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

#include "StagedWarlockScenario.h"
#include "scenarios/warlock/WarlockSpecProofHelpers.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarlockMetamorphosis.cpp
 * @brief Metamorphosis' scenario, order 1432: the form's holder (its duration, armor and damage effects), the
 * Immolation Aura it casts and the duration Glyph of Metamorphosis gives.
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
                    SpellAuraHolder* holder = p->GetSpellAuraHolder(kMetamorphosis);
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
    }

    void RegisterWarlockMetamorphosisScenarios(Runner& r)
    {
        r.Register(new WarlockMetamorphosisForm());
    }
}
