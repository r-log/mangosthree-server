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
#include "entities/player/Player.h"
#include "entities/player/PlayerRegistry.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"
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
    }

    void RegisterProcsAndStackingScenarios(Runner& r)
    {
        r.Register(new RaidArmor());
        r.Register(new RaidAttackPower());
        r.Register(new RaidAttackSpeed());
        r.Register(new RaidBuffsReset());
        r.Register(new RaidDamageDone());
        r.Register(new RaidPhysicalTaken());
    }
}
