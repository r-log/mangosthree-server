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
 * @file ScenariosWarriorSunderArmor.cpp
 * @brief The scenario of Sunder Armor, its glyphs, and Glyph of Heroic Throw's stack (1842).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of Sunder Armor (7386) and its debuff (58567), Glyph of Sunder Armor (58387), Glyph of Furious
        /// Sundering (63326), Heroic Throw (57755), Glyph of Heroic Throw (58357) and Heroic Strike (78), as prints.py writes
        /// them from the client data; the base prints (the stances, Defensive State, Victorious State and Victorious) come
        /// from WarriorPrints.
        std::vector<SpellPrint> const& SunderArmorPrints()
        {
            static std::vector<SpellPrint> const prints = WarriorPrints(
            {
// 7386: 26 fields, fnv fbd68618
{ 7386, { { "eff0.present", 1 }, { "eff0.Effect", 64 }, { "eff0.EffectBasePoints", -4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 58567 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 58567: 72 fields, fnv d76dbc39
{ 58567, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 101 }, { "eff0.EffectBasePoints", -4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 63 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 4 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 58387: 49 fields, fnv 58069611
{ 58387, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 17 }, { "eff0.EffectSpellClassMask.Flags", 16384 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 16384 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 63326: 26 fields, fnv a8b33e11
{ 63326, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 16384 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 57755: 26 fields, fnv 0f6d1699
{ 57755, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 58357: 26 fields, fnv 1b315af9
{ 58357, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 64 }, { "eff0.EffectTriggerSpell", 58567 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 78: 49 fields, fnv 9ebf1251
{ 78, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 60 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1056964608 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1842 `warrior-sunder-armor`: a level 85 human warrior in Battle Stance with a Camel A three yards ahead and a Camel
         * B three yards to its side. Each cast has a plain hit forced, rage set to its maximum and the cooldown taken off him
         * by call first; the Sunder Armor debuff (58567) is taken off both Camels after each read, and each glyph is put on him
         * by call, he its caster, and taken off after its cast:
         *  1. Sunder Armor (7386) as he is: one stack on A, 15 rage;
         *  2. with Glyph of Sunder Armor (58387): the stacks on A and on B are recorded (the glyph's second target needs an
         *     engine path the Protection round adds; it is recorded, not judged);
         *  3. with Glyph of Furious Sundering (63326): 7.5 rage (half the cost);
         *  4. with Glyph of Heroic Throw (58357): Heroic Strike (78) at A, the stacks on A recorded;
         *  5. with the same glyph: Heroic Throw (57755) at A, the stacks on A recorded.
         *
         * The glyph's text reads "your Heroic Throw applies a stack of Sunder Armor": 58357's trigger casts 58567 when a spell
         * of its class mask hits, and Heroic Strike (78) fits the same mask.
         *
         * `sunderArmor`: `sunder=<A's stacks after the first cast>,cost=<first>/<third cast's, tenths of a rage>,
         * glyphTarget=<A's>/<B's stacks after the second cast>,strike=<A's stacks after Heroic Strike>,throw=<A's after Heroic
         * Throw>`. OK at `sunder=1,cost=150/75,glyphTarget=<recorded>,strike=0,throw=1`. The master's glyph procs from Heroic
         * Strike and not from Heroic Throw (strike=1,throw=0, BUG) on world 22.16.038, where the 3.3.5 proc-event row of 58357
         * (a crit-only Heroic Strike proc) is gone; with that row, as on world 037, a clean Heroic Strike hit is refused as well
         * (strike=0,throw=0, BUG). The head's check-proc row of the glyph lets only Heroic Throw start it (OK).
         */
        class WarriorSunderArmor : public WarriorStrikeScenario
        {
        public:
            WarriorSunderArmor() : WarriorStrikeScenario("warrior-sunder-armor", 1842, "sunderArmor") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kSunderArmor, kHeroicStrike, kHeroicThrow }; }

            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { std::make_pair(0.0f, kSideYards) };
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
                for (uint32 spell : { kSunderArmor, kSunderArmor, kSunderArmor, kHeroicStrike, kHeroicThrow })
                {
                    Step cast = Cast(spell, false);
                    cast.clearCooldown = true;
                    cast.critAllowed = true;
                    // Sunder Armor's cast puts an aura and logs no damage of its own
                    cast.aura = spell == kSunderArmor;
                    steps.push_back(cast);
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return SunderArmorPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel || st.targets.size() < 2)
                {
                    return;
                }
                Mark(st, k, atRead);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                Creature* side = Get(st.targets[1]);
                if (!atRead)
                {
                    if (IsCast(st.steps[k]))
                    {
                        reads["cost"] = CostWithMods(p, kSunderArmor);
                    }
                    return;
                }
                if (k > 0)
                {
                    reads["a"] = StacksOf(camel);
                    reads["b"] = StacksOf(side);
                    // the next cast starts from Camels with no debuff
                    camel->Auras().RemoveAurasDueToSpell(kSunder);
                    if (side)
                    {
                        side->Auras().RemoveAurasDueToSpell(kSunder);
                    }
                }
                switch (k)
                {
                    case 1:
                        PutAura(p, kGlyphOfSunderArmor, p);
                        break;
                    case 2:
                        p->Auras().RemoveAurasDueToSpell(kGlyphOfSunderArmor);
                        PutAura(p, kGlyphOfFuriousSundering, p);
                        break;
                    case 3:
                        p->Auras().RemoveAurasDueToSpell(kGlyphOfFuriousSundering);
                        PutAura(p, kGlyphOfHeroicThrow, p);
                        m_rec.Note("Glyph of Heroic Throw put on him by call, he its caster: " + HolderOf(p, kGlyphOfHeroicThrow));
                        break;
                    default:
                        break;
                }
                if (k + 1 < kSteps && IsCast(st.steps[k + 1]))
                {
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
                int64 const sunder = Kept(st, 1, "a");
                int64 const costFirst = Kept(st, 1, "cost");
                int64 const costThird = Kept(st, 3, "cost");
                int64 const strike = Kept(st, 4, "a");
                int64 const thrown = Kept(st, 5, "a");
                std::string const value = "sunder=" + std::to_string(sunder) + ",cost=" + std::to_string(costFirst) + "/" + std::to_string(costThird) +
                                          ",glyphTarget=" + std::to_string(Kept(st, 2, "a")) + "/" + std::to_string(Kept(st, 2, "b")) +
                                          ",strike=" + std::to_string(strike) + ",throw=" + std::to_string(thrown);
                bool const ok = sunder == 1 && costFirst == 150 && costThird == 75 && strike == 0 && thrown == 1;
                std::string const detail =
                    "Sunder Armor (7386) puts one stack on its target for 15 rage, 7.5 with Glyph of Furious Sundering (63326); "
                    "with Glyph of Heroic Throw (58357) Heroic Throw (57755) puts a stack on its target and Heroic Strike (78) "
                    "none; the second target of Glyph of Sunder Armor (58387) is recorded, not judged";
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

            static constexpr uint32 kSunderArmor = 7386;
            static constexpr uint32 kSunder = 58567;
            static constexpr uint32 kGlyphOfSunderArmor = 58387;
            static constexpr uint32 kGlyphOfFuriousSundering = 63326;
            static constexpr uint32 kHeroicThrow = 57755;
            static constexpr uint32 kGlyphOfHeroicThrow = 58357;
            static constexpr uint32 kHeroicStrike = 78;
            static constexpr float kSideYards = 3.0f;
            static constexpr uint32 kCamels = 2;
            static constexpr uint32 kSteps = 6;

            /// The stacks of Sunder Armor's debuff on `unit`; 0 for none.
            static int64 StacksOf(Unit* unit)
            {
                SpellAuraHolder* holder = unit ? unit->Auras().GetSpellAuraHolder(kSunder) : NULL;
                return holder ? int64(holder->GetStackAmount()) : 0;
            }
        };
    }

    void RegisterWarriorSunderArmorScenarios(Runner& r)
    {
        r.Register(new WarriorSunderArmor());
    }
}
