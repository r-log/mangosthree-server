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

#include "Harness/scenarios/warrior/WarriorScenarioHelpers.h"
#include "data/dbc/DBCStores.h"

#include <algorithm>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosMagicResistance.cpp
 * @brief The scenarios of the magic hit and resist rolls (913) and of the average resistance a damage hit meets (914).
 *
 * Both stage a level 85 human warrior as the victim (StagedWarriorScenario, so that the forced outcome seam is
 * installed) and the Camel as the caster. The Camel holds Precision (13843) so that its spells cannot miss on a build
 * that rolls no resist either; its casts are made as EnemyCastsAt makes them (hostile for the cast alone, its hit made
 * certain) but with the outcomes armed for it left in place, since the seam's asks are what the scenarios read:
 * AskedChance tells the chance each roll was told, the roll's own kind having been armed as a plain hit so that the log
 * keeps it.
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of the Camel's Frost Nova (122), Frost Arrow (29502) and Precision (13843) and Mark of the
        /// Wild (79061), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& HitAndResistPrints()
        {
            static std::vector<SpellPrint> const prints = WarriorPrints(
            {
// 29502: 26 fields, fnv 6827dca7
{ 29502, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 15 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 122: 49 fields, fnv 2ec0d9e1
{ 122, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 18 }, { "eff0.EffectBonusCoefficient", 1044750795 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.EffectRadiusIndex_1", 32 }, { "eff0.EffectRealPointsPerLevel", 1056964608 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 26 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 7 }, { "eff1.EffectRadiusIndex_1", 32 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 79061: 49 fields, fnv cec2f244
{ 79061, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectAura", 137 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectMiscValue_1", 15 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 143 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 124 }, { "eff1.EffectRadiusIndex_0", 12 }, { "eff1.ImplicitTarget_0", 56 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 13843: 49 fields, fnv c66a1548
{ 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /// The same and Shadow Protection (79107) and the shadow damage spell the Camel casts in 914 (Shadow Shock
        /// 29712).
        std::vector<SpellPrint> const& AverageResistancePrints()
        {
            static std::vector<SpellPrint> const prints = WarriorPrints(
            {
// 29712: 26 fields, fnv 077f6c86
{ 29712, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 3699 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 601 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 29502: 26 fields, fnv 6827dca7
{ 29502, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 15 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 122: 49 fields, fnv 2ec0d9e1
{ 122, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 18 }, { "eff0.EffectBonusCoefficient", 1044750795 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.EffectRadiusIndex_1", 32 }, { "eff0.EffectRealPointsPerLevel", 1056964608 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 26 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 7 }, { "eff1.EffectRadiusIndex_1", 32 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 79061: 49 fields, fnv cec2f244
{ 79061, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectAura", 137 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectMiscValue_1", 15 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 143 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 124 }, { "eff1.EffectRadiusIndex_0", 12 }, { "eff1.ImplicitTarget_0", 56 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 79107: 26 fields, fnv ee9ffcc1
{ 79107, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 143 }, { "eff0.EffectBasePoints", 60 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 32 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 13843: 49 fields, fnv c66a1548
{ 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /// The 4.3.4 client's level constant of the resistance sheet, as the scenario quotes it: a level below 20
        /// counts as 20; 20 to 60: 2.5 x level; above 60: level^2 - 127.5 x level + 4200.
        double ClientLevelConstant(uint32 level)
        {
            double const l = double(std::max<uint32>(level, 20));
            return l <= 60.0 ? 2.5 * l : l * l - 127.5 * l + 4200.0;
        }

        /// The average resistance the client's sheet gives, in hundredths of a percent, truncated, held at 75%: what a
        /// damage hit's resist step tells the seam.
        int64 WantedPartial(int64 resistance, uint32 casterLevel)
        {
            double const r = double(resistance);
            double const average = std::min(r / (r + ClientLevelConstant(casterLevel)), 0.75);
            return int64(average * 10000.0);
        }

        /// The chance, in hundredths of a percent, that a spell with a non-damage effect is wholly resisted: the retail
        /// 4.3.4 sniff's fit R / (R + 5200) at the caster's level 85 (12 resists in 540 casts at 85, 97 and 195
        /// resistance).
        int64 WantedBinary(int64 resistance)
        {
            double const r = double(resistance);
            return int64(10000.0 * r / (r + 5200.0));
        }

        bool Within(int64 value, int64 wanted)
        {
            return value >= wanted - 1 && value <= wanted + 1;
        }

        /// What both scenarios share: the Camel as the caster of magic spells at him, and the asks the seam logged.
        class MagicRollScenario : public WarriorProofScenario
        {
        public:
            MagicRollScenario(char const* name, int order, char const* ownCategory)
                : WarriorProofScenario(name, order, ownCategory) {}

        protected:
            bool TakesDamage() const override { return true; }
            float TargetDistance() const override { return 5.0f; }

            /// Every step is a wait whose act is in ReadOwn.
            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < StepCount(); ++k)
                {
                    steps.push_back(Wait(kStepMs));
                }
                return steps;
            }

            virtual uint32 StepCount() const = 0;

            /// A chance read as a trace prints it: its number, or "none" when the roll asked nothing.
            static std::string ChanceText(int64 chance)
            {
                return chance == kChanceNotAsked ? std::string("none") : std::to_string(chance);
            }

            /// His health at its maximum and the Camel's cast cooldowns off: what each step's cast starts from.
            static void ReadyForCast(Player& p, Creature& camel)
            {
                p.SetHealth(p.GetMaxHealth());
                camel.m_CreatureSpellCooldowns.clear();
            }

            /// A plain hit armed for each roll kind the scenario reads, so that the seam logs the ask and, when the
            /// roll is made, lets it pass: the Camel's hit (it lands), its resist roll and the partial step of its
            /// damage.
            static void ArmReads(Creature& camel)
            {
                Force(camel, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                Force(camel, Combat::ForcedRoll::MagicResist, Combat::ForcedOutcome::Hit);
                Force(camel, Combat::ForcedRoll::PartialResist, Combat::ForcedOutcome::Hit);
            }

            /// `camel` casts `spellId` at `victim` as its own triggered cast, as EnemyCastsAt makes it (hostile for the
            /// cast alone, its spell hit raised by 100 so that the hit cannot fail) but with the armed outcomes left in
            /// place: they are what the asks read.
            static void CamelCasts(Creature& camel, Player& victim, uint32 spellId)
            {
                float const owned = camel.Combat().m_modSpellHitChance;
                uint32 const native = camel.getFaction();
                camel.Combat().m_modSpellHitChance = owned + 100.0f;
                camel.setFaction(kHostileCasterFaction);
                camel.CastSpell(&victim, spellId, true, NULL, NULL, camel.GetObjectGuid());
                camel.setFaction(native);
                camel.Combat().m_modSpellHitChance = owned;
            }

            /// The result of the Camel's own magic hit roll at `victim` for `spellId`
            /// (UnitCombat::MagicSpellHitResult), its spell hit raised by 100 as CamelCasts raises it; a forced outcome
            /// armed for the roll takes the place of the draw.
            static int64 HitResultOf(Creature& camel, Player& victim, uint32 spellId)
            {
                SpellEntry const* spell = sSpellStore.LookupEntry(spellId);
                if (!spell)
                {
                    return -1;
                }
                float const owned = camel.Combat().m_modSpellHitChance;
                camel.Combat().m_modSpellHitChance = owned + 100.0f;
                int64 const result = int64(camel.Combat().MagicSpellHitResult(&victim, spell));
                camel.Combat().m_modSpellHitChance = owned;
                return result;
            }

            /// His resistance in `school`, as the engine holds it.
            static int64 ResistanceOf(Player const& p, SpellSchools school)
            {
                return int64(p.GetResistance(school));
            }

            static constexpr uint32 kFrostNova = 122;
            /// Frost Arrow: one frost damage effect, instant and no missile (speed 0), so its hit and its partial
            /// step land inside the cast; Ice Lance (44176) flies at 38 yd/s and its partial step is asked after
            /// the act has read.
            static constexpr uint32 kFrostArrow = 29502;
            static constexpr uint32 kMark = 79061;
            static constexpr uint32 kPrecision = 13843;
            static constexpr uint32 kStepMs = 2500;
        };

        /**
         * S913 `magic-hit-and-resist-rolls`: the magic hit roll and the resist roll are two rolls, and the resist roll
         * wholly resists only a spell with a non-damage effect at a target holding resistance. A level 85 human warrior
         * (no resistance of his own) is the victim of the Camel's casts, read in steps:
         *  1. Frost Nova (122: a damage effect and a root) at him with no frost resistance: the resist roll asks
         *     nothing;
         *  2. Mark of the Wild (79061) put on him by call, he its caster (aura 143 on every school but the physical
         *     one), his frost resistance read: Frost Nova again, the resist roll asks with its chance;
         *  3. the resist roll forced to a resist (the hit roll forced to land): the result of the Camel's hit roll for
         *     Frost Nova at him, read from the engine's UnitCombat::MagicSpellHitResult;
         *  4. the hit roll forced to a miss: the result it answers;
         *  5. the Camel's Frost Arrow (29502: one frost damage effect, pure, instant: speed 0) at him with the same
         *     resistance: the resist roll asks nothing, the damage hit's partial step asks the average resistance.
         * Frost Nova's root is taken off him after each cast, and his health is at its maximum before each.
         *
         * `rolls`: `res=<his frost resistance>,zero=<the resist ask at 0 resistance>,binary=<the ask of Frost Nova at
         * res>,forcedResist=<the result when forced to resist>,forcedMiss=<the result when forced to miss>,pure=<the
         * resist ask of Frost Arrow>,partial=<the partial step's ask of Frost Arrow>`, an ask being the chance the roll
         * told in hundredths of a percent, or `none`. OK at `zero=none,binary=<10000 x R / (R + 5200)>,
         * forcedResist=2,forcedMiss=1,pure=none,partial=<10000 x R / (R + 587.5)>` (R = res, 97 here: the retail 4.3.4
         * sniff's fit and the client's resistance sheet, each truncated, within 1). On a build with no magic resist
         * roll nothing asks, and the forced hit roll gives no Miss:
         * `zero=none,binary=none,forcedResist=0,forcedMiss=0,pure=none,partial=none` reads BUG.
         */
        class MagicHitAndResistRolls : public MagicRollScenario
        {
        public:
            MagicHitAndResistRolls() : MagicRollScenario("magic-hit-and-resist-rolls", 913, "rolls") {}

        protected:
            uint32 StepCount() const override { return kSteps; }
            std::vector<SpellPrint> Prints() const override { return HitAndResistPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                size_t const before = ForcedOutcomes::LogSize();
                switch (k)
                {
                    case kStage:
                        PutAura(camel, kPrecision, camel);
                        reads["precision"] = Holds(camel, kPrecision);
                        reads["level"] = int64(camel->getLevel());
                        m_rec.Note("the Camel's Precision " + HolderOf(camel, kPrecision) + ", level " + std::to_string(reads["level"]));
                        break;
                    case kZero:
                        ReadyForCast(*p, *camel);
                        ArmReads(*camel);
                        reads["res"] = ResistanceOf(*p, SPELL_SCHOOL_FROST);
                        CamelCasts(*camel, *p, kFrostNova);
                        reads["ask"] = AskedChance(*camel, Combat::ForcedRoll::MagicResist, before);
                        reads["hitAsk"] = AskedChance(*camel, Combat::ForcedRoll::MagicHit, before);
                        p->Auras().RemoveAurasDueToSpell(kFrostNova);
                        DropForced();
                        m_rec.Note("Frost Nova at him with " + std::to_string(reads["res"]) + " frost resistance: the resist roll asked " + ChanceText(reads["ask"]));
                        break;
                    case kBinary:
                        PutAura(p, kMark, p);
                        reads["mark"] = Holds(p, kMark);
                        reads["res"] = ResistanceOf(*p, SPELL_SCHOOL_FROST);
                        ReadyForCast(*p, *camel);
                        ArmReads(*camel);
                        CamelCasts(*camel, *p, kFrostNova);
                        reads["ask"] = AskedChance(*camel, Combat::ForcedRoll::MagicResist, before);
                        p->Auras().RemoveAurasDueToSpell(kFrostNova);
                        DropForced();
                        m_rec.Note("Mark of the Wild " + HolderOf(p, kMark) + ", his frost resistance " + std::to_string(reads["res"]) + ": Frost Nova's resist roll asked " + ChanceText(reads["ask"]));
                        break;
                    case kForcedResist:
                        Force(*camel, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                        Force(*camel, Combat::ForcedRoll::MagicResist, Combat::ForcedOutcome::Resist);
                        reads["reason"] = HitResultOf(*camel, *p, kFrostNova);
                        DropForced();
                        m_rec.Note("Frost Nova's hit roll with the resist roll forced to a resist: result " + std::to_string(reads["reason"]));
                        break;
                    case kForcedMiss:
                        Force(*camel, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Miss);
                        Force(*camel, Combat::ForcedRoll::MagicResist, Combat::ForcedOutcome::Hit);
                        reads["reason"] = HitResultOf(*camel, *p, kFrostNova);
                        DropForced();
                        m_rec.Note("Frost Nova's hit roll forced to a miss: result " + std::to_string(reads["reason"]));
                        break;
                    default:
                        ReadyForCast(*p, *camel);
                        ArmReads(*camel);
                        CamelCasts(*camel, *p, kFrostArrow);
                        reads["pure"] = AskedChance(*camel, Combat::ForcedRoll::MagicResist, before);
                        reads["partial"] = AskedChance(*camel, Combat::ForcedRoll::PartialResist, before);
                        DropForced();
                        m_rec.Note("Frost Arrow at him: the resist roll asked " + ChanceText(reads["pure"]) + ", the partial step asked " + ChanceText(reads["partial"]));
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                int64 const res = Kept(st, kBinary, "res");
                std::string const value = "res=" + std::to_string(res) + ",zero=" + ChanceText(Kept(st, kZero, "ask")) +
                                          ",binary=" + ChanceText(Kept(st, kBinary, "ask")) +
                                          ",forcedResist=" + std::to_string(Kept(st, kForcedResist, "reason")) +
                                          ",forcedMiss=" + std::to_string(Kept(st, kForcedMiss, "reason")) +
                                          ",pure=" + ChanceText(Kept(st, kLance, "pure")) +
                                          ",partial=" + ChanceText(Kept(st, kLance, "partial"));
                bool const staged = Kept(st, kStage, "precision") == 1 && Kept(st, kStage, "level") == 85 &&
                                    Kept(st, kZero, "res") == 0 && Kept(st, kBinary, "mark") == 1 && res > 0;
                if (!staged)
                {
                    return "INVALID(the Camel did not hold Precision at level 85, he held resistance before Mark of the Wild, or Mark of the Wild gave him no frost resistance: " + value + ")";
                }
                // The Frost Nova of the zero step must have reached the hit roll, or its absent resist ask proves
                // nothing.
                bool const ok = Kept(st, kZero, "hitAsk") != kChanceNotAsked &&
                                Kept(st, kZero, "ask") == kChanceNotAsked &&
                                Within(Kept(st, kBinary, "ask"), WantedBinary(res)) &&
                                Kept(st, kForcedResist, "reason") == int64(SPELL_MISS_RESIST) &&
                                Kept(st, kForcedMiss, "reason") == int64(SPELL_MISS_MISS) &&
                                Kept(st, kLance, "pure") == kChanceNotAsked &&
                                Within(Kept(st, kLance, "partial"), WantedPartial(res, 85));
                std::string const detail =
                    "a harmful magic spell rolls to hit and then to resist; the resist roll asks nothing at 0 resistance, asks " +
                    std::to_string(WantedBinary(res)) + " (R / (R + 5200)) for Frost Nova at " + std::to_string(res) +
                    " resistance, a forced resist shows Resist (2) and a forced miss Miss (1); a pure damage spell is never wholly resisted by "
                    "resistance, and its damage asks the average resistance " + std::to_string(WantedPartial(res, 85)) + " (R / (R + 587.5))";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The steps, in order.
            enum : uint32
            {
                kStage, kZero, kBinary, kForcedResist, kForcedMiss, kLance,
                kSteps
            };
        };

        /**
         * S914 `magic-average-resistance`: the average resistance a damage hit meets, read from the chance its partial
         * step tells the seam, with the Camel as the caster of pure damage spells at the level 85 human warrior:
         *  1. Shadow Shock (29712: one shadow damage effect) under Shadow Protection (79107: 195 shadow resistance at
         *     his level, the client's level formula) with the Camel at level 85;
         *  2. the same with the Camel's level set to 80 by call;
         *  3. the Camel back at level 85 and Mark of the Wild put on him (97 frost resistance, the formula's
         *     half): Frost Arrow (29502: instant, speed 0);
         *  4. his frost resistance raised by call to 10000 (UNIT_MOD_RESISTANCE_FROST, a total value): Frost Arrow
         *     again, the average held at 75%;
         *  5. his frost resistance set by call to 195 alone (the raise and Mark of the Wild taken off): Frost Nova
         *     (122), its resist roll's chance read.
         * Each resistance read is printed in a note; the judge reckons from it.
         *
         * `average`: `shadow85=<ask>,shadow80=<ask>,frost85=<ask>,cap=<ask>,binary195=<ask>`, the chance each roll told
         * in hundredths of a percent or `none`. OK at the average resistance R / (R + K) with K the client's level
         * constant of the caster (587.5 at 85, 400 at 80), held at 7500, and at 10000 x R / (R + 5200) for the binary
         * roll, each from the R read and truncated, within 1 (2492, 3277, 1417, 7500 and 361 for R 195, 195, 97,
         * 10000 and 195). On a build that asks nothing, every field is `none` and the line reads BUG.
         */
        class MagicAverageResistance : public MagicRollScenario
        {
        public:
            MagicAverageResistance() : MagicRollScenario("magic-average-resistance", 914, "average") {}

        protected:
            uint32 StepCount() const override { return kSteps; }
            std::vector<SpellPrint> Prints() const override { return AverageResistancePrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                size_t const before = ForcedOutcomes::LogSize();
                switch (k)
                {
                    case kStage:
                        PutAura(camel, kPrecision, camel);
                        reads["precision"] = Holds(camel, kPrecision);
                        reads["level"] = int64(camel->getLevel());
                        m_rec.Note("the Camel's Precision " + HolderOf(camel, kPrecision) + ", level " + std::to_string(reads["level"]));
                        break;
                    case kShadow85:
                        PutAura(p, kShadowProtection, p);
                        reads["held"] = Holds(p, kShadowProtection);
                        reads["res"] = ResistanceOf(*p, SPELL_SCHOOL_SHADOW);
                        reads["ask"] = CastRead(*p, *camel, kShadowShock, before);
                        m_rec.Note("Shadow Protection " + HolderOf(p, kShadowProtection) + ", his shadow resistance " + std::to_string(reads["res"]) + ", the Camel at level " +
                                   std::to_string(camel->getLevel()) + ": Shadow Shock's partial step asked " + ChanceText(reads["ask"]));
                        break;
                    case kShadow80:
                        camel->SetLevel(80);
                        reads["level"] = int64(camel->getLevel());
                        reads["res"] = ResistanceOf(*p, SPELL_SCHOOL_SHADOW);
                        reads["ask"] = CastRead(*p, *camel, kShadowShock, before);
                        m_rec.Note("the Camel at level " + std::to_string(reads["level"]) + ", his shadow resistance " + std::to_string(reads["res"]) + ": Shadow Shock's partial step asked " + ChanceText(reads["ask"]));
                        break;
                    case kFrost85:
                        camel->SetLevel(85);
                        camel->SetHealth(camel->GetMaxHealth());
                        PutAura(p, kMark, p);
                        reads["level"] = int64(camel->getLevel());
                        reads["mark"] = Holds(p, kMark);
                        reads["shadowProtectionStands"] = Holds(p, kShadowProtection);
                        reads["res"] = ResistanceOf(*p, SPELL_SCHOOL_FROST);
                        reads["ask"] = CastRead(*p, *camel, kFrostArrow, before);
                        m_rec.Note("the Camel back at level " + std::to_string(reads["level"]) + ", Mark of the Wild " + HolderOf(p, kMark) + " (Shadow Protection " +
                                   std::string(reads["shadowProtectionStands"] ? "stands" : "replaced") + "), his frost resistance " + std::to_string(reads["res"]) +
                                   ": Frost Arrow's partial step asked " + ChanceText(reads["ask"]));
                        break;
                    case kCap:
                        p->HandleStatModifier(UNIT_MOD_RESISTANCE_FROST, TOTAL_VALUE, kHugeResistance, true);
                        reads["res"] = ResistanceOf(*p, SPELL_SCHOOL_FROST);
                        reads["ask"] = CastRead(*p, *camel, kFrostArrow, before);
                        m_rec.Note("his frost resistance raised by call to " + std::to_string(reads["res"]) + ": Frost Arrow's partial step asked " + ChanceText(reads["ask"]));
                        break;
                    default:
                        p->HandleStatModifier(UNIT_MOD_RESISTANCE_FROST, TOTAL_VALUE, kHugeResistance, false);
                        p->Auras().RemoveAurasDueToSpell(kMark);
                        p->HandleStatModifier(UNIT_MOD_RESISTANCE_FROST, TOTAL_VALUE, kOnlyResistance, true);
                        reads["res"] = ResistanceOf(*p, SPELL_SCHOOL_FROST);
                        ReadyForCast(*p, *camel);
                        ArmReads(*camel);
                        CamelCasts(*camel, *p, kFrostNova);
                        reads["ask"] = AskedChance(*camel, Combat::ForcedRoll::MagicResist, before);
                        p->Auras().RemoveAurasDueToSpell(kFrostNova);
                        DropForced();
                        p->HandleStatModifier(UNIT_MOD_RESISTANCE_FROST, TOTAL_VALUE, kOnlyResistance, false);
                        m_rec.Note("his frost resistance set by call to " + std::to_string(reads["res"]) + ": Frost Nova's resist roll asked " + ChanceText(reads["ask"]));
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                std::string const value = "shadow85=" + ChanceText(Kept(st, kShadow85, "ask")) + ",shadow80=" + ChanceText(Kept(st, kShadow80, "ask")) +
                                          ",frost85=" + ChanceText(Kept(st, kFrost85, "ask")) + ",cap=" + ChanceText(Kept(st, kCap, "ask")) +
                                          ",binary195=" + ChanceText(Kept(st, kBinary, "ask"));
                bool const staged = Kept(st, kStage, "precision") == 1 && Kept(st, kStage, "level") == 85 && Kept(st, kShadow85, "held") == 1 &&
                                    Kept(st, kShadow80, "level") == 80 && Kept(st, kFrost85, "level") == 85 && Kept(st, kFrost85, "mark") == 1 &&
                                    Kept(st, kShadow85, "res") > 0 && Kept(st, kFrost85, "res") > 0 && Kept(st, kCap, "res") >= int64(kHugeResistance) &&
                                    Kept(st, kBinary, "res") == int64(kOnlyResistance);
                if (!staged)
                {
                    return "INVALID(the Camel did not hold Precision at level 85, a level change or an aura did not take, or his resistance was not what the step set: " + value + ")";
                }
                bool const ok = Within(Kept(st, kShadow85, "ask"), WantedPartial(Kept(st, kShadow85, "res"), 85)) &&
                                Within(Kept(st, kShadow80, "ask"), WantedPartial(Kept(st, kShadow80, "res"), 80)) &&
                                Within(Kept(st, kFrost85, "ask"), WantedPartial(Kept(st, kFrost85, "res"), 85)) &&
                                Within(Kept(st, kCap, "ask"), 7500) &&
                                Within(Kept(st, kBinary, "ask"), WantedBinary(Kept(st, kBinary, "res")));
                std::string const detail =
                    "a damage hit's resist step asks the average resistance R / (R + K), K the caster's level constant (587.5 at 85, 400 at 80), held at 75%: " +
                    std::to_string(WantedPartial(Kept(st, kShadow85, "res"), 85)) + " at shadow " + std::to_string(Kept(st, kShadow85, "res")) + ", " +
                    std::to_string(WantedPartial(Kept(st, kShadow80, "res"), 80)) + " at level 80, " +
                    std::to_string(WantedPartial(Kept(st, kFrost85, "res"), 85)) + " at frost " + std::to_string(Kept(st, kFrost85, "res")) +
                    "; the binary roll asks " + std::to_string(WantedBinary(Kept(st, kBinary, "res"))) + " at " + std::to_string(Kept(st, kBinary, "res"));
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The Camel's `spellId` at him with the outcomes armed for its reads: the damage hit's partial step ask.
            int64 CastRead(Player& p, Creature& camel, uint32 spellId, size_t before)
            {
                ReadyForCast(p, camel);
                ArmReads(camel);
                CamelCasts(camel, p, spellId);
                int64 const ask = AskedChance(camel, Combat::ForcedRoll::PartialResist, before);
                DropForced();
                return ask;
            }

            /// The steps, in order.
            enum : uint32
            {
                kStage, kShadow85, kShadow80, kFrost85, kCap, kBinary,
                kSteps
            };

            static constexpr uint32 kShadowProtection = 79107;
            static constexpr uint32 kShadowShock = 29712;
            static constexpr float kHugeResistance = 10000.0f;
            static constexpr float kOnlyResistance = 195.0f;
        };
    }

    void RegisterMagicResistanceScenarios(Runner& r)
    {
        r.Register(new MagicHitAndResistRolls());
        r.Register(new MagicAverageResistance());
    }
}
