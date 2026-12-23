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
#include "spells/pipeline/Spell.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarriorThunderClap.cpp
 * @brief The scenario of Thunder Clap's reach, cost and slow, with and without its two glyphs (1841).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of Thunder Clap (6343), Glyph of Thunder Clap (58098) and Glyph of Resonating Power (58356), as
        /// prints.py writes them from the client data; the base prints (the stances, Defensive State, Victorious State and
        /// Victorious) come from WarriorPrints.
        std::vector<SpellPrint> const& ThunderClapPrints()
        {
            static std::vector<SpellPrint> const prints = WarriorPrints(
            {
// 6343: 49 fields, fnv 5dd9ed53
{ 6343, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 14 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 342 }, { "eff1.EffectBasePoints", -20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 8 }, { "eff1.EffectRadiusIndex_1", 14 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 58098: 26 fields, fnv ecd7b098
{ 58098, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 6 }, { "eff0.EffectSpellClassMask.Flags", 128 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 58356: 49 fields, fnv a3551de3
{ 58356, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 128 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 16384 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1841 `warrior-thunder-clap`: a level 85 human warrior in Battle Stance with a Camel A seven yards ahead and a Camel
         * B nine yards ahead (two yards behind A on the same line). He casts Thunder Clap (6343) three times, each cast with a
         * plain hit forced for each target and rage set to its maximum, the cooldown taken off him by call first, and the
         * debuff taken off both Camels after each read:
         *  1. as he is: the 8 yard clap reaches A and not B;
         *  2. with Glyph of Thunder Clap (58098, +2 yards) put on him by call, he its caster: it reaches both;
         *  3. with Glyph of Resonating Power (58356, -5 rage) put on him as well: it reaches both, for 5 rage less.
         *
         * The cast's cost is read at the act, as the cast reads it (Spell::CalculatePowerCost, in tenths of a rage), and the
         * slow is the second effect's aura (an attack speed aura of -20 percent) on A: its amount, and A's base attack time as its field holds it
         * (UNIT_FIELD_BASEATTACKTIME, the one a slow changes; GetAttackTime divides the slow out again)
         * before and after it (the slow lengthens it).
         *
         * `thunderClap`: `hits=<damage logs of 6343 in each cast>,cost=<each cast's>,holds=<A,B after each cast>,slow=<the
         * aura's amount on A after the first cast>,attackTime=<A's base attack time before>/<after the first cast>`. OK at
         * `hits=1/2/2,cost=200/200/150,holds=A1B0/A1B1/A1B1,slow=-20`, A's attack time longer with the slow on, on both trees:
         * Thunder Clap, its glyphs and its slow are data (the cast runs through the engine's own area targeting and the
         * glyphs' spell modifiers).
         */
        class WarriorThunderClap : public WarriorStrikeScenario
        {
        public:
            WarriorThunderClap() : WarriorStrikeScenario("warrior-thunder-clap", 1841, "thunderClap") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kThunderClap }; }

            float TargetDistance() const override { return kNearYards; }

            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { std::make_pair(kFarYards - kNearYards, 0.0f) };
            }

            void AfterStage(Player& p) override
            {
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(600));
                for (uint32 cast = 0; cast < 3; ++cast)
                {
                    Step clap = Cast(kThunderClap, false);
                    clap.clearCooldown = true;
                    clap.critAllowed = true;
                    steps.push_back(clap);
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return ThunderClapPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel || st.targets.size() < 2)
                {
                    return;
                }
                Mark(st, k, atRead);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                Creature* second = Get(st.targets[1]);
                if (!atRead)
                {
                    if (IsCast(st.steps[k]))
                    {
                        reads["cost"] = CostWithMods(p, kThunderClap);
                    }
                    return;
                }
                if (k == 0)
                {
                    reads["before"] = int64(camel->GetFloatValue(UNIT_FIELD_BASEATTACKTIME + BASE_ATTACK));
                }
                else
                {
                    reads["a"] = Holds(camel, kThunderClap);
                    reads["b"] = Holds(second, kThunderClap);
                    Aura const* slow = camel->Auras().GetAura(kThunderClap, EFFECT_INDEX_1);
                    reads["slow"] = slow ? int64(slow->GetModifier()->m_amount) : 0;
                    reads["after"] = int64(camel->GetFloatValue(UNIT_FIELD_BASEATTACKTIME + BASE_ATTACK));
                    // the next cast starts from a clean pair of Camels
                    camel->Auras().RemoveAurasDueToSpell(kThunderClap);
                    if (second)
                    {
                        second->Auras().RemoveAurasDueToSpell(kThunderClap);
                    }
                }
                if (k == 1)
                {
                    PutAura(p, kGlyphOfThunderClap, p);
                    m_rec.Note("Glyph of Thunder Clap put on him by call, he its caster: " + HolderOf(p, kGlyphOfThunderClap));
                }
                else if (k == 2)
                {
                    PutAura(p, kGlyphOfResonatingPower, p);
                    m_rec.Note("Glyph of Resonating Power put on him by call, he its caster: " + HolderOf(p, kGlyphOfResonatingPower));
                }
                if (k + 1 < kSteps && IsCast(st.steps[k + 1]))
                {
                    // the next cast: all the rage, a plain hit forced for each of the two Camels
                    SetRage(*p, 1000);
                    ForceCleanHits(*p, kCamels);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(kSteps) + ")";
                }
                std::string hits;
                std::string costs;
                std::string holds;
                for (uint32 cast = 1; cast <= 3; ++cast)
                {
                    hits += (cast > 1 ? "/" : "") + U(uint32(AmountsIn(cast, kThunderClap).size()));
                    costs += (cast > 1 ? "/" : "") + std::to_string(Kept(st, cast, "cost"));
                    holds += (cast > 1 ? "/" : "") + std::string("A") + std::to_string(Kept(st, cast, "a")) + "B" +
                             std::to_string(Kept(st, cast, "b"));
                }
                int64 const slow = Kept(st, 1, "slow");
                int64 const before = Kept(st, 0, "before");
                int64 const after = Kept(st, 1, "after");
                std::string const value = "hits=" + hits + ",cost=" + costs + ",holds=" + holds + ",slow=" + std::to_string(slow) +
                                          ",attackTime=" + std::to_string(before) + "/" + std::to_string(after);
                bool const ok = hits == "1/2/2" && costs == "200/200/150" && holds == "A1B0/A1B1/A1B1" && slow == -20 &&
                                before > 0 && after > before;
                std::string const detail =
                    "Thunder Clap (6343) hits the Camel seven yards off and not the one at nine, both with Glyph of Thunder Clap "
                    "(58098, +2 yards); it costs 20 rage, 15 with Glyph of Resonating Power (58356); its slow is an attack speed "
                    "aura of -20 percent that lengthens the Camel's attack time";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The cost a cast of `spell` takes with the spell modifiers he holds: Spell::CalculatePowerCost gives the base
            /// cost and applies the modifiers only when it is handed the live spell, so the modifier is applied here as the
            /// cast applies it (SpellModMgr::ApplySpellMod, SPELLMOD_COST, in tenths of a rage).
            static int64 CostWithMods(Player* p, uint32 spell)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                if (!info)
                {
                    return -1;
                }
                int32 cost = int32(Spell::CalculatePowerCost(info, p));
                if (SpellModMgr* mods = p->GetSpellMods())
                {
                    mods->ApplySpellMod(spell, SPELLMOD_COST, cost);
                }
                return cost < 0 ? 0 : cost;
            }

            static constexpr uint32 kThunderClap = 6343;
            static constexpr uint32 kGlyphOfThunderClap = 58098;
            static constexpr uint32 kGlyphOfResonatingPower = 58356;
            static constexpr float kNearYards = 7.0f;
            static constexpr float kFarYards = 9.0f;
            static constexpr uint32 kCamels = 2;
            static constexpr uint32 kSteps = 4;
        };
    }

    void RegisterWarriorThunderClapScenarios(Runner& r)
    {
        r.Register(new WarriorThunderClap());
    }
}
