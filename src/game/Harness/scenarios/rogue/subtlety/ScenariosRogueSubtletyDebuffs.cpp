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

#include "Harness/scenarios/rogue/RogueScenarioHelpers.h"
#include "entities/player/PlayerRegistry.h"
#include "entities/unit/UnitAuras.h"

#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosRogueSubtletyDebuffs.cpp
 * @brief The scenarios of Find Weakness (2932) and of Sanguinary Vein's Gouge (2935), and a guard of the Subtlety
 * talents that need no new script (2939).
 */

namespace Harness
{
    namespace
    {
        constexpr uint32 kBackstab = 53;
        constexpr uint32 kAmbush = 8676;
        constexpr uint32 kGarrote = 703;
        constexpr uint32 kSilence = 1330;
        constexpr uint32 kGouge = 1776;
        constexpr uint32 kCheapShot = 1833;
        constexpr uint32 kRupture = 1943;
        constexpr uint32 kDeadlyPoison = 2818;
        constexpr uint32 kShadowDance = 51713;
        constexpr uint32 kFindWeaknessTalent = 91023;   ///< rank 2
        constexpr uint32 kFindWeakness = 91021;
        constexpr uint32 kVeinOne = 79146;
        constexpr uint32 kVeinTwo = 79147;

        /**
         * S2932 `rogue-find-weakness`: a level 85 orc rogue with Find Weakness at rank 2 and a second one of his group
         * with the same. Each step is under Shadow Dance, from behind a clean Camel: Ambush, Garrote, Cheap Shot,
         * Rupture, then his Garrote and the second rogue's.
         *
         * `ambush=<amount>,garrote=<amount>,cheap=<amount>,rupture=<amount>,two=<holders>`, the amount of his Find
         * Weakness on the Camel (0 for none). BUG `ambush=0,garrote=70,cheap=0,rupture=70,two=1`; OK
         * `ambush=70,garrote=70,cheap=70,rupture=0,two=2`.
         */
        class RogueFindWeakness : public RogueProofScenario
        {
        public:
            RogueFindWeakness() : RogueProofScenario("rogue-find-weakness", 2932, "rogueFindWeakness") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kSubtlety, { kFindWeaknessTalent, kShadowDance });
            }

            std::vector<uint32> KitSpells() const override { return { kAmbush, kGarrote, kCheapShot, kRupture }; }

