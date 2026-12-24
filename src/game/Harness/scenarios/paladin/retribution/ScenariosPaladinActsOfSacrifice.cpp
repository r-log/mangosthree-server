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

#include "Harness/scenarios/paladin/PaladinScenarioHelpers.h"
#include "entities/player/PlayerRegistry.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosPaladinActsOfSacrifice.cpp
 * @brief The scenario of Acts of Sacrifice (2092): a Cleanse the paladin casts on himself also removes one movement
 * impairing effect, a root before a snare, and a Cleanse on a friend removes none.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2092 casts or puts on units beyond the base prints (the seals, the auras
        /// and what they trigger): Cleanse (4987), both ranks of Acts of Sacrifice (85446, 85795), the root (Net,
        /// 49092) and the snare (Hamstring, 1715) put on him and on the friend, as prints.py writes them from the
        /// client data.
        std::vector<SpellPrint> const& ActsOfSacrificePrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
            {
// 4987: 72 fields, fnv 77a04fe8
{ 4987, { { "eff0.present", 1 }, { "eff0.Effect", 38 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 4 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 38 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 3 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 38 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 1 }, { "eff2.ImplicitTarget_0", 21 }, { "eff2.EffectIndex", 2 } } },
// 85446: 49 fields, fnv 98c5aef8
{ 85446, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 8464 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", -10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 11 }, { "eff1.EffectSpellClassMask.Flags", 8464 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 85795: 49 fields, fnv fadd471c
{ 85795, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 8464 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", -20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 11 }, { "eff1.EffectSpellClassMask.Flags", 8464 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 49092: 26 fields, fnv 73d36d68
{ 49092, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 26 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1715: 26 fields, fnv 5ca4e43e
{ 1715, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S2092 `paladin-acts-of-sacrifice`: a level 85 human paladin with no talents and no gear, taught Cleanse
         * (4987), Acts of Sacrifice's second rank (85795, a tier 5 talent: its holder put on him by call, with him as
         * its caster, and not taught), a friend (a priest of level 85 in his group) and the Camel three yards ahead,
         * whose root and snare are put on units by call: Net (49092: a root by the spell's own mechanic, 3 s) and
         * Hamstring (1715: a snare by its effect's mechanic, 15 s). Neither is a magic effect (their dispel type is
         * none), so the dispel of Cleanse's third effect (the Magic one, which holds 0 without Sacred Cleansing and
         * takes nothing then) takes neither: what leaves them is Acts of Sacrifice's. Three steps 2.5 s apart, each acting at its
         * start with his mana full, Cleanse's cooldowns off and the cast made as the cast handler makes it
         * (CastAsHandler), every read in the act:
         *  - 0: the root and the snare put on him, Cleanse at himself: the root gone, the snare kept;
         *  - 1: Cleanse at himself again: the snare gone;
         *  - 2: the root and the snare put on the friend, Cleanse at the friend: both kept.
         *
         * `actsOfSacrifice`: `self=<root>/<snare>,again=<snare>,friend=<root>/<snare>` (one line), each `gone` or
         * `kept`. OK at `self=gone/kept,again=gone,friend=kept/kept`: one Cleanse on himself takes the root and a
         * second the snare, and a Cleanse on another takes none. At the W3 master (world 22.16.048) Cleanse takes
         * neither: `self=kept/kept,again=kept,friend=kept/kept` (BUG). INVALID when a cast was refused, or the root
         * and the snare were not both on the unit before the cast.
         */
        class PaladinActsOfSacrifice : public PaladinProofScenario
        {
        public:
            PaladinActsOfSacrifice() : PaladinProofScenario("paladin-acts-of-sacrifice", 2092, "actsOfSacrifice") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kCleanse }; }

            void AfterStage(Player& p) override
            {
                PutAura(&p, kActsOfSacrifice, &p);
                m_rec.Note(std::string("Acts of Sacrifice on him by call: ") +
                           (p.Auras().HasAura(kActsOfSacrifice) ? "held" : "NOT held"));
                m_friend = ObjectGuid();
                if (Player* mate = FriendCaster(CLASS_PRIEST, kFriendLevel))
                {
                    m_friend = mate->GetObjectGuid();
                }
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kStepMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return ActsOfSacrificePrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    if (k == kSteps - 1 && p)
                    {
                        GroupBreak(*p);
                    }
                    return;
                }
                Player* mate = m_friend ? sPlayerRegistry.Find(m_friend) : NULL;
                if (!p || !camel || !mate)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                Unit* healed = k == kFriendStep ? static_cast<Unit*>(mate) : static_cast<Unit*>(p);
                reads["talent"] = Holds(p, kActsOfSacrifice);
                if (k != kAgainStep)
                {
                    // the root and the snare: the Camel's, put on by call (the second step finds the snare left)
                    healed->Auras().RemoveAurasDueToSpell(kRoot);
                    healed->Auras().RemoveAurasDueToSpell(kSnare);
                    PutAura(healed, kRoot, camel);
                    PutAura(healed, kSnare, camel);
                }
                reads["rootBefore"] = Holds(healed, kRoot);
                reads["snareBefore"] = Holds(healed, kSnare);
                ReadyAgain(*p, kCleanse);
                SetMana(*p, p->GetMaxPower(POWER_MANA));
                reads["cast"] = int64(CastAsHandler(p, kCleanse, healed, uint8(k + 1)));
                reads["root"] = Holds(healed, kRoot);
                reads["snare"] = Holds(healed, kSnare);
                m_rec.Note("step " + U(k) + ": Cleanse at " + (k == kFriendStep ? "his friend" : "himself") +
                           " with the root " + (reads["rootBefore"] ? "on" : "NOT on") + " him and the snare " +
                           (reads["snareBefore"] ? "on" : "NOT on") + " him: the root " +
                           (reads["root"] ? "stands" : "is gone") + ", the snare " +
                           (reads["snare"] ? "stands" : "is gone"));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (!m_friend)
                {
                    return "INVALID(his friend was not staged)";
                }
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    if (Kept(st, k, "talent") != 1 || Kept(st, k, "cast") != int64(kCleanse) ||
                        CastFailedResult(k, kCleanse) != -1)
                    {
                        return "INVALID(step " + U(k) + ": the talent was not on him, or Cleanse was refused)";
                    }
                    if (Kept(st, k, "snareBefore") != 1 || (k != kAgainStep && Kept(st, k, "rootBefore") != 1))
                    {
                        return "INVALID(step " + U(k) + ": the root or the snare was not on the unit before the cast)";
                    }
                }
                std::string const value = std::string("self=") + State(st, kSelfStep, "root") + "/" +
                                          State(st, kSelfStep, "snare") + ",again=" + State(st, kAgainStep, "snare") +
                                          ",friend=" + State(st, kFriendStep, "root") + "/" +
                                          State(st, kFriendStep, "snare");
                bool const ok = value == kWanted;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Acts of Sacrifice makes a Cleanse he casts on himself take one movement impairing effect "
                       "with its dispel, a root before a snare (Net, then Hamstring); the Cleanse on the friend takes "
                       "neither)";
            }

        private:
            static constexpr uint32 kCleanse = 4987;
            static constexpr uint32 kActsOfSacrifice = 85795;
            static constexpr uint32 kRoot = 49092;
            static constexpr uint32 kSnare = 1715;
            static constexpr uint32 kFriendLevel = 85;
            static constexpr uint32 kStepMs = 2500;
            static constexpr size_t kSteps = 3;
            static constexpr uint32 kSelfStep = 0;
            static constexpr uint32 kAgainStep = 1;
            static constexpr uint32 kFriendStep = 2;

            /// The value the line reads at the head.
            static constexpr char const* kWanted = "self=gone/kept,again=gone,friend=kept/kept";

            ObjectGuid m_friend;

            /// `gone` for a read of 0 and `kept` for any other.
            static char const* State(St const& st, uint32 k, char const* name)
            {
                return Kept(st, k, name) == 0 ? "gone" : "kept";
            }
        };
    }

    void RegisterPaladinActsOfSacrificeScenarios(Runner& r)
    {
        r.Register(new PaladinActsOfSacrifice());
    }
}
