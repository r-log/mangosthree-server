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

#include "Harness/ForcedSeams.h"
#include "Harness/scenarios/priest/PriestScenarioHelpers.h"
#include "combat/DamageInfo.h"
#include "combat/MagicResistance.h"
#include "data/dbc/DBCStores.h"
#include "entities/creature/Creature.h"
#include "entities/player/Player.h"
#include "entities/player/PlayerRegistry.h"
#include "maps/grid/CellImpl.h"
#include "maps/grid/GridNotifiersImpl.h"
#include "spells/SpellModMgr.h"
#include "spells/data/SpellMgr.h"
#include "spells/pipeline/Spell.h"
#include "spells/pipeline/SpellNotifier.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"

#include <algorithm>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosAmounts.cpp
 * @brief The scenarios of how much a blow or a heal is worth (3500 on): resistance, the done and taken steps, the
 * shields and the threat that follow a blow.
 */

namespace Harness
{
    using namespace PriestScenarios;

    namespace
    {
        typedef std::map<std::string, int64> Reads;

        /// A level 85 human priest with no talents and a Camel ten yards ahead. One step: the whole measurement is made
        /// at its act (Measure), by call, and the verdict is read from what it kept (Judge).
        class AmountScenario : public PriestAbsorbScenario
        {
        public:
            AmountScenario(char const* name, int order, char const* ownCategory)
                : PriestAbsorbScenario(name, order, ownCategory) {}

        protected:
            bool Heals() const override { return true; }
            bool TakesDamage() const override { return true; }
            std::vector<Step> Steps() const override { return { Wait(1000) }; }
            std::vector<SpellPrint> Prints() const override { return std::vector<SpellPrint>(); }

            virtual void Measure(Player& p, Creature& camel, Reads& reads) = 0;

            /// The measured values as `value`, and in `ok` whether they are the wanted ones.
            virtual std::string Judge(Reads const& reads, bool& ok) const = 0;

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k == 0 && !atRead && p && camel)
                {
                    Measure(*p, *camel, st.seen[0].reads);
                    st.seen[0].reads["measured"] = 1;
                }
            }

