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

#include "Harness/scenarios/hunter/HunterScenarioHelpers.h"

#include <string>
#include <vector>

/**
 * @file ScenariosHunterShotBonuses.cpp
 * @brief What Glyph of Dazzled Prey and the tier 12 and tier 13 bonuses add to a hunter's shots: the focus of Steady
 * Shot and Cobra Shot (2620) and the three set bonus procs (2621).
 */

namespace Harness
{
    namespace
    {
        /**
         * S2620 `hunter-shot-focus-bonuses`: Steady Shot, then Cobra Shot, in five stages at a Camel 25 yards ahead:
         * plain; Glyph of Dazzled Prey (56856) with the Camel slowed by Concussive Shot (5116, a daze); the glyph with
         * it slowed by Wing Clip (2974, no daze); tier 13's two pieces (105732); both, with Concussive Shot. Each value
         * is the focus the energize lines of 77443 or 91954 name for that shot.
         *
         * OK at `steady=9/11/9/18/22,cobra=9/11/9/18/22`; BUG with neither bonus: `steady=9/9/9/9/9,cobra=9/9/9/9/9`.
         */
        class HunterShotFocusBonuses : public HunterProofScenario
        {
        public:
            HunterShotFocusBonuses()
                : HunterProofScenario("hunter-shot-focus-bonuses", 2620, "hunterShotFocusBonuses") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kSteadyShot, kCobraShot }; }

            /// Besides the bow, a polearm: Wing Clip needs a melee weapon in hand.
            void AfterStage(Player& p) override
            {
                HunterProofScenario::AfterStage(p);
                GiveMelee(p, kPolearm);
            }

            std::vector<Step> Steps() const override
            {
                return std::vector<Step>(kSteps, WaitRead(kCastMs, kCastReadAtMs));
            }

