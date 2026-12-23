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

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarlockPotentAfflictions.cpp
 * @brief Potent Afflictions' scenario, order 1437: the Affliction mastery's spell modifier and a Corruption tick under it.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1437 `warlock-potent-afflictions`: Potent Afflictions (77215: the Affliction mastery, ADD_PCT_MODIFIER on the damage
         * over time, misc 22, class mask [17418, 274, 0] which names Corruption, a bonus coefficient of 1.625 per mastery point;
         * `spell_info.py 77215`) put on a level 85 human warlock by call with him as its caster (lesson 22; not taught), who
         * casts Corruption (172) at the Camel six yards ahead three times, 3000 spell power, no crit. His mastery is 0 until he
         * holds his class's Mastery passive (86478: aura 318, 8 points; `Combat::MasteryCounts`, StatSystem.cpp:878-891), which
         * the stage does not teach: step 1 learns it by call, as destruction/ScenariosWarlockFieryApocalypse.cpp:116 does. His mana is set to its
         * maximum and the Camel's health to its maximum before each cast. Steps, each a wait whose act is named:
         *  1. at 0.3 s: the Mastery passive learned, the plain read (his mastery, the modifier), then Corruption; the step lasts 4 s, which holds its first
         *     tick (3 s);
         *  2. at 4.3 s: the Corruption taken off the Camel, Potent Afflictions put on him, the read, Corruption again; 4 s;
         *  3. at 8.3 s: the Corruption taken off, 1793 mastery rating added by call (Player::ApplyRatingMod, which reckons his
         *     mastery again, as 1340 does), Potent Afflictions taken off and put on again (the rating path refreshes only the
         *     mastery spells of his primary tree, StatSystem.cpp:893-899, and he has no talent tree here, so the holder of the
         *     step before keeps its value), the read, Corruption again; 4 s;
         *  4. at 12.3 s: the step marks the end.
         * Each read is his mastery in hundredths of a point and what his spell modifiers of the damage over time make of 10,000
         * for Corruption (SpellModMgr::ApplySpellMod, the call the engine makes), so 10,000 plus the percent in hundredths.
         *
         * `potentafflictions`: `potentafflictions=points=<mastery hundredths at the three casts>,mod=<the modifier of 10,000 at
         * the three>,tick=<the first tick of each>`. OK when the plain modifier is 10,000, each later modifier is 10,000 plus
         * 1.625 times the mastery in hundredths (within 2), the mastery rose with the rating, and each tick over the plain tick
         * is the modifier over 10,000 within 4 thousandths (the claim of issue #925: "1.625% a mastery point on the Affliction
         * damage-over-time effects"). Units: the mastery in hundredths of a point, the modifier in hundredths of a percent over
         * 10,000, the tick in points of damage, the ratio in thousandths. The master reads the same rows: the line is the same
         * on both trees.
         * Expected: `potentafflictions=points=800/800/1800,mod=10000/11300/12925,tick=<t>/<1.13t>/<1.2925t>` (8 points from 86478;
         * 1793 rating / 179.28 = 10.0 more).
         */
        class WarlockPotentAfflictions : public WarlockSpecProofScenario
        {
        public:
            WarlockPotentAfflictions() : WarlockSpecProofScenario("warlock-potent-afflictions", 1437, "potentafflictions") {}

        protected:
            std::vector<uint32> Spells() const override { return { kCorruption }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kRunMs), Wait(kRunMs), Wait(kRunMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return StagePrints({
// 172: 49 fields, fnv d737c349
{ 172, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1043609944 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 77215: 49 fields, fnv c3a903a8
// 86478: 26 fields, fnv d7de8265
{ 86478, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 318 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
{ 77215, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBonusCoefficient", 1070596096 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 22 }, { "eff0.EffectSpellClassMask.Flags", 1176821056522 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 163 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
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
                if (k == kEnd)
                {
                    return;
                }
                if (k == 0)
                {
                    p->learnSpell(kMasteryPassive, false);
                    m_rec.Note(std::string("he learns his Mastery passive (") + U(kMasteryPassive) + "): " + (p->HasSpell(kMasteryPassive) ? "known" : "unknown") + ", its aura on him: " +
                               HolderOf(p, kMasteryPassive));
                }
                else if (k == 1)
                {
                    camel->Auras().RemoveAurasDueToSpell(kCorruption);
                    PutAura(p, kMastery, p);
                    m_rec.Note("Corruption taken off the Camel; Potent Afflictions (" + U(kMastery) + ") put on him by call: " + HolderOf(p, kMastery));
                }
                else if (k == 2)
                {
                    camel->Auras().RemoveAurasDueToSpell(kCorruption);
                    p->ApplyRatingMod(CR_MASTERY, kRating, true);
                    m_rec.Note(U(uint32(kRating)) + " mastery rating added by call");
                    camel->Auras().RemoveAurasDueToSpell(kCorruption);
                    p->Auras().RemoveAurasDueToSpell(kMastery);
                    PutAura(p, kMastery, p);
                    m_rec.Note("Potent Afflictions put on him again, so that its holder is made at the new mastery: " + HolderOf(p, kMastery));
                }
                reads["points"] = int64(p->GetFloatValue(PLAYER_MASTERY) * 100.0f + 0.5f);
                reads["mod"] = ModifiedBy(p, kCorruption, SPELLMOD_DOT, 10000.0f);
                m_rec.Note("his mastery " + std::to_string(reads["points"]) + " hundredths of a point; his modifier of Corruption's damage over time makes 10000 of " + std::to_string(reads["mod"]));
                camel->SetHealth(camel->GetMaxHealth());
                reads["cast"] = Cast(p, kCorruption, camel, k);
                m_rec.Note("he casts Corruption: cast " + U(uint32(reads["cast"])));
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                int64 points[3], mod[3], tick[3];
                bool ok = true;
                for (uint32 k = 0; k < 3; ++k)
                {
                    std::vector<uint32> const ticks = TickAmounts(k, kCorruption);
                    points[k] = Kept(st, k, "points");
                    mod[k] = Kept(st, k, "mod");
                    tick[k] = ticks.empty() ? 0 : int64(ticks[0]);
                    ok = ok && Kept(st, k, "cast") == int64(kCorruption) && ticks.size() == 1 && tick[k] > 0;
                }
                bool const plain = mod[0] == 10000;
                bool const risen = points[1] > 0 && points[2] > points[1];
                bool moved = true;
                bool ticked = true;
                for (uint32 k = 1; k < 3; ++k)
                {
                    int64 const want = 10000 + int64(std::llround(1.625 * double(points[k])));
                    moved = moved && mod[k] >= want - 2 && mod[k] <= want + 2;
                    int64 const ratio = Permille(tick[k], tick[0]);
                    int64 const wantRatio = (mod[k] + 5) / 10;
                    ticked = ticked && tick[0] > 0 && ratio >= wantRatio - 4 && ratio <= wantRatio + 4;
                }
                ok = ok && plain && risen && moved && ticked;
                std::string const value = "potentafflictions=points=" + std::to_string(points[0]) + "/" + std::to_string(points[1]) + "/" + std::to_string(points[2]) +
                                          ",mod=" + std::to_string(mod[0]) + "/" + std::to_string(mod[1]) + "/" + std::to_string(mod[2]) +
                                          ",tick=" + std::to_string(tick[0]) + "/" + std::to_string(tick[1]) + "/" + std::to_string(tick[2]);
                std::string const detail =
                    "Potent Afflictions (" + U(kMastery) + ") adds 1.625 percent a mastery point to Corruption's damage over time, and its tick is that much larger, "
                    "as his mastery rises with the rating";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kCorruption = 172;
            static constexpr uint32 kMasteryPassive = 86478;    ///< the warlock's Mastery: aura 318 MASTERY, 8 points; the stage teaches none
            static constexpr uint32 kMastery = 77215;           ///< the Affliction mastery: 1.625 percent a point on the periodic Shadow damage
            static constexpr int32 kRating = 1793;              ///< mastery rating, as 1340 adds it
            static constexpr uint32 kRunMs = 4000;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kEnd = 3;
            static constexpr size_t kSteps = 4;
        };
    }

    void RegisterWarlockPotentAfflictionsScenarios(Runner& r)
    {
        r.Register(new WarlockPotentAfflictions());
    }
}