            std::string Own(St const& st) const override
            {
                if (Kept(st, 0, "measured") != 1)
                {
                    return "INVALID(the step did not run)";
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
        };

        /**
         * S3500 `damage-two-school-resist`: the Camel's fire resistance set to 200 and its frost resistance to 100, then
         * the other way round; the resistance it shows the priest's spell of both schools (Frostfire) is read each time.
         * OK at `fireHigh=100,frostHigh=100`; a build that reads the first school of the mask reads `fireHigh=200`.
         */
        class TwoSchoolResist : public AmountScenario
        {
        public:
            TwoSchoolResist() : AmountScenario("damage-two-school-resist", 3500, "resist") {}

        protected:
            void Measure(Player& p, Creature& camel, Reads& reads) override
            {
                uint32 const mask = SPELL_SCHOOL_MASK_FIRE | SPELL_SCHOOL_MASK_FROST;
                camel.SetResistance(SPELL_SCHOOL_FIRE, 200);
                camel.SetResistance(SPELL_SCHOOL_FROST, 100);
                reads["fireHigh"] = Combat::ResistanceAgainst(camel, p, mask);
                camel.SetResistance(SPELL_SCHOOL_FIRE, 100);
                camel.SetResistance(SPELL_SCHOOL_FROST, 200);
                reads["frostHigh"] = Combat::ResistanceAgainst(camel, p, mask);
            }

            std::string Judge(Reads const& reads, bool& ok) const override
            {
                ok = Read(reads, "fireHigh") == 100 && Read(reads, "frostHigh") == 100;
                return Field(reads, "fireHigh") + "," + Field(reads, "frostHigh");
            }
        };

        /**
         * S3501 `damage-resisted-critical`: the Camel's Shadow Shock (29712) worth a critical hit of 3000 (2000 before
         * the Camel's +50%) at the priest, whose shadow resistance is 64: below a tenth on average, so a resisted hit
         * loses one tenth. The hit is worked out again until one is resisted (kTries at most). OK at
         * `resisted=200,net=2700`: the log shows a tenth of the hit before its critical bonus, and the resisted part
         * takes its bonus with it. A build that logs the step of the whole amount reads resisted=300; one that takes
         * off the logged part alone reads net=2800.
         */
        class ResistedCritical : public AmountScenario
        {
        public:
            ResistedCritical() : AmountScenario("damage-resisted-critical", 3501, "resist") {}

        protected:
            void Measure(Player& p, Creature& camel, Reads& reads) override
            {
                SpellEntry const* shock = sSpellStore.LookupEntry(kShadowShock);
                if (!shock)
                {
                    return;
                }
                p.SetResistance(SPELL_SCHOOL_SHADOW, kResistance);
                for (uint32 n = 0; n < kTries; ++n)
                {
                    SpellNonMeleeDamage info(&camel, &p, kShadowShock, SPELL_SCHOOL_MASK_SHADOW);
                    info.damage = 3000;
                    info.HitInfo = SPELL_HIT_TYPE_CRIT;
                    p.Combat().CalculateAbsorbResistBlock(&camel, &info, shock);
                    if (info.resist)
                    {
                        reads["resisted"] = info.resist;
                        reads["net"] = info.damage;
                        break;
                    }
                }
            }

            std::string Judge(Reads const& reads, bool& ok) const override
            {
                ok = Read(reads, "resisted") == 200 && Read(reads, "net") == 2700;
                return Field(reads, "resisted") + "," + Field(reads, "net");
            }

        private:
            static constexpr uint32 kShadowShock = 29712;
            static constexpr uint32 kResistance = 64;
            static constexpr uint32 kTries = 50;
        };

        /**
         * S3833 `damage-resisted-critical-tick`: the priest's Shadow Word: Pain (589), its tick set to 2000, on the
         * Camel, whose shadow resistance is 64 (below a tenth on average, so a resisted tick loses one tenth). Each
         * tick is forced critical (3000) until one is resisted (kTries at most). OK at `resisted=200,damage=2700`: the
         * log shows a tenth of the tick before its bonus, and the resisted part takes its bonus with it; a build that
         * logs the step of the whole tick reads resisted=300.
         */
        class ResistedCriticalTick : public AmountScenario
        {
        public:
            ResistedCriticalTick() : AmountScenario("damage-resisted-critical-tick", 3833, "resist") {}

        protected:
            void Measure(Player& p, Creature& camel, Reads& reads) override
            {
                camel.SetResistance(SPELL_SCHOOL_SHADOW, kResistance);
                camel.SetMaxHealth(1000000);
                camel.SetHealth(1000000);
                PutWithAmount(&camel, kShadowWordPain, kAuraMs, 2000, &p);
                Aura* aura = camel.Auras().GetAura(kShadowWordPain, EFFECT_INDEX_0);
                if (!aura)
                {
                    return;
                }
                ForcedOutcomes::Install();
                for (uint32 n = 0; n < kTries && !reads.count("resisted"); ++n)
                {
                    size_t const from = m_rec.Packets().size();
                    ForcedOutcomes::Arm(p.GetObjectGuid(), Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Crit);
                    aura->UpdateAura(kPastAPeriodMs);
                    ReadTick(from, reads);
                }
                ForcedOutcomes::Remove();
            }

            std::string Judge(Reads const& reads, bool& ok) const override
            {
                ok = Read(reads, "resisted") == 200 && Read(reads, "damage") == 2700;
                return Field(reads, "resisted") + "," + Field(reads, "damage");
            }

        private:
            /// The first resisted tick of Shadow Word: Pain logged since `from`.
            void ReadTick(size_t from, Reads& reads) const
            {
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = from; i < packets.size(); ++i)
                {
                    Trace::PeriodicAuraLog tick;
                    if (packets[i].opcode != SMSG_PERIODICAURALOG || packets[i].payload.empty() ||
                        !Trace::ReadPeriodicAuraLog(&packets[i].payload[0], packets[i].payload.size(), tick) ||
                        tick.spell != kShadowWordPain)
                    {
                        continue;
                    }
                    for (Trace::PeriodicAuraLogEntry const& entry : tick.entries)
                    {
                        if (entry.critical && entry.resist)
                        {
                            reads["resisted"] = entry.resist;
                            reads["damage"] = entry.amount;
                        }
                    }
                }
            }

            static constexpr uint32 kShadowWordPain = 589;
            static constexpr uint32 kResistance = 64;
            static constexpr uint32 kPastAPeriodMs = 60000;
            static constexpr uint32 kTries = 50;
        };

