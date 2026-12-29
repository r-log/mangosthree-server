/**
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * MaNGOS is a full featured server for World of Warcraft, supporting
 * the following clients: 1.12.x, 2.4.3, 3.3.5a, 4.3.4a and 5.4.8
 *
 * Copyright (C) 2005-2026 MaNGOS <https://www.getmangos.eu>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 *
 * World of Warcraft, and all World of Warcraft or Warcraft art, images,
 * and lore are copyrighted by Blizzard Entertainment, Inc.
 */

#include "Harness/scenarios/priest/PriestScenarioHelpers.h"
#include "data/dbc/DBCStores.h"
#include "entities/creature/Creature.h"
#include "entities/creature/TemporarySummon.h"
#include "entities/player/Player.h"
#include "entities/player/PlayerRegistry.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCasting.h"
#include "entities/unit/UnitCombat.h"
#include "maps/Map.h"
#include "spells/auras/SpellAuras.h"

#include <cmath>
#include <functional>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosProcsAndStacking.cpp
 * @brief The scenarios of which auras count, proc, stand together and break (3440 on).
 *
 * The auras are put on whoever the scenario needs, whatever class gives them: the caster is a level 85 human priest
 * with no talents, the target a Camel ten yards ahead.
 */

namespace Harness
{
    using namespace PriestScenarios;

    namespace
    {
        typedef std::map<std::string, int64> Reads;

        /// The base of these scenarios: a step per entry of Waits(), each doing its work at its act (Act) by call, and
        /// the verdict read from what the steps kept (Judge).
        class ProcStackScenario : public PriestAbsorbScenario
        {
        public:
            ProcStackScenario(char const* name, int order, char const* ownCategory)
                : PriestAbsorbScenario(name, order, ownCategory) {}

        protected:
            bool Heals() const override { return true; }
            bool TakesDamage() const override { return true; }
            std::vector<SpellPrint> Prints() const override { return std::vector<SpellPrint>(); }

            /// The time each step stands before the next; one entry a step.
            virtual std::vector<uint32> Waits() const { return { 1000 }; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 everyMs : Waits())
                {
                    steps.push_back(Wait(everyMs));
                }
                return steps;
            }

            virtual void Act(uint32 k, Player& p, Creature& camel, Reads& reads) = 0;