            std::vector<SpellPrint> Prints() const override
            {
                return HunterPrints({
// 56641: 72 fields, fnv 88fc46be
{ 56641, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 62 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1056763281 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 77767: 49 fields, fnv 3e6249e6
{ 77767, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 77 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 77443: 26 fields, fnv af1a61d7
{ 77443, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 9 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 91954: 26 fields, fnv af1a61d7
{ 91954, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 9 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 56856: 26 fields, fnv dd24e149
{ 56856, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectSpellClassMask.Flags", 2199023255552 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 105732: 26 fields, fnv 27d1b028
{ 105732, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 35 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 16 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5116: 49 fields, fnv 739527f9
{ 5116, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 191 }, { "eff1.EffectBasePoints", 7 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 2974: 26 fields, fnv 5ca4e43e
{ 2974, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || k >= kSteps || !p || !camel)
                {
                    return;
                }
                Stage const& stage = kStages[k / 2];
                uint32 const spell = k % 2 ? kCobraShot : kSteadyShot;
                if (atRead)
                {
                    int64 focus = 0;
                    for (int64 amount : EnergizesSince(m_rec, m_from, *p, k % 2 ? kCobraEnergize : kSteadyEnergize))
                    {
                        focus += amount;
                    }
                    st.seen[k].reads["focus"] = focus;
                    st.seen[k].reads["staged"] = (!stage.slow || Holds(camel, stage.slow)) &&
                                                 Holds(p, kGlyph) == (stage.glyph ? 1 : 0) &&
                                                 Holds(p, kTier13) == (stage.tier ? 1 : 0);
                    m_rec.Note("shot " + std::to_string(k) + ": spell " + std::to_string(spell) + ", focus " +
                               std::to_string(focus));
                    return;
                }
                StopAutoShot(*p);
                PlaceTarget(*p, *camel, TargetDistance());
                HoldInCombat(*p, *camel);
                camel->SetHealth(camel->GetMaxHealth());
                p->Auras().RemoveAurasDueToSpell(kGlyph);
                p->Auras().RemoveAurasDueToSpell(kTier13);
                camel->Auras().RemoveAurasDueToSpell(kConcussiveShot);
                camel->Auras().RemoveAurasDueToSpell(kWingClip);
                if (stage.glyph)
                {
                    p->CastSpell(p, kGlyph, true);
                }
                if (stage.tier)
                {
                    p->CastSpell(p, kTier13, true);
                }
                if (stage.slow)
                {
                    ReadyAgain(*p, stage.slow);
                    EnemyCastsAt(*p, *camel, stage.slow);   // lands before the shot's cast ends
                }
                ArmShot(*p, Combat::ForcedOutcome::Hit);
                ReadyAgain(*p, spell);
                SetFocus(*p, 50);
                m_from = m_rec.Packets().size();
                p->CastSpell(camel, spell, false);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                std::vector<int64> steady;
                std::vector<int64> cobra;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    if (Kept(st, k, "staged") != 1)
                    {
                        return "INVALID(a glyph, bonus or slow of a stage was not held)";
                    }
                    (k % 2 ? cobra : steady).push_back(Kept(st, k, "focus"));
                }
                std::string const value = "steady=" + Slashed(steady) + ",cobra=" + Slashed(cobra);
                bool const ok = value == "steady=9/11/9/18/22,cobra=9/11/9/18/22";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "the glyph adds 2 on a dazed target and tier 13 doubles the shot's focus, the glyph's too)";
            }

        private:
            /// What a pair of shots is staged with: the glyph, tier 13 and a slow on the Camel (0 for none).
            struct Stage
            {
                bool glyph;
                bool tier;
                uint32 slow;
            };

            static constexpr uint32 kSteadyShot = 56641;
            static constexpr uint32 kCobraShot = 77767;
            static constexpr uint32 kSteadyEnergize = 77443;
            static constexpr uint32 kCobraEnergize = 91954;
            static constexpr uint32 kGlyph = 56856;
            static constexpr uint32 kTier13 = 105732;
            static constexpr uint32 kConcussiveShot = 5116;
            static constexpr uint32 kWingClip = 2974;
            static constexpr Stage kStages[] =
            {
                { false, false, 0 },
                { true, false, kConcussiveShot },
                { true, false, kWingClip },
                { false, true, 0 },
                { true, true, kConcussiveShot },
            };
            static constexpr uint32 kSteps = 2 * 5;             ///< a Steady and a Cobra Shot for each stage
            static constexpr uint32 kCastMs = 4500;
            static constexpr uint32 kCastReadAtMs = 4000;

            size_t m_from = 0;                                  ///< packets before the current shot
        };

        /**
         * S2621 `hunter-tier-procs`: each set bonus with its chance forced, at a Camel 25 yards ahead. Tier 12's two
         * pieces (99057): a Steady, a Cobra and an Arcane Shot, `arrow` the damage lines of Flaming Arrow (99058) after
         * each. Its four pieces (99059): an Auto Shot, `free` yes when he then holds 99060 with one charge, `cost` the
         * focus the next two Arcane Shots take. Tier 13's four pieces (105921): an Arcane Shot and then a Steady Shot,
         * `haste` yes when he holds 105919 after it.
         *
         * OK at `arrow=1/1/0,free=yes,cost=0/25,haste=yes/no`; BUG when no bonus procs:
         * `arrow=0/0/0,free=no,cost=25/25,haste=no/no`.
         */
        class HunterTierProcs : public HunterProofScenario
        {
        public:
            HunterTierProcs() : HunterProofScenario("hunter-tier-procs", 2621, "hunterTierProcs") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kSteadyShot, kCobraShot, kArcaneShot }; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps(kSteps, WaitRead(kCastMs, kCastReadAtMs));
                steps[kAutoStep] = WaitRead(kCastMs, kAutoReadAtMs);
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                return HunterPrints({
// 56641: 72 fields, fnv 88fc46be
{ 56641, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 62 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1056763281 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 77767: 49 fields, fnv 3e6249e6
{ 77767, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 77 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 77443: 26 fields, fnv af1a61d7
{ 77443, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 9 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 91954: 26 fields, fnv af1a61d7
{ 91954, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 9 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 3044: 49 fields, fnv a152202d
{ 3044, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 61 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1056763281 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 75: 26 fields, fnv 7bac6bf5
{ 75, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 99057: 26 fields, fnv 5066c884
{ 99057, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 8388608 }, { "eff0.EffectTriggerSpell", 99058 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 99058: 72 fields, fnv 84a657f1
{ 99058, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 80 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 50 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 99059: 26 fields, fnv 066bfc07
{ 99059, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 8388608 }, { "eff0.EffectTriggerSpell", 99060 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 99060: 26 fields, fnv 7636bfb0
{ 99060, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -1000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", -9222800290808194560 }, { "eff0.EffectSpellClassMask.Flags2", 33025 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 105921: 26 fields, fnv 9dddfc60
{ 105921, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 8388608 }, { "eff0.EffectTriggerSpell", 105919 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 105919: 49 fields, fnv 31add8c8
{ 105919, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 193 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 108687 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 108687: 26 fields, fnv 20e94973
{ 108687, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 193 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 5 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || k >= kSteps || !p || !camel)
                {
                    return;
                }
                if (atRead)
                {
                    Read(st, k, *p);
                    return;
                }
                StopAutoShot(*p);
                PlaceTarget(*p, *camel, TargetDistance());
                HoldInCombat(*p, *camel);
                camel->SetHealth(camel->GetMaxHealth());
                for (uint32 bonus : { kTier12Two, kTier12Four, kTier13Four, kHaste })
                {
                    p->Auras().RemoveAurasDueToSpell(bonus);
                }
                DropForced();
                DropForcedProcs();
                uint32 const bonus = k < kAutoStep ? kTier12Two : k == kAutoStep ? kTier12Four
                                     : k >= kHasteStep ? kTier13Four : 0;
                if (bonus)
                {
                    p->CastSpell(p, bonus, true);
                    ForceProcs(*p, bonus, true);
                }
                m_from = m_rec.Packets().size();
                if (k == kAutoStep)
                {
                    p->Auras().RemoveAurasDueToSpell(kFreeShot);
                    ArmShot(*p, Combat::ForcedOutcome::Hit);
                    st.seen[k].reads["armed"] = StartAutoShot(*p, *camel) ? 1 : 0;
                    return;
                }
                uint32 const spell = Shot(k);
                ArmShot(*p, Combat::ForcedOutcome::Hit);
                if (k < kAutoStep)
                {
                    // The Flaming Arrow's own rolls, after the shot's.
                    Force(*p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                    Force(*p, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
                    Force(*p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                }
                ReadyCast(*p, spell);
                p->CastSpell(camel, spell, false);
                if (spell == kArcaneShot)
                {
                    // An instant shot takes its focus at once.
                    st.seen[k].reads["cost"] = int64(100) - int64(FocusOf(*p));
                    st.seen[k].reads["cast"] = CastsSince(m_rec, m_from, *p, kArcaneShot);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                for (uint32 k : { 2u, kFirstCostStep, kSecondCostStep, kHasteStep })
                {
                    if (Kept(st, k, "cast") != 1)
                    {
                        return "INVALID(an Arcane Shot did not go off)";
                    }
                }
                if (Kept(st, kAutoStep, "armed") != 1 || Kept(st, kAutoStep, "shots") != 1)
                {
                    return "INVALID(not one Auto Shot)";
                }
                std::string const value =
                    "arrow=" + Slashed({ Kept(st, 0, "arrows"), Kept(st, 1, "arrows"), Kept(st, 2, "arrows") }) +
                    ",free=" + Word(Kept(st, kAutoStep, "charges") == 1) +
                    ",cost=" + Slashed({ Kept(st, kFirstCostStep, "cost"), Kept(st, kSecondCostStep, "cost") }) +
                    ",haste=" + Word(Kept(st, kHasteStep, "haste") == 1) + "/" +
                    Word(Kept(st, kSteps - 1, "haste") == 1);
                bool const ok = value == "arrow=1/1/0,free=yes,cost=0/25,haste=yes/no";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "the shots each set bonus names proc it: Steady and Cobra, Auto Shot, Arcane)";
            }

        private:
            static constexpr uint32 kSteadyShot = 56641;
            static constexpr uint32 kCobraShot = 77767;
            static constexpr uint32 kArcaneShot = 3044;
            static constexpr uint32 kTier12Two = 99057;
            static constexpr uint32 kFlamingArrow = 99058;
            static constexpr uint32 kTier12Four = 99059;
            static constexpr uint32 kFreeShot = 99060;
            static constexpr uint32 kTier13Four = 105921;
            static constexpr uint32 kHaste = 105919;
            static constexpr uint32 kAutoStep = 3;              ///< after the three shots of tier 12's two pieces
            static constexpr uint32 kFirstCostStep = 4;
            static constexpr uint32 kSecondCostStep = 5;
            static constexpr uint32 kHasteStep = 6;             ///< the Arcane Shot; the Steady Shot follows
            static constexpr uint32 kSteps = 8;
            static constexpr uint32 kCastMs = 4500;
            static constexpr uint32 kCastReadAtMs = 4000;       ///< after a Steady Shot's cast and flight
            static constexpr uint32 kAutoReadAtMs = 2000;       ///< before a second Auto Shot of the 3.0 s bow

            /// The shot step k casts.
            static uint32 Shot(uint32 k)
            {
                return k == 0 || k == kSteps - 1 ? kSteadyShot : k == 1 ? kCobraShot : kArcaneShot;
            }

            void Read(St& st, uint32 k, Player& p)
            {
                st.seen[k].reads["arrows"] = HitsSince(m_rec, m_from, kFlamingArrow);
                st.seen[k].reads["haste"] = Holds(&p, kHaste);
                if (k == kAutoStep)
                {
                    SpellAuraHolder const* free = p.Auras().GetSpellAuraHolder(kFreeShot);
                    st.seen[k].reads["charges"] = free ? int64(free->GetAuraCharges()) : 0;
                    st.seen[k].reads["shots"] = HitsSince(m_rec, m_from, kAutoShot);
                    StopAutoShot(p);
                }
                m_rec.Note("step " + std::to_string(k) + ": arrows " + std::to_string(st.seen[k].reads["arrows"]) +
                           ", 99060 held " + std::to_string(Holds(&p, kFreeShot)) + ", 105919 held " +
                           std::to_string(st.seen[k].reads["haste"]));
            }

            size_t m_from = 0;                                  ///< packets before the current shot
        };
    }

    void RegisterHunterShotBonusesScenarios(Runner& r)
    {
        r.Register(new HunterShotFocusBonuses());
        r.Register(new HunterTierProcs());
    }
}