        /**
         * S3502 `damage-flagged-spell-done-percent`: the priest holds Avenging Wrath (31884: all damage and healing done
         * +20%) and reckons 1000 of Mark of Kaz'rogal's damage (31463) and of Divine Touch's heal (63544), both with
         * SPELL_ATTR_EX3_NO_DONE_BONUS, and 1000 of a melee-class damage spell that carries it too (78043). OK at
         * `damage=1000,heal=1000,melee=1000`; a build that gives them the percents reads 1200 in each.
         */
        class FlaggedDonePercent : public AmountScenario
        {
        public:
            FlaggedDonePercent() : AmountScenario("damage-flagged-spell-done-percent", 3502, "donePercent") {}

        protected:
            void Measure(Player& p, Creature& camel, Reads& reads) override
            {
                SpellEntry const* mark = sSpellStore.LookupEntry(31463);
                SpellEntry const* touch = sSpellStore.LookupEntry(63544);
                SpellEntry const* rend = sSpellStore.LookupEntry(78043);
                if (!mark || !touch || !rend)
                {
                    return;
                }
                PutAura(&p, 31884);
                reads["wrath"] = p.Auras().HasAura(31884);
                reads["damage"] = p.Combat().SpellDamageBonusDone(&camel, mark, 1000, SPELL_DIRECT_DAMAGE);
                reads["heal"] = p.Combat().SpellHealingBonusDone(&p, touch, 1000, HEAL);
                reads["melee"] = p.Combat().MeleeDamageBonusDone(&camel, 1000, BASE_ATTACK, rend, SPELL_DIRECT_DAMAGE);
                p.Auras().RemoveAurasDueToSpell(31884);
            }

            std::string Judge(Reads const& reads, bool& ok) const override
            {
                ok = Read(reads, "wrath") == 1 && Read(reads, "damage") == 1000 && Read(reads, "heal") == 1000 &&
                     Read(reads, "melee") == 1000;
                return Field(reads, "damage") + "," + Field(reads, "heal") + "," + Field(reads, "melee");
            }
        };

        /**
         * S3503 `heal-done-fraction`: the priest holds Avenging Wrath (31884: healing done +20%) and Guardian Spirit
         * (47788: healing taken +60%) and heals himself for a cast value of 1004 of Heal on Kill (18984: no
         * coefficient), from 1 health and with no chance to crit. The done heal is 1204.8. OK at `healed=1927`
         * (1204.8 x 1.6 cut once); a build that cuts the done heal first reads 1926.
         */
        class HealFraction : public AmountScenario
        {
        public:
            HealFraction() : AmountScenario("heal-done-fraction", 3503, "healFraction") {}

        protected:
            void Measure(Player& p, Creature& /*camel*/, Reads& reads) override
            {
                PutAura(&p, 31884);
                PutAura(&p, 47788);
                reads["auras"] = p.Auras().HasAura(31884) && p.Auras().HasAura(47788);
                uint16 const sheet = uint16(PLAYER_SPELL_CRIT_PERCENTAGE1 + SPELL_SCHOOL_HOLY);
                float const crit = p.GetFloatValue(sheet);
                p.SetFloatValue(sheet, -100.0f);
                p.SetHealth(1);
                int32 value = 1004;
                p.CastCustomSpell(&p, 18984, &value, NULL, NULL, true);
                reads["healed"] = int64(p.GetHealth()) - 1;
                p.SetFloatValue(sheet, crit);
                p.Auras().RemoveAurasDueToSpell(31884);
                p.Auras().RemoveAurasDueToSpell(47788);
            }

            std::string Judge(Reads const& reads, bool& ok) const override
            {
                ok = Read(reads, "auras") == 1 && Read(reads, "healed") == 1927;
                return Field(reads, "healed");
            }
        };

        /**
         * S3504 `melee-taken-attacker-school`: the Camel's melee school set to fire, the priest holding Curse of the
         * Elements (1490: magic damage taken +8%): the taken step of a 1000 swing of the Camel at him. OK at
         * `taken=1080`; a build that reads the victim's own school reads 1000.
         */
        class SwingSchoolTaken : public AmountScenario
        {
        public:
            SwingSchoolTaken() : AmountScenario("melee-taken-attacker-school", 3504, "swingSchool") {}

