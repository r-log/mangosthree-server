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

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosPaladinZealotry.cpp
 * @brief The scenario of Zealotry (2084): the cast that needs 3 Holy Power and consumes none, and the 2 more Holy
 * Power each Crusader Strike gives for its 20 seconds.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2084 casts or puts on him beyond the base prints: Crusader Strike
        /// (35395, whose third effect gives the Holy Power) and Zealotry (85696, whose aura adds 2 to that effect), as
        /// prints.py writes them from the client data.
        std::vector<SpellPrint> const& ZealotryPrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
            {
// 35395: 72 fields, fnv 0a1bc219
{ 35395, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 135 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 30 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 9 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 85696: 26 fields, fnv 6ba34f06
{ 85696, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 23 }, { "eff0.EffectSpellClassMask.Flags", 140737488355328 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S2084 `paladin-zealotry`: a level 85 human paladin with no talents, taught Crusader Strike (35395) and
         * Zealotry (85696), a two-hander (3.6 s) in his hands and a Camel three yards ahead. Seven steps, each acting
         * at its start with the cast made as the cast handler makes it (CastAsHandler: his cooldown, the category's and
         * the global cooldown off first, his mana full, every roll of the cast a plain hit):
         *  - 0: his Holy Power 2, Zealotry cast: refused for power (it needs 3), no holder, his Holy Power 2 after;
         *  - 1: his Holy Power 3, Zealotry cast: his holder lasts 20000 ms and his Holy Power is still 3 (the cast
         *    consumes none, Spell::TakePower);
         *  - 2 and 3: his Holy Power 0, Crusader Strike cast: the Holy Power it gives, read at the step's read (its
         *    third effect energizes 1 and Zealotry's aura adds 2: aura 107, misc 23, on that effect);
         *  - 4: a wait of 17 s, so that the next act is more than 20 s after the cast of Zealotry;
         *  - 5: Zealotry's holder gone, his Holy Power 0, Crusader Strike cast: the Holy Power it gives now;
         *  - 6: nothing (the last read).
         *
         * `zealotry`: `short=<the refusal>/<his Holy Power after>,cast=<the holder held>/<its duration in ms>/<his
         * Holy Power after>,cs=<the gain at step 2>/<at step 3>,end=<the gain at step 5>`. OK at `short=no-power/2,
         * cast=1/20000/3,cs=3/3,end=1` (one line): Zealotry needs 3 Holy Power and spends none, lasts 20 s, and
         * makes each Crusader Strike of the 20 s give 3 Holy Power and one after them 1. The line reads OK on both
         * trees: the engine's own reads of the spell (Spell::TakePower) are not touched. INVALID when the stage did not
         * teach Zealotry or give him the two-hander, a Crusader Strike was refused, or Zealotry's holder stood on at
         * step 5.
         */
        class PaladinZealotry : public PaladinSealScenario
        {
        public:
            PaladinZealotry() : PaladinSealScenario("paladin-zealotry", 2084, "zealotry") {}

        protected:
            /// Crusader Strike and Zealotry: the spells he casts, which his stage teaches.
            std::vector<uint32> KitSpells() const override { return { kCrusaderStrike, kZealotry }; }

            void AfterStage(Player& p) override
            {
                m_hands = GiveTwoHander(p) != NULL;
                m_rec.Note(std::string("his two-hander: ") + (m_hands ? "equipped" : "not equipped"));
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(k == kWaitStep ? kWaitMs : kStepMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return ZealotryPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (!p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    // the Holy Power a Crusader Strike gave, a moment after its act
                    if (k == kFirstStrikeStep || k == kSecondStrikeStep || k == kEndStrikeStep)
                    {
                        reads["late"] = int64(HolyPower(*p));
                    }
                    return;
                }
                if (k > kShortStep && k <= kEndStrikeStep)
                {
                    // what the cast of the step before left on him
                    reads["prevLeft"] = int64(HolyPower(*p));
                }
                reads["zeal"] = Holds(p, kZealotry);
                switch (k)
                {
                    case kShortStep:
                        Act(*p, *camel, k, kZealotry, 2, reads);
                        break;
                    case kCastStep:
                        Act(*p, *camel, k, kZealotry, kMaxHolyPower, reads);
                        {
                            SpellAuraHolder const* holder = p->Auras().GetSpellAuraHolder(kZealotry);
                            reads["held"] = holder ? 1 : 0;
                            reads["dur"] = holder ? int64(holder->GetAuraMaxDuration()) : -1;
                        }
                        break;
                    case kFirstStrikeStep:
                    case kSecondStrikeStep:
                    case kEndStrikeStep:
                        Act(*p, *camel, k, kCrusaderStrike, 0, reads);
                        break;
                    default:
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (!m_hands)
                {
                    return "INVALID(his two-hander did not hold in his hands; the gear notes name what he holds)";
                }
                int32 const refusal = CastFailedResult(kShortStep, kZealotry);
                int64 const gainOne = Kept(st, kFirstStrikeStep, "late") - Kept(st, kFirstStrikeStep, "before");
                int64 const gainTwo = Kept(st, kSecondStrikeStep, "late") - Kept(st, kSecondStrikeStep, "before");
                int64 const gainEnd = Kept(st, kEndStrikeStep, "late") - Kept(st, kEndStrikeStep, "before");
                // a Crusader Strike the engine acted on gives its energize log, whatever the bar holds
                for (uint32 k : { kFirstStrikeStep, kSecondStrikeStep, kEndStrikeStep })
                {
                    if (CastFailedResult(k, kCrusaderStrike) != -1)
                    {
                        return "INVALID(Crusader Strike was refused at step " + U(k + 1) + ")";
                    }
                }
                if (Kept(st, kEndStrikeStep, "zeal") != 0)
                {
                    return "INVALID(Zealotry's holder stood on at step " + U(kEndStrikeStep + 1) + ", more than 20 s "
                           "after its cast)";
                }
                std::string const value = "short=" + RefusalName(refusal) + "/" +
                                          std::to_string(Kept(st, kCastStep, "prevLeft")) + ",cast=" +
                                          std::to_string(Kept(st, kCastStep, "held")) + "/" +
                                          std::to_string(Kept(st, kCastStep, "dur")) + "/" +
                                          std::to_string(Kept(st, kFirstStrikeStep, "prevLeft")) + ",cs=" +
                                          std::to_string(gainOne) + "/" + std::to_string(gainTwo) + ",end=" +
                                          std::to_string(gainEnd);
                bool const ok = refusal == SPELL_FAILED_NO_POWER && Kept(st, kCastStep, "prevLeft") == 2 &&
                                Kept(st, kCastStep, "held") == 1 && Kept(st, kCastStep, "dur") == 20000 &&
                                Kept(st, kFirstStrikeStep, "prevLeft") == int64(kMaxHolyPower) && gainOne == 3 &&
                                gainTwo == 3 && gainEnd == 1;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Zealotry needs 3 Holy Power (a cast at 2 is refused for power and leaves them), consumes none "
                       "and lasts 20 s; each Crusader Strike of those 20 s gives 3 Holy Power, 1 more than that "
                       "energize and 2 more (aura 107 on its third effect), and one after them gives 1)";
            }

        private:
            /// `spell` cast at the Camel (Zealotry at himself) at step k with his Holy Power at `holyPower` as the cast
            /// handler makes it: the Camel held in combat with him so that the Holy Power does not fade, his Holy Power
            /// set, every roll of the cast a plain hit, his own attack stopped after it.
            void Act(Player& p, Creature& camel, uint32 k, uint32 spell, uint32 holyPower,
                     std::map<std::string, int64>& reads)
            {
                camel.SetHealth(camel.GetMaxHealth());
                HoldInCombat(p, camel);
                HoldWeaponDamage(p);
                ReadyCast(p, spell);
                reads["before"] = int64(SetHolyPower(p, holyPower));
                ArmSealRolls(p);
                reads["cast"] = CastAsHandler(&p, spell, spell == kZealotry ? static_cast<Unit*>(&p)
                                                                             : static_cast<Unit*>(&camel),
                                              uint8(k + 1)) ? 1 : 0;
                p.Combat().AttackStop();
                m_rec.Note("step " + U(k + 1) + ": " + U(spell) + " cast with Holy Power " +
                           U(uint32(reads["before"])) + ", " + U(HolyPower(p)) + " right after");
            }

            static constexpr uint32 kCrusaderStrike = 35395;
            static constexpr uint32 kZealotry = 85696;
            static constexpr uint32 kStepMs = 2500;
            /// The wait that leaves the cast of Zealotry (step 1) more than 20 s behind the act of the last strike: the
            /// steps 1 to 3 take 7.5 s, and this one 17.
            static constexpr uint32 kWaitMs = 17000;
            static constexpr uint32 kShortStep = 0;
            static constexpr uint32 kCastStep = 1;
            static constexpr uint32 kFirstStrikeStep = 2;
            static constexpr uint32 kSecondStrikeStep = 3;
            static constexpr uint32 kWaitStep = 4;
            static constexpr uint32 kEndStrikeStep = 5;
            static constexpr size_t kSteps = 7;

            bool m_hands = false;
        };
    }

    void RegisterPaladinZealotryScenarios(Runner& r)
    {
        r.Register(new PaladinZealotry());
    }
}