            std::vector<Step> Steps() const override
            {
                return { WaitRead(2500, 1000), WaitRead(2500, 1000), WaitRead(2500, 1000), WaitRead(2500, 1000),
                         WaitRead(2500, 1000) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(kSubtlety, {
// 31211: 49 fields, fnv 1ac895a9
{ 31211, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 229 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 1000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectSpellClassMask.Flags", 134217728 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 91023: 26 fields, fnv 66b5bc1f
{ 91023, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 231 }, { "eff0.EffectBasePoints", 70 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 22 }, { "eff0.EffectSpellClassMask.Flags", 1048832 }, { "eff0.EffectTriggerSpell", 91021 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 91021: 26 fields, fnv 2909eee2
{ 91021, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 345 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 51713: 49 fields, fnv cab65f78
{ 51713, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 275 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 35323958527872 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 36 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 13 }, { "eff2.EffectSpellClassMask.Flags", 1024 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 8676: 72 fields, fnv b0596f6b
{ 8676, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 28 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 90 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1068624773 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 80 }, { "eff2.EffectBasePoints", 2 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 703: 72 fields, fnv b1d1359e
{ 703, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 80 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 1330 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 1330: 26 fields, fnv ee01506c
{ 1330, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 27 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 9 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1833: 49 fields, fnv f276c564
{ 1833, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 80 }, { "eff1.EffectBasePoints", 2 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 1943: 26 fields, fnv 512a350a
{ 1943, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.EffectPointsPerResource", 1073741824 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    });
            }

            void AfterStage(Player& p) override
            {
                RogueProofScenario::AfterStage(p);
                Player* mate = FriendCaster(CLASS_ROGUE);
                if (mate)
                {
                    PutAura(mate, kFindWeaknessTalent);
                    m_mate = mate->GetObjectGuid();
                }
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                Player* mate = sPlayerRegistry.Find(m_mate);
                if (!p || !camel || !mate || !Mark(st, k, atRead))
                {
                    return;
                }
                if (atRead)
                {
                    if (k < 4)
                    {
                        int32 const amount = AmountOf(*camel, kFindWeakness, EFFECT_INDEX_0, p->GetObjectGuid());
                        m_amounts[k] = amount < 0 ? 0 : amount;
                    }
                    else
                    {
                        m_two = int64(camel->Auras().GetSpellAuraHolderMap().count(kFindWeakness));
                        GroupBreak(*p);
                    }
                    return;
                }
                Clear(*camel);
                PlaceBehind(*p, *camel, TargetDistance());
                DropForced();
                if (k == 0)
                {
                    Cast(*p, *camel, kAmbush);
                }
                else if (k == 1)
                {
                    Cast(*p, *camel, kGarrote);
                }
                else if (k == 2)
                {
                    Cast(*p, *camel, kCheapShot);
                }
                else if (k == 3)
                {
                    SetCombo(*p, *camel, 5);
                    Cast(*p, *camel, kRupture);
                }
                else
                {
                    Cast(*p, *camel, kGarrote);
                    ArmStrikes(*mate, Combat::ForcedOutcome::Hit, Combat::ForcedOutcome::Hit);
                    mate->CastSpell(camel, kGarrote, true);
                    mate->Combat().AttackStop();
                }
                p->Combat().AttackStop();
                DropForced();
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 5))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_cast)
                {
                    return "INVALID(a cast was refused)";
                }
                std::string const value = "ambush=" + std::to_string(m_amounts[0]) + ",garrote=" +
                                          std::to_string(m_amounts[1]) + ",cheap=" + std::to_string(m_amounts[2]) +
                                          ",rupture=" + std::to_string(m_amounts[3]) + ",two=" + std::to_string(m_two);
                bool const ok = value == "ambush=70,garrote=70,cheap=70,rupture=0,two=2";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Ambush, Garrote and Cheap Shot bring Find Weakness, Rupture does not, and each rogue keeps his "
                       "own)";
            }

        private:
            static void Clear(Creature& camel)
            {
                for (uint32 spell : { kFindWeakness, kGarrote, kSilence, kCheapShot, kRupture })
                {
                    camel.Auras().RemoveAurasDueToSpell(spell);
                }
                camel.SetHealth(camel.GetMaxHealth());
            }

            /// Shadow Dance, then `spell` with its strikes landing.
            void Cast(Player& p, Creature& camel, uint32 spell)
            {
                ReadyAgain(p, kShadowDance);
                SpellCastResult const dance = Strike(p, p, kShadowDance);
                ReadyAgain(p, spell);
                ArmStrikes(p, Combat::ForcedOutcome::Hit, Combat::ForcedOutcome::Hit);
                SpellCastResult const result = Strike(p, camel, spell);
                m_cast = m_cast && dance == SPELL_CAST_OK && result == SPELL_CAST_OK;
                m_rec.Note("Shadow Dance: " + RefusalName(int32(dance)) + ", " + std::to_string(spell) + ": " +
                           RefusalName(int32(result)));
            }

            ObjectGuid m_mate;
            bool m_cast = true;
            int32 m_amounts[4] = { 0, 0, 0, 0 };
            int64 m_two = 0;
        };

        /**
         * S2935 `rogue-gouge-bleeds`: Gouge right after a damage over time is put on the Camel, read after its first
         * tick. Sanguinary Vein at rank 2: his Rupture, his Garrote, a second rogue's Rupture, his Deadly Poison. At
         * rank 1: his Rupture, the roll forced to land, then to fail. Without the talent: his Rupture.
         *
         * `rupture=<held|broken>,garrote=<..>,other=<..>,poison=<..>,half=<..>/<..>,bare=<..>`. BUG
         * `rupture=broken,garrote=broken,other=broken,poison=broken,half=broken/broken,bare=broken`; OK
         * `rupture=held,garrote=held,other=broken,poison=broken,half=held/broken,bare=broken`.
         */
        class RogueGougeBleeds : public RogueProofScenario
        {
        public:
            RogueGougeBleeds() : RogueProofScenario("rogue-gouge-bleeds", 2935, "rogueGougeBleeds") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return TreeTalents(kSubtlety); }

            std::vector<uint32> KitSpells() const override { return { kGouge, kRupture, kGarrote, kDeadlyPoison }; }

            std::vector<Step> Steps() const override
            {
                return std::vector<Step>(kSteps, WaitRead(kStepMs, kReadMs));
            }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(kSubtlety, {
// 31211: 49 fields, fnv 1ac895a9
{ 31211, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 229 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 1000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectSpellClassMask.Flags", 134217728 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 79146: 49 fields, fnv 59bd3973
{ 79146, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 303 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 18 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 79147: 49 fields, fnv 616372e0
{ 79147, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 303 }, { "eff0.EffectBasePoints", 16 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 18 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 1776: 72 fields, fnv 08798496
{ 1776, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 80 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 12 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMechanic", 14 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 1943: 26 fields, fnv 512a350a
{ 1943, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.EffectPointsPerResource", 1073741824 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 703: 72 fields, fnv b1d1359e
{ 703, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 80 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 1330 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 1330: 26 fields, fnv ee01506c
{ 1330, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 27 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 9 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 2818: 26 fields, fnv e625c1c4
{ 2818, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    });
            }

            void AfterStage(Player& p) override
            {
                RogueProofScenario::AfterStage(p);
                Player* mate = FriendCaster(CLASS_ROGUE);
                m_mate = mate ? mate->GetObjectGuid() : ObjectGuid();
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                Player* mate = sPlayerRegistry.Find(m_mate);
                if (!p || !camel || !mate || k >= kSteps || !Mark(st, k, atRead))
                {
                    return;
                }
                Player& caster = k == 2 ? *mate : *p;
                uint32 const bleed = k == 1 ? kGarrote : k == 3 ? kDeadlyPoison : kRupture;
                if (atRead)
                {
                    m_staged = m_staged && !TicksSince(m_rec, m_from, caster, bleed).empty();
                    m_words[k] = Holds(camel, kGouge) ? "held" : "broken";
                    m_rec.Note("step " + std::to_string(k) + ": Gouge " + m_words[k]);
                    if (k + 1 == kSteps)
                    {
                        GroupBreak(*p);
                    }
                    return;
                }
                for (uint32 spell : { kGarrote, kSilence, kGouge, kRupture, kDeadlyPoison })
                {
                    camel->Auras().RemoveAurasDueToSpell(spell);
                }
                camel->SetHealth(camel->GetMaxHealth());
                PlaceTarget(*p, *camel, TargetDistance());
                DropForced();
                DropForcedProcs();
                Rank(*p, k < 4 ? kVeinTwo : k < 6 ? kVeinOne : 0);
                if (k == 4 || k == 5)
                {
                    ForceProcs(*p, kVeinOne, k == 4);
                }
                m_from = m_rec.Packets().size();
                if (bleed == kDeadlyPoison)
                {
                    ArmPoison(caster, Combat::ForcedOutcome::Hit);
                }
                else
                {
                    SetCombo(caster, *camel, 5);
                    ArmStrikes(caster, Combat::ForcedOutcome::Hit, Combat::ForcedOutcome::Hit);
                }
                if (bleed == kGarrote)
                {
                    PlaceBehind(*p, *camel, TargetDistance());      // and the Gouge after it wants its face
                }
                caster.CastSpell(camel, bleed, true);
                PlaceTarget(*p, *camel, TargetDistance());
                ReadyAgain(*p, kGouge);
                ArmStrike(*p, Combat::ForcedOutcome::Hit);
                p->CastSpell(camel, kGouge, true);
                m_staged = m_staged && Holds(camel, kGouge) == 1;
                // no swing of either may wake the Camel
                p->Combat().AttackStop();
                mate->Combat().AttackStop();
                DropForced();
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_staged)
                {
                    return "INVALID(a Gouge did not land or a damage over time did not tick)";
                }
                std::string const value = "rupture=" + m_words[0] + ",garrote=" + m_words[1] + ",other=" + m_words[2] +
                                          ",poison=" + m_words[3] + ",half=" + m_words[4] + "/" + m_words[5] +
                                          ",bare=" + m_words[6];
                bool const ok =
                    value == "rupture=held,garrote=held,other=broken,poison=broken,half=held/broken,bare=broken";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "the ticks of the rogue's own bleeds leave his Gouge alone at Sanguinary Vein's chance, and any "
                       "other damage breaks it)";
            }

        private:
            /// The rank of Sanguinary Vein he holds: `rank`, or none for 0.
            static void Rank(Player& p, uint32 rank)
            {
                p.Auras().RemoveAurasDueToSpell(kVeinOne);
                p.Auras().RemoveAurasDueToSpell(kVeinTwo);
                if (rank)
                {
                    PutAura(&p, rank);
                }
            }

            static constexpr size_t kSteps = 7;
            static constexpr uint32 kReadMs = 3500;     ///< past the first tick (2 or 3 s), within Gouge's 4 s
            static constexpr uint32 kStepMs = 4500;

            ObjectGuid m_mate;
            bool m_staged = true;
            size_t m_from = 0;
            std::string m_words[kSteps];
        };

        /**
         * S2939 `rogue-subtlety-kit`, a guard of what needs no script of its own, the same line on both trees. A level
         * 85 orc rogue with Waylay and Initiative at rank 2, Energetic Recovery at rank 3, Slaughter from the Shadows
         * at rank 3, Shadow Dance and Hemorrhage: Shadow Dance in the open; then, each under it, Backstab and Ambush
         * from behind, Cheap Shot, one tick of Recuperate, the cost of Backstab and Hemorrhage, and Shadowstep's buff
         * (put on him) through a Backstab and an Ambush.
         *
         * `dance=<31665 window>,waylay=<0|1>/<0|1>,initiative=<points>,recovery=<energy>,cost=<Backstab>/<Hemorrhage>,
         * step=<up|spent>/<up|spent>`. Both `dance=none,waylay=1/1,initiative=3,recovery=12,cost=40/29,step=up/spent`.
         */
        class RogueSubtletyKit : public RogueProofScenario
        {
        public:
            RogueSubtletyKit() : RogueProofScenario("rogue-subtlety-kit", 2939, "rogueSubtletyKit") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kSubtlety, { kWaylayTalent, kInitiative, kRecovery, kSlaughter, kShadowDance,
                                                kHemorrhage });
            }

            std::vector<uint32> KitSpells() const override
            {
                return { kBackstab, kAmbush, kCheapShot, kRecuperate };
            }

            bool Heals() const override { return true; }

            std::vector<Step> Steps() const override
            {
                return { WaitRead(2500, 1000), WaitRead(2500, 1000), WaitRead(2500, 1000), WaitRead(2500, 1000),
                         WaitRead(4500, 3500), WaitRead(2500, 1000), WaitRead(2500, 1000) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(kSubtlety, {
// 31211: 49 fields, fnv 1ac895a9
{ 31211, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 229 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 1000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectSpellClassMask.Flags", 134217728 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 31665: 26 fields, fnv 4e01b340
{ 31665, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 51713: 49 fields, fnv cab65f78
{ 51713, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 275 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 35323958527872 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 36 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 13 }, { "eff2.EffectSpellClassMask.Flags", 1024 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 51696: 26 fields, fnv ee973b2a
{ 51696, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectTriggerSpell", 51693 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 51693: 49 fields, fnv d192e86c
{ 51693, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 192 }, { "eff0.EffectBasePoints", -20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 33 }, { "eff1.EffectBasePoints", -50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 33554436 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 13979: 26 fields, fnv da2a8784
{ 13979, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 109 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 1792 }, { "eff0.EffectTriggerSpell", 13977 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 13977: 26 fields, fnv fde0756d
{ 13977, { { "eff0.present", 1 }, { "eff0.Effect", 80 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 79152: 26 fields, fnv ba2e75ea
{ 79152, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 12 }, { "eff0.EffectSpellClassMask.Flags", 576460752303423488 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 51710: 49 fields, fnv 30d57437
{ 51710, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 516 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 14 }, { "eff1.EffectSpellClassMask.Flags", 1125899940397056 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 36563: 72 fields, fnv e8e40191
{ 36563, { { "eff0.present", 1 }, { "eff0.Effect", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 7 }, { "eff0.ImplicitTarget_0", 1 }, { "eff0.ImplicitTarget_1", 65 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 512 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", 30 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 22 }, { "eff2.EffectSpellClassMask.Flags", 256 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 53: 72 fields, fnv a3a851f7
{ 53, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 109 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1069279085 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 80 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 8676: 72 fields, fnv b0596f6b
{ 8676, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 28 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 90 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1068624773 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 80 }, { "eff2.EffectBasePoints", 2 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 1833: 49 fields, fnv f276c564
{ 1833, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 80 }, { "eff1.EffectBasePoints", 2 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 16511: 72 fields, fnv fce42816
{ 16511, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 97 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1066443735 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 255 }, { "eff2.EffectBasePoints", 30 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 15 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 73651: 72 fields, fnv 393ac22a
{ 73651, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 8 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 24 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 3 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 87 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                    });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!p || !camel || !Mark(st, k, atRead))
                {
                    return;
                }
                if (atRead)
                {
                    if (k == 0)
                    {
                        m_dance = Window(LeftOf(*p, kSubtletyBuff));
                    }
                    else if (k == 1 || k == 2)
                    {
                        m_waylay[k - 1] = Holds(camel, kWaylay);
                    }
                    else if (k == 4)
                    {
                        m_recovery = Energized(*p);
                    }
                    return;
                }
                camel->Auras().RemoveAurasDueToSpell(kWaylay);
                camel->Auras().RemoveAurasDueToSpell(kCheapShot);
                camel->SetHealth(camel->GetMaxHealth());
                PlaceBehind(*p, *camel, TargetDistance());
                DropForced();
                if (k == 0)
                {
                    Dance(*p);
                }
                else if (k == 1 || k == 2)
                {
                    Dance(*p);
                    Cast(*p, *camel, k == 1 ? kBackstab : kAmbush);
                }
                else if (k == 3)
                {
                    Dance(*p);
                    p->ClearComboPoints();
                    Cast(*p, *camel, kCheapShot);
                    m_points = p->GetComboPoints();
                }
                else if (k == 4)
                {
                    SetCombo(*p, *camel, 5);
                    ReadyAgain(*p, kRecuperate);
                    m_from = m_rec.Packets().size();
                    SpellCastResult const result = Strike(*p, *p, kRecuperate);
                    SetEnergy(*p, 10);      // room for the tick
                    m_cast = m_cast && result == SPELL_CAST_OK;
                    m_rec.Note("Recuperate: " + RefusalName(int32(result)));
                }
                else if (k == 5)
                {
                    Cast(*p, *camel, kBackstab);
                    m_backstabCost = 100 - int64(p->GetPower(POWER_ENERGY));
                    Cast(*p, *camel, kHemorrhage);
                    m_hemorrhageCost = 100 - int64(p->GetPower(POWER_ENERGY));
                }
                else
                {
                    PutAura(p, kShadowstepBuff);
                    Cast(*p, *camel, kBackstab);
                    m_afterBackstab = Holds(p, kShadowstepBuff) ? "up" : "spent";
                    Dance(*p);
                    Cast(*p, *camel, kAmbush);
                    m_afterAmbush = Holds(p, kShadowstepBuff) ? "up" : "spent";
                }
                p->Combat().AttackStop();
                DropForced();
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 7))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_cast)
                {
                    return "INVALID(a cast was refused)";
                }
                std::string const value = "dance=" + m_dance + ",waylay=" + std::to_string(m_waylay[0]) + "/" +
                                          std::to_string(m_waylay[1]) + ",initiative=" + std::to_string(m_points) +
                                          ",recovery=" + std::to_string(m_recovery) + ",cost=" +
                                          std::to_string(m_backstabCost) + "/" + std::to_string(m_hemorrhageCost) +
                                          ",step=" + m_afterBackstab + "/" + m_afterAmbush;
                bool const ok =
                    value == "dance=none,waylay=1/1,initiative=3,recovery=12,cost=40/29,step=up/spent";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Shadow Dance, Waylay, Initiative, Energetic Recovery, Slaughter from the Shadows and "
                       "Shadowstep's buff do their part)";
            }

        private:
            static constexpr uint32 kWaylayTalent = 51696;
            static constexpr uint32 kWaylay = 51693;
            static constexpr uint32 kInitiative = 13979;
            static constexpr uint32 kRecovery = 79152;
            static constexpr uint32 kSlaughter = 51710;
            static constexpr uint32 kHemorrhage = 16511;
            static constexpr uint32 kRecuperate = 73651;
            static constexpr uint32 kShadowstepBuff = 36563;
            static constexpr uint32 kSubtletyBuff = 31665;

            void Dance(Player& p)
            {
                ReadyAgain(p, kShadowDance);
                SpellCastResult const result = Strike(p, p, kShadowDance);
                m_cast = m_cast && result == SPELL_CAST_OK;
                m_rec.Note("Shadow Dance: " + RefusalName(int32(result)));
            }

            /// `spell` at the Camel at full energy, its strike landing.
            void Cast(Player& p, Creature& camel, uint32 spell)
            {
                ReadyAgain(p, spell);
                ArmStrike(p, Combat::ForcedOutcome::Hit);
                SpellCastResult const result = Strike(p, camel, spell);
                m_cast = m_cast && result == SPELL_CAST_OK;
                m_rec.Note(std::to_string(spell) + ": " + RefusalName(int32(result)));
            }

            /// The energy of the first tick of Recuperate since its cast; 0 with none.
            int64 Energized(Player const& p) const
            {
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = m_from; i < packets.size(); ++i)
                {
                    Trace::PeriodicAuraLog tick;
                    if (packets[i].opcode != SMSG_PERIODICAURALOG || packets[i].payload.empty() ||
                        !Trace::ReadPeriodicAuraLog(&packets[i].payload[0], packets[i].payload.size(), tick) ||
                        tick.caster != p.GetObjectGuid().GetRawValue() || tick.spell != kRecuperate)
                    {
                        continue;
                    }
                    for (Trace::PeriodicAuraLogEntry const& entry : tick.entries)
                    {
                        if (entry.aura == SPELL_AURA_PERIODIC_ENERGIZE)
                        {
                            return int64(entry.amount);
                        }
                    }
                }
                return 0;
            }

            std::string m_dance = "unread";
            std::string m_afterBackstab = "unread";
            std::string m_afterAmbush = "unread";
            int64 m_waylay[2] = { -1, -1 };
            int64 m_recovery = 0;
            int64 m_backstabCost = 0;
            int64 m_hemorrhageCost = 0;
            uint32 m_points = 0;
            size_t m_from = 0;
            bool m_cast = true;
        };
    }

    void RegisterRogueSubtletyDebuffsScenarios(Runner& r)
    {
        r.Register(new RogueFindWeakness());
        r.Register(new RogueGougeBleeds());
        r.Register(new RogueSubtletyKit());
    }
}