        protected:
            void Measure(Player& p, Creature& camel, Reads& reads) override
            {
                camel.SetMeleeDamageSchool(SPELL_SCHOOL_FIRE);
                PutAura(&p, 1490, &camel);
                reads["curse"] = p.Auras().HasAura(1490);
                reads["taken"] = p.Combat().MeleeDamageBonusTaken(&camel, 1000, BASE_ATTACK);
                p.Auras().RemoveAurasDueToSpell(1490);
                camel.SetMeleeDamageSchool(SPELL_SCHOOL_NORMAL);
            }

            std::string Judge(Reads const& reads, bool& ok) const override
            {
                ok = Read(reads, "curse") == 1 && Read(reads, "taken") == 1080;
                return Field(reads, "taken");
            }
        };

        /**
         * S3505 `mana-shield-amount-resent`: Mana Shield (1463) put on the priest, then 100 of the Camel's physical
         * damage worked through his absorbs. `resent` counts the aura updates sent for him naming Mana Shield in that
         * call, `left` the shield's amount after it (set to 120 by call, less the 100). OK at `left=20,resent=1`; a
         * build that does not send it again reads `resent=0`.
         */
        class ManaShieldResent : public AmountScenario
        {
        public:
            ManaShieldResent() : AmountScenario("mana-shield-amount-resent", 3505, "manaShield") {}

        protected:
            void Measure(Player& p, Creature& camel, Reads& reads) override
            {
                PutWithAmount(&p, kManaShield, kAuraMs, 120);
                p.SetPower(POWER_MANA, p.GetMaxPower(POWER_MANA));
                size_t const from = m_rec.Packets().size();
                uint32 absorb = 0, resist = 0;
                p.Combat().CalculateDamageAbsorbAndResist(&camel, SPELL_SCHOOL_MASK_NORMAL, DIRECT_DAMAGE, 100, &absorb, &resist);
                Aura const* shield = p.Auras().GetAura(kManaShield, EFFECT_INDEX_0);
                reads["left"] = shield ? shield->GetModifier()->m_amount : -1;
                int64 resent = 0;
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = from; i < packets.size(); ++i)
                {
                    if (packets[i].opcode == SMSG_AURA_UPDATE && Names(packets[i].payload, kManaShield))
                    {
                        ++resent;
                    }
                }
                reads["resent"] = resent;
                p.Auras().RemoveAurasDueToSpell(kManaShield);
            }

            std::string Judge(Reads const& reads, bool& ok) const override
            {
                ok = Read(reads, "left") == 20 && Read(reads, "resent") == 1;
                return Field(reads, "left") + "," + Field(reads, "resent");
            }

        private:
            /// Whether `payload` (an aura update: the packed guid, the slot, the spell) names `spell`.
            static bool Names(std::vector<uint8> const& payload, uint32 spell)
            {
                if (payload.empty())
                {
                    return false;
                }
                size_t pos = 1;
                for (uint8 bits = payload[0]; bits; bits >>= 1)
                {
                    pos += bits & 1;
                }
                pos += 1;       // the slot
                if (pos + 4 > payload.size())
                {
                    return false;
                }
                uint32 const named = uint32(payload[pos]) | uint32(payload[pos + 1]) << 8 |
                                     uint32(payload[pos + 2]) << 16 | uint32(payload[pos + 3]) << 24;
                return named == spell;
            }

