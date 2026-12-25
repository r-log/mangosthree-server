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

#include "Harness/StagedWarlockScenario.h"
#include "Harness/scenarios/warlock/WarlockSpecProofHelpers.h"
#include "maps/GridMap.h"
#include "movement/MoveSpline.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarlockMetamorphosis.cpp
 * @brief Metamorphosis' scenario, order 1432: the form's holder (its duration, armor and damage effects), the
 * Immolation Aura it casts and the duration Glyph of Metamorphosis gives, and orders 1499 (the mastery on the form, its cooldown, boosts and Shadow Bolt) and 1500 (Demon Leap).
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1432 `warlock-metamorphosis-form`: Metamorphosis (47241: MOD_SHAPESHIFT of form 22, MOD_BASE_RESISTANCE_PCT of 600 on the
         * armor, MOD_DAMAGE_PERCENT_DONE of 20, 30,000 ms; `spell_info.py 47241`) cast by a level 85 human warlock at himself
         * through the cast handler (it is taught as a spell), then Immolation Aura (50589: PERIODIC_TRIGGER_SPELL every
         * 1,000 ms of 50590, a Fire hit on the enemies around him; Metamorphosis only), the Camel six yards ahead. His mana is
         * set to its maximum before each cast. Steps, each a wait whose act is named:
         *  1. at 0.3 s: Metamorphosis; the step lasts 1.5 s;
         *  2. at 1.8 s: the form and its holder read, then Immolation Aura; the step lasts 4.5 s;
         *  3. at 6.3 s: the form read again; the step marks the end.
         * The aura's hits are the damage logs of 50590 in the second step's windows. In the last step Glyph of Metamorphosis
         * (63303: ADD_FLAT_MODIFIER of 6,000 on the duration, misc 1, class mask word 2 0x2000) is put on him by call and the
         * duration his modifiers make of 30,000 ms for Metamorphosis is read (SpellModMgr::ApplySpellMod).
         *
         * `metamorphosis`: `metamorphosis=form=<his shapeshift form>,whole=<the holder's duration in ms>,armor=<effect 1's amount>,
         * damage=<effect 2's amount>,immolation=<hits of 50590 in step 2>,glyph=<the duration with the glyph, ms>`. OK at `form=22,whole=30000,armor=600,damage=20,...,glyph=36000` (issue #932: Glyph of Metamorphosis +6 s) with
         * at least 3 immolation hits, each of an amount above 0 (issue #932: "form: armor +600%, damage +20%, 30 s" and Immolation
         * Aura; a tick every second over 4.5 s is 3 or 4). Units: percent, milliseconds. Demon Leap's displacement is server side
         * and not staged. The master reads the same rows: the line is the same on both trees.
         */
        class WarlockMetamorphosisForm : public WarlockSpecProofScenario
        {
        public:
            WarlockMetamorphosisForm() : WarlockSpecProofScenario("warlock-metamorphosis-form", 1432, "metamorphosis") {}

        protected:
            std::vector<uint32> Spells() const override { return { kMetamorphosis, kImmolationAura }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kFormMs), Wait(kAuraMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return StagePrints({
                    // 47241: 72 fields, fnv 7283bd5c
                    { 47241, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 22 }, { "eff0.EffectSpellClassMask.Flags", 67108864 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 142 }, { "eff1.EffectBasePoints", 600 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectSpellClassMask.Flags", 70368744177664 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 79 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                    // 50589: 49 fields, fnv 92a3b6f6
                    { 50589, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 23 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 50590 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 77 }, { "eff2.EffectBasePoints", 100 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 16 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                    // 63303: 26 fields, fnv 1dbd7466
                    { 63303, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 6000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags2", 8192 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 50590: 26 fields, fnv baeffed9
                    { 50590, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1036831949 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.EffectRealPointsPerLevel", 1094189056 }, { "eff0.ImplicitTarget_0", 18 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    reads["read"] = 1;
                    return;
                }
                reads["ran"] = 1;
                if (k > 0)
                {
                    SpellAuraHolder* holder = p->Auras().GetSpellAuraHolder(kMetamorphosis);
                    reads["form"] = int64(p->GetShapeshiftForm());
                    reads["whole"] = holder ? int64(holder->GetAuraMaxDuration()) : -1;
                    reads["armor"] = AmountOf(p, kMetamorphosis, p->GetObjectGuid(), EFFECT_INDEX_1);
                    reads["damage"] = AmountOf(p, kMetamorphosis, p->GetObjectGuid(), EFFECT_INDEX_2);
                    m_rec.Note("his form " + std::to_string(reads["form"]) + "; Metamorphosis: whole " + std::to_string(reads["whole"]) + " ms, armor " + std::to_string(reads["armor"]) +
                               ", damage " + std::to_string(reads["damage"]));
                }
                if (k == kEnd)
                {
                    PutAura(p, kGlyph, p);
                    reads["glyph"] = ModifiedBy(p, kMetamorphosis, SPELLMOD_DURATION, 30000.0f);
                    m_rec.Note("Glyph of Metamorphosis (" + U(kGlyph) + ") put on him by call: " + HolderOf(p, kGlyph) + "; the duration his modifiers make of 30000 ms for Metamorphosis: " +
                               std::to_string(reads["glyph"]));
                    return;
                }
                camel->SetHealth(camel->GetMaxHealth());
                reads["cast"] = Cast(p, k == 0 ? kMetamorphosis : kImmolationAura, k == 0 ? static_cast<Unit*>(p) : static_cast<Unit*>(camel), k);
                m_rec.Note("he casts " + U(k == 0 ? kMetamorphosis : kImmolationAura) + ": cast " + U(uint32(reads["cast"])));
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                std::vector<HitLog> const hits = HitLogs(1, kImmolation);
                bool amounts = !hits.empty();
                for (HitLog const& hit : hits)
                {
                    amounts = amounts && hit.damage + hit.absorb + hit.resist > 0;
                }
                bool const cast = Kept(st, 0, "cast") == int64(kMetamorphosis) && Kept(st, 1, "cast") == int64(kImmolationAura);
                bool const ok = cast && Kept(st, 1, "form") == 22 && Kept(st, 1, "whole") == 30000 && Kept(st, 1, "armor") == 600 && Kept(st, 1, "damage") == 20 &&
                                hits.size() >= 3 && amounts && Kept(st, kEnd, "glyph") == 36000;
                std::string const value = "metamorphosis=form=" + std::to_string(Kept(st, 1, "form")) + ",whole=" + std::to_string(Kept(st, 1, "whole")) + ",armor=" +
                                          std::to_string(Kept(st, 1, "armor")) + ",damage=" + std::to_string(Kept(st, 1, "damage")) + ",immolation=" + U(uint32(hits.size())) + ",glyph=" + std::to_string(Kept(st, kEnd, "glyph"));
                std::string const detail =
                    "Metamorphosis (" + U(kMetamorphosis) + ") puts him in form 22 for 30 s with 600 percent armor and 20 percent damage, and Immolation Aura (" + U(kImmolationAura) +
                    ") hits the Camel (" + U(kImmolation) + ") every second";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kMetamorphosis = 47241;
            static constexpr uint32 kImmolationAura = 50589;
            static constexpr uint32 kImmolation = 50590;
            static constexpr uint32 kGlyph = 63303;             ///< Glyph of Metamorphosis: ADD_FLAT_MODIFIER of 6000 on the duration
            static constexpr uint32 kFormMs = 1500;
            static constexpr uint32 kAuraMs = 4500;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kEnd = 2;
            static constexpr size_t kSteps = 3;
        };

        /**
         * S1499 `warlock-metamorphosis-mastery`: Metamorphosis' mastery number, cooldown, boosts and Shadow Bolt in the form (issue
         * #932, To prove 1: "the mastery on Metamorphosis snapshotted at the cast", "180 s cooldown", "casting in the form", "its
         * boosts", "no Shadow Cleave"). Metamorphosis (47241: form 22, a recovery of 180,000 ms, MOD_DAMAGE_PERCENT_DONE of 20 as
         * effect 2; `spell_info.py 47241`) takes Master Demonologist's modifier (77219: effect 1 ADD_FLAT_MODIFIER misc 23, the
         * third effect's amount, 2.3 a point of mastery, `spell_info.py 77219`) when it is cast, as the holder's amount is made. A
         * level 85 human warlock (3000 spell power, Precision, no crit, no talent) learns the Mastery passive (86478, 8 points,
         * by call as 1437 learns it) and has 77219 put on him by call with him as caster (lesson 22), casts Metamorphosis, adds
         * 1793 mastery rating by call (10 points more: 18 points), has 77219 taken off and put on again (the rating path refreshes
         * only the mastery spells of his primary tree and he has none, 1437's reason), reads again, casts Shadow Bolt (686) at the
         * Camel six yards ahead in the form, takes the form off with its cooldown, and casts Metamorphosis again. His mana is
         * set to its maximum before each cast. Steps, each a wait whose act is named:
         *  1. at 0.3 s: his mastery in hundredths of a point, `mod` (what his modifiers of the third effect make of 20 for
         *     Metamorphosis, `SpellModMgr::ApplySpellMod`), Metamorphosis; the step lasts 1.5 s;
         *  2. at 1.8 s: the form, the holder's effect 2 amount (`damage`), the cooldown, the boosts (54817, 54879 held), whether
         *     the bolt is a spell his auras let him cast in a form (`HasAffectedAura(SPELL_AURA_MOD_IGNORE_SHAPESHIFT, bolt)`),
         *     Shadow Cleave (50581: not in the client's data) known and in the spell store; then 1793 mastery rating, 77219 off and
         *     on, `mod` and `damage` again (the holder keeps its amount: the snapshot), Shadow Bolt at the Camel; the step lasts
         *     4.5 s (the cast and its flight);
         *  3. at 6.3 s: the form taken off him, the cooldown of Metamorphosis taken off by call
         *     (`UnitCasting::RemoveSpellCooldown`), Metamorphosis again; the step lasts 1.5 s;
         *  4. at 7.8 s: `damage` read again; the step marks the end.
         *
         * `metamastery`: `metamastery=points=<mastery hundredths at the first cast>/<after the rating>,mod=<before>/<after>,damage=
         * <holder amount after the first cast>/<after the rating>/<after the second cast>,
         * cooldown=<seconds, 179..180 for either>,boosts=<54817 held>/
         * <54879 held>,ignore=<1 when the aura is held>,bolt=<255 when the bolt's cast went: a SPELL_GO and no SMSG_CAST_FAILED>/<its
         * hit logs>,cleave=<50581 in the spell store>/<he knows it>`. OK at `points=800/1800,mod=38/61,damage=38/38/61,
         * cooldown=179..180,boosts=1/1,ignore=1,bolt=255/1,cleave=0/0` (the claims of #932: the amount follows the mastery at the
         * cast and keeps it after, the cooldown 180 s on the wall clock, which the stepped run moves by under a second (so 179 or 180), the boosts held with
         * the form, Shadow Bolt cast in the form, no Shadow Cleave). Sources: 77219's coefficient 2.3 a point (8 points 18.4 cut to
         * 18, 41 at 18 points: 1340's pins) added to the 20; 47241's recovery 180,000 ms; form 22's flags 216 (bit 1 clear: Shadow
         * Bolt's SPELL_ATTR_NOT_SHAPESHIFT would refuse the cast) but 54879's effect 2 MOD_IGNORE_SHAPESHIFT (the full mask) passes
         * every spell (`SpellChecks.cpp:140-150`; `SpellAuraMisc.cpp:122` casts 54817 and 54879 with the form); 50581 is not in
         * Spell.dbc. Units: hundredths of a point, percent, seconds, counts. The master reads the same rows: the line is the same
         * on both trees.
         */
        class WarlockMetamorphosisMastery : public WarlockSpecProofScenario
        {
        public:
            WarlockMetamorphosisMastery() : WarlockSpecProofScenario("warlock-metamorphosis-mastery", 1499, "metamastery") {}

        protected:
            std::vector<uint32> Spells() const override { return { kMetamorphosis, kShadowBolt }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kFormMs), Wait(kBoltMs), Wait(kFormMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return StagePrints({
// 47241: 72 fields, fnv 7283bd5c
{ 47241, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 22 }, { "eff0.EffectSpellClassMask.Flags", 67108864 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 142 }, { "eff1.EffectBasePoints", 600 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectSpellClassMask.Flags", 70368744177664 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 79 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 686: 26 fields, fnv 6ec63164
{ 686, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1061226021 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 86478: 26 fields, fnv d7de8265
{ 86478, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 318 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 77219: 72 fields, fnv 92134683
{ 77219, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBonusCoefficient", 1075000115 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectSpellClassMask.Flags", 67108864 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBonusCoefficient", 1075000115 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 23 }, { "eff1.EffectSpellClassMask.Flags2", 8192 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 4 }, { "eff2.EffectBasePoints", 230 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 54817: 72 fields, fnv 1fccf81e
{ 54817, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 232 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 67108864 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 232 }, { "eff1.EffectBasePoints", -50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 12 }, { "eff1.EffectSpellClassMask.Flags", 70368744177664 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 99 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 54879: 72 fields, fnv 9d4a1430
{ 54879, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 187 }, { "eff0.EffectBasePoints", -6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 67108864 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 75 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 8 }, { "eff1.EffectSpellClassMask.Flags", 70368744177664 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 275 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags", -1 }, { "eff2.EffectSpellClassMask.Flags2", 255 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                });
            }

            /// His mastery in hundredths of a point.
            static int64 PointsOf(Player* p) { return int64(p->GetFloatValue(PLAYER_MASTERY) * 100.0f + 0.5f); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    reads["read"] = 1;
                    return;
                }
                reads["ran"] = 1;
                if (k == kFirst)
                {
                    p->learnSpell(kMasteryPassive, false);
                    PutAura(p, kMasterDemonologist, p);
                    reads["points"] = PointsOf(p);
                    reads["mod"] = ModifiedBy(p, kMetamorphosis, SPELLMOD_EFFECT3, 20.0f);
                    m_rec.Note("he learns his Mastery passive (" + U(kMasteryPassive) + "): " + (p->HasSpell(kMasteryPassive) ? "known" : "unknown") + "; Master Demonologist (" +
                               U(kMasterDemonologist) + ") put on him by call: " + HolderOf(p, kMasterDemonologist) + "; his mastery " + std::to_string(reads["points"]) +
                               " hundredths of a point, the modifier of Metamorphosis' third effect makes 20 of " + std::to_string(reads["mod"]));
                    reads["cast"] = Cast(p, kMetamorphosis, p, k);
                    m_rec.Note("he casts Metamorphosis: cast " + U(uint32(reads["cast"])));
                }
                else if (k == kBolt)
                {
                    SpellEntry const* bolt = sSpellStore.LookupEntry(kShadowBolt);
                    reads["form"] = int64(p->GetShapeshiftForm());
                    reads["damage"] = AmountOf(p, kMetamorphosis, p->GetObjectGuid(), EFFECT_INDEX_2);
                    reads["cooldown"] = int64(p->GetSpellCooldownDelay(kMetamorphosis));
                    reads["boost1"] = Holds(p, kBoostA);
                    reads["boost2"] = Holds(p, kBoostB);
                    reads["ignore"] = bolt && p->Auras().HasAffectedAura(SPELL_AURA_MOD_IGNORE_SHAPESHIFT, bolt) ? 1 : 0;
                    reads["cleaveData"] = sSpellStore.LookupEntry(kShadowCleave) ? 1 : 0;
                    reads["cleaveKnown"] = p->HasSpell(kShadowCleave) ? 1 : 0;
                    m_rec.Note("his form " + std::to_string(reads["form"]) + "; Metamorphosis' effect 2 amount " + std::to_string(reads["damage"]) + ", its cooldown " +
                               SecondsWithin(reads["cooldown"], 179, 180) + " s; the boosts " + U(kBoostA) + "/" + U(kBoostB) + " held " + std::to_string(reads["boost1"]) + "/" +
                               std::to_string(reads["boost2"]) + "; the aura that lets a spell pass the form's flags is " + (reads["ignore"] ? "held" : "not held") +
                               "; Shadow Cleave in the store " + std::to_string(reads["cleaveData"]) + ", known " + std::to_string(reads["cleaveKnown"]));
                    p->ApplyRatingMod(CR_MASTERY, kRating, true);
                    p->Auras().RemoveAurasDueToSpell(kMasterDemonologist);
                    PutAura(p, kMasterDemonologist, p);
                    reads["points"] = PointsOf(p);
                    reads["mod"] = ModifiedBy(p, kMetamorphosis, SPELLMOD_EFFECT3, 20.0f);
                    reads["damageAfter"] = AmountOf(p, kMetamorphosis, p->GetObjectGuid(), EFFECT_INDEX_2);
                    m_rec.Note(U(uint32(kRating)) + " mastery rating added by call, Master Demonologist put on again: his mastery " + std::to_string(reads["points"]) +
                               " hundredths of a point, the modifier makes 20 of " + std::to_string(reads["mod"]) + ", the holder's amount " + std::to_string(reads["damageAfter"]));
                    camel->SetHealth(camel->GetMaxHealth());
                    reads["cast"] = Cast(p, kShadowBolt, camel, k);
                    m_rec.Note("he casts Shadow Bolt at the Camel in the form: cast " + U(uint32(reads["cast"])));
                }
                else if (k == kSecond)
                {
                    p->Auras().RemoveAurasDueToSpell(kMetamorphosis);
                    p->Casting().RemoveSpellCooldown(kMetamorphosis, true);
                    reads["cast"] = Cast(p, kMetamorphosis, p, k);
                    m_rec.Note("the form taken off, its cooldown off him; he casts Metamorphosis again: cast " + U(uint32(reads["cast"])));
                }
                else
                {
                    reads["damage"] = AmountOf(p, kMetamorphosis, p->GetObjectGuid(), EFFECT_INDEX_2);
                    m_rec.Note("Metamorphosis' effect 2 amount after the second cast: " + std::to_string(reads["damage"]));
                }
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                CastPath const path = CastPathOf(kBolt);
                int64 const boltCast = path.failed ? int64(path.result) : (path.go == kShadowBolt ? int64(SPELL_CAST_OK) : -1);
                int64 const hits = int64(HitLogs(kBolt, kShadowBolt).size());
                int64 const cooldown = Kept(st, kBolt, "cooldown");
                bool const ok = Kept(st, kFirst, "cast") == int64(kMetamorphosis) && Kept(st, kBolt, "cast") == int64(kShadowBolt) &&
                                Kept(st, kSecond, "cast") == int64(kMetamorphosis) && Kept(st, kFirst, "points") == 800 && Kept(st, kBolt, "points") == 1800 &&
                                Kept(st, kFirst, "mod") == 38 && Kept(st, kBolt, "mod") == 61 && Kept(st, kBolt, "damage") == 38 && Kept(st, kBolt, "damageAfter") == 38 &&
                                Kept(st, kEnd, "damage") == 61 && cooldown >= 179 && cooldown <= 180 && Kept(st, kBolt, "boost1") == 1 && Kept(st, kBolt, "boost2") == 1 &&
                                Kept(st, kBolt, "ignore") == 1 && boltCast == int64(SPELL_CAST_OK) && hits == 1 && Kept(st, kBolt, "cleaveData") == 0 &&
                                Kept(st, kBolt, "cleaveKnown") == 0;
                std::string const value = "metamastery=points=" + std::to_string(Kept(st, kFirst, "points")) + "/" + std::to_string(Kept(st, kBolt, "points")) +
                                          ",mod=" + std::to_string(Kept(st, kFirst, "mod")) + "/" + std::to_string(Kept(st, kBolt, "mod")) +
                                          ",damage=" + std::to_string(Kept(st, kBolt, "damage")) + "/" + std::to_string(Kept(st, kBolt, "damageAfter")) + "/" +
                                          std::to_string(Kept(st, kEnd, "damage")) + ",cooldown=" + SecondsWithin(cooldown, 179, 180) +
                                          ",boosts=" + std::to_string(Kept(st, kBolt, "boost1")) + "/" + std::to_string(Kept(st, kBolt, "boost2")) +
                                          ",ignore=" + std::to_string(Kept(st, kBolt, "ignore")) + ",bolt=" + std::to_string(boltCast) + "/" + std::to_string(hits) +
                                          ",cleave=" + std::to_string(Kept(st, kBolt, "cleaveData")) + "/" + std::to_string(Kept(st, kBolt, "cleaveKnown"));
                std::string const detail =
                    "Metamorphosis (" + U(kMetamorphosis) + ") takes the mastery of its cast into its damage amount (20 plus 2.3 a point: 38 at 8 points, 61 at 18) and keeps it, has "
                    "a cooldown of 180 s, brings its boosts, lets him cast Shadow Bolt in the form and gives him no Shadow Cleave";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kMetamorphosis = 47241;
            static constexpr uint32 kShadowBolt = 686;
            static constexpr uint32 kMasteryPassive = 86478;    ///< the warlock's Mastery: 8 points
            static constexpr uint32 kMasterDemonologist = 77219;///< 2.3 a point on Metamorphosis' third effect
            static constexpr uint32 kBoostA = 54817;            ///< with the form: cast by the form's aura
            static constexpr uint32 kBoostB = 54879;            ///< with the form: its effect 2 lets every spell pass the form's flags
            static constexpr uint32 kShadowCleave = 50581;      ///< not in the client's data
            static constexpr int32 kRating = 1793;              ///< mastery rating, 10 points more, as 1340 adds it
            static constexpr uint32 kFormMs = 1500;
            static constexpr uint32 kBoltMs = 4500;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kFirst = 0;
            static constexpr uint32 kBolt = 1;
            static constexpr uint32 kSecond = 2;
            static constexpr uint32 kEnd = 3;
            static constexpr size_t kSteps = 4;
        };

        /**
         * S1500 `warlock-demon-leap`: Demon Leap (54785: Metamorphosis only, SpellShapeshift row 803 asks for form 22; effect 0
         * JUMP_DEST to the point in front of him, a radius of 16 yards in its second radius index; effect 1 casts 54786 at
         * him, a 2 s MOD_STUN and a Shadow hit in 5 yards, bonus 1, a scaling row of class 9 with Coefficient_1 2.514 and
         * Variance_1 0.17 (Coefficient_0 is the stun's, 0.0); `spell_info.py 54785 54786`),
         * issue #932 To prove 1: "Demon Leap (a 16 yd leap, a 2 s stun and Shadow damage in 5 yd)". A level 85 human warlock (3000
         * spell power, Precision, no crit, no talent) in Metamorphosis, with Hit Me (100446) held by the Camel from its spawn so
         * that the stun and the hit land, casts it. Trace (lesson 9): target 47 (DEST_CASTER_FRONT) sets the destination ahead of him,
         * his radius and his own extent in front (`SpellTargeting.cpp:1395-1430`); `EffectJump` moves him there
         * (`SpellEffectDamageTeleport.cpp:578`); effect 1, `EffectTriggerSpell`, casts 54786 at him (its target is UNIT_CASTER, and its last line is
         * `caster->CastSpell(unitTarget, ...)`, `SpellEffectDamageTeleport.cpp:533`; the destination branch is
         * `EffectTriggerMissileSpell`'s, :570, not this one). `Unit::CastSpell` runs `targets.setUnitTarget(Victim)`
         * (`Unit.cpp:659`), which copies his position into the destination (`Spell.cpp:116-125`) in the same call as effect 0's
         * `MoveJump` (:671), before the jump spline has moved him, so target 16 (PUSH_DEST_CENTER, `SpellTargeting.cpp:726`) fills
         * its 5 yards from his TAKE-OFF point, not the landing. Whether the stun and the damage land at the landing or at the cast
         * is issue #932's open question; the server casts them at the cast, which this scenario proves. The Camel is moved, by
         * `NearTeleportTo` before the cast, 2 yards ahead of him edge to edge (5 yards of the area's radius are edge to edge
         * too), so it is inside the area at the cast. His mana is set to its maximum and the Camel's health to its maximum before the cast. Steps, each a wait whose
         * act is named:
         *  1. at 0.3 s: Metamorphosis; the step lasts 1.5 s;
         *  2. at 1.8 s: his place noted, the Camel moved 2 yards ahead of him, his shadow spell power and the hit's base and spread
         *     read, Demon Leap at himself;
         *     the step lasts 1.2 s (the jump's flight, `movespline->ComputePosition()`);
         *  3. at 3.0 s: the stun held on the Camel and its whole duration, the place he is at (the spline's live position while he
         *     flies, else his placement) read; the step marks the end.
         *
         * `demonleap`: `demonleap=cast=<255 when the leap's cast went: a SPELL_GO and no SMSG_CAST_FAILED>,stun=<54786 held on the
         * Camel>/<its whole duration, ms>,damage=<damage logs of 54786>/<the hit>/<low>..<high>/base=<base>,moved=<his distance
         * from his start, hundredths of a yard>`. The hit is effect 1's scaling value
         * (`UnitCombat::CalculateSpellDamage`, `Unit.cpp:2665-2700`): `base` is int(Coefficient_1 2.514 x the
         * gtSpellScaling value of class 9 at level 85, 962.33563), 2419, plus irand(-rp, rp) / 2 with rp =
         * int(Coefficient_1 x gt x Variance_1 0.17) (411, so +-205), plus his spell power part int(0.214 x his shadow
         * spell power) (the effect's bonus coefficient), all x 1.20 (Metamorphosis' 20 percent). `<low>..<high>` is
         * that range with 2 of rounding slack each way, printed. OK at
         * `cast=255,stun=1/2000,damage=1/<d>/<low>..<high>`: one hit inside the range, no resist or absorb, no crit.
         * `moved` is a print (the claim's 16 yards are the dev client's: how far the jump carries him is seen there).
         * `stun=0` would be the engine gap (the area missing the Camel or the cast not reaching 54786). Units:
         * milliseconds, points of damage, hundredths of a yard. The master reads the same rows: the line is the same on
         * both trees.
         */
        class WarlockDemonLeap : public WarlockSpecProofScenario
        {
        public:
            WarlockDemonLeap() : WarlockSpecProofScenario("warlock-demon-leap", 1500, "demonleap") {}

        protected:
            std::vector<uint32> Spells() const override { return { kMetamorphosis, kLeap }; }
            uint32 TargetAura() const override { return kHitMe; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kFormMs), Wait(kLeapMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return StagePrints({
// 47241: 72 fields, fnv 7283bd5c
{ 47241, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 22 }, { "eff0.EffectSpellClassMask.Flags", 67108864 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 142 }, { "eff1.EffectBasePoints", 600 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectSpellClassMask.Flags", 70368744177664 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 79 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 54785: 49 fields, fnv 8ff6b756
{ 54785, { { "eff0.present", 1 }, { "eff0.Effect", 42 }, { "eff0.EffectAmplitude", 1084227584 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 15 }, { "eff0.EffectMiscValue_1", 75 }, { "eff0.EffectRadiusIndex_1", 43 }, { "eff0.ImplicitTarget_0", 1 }, { "eff0.ImplicitTarget_1", 47 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 54786 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 54786: 49 fields, fnv 0d918a0b
{ 54786, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 12 }, { "eff0.EffectRadiusIndex_0", 8 }, { "eff0.ImplicitTarget_0", 16 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1046160081 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 8 }, { "eff1.ImplicitTarget_0", 16 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 100446: 72 fields, fnv d831e1e8
{ 100446, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 49 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 184 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 186 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    reads["read"] = 1;
                    return;
                }
                reads["ran"] = 1;
                if (k == 0)
                {
                    reads["cast"] = Cast(p, kMetamorphosis, p, k);
                    m_rec.Note("he casts Metamorphosis: cast " + U(uint32(reads["cast"])));
                }
                else if (k == 1)
                {
                    reads["startx"] = int64(std::llround(double(p->Where().X()) * 100.0));
                    reads["starty"] = int64(std::llround(double(p->Where().Y()) * 100.0));
                    float const x = p->Where().X() + p->Where().Extent() + kAheadYards + camel->Where().Extent();
                    camel->NearTeleportTo(x, p->Where().Y(), Ground(x, p->Where().Y(), camel->Where().Z()), camel->Where().Facing());
                    m_rec.Note("the Camel moved " + std::to_string(int64(std::llround(double(camel->Where().X() - p->Where().X()) * 100.0))) +
                               " hundredths of a yard ahead of him (2 yards edge to edge)");
                    camel->SetHealth(camel->GetMaxHealth());
                    reads["power"] = int64(p->Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_SHADOW));
                    SpellEntry const* stunInfo = sSpellStore.LookupEntry(kStun);
                    SpellScalingEntry const* scaling = stunInfo ? stunInfo->GetSpellScaling() : NULL;
                    GtSpellScalingEntry const* gt = scaling ? sGtSpellScalingStore.LookupEntry(
                        (int32(scaling->Class) == -1 ? uint32(MAX_CLASSES - 1) : scaling->Class - 1) * GT_MAX_LEVEL + 85 - 1) : NULL;
                    reads["hitbase"] = scaling && gt ? int64(int32(scaling->Coefficient[1] * gt->value)) : -1;
                    reads["hitspread"] = scaling && gt ? int64(int32(scaling->Coefficient[1] * gt->value * scaling->Variance[1])) / 2 : -1;
                    m_rec.Note("the hit's base " + std::to_string(reads["hitbase"]) + " (effect 1's scaling row), its roll +-" + std::to_string(reads["hitspread"]));
                    {
                        // the area under his landing point (16 yards and his extent ahead along his facing) joins the areas
                        // his own movement explores (QuestPlan::exploredAreas), as Soulburn's MoveTo does: the leap's move
                        // explores it (box run lc2c-030: EXPLORE_AREA criteria 903 fired), and noPersistence judges each such
                        // criteria against those areas
                        float const reach = kLeapYards + p->Where().Extent();
                        float const lx = p->Where().X() + reach * std::cos(p->Where().Facing());
                        float const ly = p->Where().Y() + reach * std::sin(p->Where().Facing());
                        Load(lx, ly);
                        Map* map = GetMap();
                        uint32 const area = map ? map->GetTerrain()->GetAreaId(lx, ly, Ground(lx, ly, p->Where().Z())) : 0;
                        if (area)
                        {
                            st.plan.exploredAreas.insert(area);
                        }
                        m_rec.Note("the area under his landing point: " + U(area) + ", explored by his movement");
                    }
                    reads["form"] = int64(p->GetShapeshiftForm());
                    reads["cast"] = Cast(p, kLeap, p, k);
                    m_rec.Note("his form " + std::to_string(reads["form"]) + ", his shadow spell power " + std::to_string(reads["power"]) + "; he casts Demon Leap: cast " +
                               U(uint32(reads["cast"])));
                }
                else
                {
                    reads["stun"] = Holds(camel, kStun);
                    reads["whole"] = int64(HolderDuration(camel, kStun));
                    float x = p->Where().X(), y = p->Where().Y();
                    if (p->movespline && !p->movespline->Finalized())
                    {
                        Movement::Location const live = p->movespline->ComputePosition();
                        x = live.x;
                        y = live.y;
                    }
                    double const dx = double(x) - double(StartYard(st, "startx")), dy = double(y) - double(StartYard(st, "starty"));
                    reads["moved"] = int64(std::llround(std::sqrt(dx * dx + dy * dy) * 100.0));
                    m_rec.Note("the stun on the Camel: " + std::to_string(reads["stun"]) + ", whole " + std::to_string(reads["whole"]) + " ms; he is " +
                               std::to_string(reads["moved"]) + " hundredths of a yard from his start");
                }
            }

            /// Step 2's start place, in hundredths of a yard, as a yard.
            static float StartYard(St const& st, char const* name)
            {
                return float(double(Kept(st, 1, name)) / 100.0);
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                CastPath const path = CastPathOf(1);
                int64 const cast = path.failed ? int64(path.result) : (path.go == kLeap ? int64(SPELL_CAST_OK) : -1);
                std::vector<HitLog> const hits = HitLogs(1, kStun);
                int64 const power = Kept(st, 1, "power");
                int64 const hitBase = Kept(st, 1, "hitbase"), spread = Kept(st, 1, "hitspread");
                int64 const part = int64(int32(0.214f * float(power)));
                int64 const low = int64(double(hitBase - spread + part) * 1.20) - 2, high = int64(double(hitBase + spread + part) * 1.20) + 2;
                int64 const amount = hits.size() == 1 ? int64(hits[0].damage) : -1;
                bool const clean = hits.size() == 1 && hits[0].crit == 0 && hits[0].absorb == 0 && hits[0].resist == 0;
                bool const sized = hitBase > 0 && amount >= low && amount <= high;
                bool const ok = Kept(st, 0, "cast") == int64(kMetamorphosis) && Kept(st, 1, "cast") == int64(kLeap) && cast == int64(SPELL_CAST_OK) &&
                                Kept(st, kEnd, "stun") == 1 && Kept(st, kEnd, "whole") == 2000 && clean && sized;
                std::string const value = "demonleap=cast=" + std::to_string(cast) + ",stun=" + std::to_string(Kept(st, kEnd, "stun")) + "/" + std::to_string(Kept(st, kEnd, "whole")) +
                                          ",damage=" + U(uint32(hits.size())) + "/" + std::to_string(amount) + "/" + std::to_string(low) + ".." + std::to_string(high) + "/base=" + std::to_string(hitBase) +
                                          ",moved=" + std::to_string(Kept(st, kEnd, "moved")) + ",form=" + std::to_string(Kept(st, 1, "form"));
                std::string const detail =
                    "Demon Leap (" + U(kLeap) + ") in Metamorphosis casts its stun and Shadow hit (" + U(kStun) + ") at his take-off point (the cast): the Camel is stunned for 2 s and hit once for its scaling value plus 0.214 of his "
                    "spell power, plus 20 percent";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kMetamorphosis = 47241;
            static constexpr uint32 kLeap = 54785;
            static constexpr uint32 kStun = 54786;              ///< the stun of 2 s and the Shadow hit, cast at him by the leap
            static constexpr uint32 kHitMe = 100446;            ///< +20 percent spell hit against its holder, which the Camel holds from its spawn
            static constexpr float kLeapYards = 16.0f;          ///< the leap's reach (54785 radius B, 16 yd; the box read moved=1600)
            static constexpr float kAheadYards = 2.0f;          ///< the Camel's edge ahead of his, inside the area at his take-off point
            static constexpr uint32 kFormMs = 1500;
            static constexpr uint32 kLeapMs = 1200;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kEnd = 2;
            static constexpr size_t kSteps = 3;
        };
    }

    void RegisterWarlockMetamorphosisScenarios(Runner& r)
    {
        r.Register(new WarlockMetamorphosisForm());
        r.Register(new WarlockMetamorphosisMastery());
        r.Register(new WarlockDemonLeap());
    }
}