            /// The measured values as text, and in `ok` whether they are the wanted ones.
            virtual std::string Judge(Reads const& reads, bool& ok) const = 0;

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!atRead && p && camel)
                {
                    Act(k, *p, *camel, st.seen[0].reads);
                    ++st.seen[0].reads["acted"];
                }
            }

            std::string Own(St const& st) const override
            {
                if (Kept(st, 0, "acted") != int64(Waits().size()))
                {
                    return "INVALID(a step did not run)";
                }
                bool ok = false;
                std::string const value = Judge(st.seen[0].reads, ok);
                return value + (ok ? "(OK)" : "(BUG)");
            }

            static int64 Read(Reads const& reads, char const* name)
            {
                Reads::const_iterator i = reads.find(name);
                return i == reads.end() ? -2 : i->second;
            }

            static std::string Field(Reads const& reads, char const* name)
            {
                return std::string(name) + "=" + Shown(Read(reads, name));
            }

            static std::string Fields(Reads const& reads, std::vector<char const*> const& names)
            {
                std::string out;
                for (char const* name : names)
                {
                    out += (out.empty() ? "" : ",") + Field(reads, name);
                }
                return out;
            }

            /// The aura of `spell` put on `unit` from `caster` as PutReadyAura puts it, every effect's amount divided by
            /// `divide` before the unit takes the holder.
            static void PutDivided(Unit& unit, uint32 spell, Unit& caster, int32 divide)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                if (!info)
                {
                    return;
                }
                SpellAuraHolder* holder = CreateSpellAuraHolder(info, &unit, &caster);
                for (uint32 i = 0; i < MAX_EFFECT_INDEX; ++i)
                {
                    SpellEffectEntry const* effect = info->GetSpellEffect(SpellEffectIndex(i));
                    if (effect && effect->Effect < TOTAL_SPELL_EFFECTS &&
                        (IsAreaAuraEffect(effect->Effect) || effect->Effect == SPELL_EFFECT_APPLY_AURA ||
                         effect->Effect == SPELL_EFFECT_PERSISTENT_AREA_AURA))
                    {
                        Aura* aura = CreateAura(info, SpellEffectIndex(i), NULL, holder, &unit, &caster);
                        aura->GetModifier()->m_amount /= divide;
                        holder->AddAura(aura, SpellEffectIndex(i));
                    }
                }
                if (unit.Auras().AddSpellAuraHolder(holder))
                {
                    holder->SetState(SPELLAURAHOLDER_STATE_READY);
                }
            }

            static int64 Held(Unit& unit, uint32 spell)
            {
                return unit.Auras().GetSpellAuraHolder(spell) ? 1 : 0;
            }

            /// The holders of `spell` on `unit` that `caster` put there.
            static int64 HeldOf(Unit& unit, uint32 spell, Unit& caster)
            {
                int64 held = 0;
                UnitAuras::SpellAuraHolderBounds const bounds = unit.Auras().GetSpellAuraHolderBounds(spell);
                for (UnitAuras::SpellAuraHolderMap::const_iterator i = bounds.first; i != bounds.second; ++i)
                {
                    held += i->second->GetCasterGuid() == caster.GetObjectGuid() ? 1 : 0;
                }
                return held;
            }

            /// Whether `payload` names `spell` after `guids` packed guids and `skip` further bytes.
            static bool NamesSpell(std::vector<uint8> const& payload, uint32 guids, uint32 skip, uint32 spell)
            {
                size_t pos = 0;
                for (uint32 guid = 0; guid < guids; ++guid)
                {
                    if (pos >= payload.size())
                    {
                        return false;
                    }
                    uint8 bits = payload[pos++];
                    for (; bits; bits >>= 1)
                    {
                        pos += bits & 1;
                    }
                }
                pos += skip;
                if (pos + 4 > payload.size())
                {
                    return false;
                }
                uint32 const named = uint32(payload[pos]) | uint32(payload[pos + 1]) << 8 |
                                     uint32(payload[pos + 2]) << 16 | uint32(payload[pos + 3]) << 24;
                return named == spell;
            }

            /// The packets of `opcode` recorded from index `from` on that name `spell` (NamesSpell).
            int64 CountNaming(size_t from, uint16 opcode, uint32 guids, uint32 skip, uint32 spell) const
            {
                int64 count = 0;
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = from; i < packets.size(); ++i)
                {
                    if (packets[i].opcode == opcode && NamesSpell(packets[i].payload, guids, skip, spell))
                    {
                        ++count;
                    }
                }
                return count;
            }

            static void ReadyToCast(Player& p)
            {
                p.SetPower(POWER_MANA, p.GetMaxPower(POWER_MANA));
            }
        };

        /**
         * One raid effect from two classes. A weak and a strong one (their amounts divided as the scenario says) are
         * measured alone, then together, then with the strong one gone, then with both gone; each value in thousandths
         * of the bare one. OK when both together read as the strong one alone, the weak one counts again when the strong
         * one leaves, and the value ends bare.
         */
        class RaidPair : public ProcStackScenario
        {
        public:
            RaidPair(char const* name, int order, uint32 weak, int32 weakDivide, uint32 strong)
                : ProcStackScenario(name, order, "raidPair"), m_weak(weak), m_weakDivide(weakDivide), m_strong(strong) {}

        protected:
            /// The unit the two auras sit on.
            virtual Unit& Bearer(Player& p, Creature& camel) const = 0;
            virtual double Value(Player& p, Creature& camel) const = 0;
            virtual void Prime(Player& /*p*/, Creature& /*camel*/, bool /*apply*/) const {}

            void Act(uint32 /*k*/, Player& p, Creature& camel, Reads& reads) override
            {
                Prime(p, camel, true);
                Unit& on = Bearer(p, camel);
                double const bare = Value(p, camel);
                auto thousandths = [&]() { return bare > 0.0 ? int64(std::llround(Value(p, camel) * 1000.0 / bare)) : -1; };
                PutDivided(on, m_weak, p, m_weakDivide);
                reads["weak"] = thousandths();
                on.Auras().RemoveAurasDueToSpell(m_weak);
                PutDivided(on, m_strong, p, 1);
                reads["strong"] = thousandths();
                on.Auras().RemoveAurasDueToSpell(m_strong);
                PutDivided(on, m_weak, p, m_weakDivide);
                PutDivided(on, m_strong, p, 1);
                reads["held"] = Held(on, m_weak) + Held(on, m_strong);
                reads["both"] = thousandths();
                on.Auras().RemoveAurasDueToSpell(m_strong);
                reads["weakLeft"] = thousandths();
                on.Auras().RemoveAurasDueToSpell(m_weak);
                reads["end"] = thousandths();
                Prime(p, camel, false);
            }

            std::string Judge(Reads const& reads, bool& ok) const override
            {
                ok = Read(reads, "held") == 2 && Read(reads, "weak") != 1000 &&
                     Near(Read(reads, "both"), Read(reads, "strong")) && !Near(Read(reads, "strong"), Read(reads, "weak")) &&
                     Near(Read(reads, "weakLeft"), Read(reads, "weak")) && Near(Read(reads, "end"), 1000);
                return Fields(reads, { "weak", "strong", "held", "both", "weakLeft", "end" });
            }

            static bool Near(int64 a, int64 b) { return a - b <= 1 && b - a <= 1; }

        private:
            uint32 m_weak;
            int32 m_weakDivide;
            uint32 m_strong;
        };

        /// S3440 `raid-armor-debuff-strongest`: Sunder Armor (58567, 4%) and Expose Armor (8647, 12%) on a Camel given
        /// 10000 armor. OK at `weak=960,strong=880,held=2,both=880,weakLeft=960,end=1000`.
        class RaidArmor : public RaidPair
        {
        public:
            RaidArmor() : RaidPair("raid-armor-debuff-strongest", 3440, 58567, 1, 8647) {}

        protected:
            Unit& Bearer(Player& /*p*/, Creature& camel) const override { return camel; }
            double Value(Player& /*p*/, Creature& camel) const override { return double(camel.GetArmor()); }
            void Prime(Player& /*p*/, Creature& camel, bool apply) const override
            {
                camel.HandleStatModifier(UNIT_MOD_ARMOR, TOTAL_VALUE, 10000.0f, apply);
            }
        };

        /// S3441 `raid-attack-power-strongest`: Trueshot Aura (19506) at half its 20% and Blessing of Might (79102, 20%)
        /// on the priest, given 1000 attack power. OK at `weak=1100,strong=1200,held=2,both=1200,weakLeft=1100,end=1000`.
        class RaidAttackPower : public RaidPair
        {
        public:
            RaidAttackPower() : RaidPair("raid-attack-power-strongest", 3441, 19506, 2, 79102) {}

        protected:
            Unit& Bearer(Player& p, Creature& /*camel*/) const override { return p; }
            double Value(Player& p, Creature& /*camel*/) const override
            {
                return double(p.GetTotalAttackPowerValue(BASE_ATTACK));
            }
            void Prime(Player& p, Creature& /*camel*/, bool apply) const override
            {
                p.HandleStatModifier(UNIT_MOD_ATTACK_POWER, TOTAL_VALUE, 1000.0f, apply);
            }
        };

        /// S3442 `raid-attack-speed-strongest`: Hunting Party (53290) at half its 10% and Windfury Totem (8515, 10%) on
        /// the priest; the value is his main hand's swing time. OK at
        /// `weak=952,strong=909,held=2,both=909,weakLeft=952,end=1000`.
        class RaidAttackSpeed : public RaidPair
        {
        public:
            RaidAttackSpeed() : RaidPair("raid-attack-speed-strongest", 3442, 53290, 2, 8515) {}

        protected:
            Unit& Bearer(Player& p, Creature& /*camel*/) const override { return p; }
            double Value(Player& p, Creature& /*camel*/) const override
            {
                return double(p.GetFloatValue(UNIT_FIELD_BASEATTACKTIME));
            }
        };

        /// S3444 `raid-damage-done-debuff-strongest`: Curse of Weakness (702) at half its 10% and Demoralizing Shout
        /// (1160, 10%) on the Camel; the value is its least swing damage. OK at
        /// `weak=950,strong=900,held=2,both=900,weakLeft=950,end=1000`.
        class RaidDamageDone : public RaidPair
        {
        public:
            RaidDamageDone() : RaidPair("raid-damage-done-debuff-strongest", 3444, 702, 2, 1160) {}

        protected:
            Unit& Bearer(Player& /*p*/, Creature& camel) const override { return camel; }
            double Value(Player& /*p*/, Creature& camel) const override
            {
                return double(camel.GetFloatValue(UNIT_FIELD_MINDAMAGE));
            }
        };

        /// S3445 `raid-physical-vulnerability-once`: Savage Combat (58684, 2%) and Blood Frenzy (30070, 4%) on the
        /// Camel; the value is what a 10000 swing of the priest's is worth on it. OK at
        /// `weak=1020,strong=1040,held=2,both=1040,weakLeft=1020,end=1000`.
        class RaidPhysicalTaken : public RaidPair
        {
        public:
            RaidPhysicalTaken() : RaidPair("raid-physical-vulnerability-once", 3445, 58684, 1, 30070) {}

        protected:
            Unit& Bearer(Player& /*p*/, Creature& camel) const override { return camel; }
            double Value(Player& p, Creature& camel) const override
            {
                return double(camel.Combat().MeleeDamageBonusTaken(&p, 10000, BASE_ATTACK));
            }
        };

        /**
         * S3443 `raid-buffs-survive-stat-reset`: the priest holds Trueshot Aura at half strength and Blessing of Might,
         * Sunder Armor and Expose Armor, while the call of the `.reset stats` command (InitStatsForLevel) takes all his
         * auras' mods off and puts them back. Attack power and armor in thousandths of the bare ones. OK at
         * `ap=1200,armor=880,apAfter=1200,armorAfter=880,apEnd=1000,armorEnd=1000`.
         */
        class RaidBuffsReset : public ProcStackScenario
        {
        public:
            RaidBuffsReset() : ProcStackScenario("raid-buffs-survive-stat-reset", 3443, "statReset") {}

        protected:
            void Act(uint32 /*k*/, Player& p, Creature& /*camel*/, Reads& reads) override
            {
                p.HandleStatModifier(UNIT_MOD_ATTACK_POWER, TOTAL_VALUE, 1000.0f, true);
                p.HandleStatModifier(UNIT_MOD_ARMOR, TOTAL_VALUE, 10000.0f, true);
                p.InitStatsForLevel(true);
                double const ap = p.GetTotalAttackPowerValue(BASE_ATTACK);
                double const armor = p.GetArmor();
                auto note = [&](char const* apName, char const* armorName)
                {
                    reads[apName] = ap > 0.0 ? int64(std::llround(p.GetTotalAttackPowerValue(BASE_ATTACK) * 1000.0 / ap)) : -1;
                    reads[armorName] = armor > 0.0 ? int64(std::llround(p.GetArmor() * 1000.0 / armor)) : -1;
                };
                PutDivided(p, 19506, p, 2);
                PutDivided(p, 79102, p, 1);
                PutDivided(p, 58567, p, 1);
                PutDivided(p, 8647, p, 1);
                reads["held"] = Held(p, 19506) + Held(p, 79102) + Held(p, 58567) + Held(p, 8647);
                note("ap", "armor");
                p.InitStatsForLevel(true);
                note("apAfter", "armorAfter");
                for (uint32 spell : { 19506u, 79102u, 58567u, 8647u })
                {
                    p.Auras().RemoveAurasDueToSpell(spell);
                }
                note("apEnd", "armorEnd");
                p.HandleStatModifier(UNIT_MOD_ATTACK_POWER, TOTAL_VALUE, 1000.0f, false);
                p.HandleStatModifier(UNIT_MOD_ARMOR, TOTAL_VALUE, 10000.0f, false);
            }

            std::string Judge(Reads const& reads, bool& ok) const override
            {
                auto within = [&](char const* name, int64 wanted)
                {
                    return Read(reads, name) >= wanted - 1 && Read(reads, name) <= wanted + 1;
                };
                ok = Read(reads, "held") == 4 && within("ap", 1200) && within("armor", 880) && within("apAfter", 1200) &&
                     within("armorAfter", 880) && within("apEnd", 1000) && within("armorEnd", 1000);
                return Fields(reads, { "held", "ap", "armor", "apAfter", "armorAfter", "apEnd", "armorEnd" });
            }
        };

        /**
         * S3446 `classless-spell-keeps-modifier-charge`: Nature's Swiftness (16188, one charge) on the priest, who casts
         * Every Man for Himself (59752, no class options) and then Lightning Bolt (403, of its mask). `classless` is 1
         * when the first cast went off (its cooldown runs). OK at `classless=1,kept=1,left=0`.
         */
        class ModifierCharge : public ProcStackScenario
        {
        public:
            ModifierCharge() : ProcStackScenario("classless-spell-keeps-modifier-charge", 3446, "modCharge") {}

        protected:
            void Act(uint32 /*k*/, Player& p, Creature& camel, Reads& reads) override
            {
                PutReadyAura(&p, 16188, kAuraMs);
                ReadyToCast(p);
                p.CastSpell(&p, 59752, false);
                reads["classless"] = p.HasSpellCooldown(59752) ? 1 : 0;
                reads["kept"] = Held(p, 16188);
                ReadyToCast(p);
                p.CastSpell(&camel, 403, false);
                reads["left"] = Held(p, 16188);
                p.Auras().RemoveAurasDueToSpell(16188);
            }

            std::string Judge(Reads const& reads, bool& ok) const override
            {
                ok = Read(reads, "classless") == 1 && Read(reads, "kept") == 1 && Read(reads, "left") == 0;
                return Fields(reads, { "classless", "kept", "left" });
            }
        };

        /**
         * S3447 `seed-leaves-other-corruption`: the Camel holds Corruption (172) of two casters, the priest and the
         * Camel itself; then the priest's Seed of Corruption (27243) goes on it. OK at `before=2,seed=1,others=1,own=0`.
         */
        class SeedAndCorruption : public ProcStackScenario
        {
        public:
            SeedAndCorruption() : ProcStackScenario("seed-leaves-other-corruption", 3447, "seed") {}

        protected:
            void Act(uint32 /*k*/, Player& p, Creature& camel, Reads& reads) override
            {
                PutReadyAura(&camel, 172, kAuraMs, &camel);
                PutReadyAura(&camel, 172, kAuraMs, &p);
                reads["before"] = HeldOf(camel, 172, camel) + HeldOf(camel, 172, p);
                PutReadyAura(&camel, 27243, kAuraMs, &p);
                reads["seed"] = HeldOf(camel, 27243, p);
                reads["others"] = HeldOf(camel, 172, camel);
                reads["own"] = HeldOf(camel, 172, p);
                camel.Auras().RemoveAurasDueToSpell(172);
                camel.Auras().RemoveAurasDueToSpell(27243);
            }

            std::string Judge(Reads const& reads, bool& ok) const override
            {
                ok = Read(reads, "before") == 2 && Read(reads, "seed") == 1 && Read(reads, "others") == 1 &&
                     Read(reads, "own") == 0;
                return Fields(reads, { "before", "seed", "others", "own" });
            }
        };

        /**
         * S3448 `anti-magic-shell-sheds-traps`: the priest holds the ground auras of Ice Trap (13810) and Explosive Trap
         * (13812), then casts Anti-Magic Shell (48707) on himself; `immune` counts which of the two the shell then keeps
         * off him. OK at `before=2,shell=1,left=0,immune=2`.
         */
        class ShellAndTraps : public ProcStackScenario
        {
        public:
            ShellAndTraps() : ProcStackScenario("anti-magic-shell-sheds-traps", 3448, "shellTraps") {}

        protected:
            void Act(uint32 /*k*/, Player& p, Creature& camel, Reads& reads) override
            {
                PutReadyAura(&p, 13810, kAuraMs, &camel);
                PutReadyAura(&p, 13812, kAuraMs, &camel);
                reads["before"] = Held(p, 13810) + Held(p, 13812);
                p.CastSpell(&p, 48707, true);
                reads["shell"] = Held(p, 48707);
                reads["left"] = Held(p, 13810) + Held(p, 13812);
                SpellEntry const* ice = sSpellStore.LookupEntry(13810);
                SpellEntry const* fire = sSpellStore.LookupEntry(13812);
                reads["immune"] = (ice && p.IsImmuneToSpellEffect(ice, EFFECT_INDEX_0, false) ? 1 : 0) +
                                  (fire && p.IsImmuneToSpellEffect(fire, EFFECT_INDEX_1, false) ? 1 : 0);
                for (uint32 spell : { 13810u, 13812u, 48707u })
                {
                    p.Auras().RemoveAurasDueToSpell(spell);
                }
            }

            std::string Judge(Reads const& reads, bool& ok) const override
            {
                ok = Read(reads, "before") == 2 && Read(reads, "shell") == 1 && Read(reads, "left") == 0 &&
                     Read(reads, "immune") == 2;
                return Fields(reads, { "before", "shell", "left", "immune" });
            }
        };

        /**
         * S3700 `ground-aura-back-at-next-pulse`: the priest lays an Ice Trap's ground (13810) under the Camel; 1.1 s
         * later its slow is taken off the Camel by call (`before` 1 if he held it). `soon` is whether he holds it half a
         * second after that, `later` one second after that, the Camel inside all along. OK at `before=1,soon=0,later=1`.
         */
        class GroundAuraPulse : public ProcStackScenario
        {
        public:
            GroundAuraPulse() : ProcStackScenario("ground-aura-back-at-next-pulse", 3700, "groundPulse") {}

        protected:
            std::vector<uint32> Waits() const override { return { 1100, 500, 1000, 1000 }; }

            void Act(uint32 k, Player& p, Creature& camel, Reads& reads) override
            {
                switch (k)
                {
                    case 0:
                        p.CastSpell(camel.Where().X(), camel.Where().Y(), camel.Where().Z(), 13810, true);
                        break;
                    case 1:
                        reads["before"] = Held(camel, 13810);
                        camel.Auras().RemoveAurasDueToSpell(13810);
                        break;
                    case 2:
                        reads["soon"] = Held(camel, 13810);
                        break;
                    default:
                        reads["later"] = Held(camel, 13810);
                        p.Casting().RemoveDynObject(13810);
                        camel.Auras().RemoveAurasDueToSpell(13810);
                        break;
                }
            }

            std::string Judge(Reads const& reads, bool& ok) const override
            {
                ok = Read(reads, "before") == 1 && Read(reads, "soon") == 0 && Read(reads, "later") == 1;
                return Fields(reads, { "before", "soon", "later" });
            }
        };

        /// S3449 `cloak-of-shadows-immunity`: the priest casts Cloak of Shadows (31224) on himself; the duration of the
        /// immunity (81549) it then gives, -1 for none. OK at `immunityMs=1000`.
        class CloakImmunity : public ProcStackScenario
        {
        public:
            CloakImmunity() : ProcStackScenario("cloak-of-shadows-immunity", 3449, "cloak") {}

        protected:
            void Act(uint32 /*k*/, Player& p, Creature& /*camel*/, Reads& reads) override
            {
                p.CastSpell(&p, 31224, true);
                SpellAuraHolder const* holder = p.Auras().GetSpellAuraHolder(81549);
                reads["immunityMs"] = holder ? holder->GetAuraMaxDuration() : -1;
                p.Auras().RemoveAurasDueToSpell(81549);
                p.Auras().RemoveAurasDueToSpell(31224);
            }

            std::string Judge(Reads const& reads, bool& ok) const override
            {
                ok = Read(reads, "immunityMs") == 1000;
                return Field(reads, "immunityMs");
            }
        };

        /**
         * S3450 `same-icon-pairs-stand-together`: Power Word: Barrier's ward (81782) then Divine Guardian (70940) on the
         * priest, and Entrapment (19185) then Entangling Roots (339) on the Camel; the auras of each pair then held.
         * OK at `wards=2,roots=2`.
         */
        class IconPairs : public ProcStackScenario
        {
        public:
            IconPairs() : ProcStackScenario("same-icon-pairs-stand-together", 3450, "iconPairs") {}

        protected:
            void Act(uint32 /*k*/, Player& p, Creature& camel, Reads& reads) override
            {
                PutReadyAura(&p, 81782, kAuraMs);
                PutReadyAura(&p, 70940, kAuraMs);
                reads["wards"] = Held(p, 81782) + Held(p, 70940);
                PutReadyAura(&camel, 19185, kAuraMs, &p);
                PutReadyAura(&camel, 339, kAuraMs, &p);
                reads["roots"] = Held(camel, 19185) + Held(camel, 339);
                p.Auras().RemoveAurasDueToSpell(81782);
                p.Auras().RemoveAurasDueToSpell(70940);
                camel.Auras().RemoveAurasDueToSpell(19185);
                camel.Auras().RemoveAurasDueToSpell(339);
            }

            std::string Judge(Reads const& reads, bool& ok) const override
            {
                ok = Read(reads, "wards") == 2 && Read(reads, "roots") == 2;
                return Fields(reads, { "wards", "roots" });
            }
        };

        /// The priest's Smite (585) at the Camel, cast again until it takes health (kTries at most); the index of the
        /// first packet of the cast that did, or `none` when no cast did.
        template <class Packets>
        size_t SmiteUntilHit(Player& p, Creature& camel, Packets const& packets)
        {
            for (uint32 tries = 0; tries < 20; ++tries)
            {
                size_t const from = packets.size();
                uint32 const health = camel.GetHealth();
                p.SetPower(POWER_MANA, p.GetMaxPower(POWER_MANA));
                p.CastSpell(&camel, 585, true);
                if (camel.GetHealth() < health)
                {
                    return from;
                }
            }
            return size_t(-1);
        }

        /**
         * S3702 `replenishment-starts-no-helpful-procs`: the priest holds Blessing of Life (38332), which gives the unit
         * his heals land on Fecundity (38333), and casts Replenishment (57669) as the class scripts do, then a plain
         * heal (69733). OK at `replenished=1,fromReplenishment=0,fromHeal=1`.
         */
        class ReplenishmentProcs : public ProcStackScenario
        {
        public:
            ReplenishmentProcs() : ProcStackScenario("replenishment-starts-no-helpful-procs", 3702, "replenishProc") {}

        protected:
            void Act(uint32 /*k*/, Player& p, Creature& /*camel*/, Reads& reads) override
            {
                PutReadyAura(&p, 38332, kAuraMs);
                p.CastSpell(&p, 57669, true);
                reads["replenished"] = Held(p, 57669);
                reads["fromReplenishment"] = Held(p, 38333);
                p.Auras().RemoveAurasDueToSpell(38333);
                p.CastSpell(&p, 69733, true);
                reads["fromHeal"] = Held(p, 38333);
                for (uint32 spell : { 38332u, 38333u, 57669u })
                {
                    p.Auras().RemoveAurasDueToSpell(spell);
                }
            }

            std::string Judge(Reads const& reads, bool& ok) const override
            {
                ok = Read(reads, "replenished") == 1 && Read(reads, "fromReplenishment") == 0 &&
                     Read(reads, "fromHeal") == 1;
                return Fields(reads, { "replenished", "fromReplenishment", "fromHeal" });
            }
        };

        /**
         * S3451 `direct-damage-aura-outlasts-ticks`: Hurl Net (77682, broken by direct damage only) on the Camel beside
         * the priest's Shadow Word: Pain (589); 4.1 s later, after a tick, and then after a Smite that hits. OK at
         * `ticked=yes,afterTick=1,hit=1,afterHit=0`.
         */
        class DirectDamageBreak : public ProcStackScenario
        {
        public:
            DirectDamageBreak() : ProcStackScenario("direct-damage-aura-outlasts-ticks", 3451, "directBreak") {}

        protected:
            std::vector<uint32> Waits() const override { return { 4100, 1000 }; }

            void Act(uint32 k, Player& p, Creature& camel, Reads& reads) override
            {
                if (k == 0)
                {
                    PutReadyAura(&camel, 77682, kAuraMs, &p);
                    for (uint32 tries = 0; tries < 20 && !Held(camel, 589); ++tries)
                    {
                        p.CastSpell(&camel, 589, true);
                    }
                    reads["put"] = Held(camel, 77682);
                    reads["from"] = int64(m_rec.Packets().size());
                    return;
                }
                reads["ticks"] = CountNaming(size_t(Read(reads, "from")), SMSG_PERIODICAURALOG, 2, 0, 589);
                reads["afterTick"] = Held(camel, 77682);
                reads["hit"] = SmiteUntilHit(p, camel, m_rec.Packets()) != size_t(-1) ? 1 : 0;
                reads["afterHit"] = Held(camel, 77682);
                camel.Auras().RemoveAurasDueToSpell(77682);
                camel.Auras().RemoveAurasDueToSpell(589);
            }

            std::string Judge(Reads const& reads, bool& ok) const override
            {
                ok = Read(reads, "put") == 1 && Read(reads, "ticks") > 0 && Read(reads, "afterTick") == 1 &&
                     Read(reads, "hit") == 1 && Read(reads, "afterHit") == 0;
                return std::string("ticked=") + (Read(reads, "ticks") > 0 ? "yes" : "no") + "," +
                       Fields(reads, { "put", "afterTick", "hit", "afterHit" });
            }
        };

        /**
         * S3704 `area-sees-from-the-ground`: a pole on the plain (the one of the Healing Rain scenario 3027), a Camel
         * three yards behind it from the priest and one three yards in front of it; a Blizzard pulse (42208) cast at the
         * first Camel's place. `seen` is whether the priest and the place see each Camel, `hidden` and `shadowed` whether
         * the pulse took health from the one behind and the one in front. OK at `priestSeesHidden=0,placeSeesHidden=1,
         * priestSeesShadowed=1,placeSeesShadowed=0,hidden=1,shadowed=0`.
         */
        class AreaSightFromGround : public ProcStackScenario
        {
        public:
            AreaSightFromGround() : ProcStackScenario("area-sees-from-the-ground", 3704, "areaSight") {}

        protected:
            void Act(uint32 /*k*/, Player& p, Creature& camel, Reads& reads) override
            {
                float const poleX = -3112.07f;              // the axis of a pole on the plain
                float const poleY = -234.49f;
                float const dx = poleX - p.Where().X();
                float const dy = poleY - p.Where().Y();
                float const length = std::sqrt(dx * dx + dy * dy);
                auto const beside = [&](float yards)
                {
                    float const x = poleX + yards * dx / length;
                    float const y = poleY + yards * dy / length;
                    Load(x, y);
                    return SpawnTarget(kCamel, 85, x, y, Ground(x, y, camel.Where().Z()), 0.0f);
                };
                Creature* behind = beside(3.0f);
                Creature* before = beside(-3.0f);
                if (!behind || !before)
                {
                    return;
                }
                p.CastSpell(&p, 13843, true);               // Precision: no miss at its own level
                Geometry::Vector3 const place(behind->Where().X(), behind->Where().Y(), behind->Where().Z());
                reads["priestSeesHidden"] = HasLineOfSight(*behind, p) ? 1 : 0;
                reads["placeSeesHidden"] = HasLineOfSight(*behind, place) ? 1 : 0;
                reads["priestSeesShadowed"] = HasLineOfSight(*before, p) ? 1 : 0;
                reads["placeSeesShadowed"] = HasLineOfSight(*before, place) ? 1 : 0;
                behind->SetHealth(behind->GetMaxHealth());
                before->SetHealth(before->GetMaxHealth());
                p.CastSpell(place.x, place.y, place.z, 42208, true);
                reads["hidden"] = behind->GetHealth() < behind->GetMaxHealth() ? 1 : 0;
                reads["shadowed"] = before->GetHealth() < before->GetMaxHealth() ? 1 : 0;
                static_cast<TemporarySummon*>(behind)->UnSummon();
                static_cast<TemporarySummon*>(before)->UnSummon();
                p.Auras().RemoveAurasDueToSpell(13843);
            }

            std::string Judge(Reads const& reads, bool& ok) const override
            {
                ok = Read(reads, "priestSeesHidden") == 0 && Read(reads, "placeSeesHidden") == 1 &&
                     Read(reads, "priestSeesShadowed") == 1 && Read(reads, "placeSeesShadowed") == 0 &&
                     Read(reads, "hidden") == 1 && Read(reads, "shadowed") == 0;
                return Fields(reads, { "priestSeesHidden", "placeSeesHidden", "priestSeesShadowed",
                                       "placeSeesShadowed", "hidden", "shadowed" });
            }
        };

        /**
         * S3452 `frost-root-sent-again-on-hit`: Frost Nova's root (122) on the Camel, then at once a Smite that hits it
         * (within the half second in which no hit breaks a root); `resent` counts the aura updates naming 122 from that
         * cast. OK at `hit=1,left=1,resent=1`.
         */
        class FrostRootResent : public ProcStackScenario
        {
        public:
            FrostRootResent() : ProcStackScenario("frost-root-sent-again-on-hit", 3452, "freeze") {}

        protected:
            void Act(uint32 /*k*/, Player& p, Creature& camel, Reads& reads) override
            {
                PutReadyAura(&camel, 122, 8000, &p);
                reads["put"] = Held(camel, 122);
                size_t const from = SmiteUntilHit(p, camel, m_rec.Packets());
                reads["hit"] = from != size_t(-1) ? 1 : 0;
                reads["left"] = Held(camel, 122);
                // an aura update: the packed guid, the slot, the spell
                reads["resent"] = from != size_t(-1) ? CountNaming(from, SMSG_AURA_UPDATE, 1, 1, 122) : -1;
                camel.Auras().RemoveAurasDueToSpell(122);
            }

            std::string Judge(Reads const& reads, bool& ok) const override
            {
                ok = Read(reads, "put") == 1 && Read(reads, "hit") == 1 && Read(reads, "left") == 1 &&
                     Read(reads, "resent") == 1;
                return Fields(reads, { "put", "hit", "left", "resent" });
            }
        };

        /**
         * S3703 `maelstrom-gained-mid-cast`: the priest begins a Lightning Bolt (403); 0.7 s into it he is given a
         * Maelstrom Weapon (53817); after it ends `mid` is whether he still holds the buff. He casts Lightning Bolt again
         * and `after` is whether he holds it once that one ended. OK at `casting=1,mid=1,after=0`.
         */
        class MaelstromMidCast : public ProcStackScenario
        {
        public:
            MaelstromMidCast() : ProcStackScenario("maelstrom-gained-mid-cast", 3703, "maelstromMid") {}

        protected:
            std::vector<uint32> Waits() const override { return { 700, 3000, 3000, 1000 }; }

            std::vector<SpellPrint> Prints() const override
            {
                return {
                    { 53817, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 140737488355779 }, { "eff0.EffectSpellClassMask.Flags2", 1114112 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 272 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 140737488355779 }, { "eff1.EffectSpellClassMask.Flags2", 1114112 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", -20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 14 }, { "eff2.EffectSpellClassMask.Flags", 140737488355779 }, { "eff2.EffectSpellClassMask.Flags2", 1114112 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } }
                };
            }

            void Act(uint32 k, Player& p, Creature& camel, Reads& reads) override
            {
                p.SetPower(POWER_MANA, p.GetMaxPower(POWER_MANA));
                switch (k)
                {
                    case 0:
                        p.CastSpell(&camel, 403, false);
                        break;
                    case 1:
                        reads["casting"] = p.Casting().IsNonMeleeSpellCasted(false) ? 1 : 0;
                        PutReadyAura(&p, 53817, kAuraMs);
                        break;
                    case 2:
                        reads["mid"] = Held(p, 53817);
                        p.CastSpell(&camel, 403, false);
                        break;
                    default:
                        reads["after"] = Held(p, 53817);
                        p.Auras().RemoveAurasDueToSpell(53817);
                        break;
                }
            }

            std::string Judge(Reads const& reads, bool& ok) const override
            {
                ok = Read(reads, "casting") == 1 && Read(reads, "mid") == 1 && Read(reads, "after") == 0;
                return Fields(reads, { "casting", "mid", "after" });
            }
        };

        /**
         * S3453 `elunes-wrath-spent-by-starfire`: Elune's Wrath (64823) on the priest, who casts Starfire (2912) at the
         * Camel. It needs the world's proc row of 64823 to give a chance. OK at `put=1,left=0`.
         */
        class ElunesWrath : public ProcStackScenario
        {
        public:
            ElunesWrath() : ProcStackScenario("elunes-wrath-spent-by-starfire", 3453, "elunesWrath") {}

        protected:
            void Act(uint32 /*k*/, Player& p, Creature& camel, Reads& reads) override
            {
                PutReadyAura(&p, 64823, 10000);
                reads["put"] = Held(p, 64823);
                ReadyToCast(p);
                p.CastSpell(&camel, 2912, false);
                reads["left"] = Held(p, 64823);
                p.Auras().RemoveAurasDueToSpell(64823);
            }

            std::string Judge(Reads const& reads, bool& ok) const override
            {
                ok = Read(reads, "put") == 1 && Read(reads, "left") == 0;
                return Fields(reads, { "put", "left" });
            }
        };

        /**
         * S3701 `area-damage-cap`: the priest, who neither misses nor crits, casts Blizzard's pulse (42208) at the
         * Camel's place and Hellfire's (5857) around himself at one Camel, at ten and at twelve, all within both areas;
         * each is read as the health a Camel lost, the least and the most among them. OK when the one Camel's loss is
         * above 0, each of ten loses the same, and each of twelve ten twelfths of it (within 1), for both spells.
         */
        class AreaDamageCap : public ProcStackScenario
        {
        public:
            AreaDamageCap() : ProcStackScenario("area-damage-cap", 3701, "areaCap") {}

        protected:
            float TargetDistance() const override { return 5.0f; }
            std::vector<uint32> Waits() const override { return { 500, 500, 500 }; }

            void Act(uint32 k, Player& p, Creature& camel, Reads& reads) override
            {
                if (k == 0)
                {
                    m_extras.clear();
                    int32 noCrit = -100;
                    p.CastCustomSpell(&p, kCritAura, &noCrit, NULL, NULL, true);
                    p.CastSpell(&p, 13843, true);               // Precision: no miss at its own level
                }
                uint32 const camels = k == 0 ? 1u : k == 1 ? 10u : 12u;
                while (m_extras.size() + 1 < camels)
                {
                    float const x = camel.Where().X();
                    float const y = camel.Where().Y() + 0.2f * float(m_extras.size() + 1);
                    Creature* extra = SpawnTarget(kCamel, 85, x, y, Ground(x, y, camel.Where().Z()), 0.0f);
                    if (!extra)
                    {
                        break;
                    }
                    m_extras.push_back(extra->GetObjectGuid());
                }
                std::vector<Creature*> all(1, &camel);
                for (ObjectGuid const& guid : m_extras)
                {
                    if (Creature* extra = p.GetMap()->GetCreature(guid))
                    {
                        all.push_back(extra);
                    }
                }
                std::string const at = std::to_string(camels);
                reads["n" + at] = int64(all.size());
                Measure(p, camel, all, 42208, false, reads["bzLow" + at], reads["bzHigh" + at]);
                Measure(p, camel, all, 5857, true, reads["hfLow" + at], reads["hfHigh" + at]);
                if (k == 2)
                {
                    for (size_t i = 1; i < all.size(); ++i)
                    {
                        static_cast<TemporarySummon*>(all[i])->UnSummon();
                    }
                    p.Auras().RemoveAurasDueToSpell(kCritAura);
                    p.Auras().RemoveAurasDueToSpell(13843);
                }
            }

            std::string Judge(Reads const& reads, bool& ok) const override
            {
                ok = Read(reads, "n1") == 1 && Read(reads, "n10") == 10 && Read(reads, "n12") == 12;
                for (std::string const spell : { "bz", "hf" })
                {
                    int64 const one = Read(reads, (spell + "Low1").c_str());
                    ok = ok && one > 0;
                    for (char const* bound : { "Low", "High" })
                    {
                        int64 const ten = Read(reads, (spell + bound + "10").c_str());
                        int64 const twelve = Read(reads, (spell + bound + "12").c_str());
                        ok = ok && ten >= one - 1 && ten <= one + 1 &&
                             twelve * 12 >= one * 10 - 12 && twelve * 12 <= one * 10 + 12;
                    }
                }
                return Fields(reads, { "bzLow1", "bzLow10", "bzHigh10", "bzLow12", "bzHigh12",
                                       "hfLow1", "hfLow10", "hfHigh10", "hfLow12", "hfHigh12" });
            }

        private:
            /// Casts `spell` once, at himself or at the Camel's place, and keeps the least and the most health a Camel
            /// lost to it.
            static void Measure(Player& p, Creature& camel, std::vector<Creature*> const& all, uint32 spell,
                                bool aroundHim, int64& low, int64& high)
            {
                for (Creature* target : all)
                {
                    target->SetHealth(target->GetMaxHealth());
                }
                if (aroundHim)
                {
                    p.CastSpell(&p, spell, true);
                }
                else
                {
                    p.CastSpell(camel.Where().X(), camel.Where().Y(), camel.Where().Z(), spell, true);
                }
                low = -1;
                high = -1;
                for (Creature* target : all)
                {
                    int64 const lost = int64(target->GetMaxHealth()) - int64(target->GetHealth());
                    low = low < 0 || lost < low ? lost : low;
                    high = lost > high ? lost : high;
                    target->SetHealth(target->GetMaxHealth());
                }
            }

            std::vector<ObjectGuid> m_extras;
        };

        /**
         * S3454 `meteor-fists-fires-at-each-hit`: the Camel holds Meteor Fists (66808) and swings twelve times at the
         * priest, who faces away. `landed` counts the swings that took health, `fired` the damage lines of its triggered
         * blow (66809), which may itself miss. It needs the world's proc row of 66808 to give a chance. OK when at least
         * six swings in ten that landed fired.
         */
        class MeteorFists : public ProcStackScenario
        {
        public:
            MeteorFists() : ProcStackScenario("meteor-fists-fires-at-each-hit", 3454, "meteorFists") {}

        protected:
            /// Away from the Camel, so that he neither parries nor blocks its swing.
            float PlayerFacing() const override { return M_PI_F; }

            void Act(uint32 /*k*/, Player& p, Creature& camel, Reads& reads) override
            {
                PutReadyAura(&camel, 66808, kAuraMs);
                size_t const from = m_rec.Packets().size();
                int64 landed = 0;
                for (uint32 swing = 0; swing < 12; ++swing)
                {
                    p.SetHealth(p.GetMaxHealth());
                    camel.Combat().AttackerStateUpdate(&p);
                    landed += p.GetHealth() < p.GetMaxHealth() ? 1 : 0;
                }
                reads["landed"] = landed;
                // a spell's damage line: the target's and the attacker's packed guids, the spell
                reads["fired"] = CountNaming(from, SMSG_SPELLNONMELEEDAMAGELOG, 2, 0, 66809);
                camel.Auras().RemoveAurasDueToSpell(66808);
                p.SetHealth(p.GetMaxHealth());
            }

            std::string Judge(Reads const& reads, bool& ok) const override
            {
                ok = Read(reads, "landed") > 0 && Read(reads, "fired") > 0 &&
                     Read(reads, "fired") * 10 >= Read(reads, "landed") * 6;
                return Fields(reads, { "landed", "fired" });
            }
        };
    }

    void RegisterProcsAndStackingScenarios(Runner& r)
    {
        r.Register(new RaidArmor());
        r.Register(new RaidAttackPower());
        r.Register(new ReplenishmentProcs());
        r.Register(new RaidAttackSpeed());
        r.Register(new AreaSightFromGround());
        r.Register(new RaidBuffsReset());
        r.Register(new RaidDamageDone());
        r.Register(new AreaDamageCap());
        r.Register(new RaidPhysicalTaken());
        r.Register(new ModifierCharge());
        r.Register(new SeedAndCorruption());
        r.Register(new MaelstromMidCast());
        r.Register(new ShellAndTraps());
        r.Register(new CloakImmunity());
        r.Register(new IconPairs());
        r.Register(new DirectDamageBreak());
        r.Register(new FrostRootResent());
        r.Register(new ElunesWrath());
        r.Register(new MeteorFists());
        r.Register(new GroundAuraPulse());
    }
}