            static constexpr uint32 kManaShield = 1463;
        };

        /**
         * S3509 `area-friends-other-faction`: a second player beside the priest is given an orc's faction and no PvP
         * flag; the friendly units the priest's area fill finds around him (SpellNotifierCreatureAndPlayer, as
         * Spell::FillAreaTargets runs it). OK at `self=1,stranger=0`; a build that asks IsFriendlyTo alone reads
         * `stranger=1`.
         */
        class AreaFriendsOtherFaction : public AmountScenario
        {
        public:
            AreaFriendsOtherFaction() : AmountScenario("area-friends-other-faction", 3509, "areaFaction") {}

        protected:
            void AfterStage(Player& /*p*/) override
            {
                m_stranger = ObjectGuid();
                float const y = P0.y + kSideYards;
                Load(P0.x, y);
                if (Player* stranger = SpawnPlayer(P0.x, y, Ground(P0.x, y, P0.z), PlayerFacing(), CLASS_WARRIOR))
                {
                    m_stranger = stranger->GetObjectGuid();
                }
            }

            void Measure(Player& p, Creature& /*camel*/, Reads& reads) override
            {
                Player* stranger = sPlayerRegistry.Find(m_stranger);
                SpellEntry const* heal = sSpellStore.LookupEntry(18984);
                if (!stranger || !heal)
                {
                    return;
                }
                uint32 const native = stranger->getFaction();
                stranger->setFaction(kOrcFaction);
                // the place may have flagged him, and a flagged enemy is no friend to either build
                stranger->UpdatePvP(false, true);
                reads["flagged"] = stranger->IsPvP();
                Spell spell(&p, heal, true);
                Spell::UnitList found;
                MaNGOS::SpellNotifierCreatureAndPlayer notifier(spell, found, kRadius, PUSH_SELF_CENTER,
                                                                SPELL_TARGETS_FRIENDLY, &p);
                Cell::VisitAllObjects(&p, notifier, kRadius);
                reads["self"] = std::find(found.begin(), found.end(), static_cast<Unit*>(&p)) != found.end();
                reads["stranger"] = std::find(found.begin(), found.end(), static_cast<Unit*>(stranger)) != found.end();
                stranger->setFaction(native);
            }

            std::string Judge(Reads const& reads, bool& ok) const override
            {
                ok = Read(reads, "flagged") == 0 && Read(reads, "self") == 1 && Read(reads, "stranger") == 0;
                return Field(reads, "self") + "," + Field(reads, "stranger");
            }

        private:
            static constexpr uint32 kOrcFaction = 2;
            static constexpr float kRadius = 30.0f;
            static constexpr float kSideYards = 5.0f;
            ObjectGuid m_stranger;
        };

        /**
         * S3510 `stacked-periodic-power-share`: the priest's spell power raised by call until a tick's share of Shadow
         * Word: Pain (589) ends in a half or more, then 300 a stack reckoned for three stacks. OK at
         * `done=<900 + the whole part of three shares>`; a build that cuts the share before the stacks reads
         * 900 + three times its whole part, `perStack`, which is less.
         */
        class StackedShare : public AmountScenario
        {
        public:
            StackedShare() : AmountScenario("stacked-periodic-power-share", 3510, "stackedShare") {}

        protected:
            void Measure(Player& p, Creature& camel, Reads& reads) override
            {
                SpellEntry const* pain = sSpellStore.LookupEntry(589);
                if (!pain)
                {
                    return;
                }
                float const coefficient = EffectBonusCoefficient(pain, p.getLevel(), SPELL_BONUS_KIND_DAMAGE, DOT);
                float share = 0.0f;
                for (uint32 n = 0; n < 100; ++n)
                {
                    int32 const power = p.Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_SHADOW);
                    share = power * coefficient;
                    if (share - float(int32(share)) >= 0.5f)
                    {
                        break;
                    }
                    p.ApplySpellPowerBonus(1, true);
                }
                reads["expected"] = 900 + int32(share * 3.0f);
                reads["perStack"] = 900 + 3 * int32(share);
                reads["done"] = p.Combat().SpellDamageBonusDone(&camel, pain, 300 * 3, DOT, 3);
            }

            std::string Judge(Reads const& reads, bool& ok) const override
            {
                ok = Read(reads, "done") == Read(reads, "expected") && Read(reads, "expected") != Read(reads, "perStack");
                return Field(reads, "done") + "," + Field(reads, "expected") + "," + Field(reads, "perStack");
            }
        };

        /**
         * S3511 `attack-power-coefficient-flat-modifier`: a flat spell modifier of +1 on the spell bonus operation
         * (24), for Censure's (31803) family and class mask, listed for the priest by call, who is given 1000 attack
         * power; the attack power share of a Censure tick is reckoned without it and with it. The client adds the value to the raw coefficient, so the share
         * grows by his attack power: OK at `grown=yes`; a build that reads the value as hundredths grows it by a
         * hundredth of his attack power and reads `grown=no`.
         */
        class FlatModifierOnAttackPower : public AmountScenario
        {
        public:
            FlatModifierOnAttackPower() : AmountScenario("attack-power-coefficient-flat-modifier", 3511, "apFlatMod") {}

        protected:
            void Measure(Player& p, Creature& /*camel*/, Reads& reads) override
            {
                SpellEntry const* censure = sSpellStore.LookupEntry(31803);
                SpellClassOptionsEntry const* options = censure ? censure->GetSpellClassOptions() : NULL;
                SpellModMgr* mods = p.GetSpellMods();
                if (!options || !mods)
                {
                    return;
                }
                p.HandleStatModifier(UNIT_MOD_ATTACK_POWER, TOTAL_VALUE, 1000.0f, true);
                float const attackPower = p.GetTotalAttackPowerValue(BASE_ATTACK);
                int32 const plain = p.Combat().SpellBonusWithCoeffs(censure, 0, 0, 0, DOT, true, SPELL_BONUS_KIND_DAMAGE);
                float const amount = 1.0f;
                ClassFamilyMask const mask = options->SpellClassMask;
                SpellModEntry const entry = { reinterpret_cast<Aura const*>(&p), true, &amount,
                                              int32(SPELLMOD_SPELL_BONUS_DAMAGE), uint32(options->SpellClassSet), &mask,
                                              false, 0, 0 };
                SpellModChangedSink const silent = [](SpellModChangedFact const&) {};
                mods->Change(entry, true, silent);
                int32 const modified = p.Combat().SpellBonusWithCoeffs(censure, 0, 0, 0, DOT, true, SPELL_BONUS_KIND_DAMAGE);
                mods->Change(entry, false, silent);
                p.HandleStatModifier(UNIT_MOD_ATTACK_POWER, TOTAL_VALUE, 1000.0f, false);
                reads["plain"] = plain;
                reads["modified"] = modified;
                reads["attackPower"] = int64(attackPower);
            }

            std::string Judge(Reads const& reads, bool& ok) const override
            {
                bool const grown = Read(reads, "modified") - Read(reads, "plain") >= Read(reads, "attackPower") - 1;
                ok = Read(reads, "plain") > 0 && Read(reads, "attackPower") >= 1000 && grown;
                return std::string("grown=") + (grown ? "yes" : "no") + "," + Field(reads, "plain") + "," +
                       Field(reads, "modified") + "," + Field(reads, "attackPower");
            }
        };

        /**
         * S3506 `mastery-effect-takes-effect-modifiers`: a flat spell modifier of +5 on all effects, for Shadow Orb
         * Power's (77486) family and class mask, listed for the priest by call; the value of its mastery effect (effect
         * 0) is reckoned without it and with it. OK at `added=5`; a build that returns the mastery's value before the
         * modifiers reads `added=0`.
         */
        class MasteryTakesModifiers : public AmountScenario
        {
        public:
            MasteryTakesModifiers() : AmountScenario("mastery-effect-takes-effect-modifiers", 3506, "masteryMods") {}

        protected:
            void Measure(Player& p, Creature& /*camel*/, Reads& reads) override
            {
                SpellEntry const* orbs = sSpellStore.LookupEntry(77486);
                SpellClassOptionsEntry const* options = orbs ? orbs->GetSpellClassOptions() : NULL;
                SpellModMgr* mods = p.GetSpellMods();
                if (!options || !mods)
                {
                    return;
                }
                int32 const plain = p.Combat().CalculateSpellDamage(&p, orbs, EFFECT_INDEX_0);
                float const amount = 5.0f;
                ClassFamilyMask const mask = options->SpellClassMask;
                SpellModEntry const entry = { reinterpret_cast<Aura const*>(&p), true, &amount,
                                              int32(SPELLMOD_ALL_EFFECTS), uint32(options->SpellClassSet), &mask,
                                              false, 0, 0 };
                SpellModChangedSink const silent = [](SpellModChangedFact const&) {};
                mods->Change(entry, true, silent);
                int32 const modified = p.Combat().CalculateSpellDamage(&p, orbs, EFFECT_INDEX_0);
                mods->Change(entry, false, silent);
                reads["added"] = modified - plain;
            }

            std::string Judge(Reads const& reads, bool& ok) const override
            {
                ok = Read(reads, "added") == 5;
                return Field(reads, "added");
            }
        };
    }

    void RegisterAmountsScenarios(Runner& r)
    {
        r.Register(new TwoSchoolResist());
        r.Register(new ResistedCritical());
        r.Register(new ResistedCriticalTick());
        r.Register(new FlaggedDonePercent());
        r.Register(new HealFraction());
        r.Register(new SwingSchoolTaken());
        r.Register(new ManaShieldResent());
        r.Register(new AreaFriendsOtherFaction());
        r.Register(new MasteryTakesModifiers());
        r.Register(new StackedShare());
        r.Register(new FlatModifierOnAttackPower());
    }
}
