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

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarriorDisciplinesExcluded.cpp
 * @brief The scenario of Disciplines Excluded, the aura Recklessness, Retaliation and Shield Wall put on the warrior (1853).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of Recklessness (1719), Shield Wall (871), Retaliation (20230) and Disciplines Excluded (98836),
        /// as prints.py writes them from the client data; the base prints (the stances, Defensive State, Victorious State and
        /// Victorious) come from WarriorPrints.
        std::vector<SpellPrint> const& DisciplinesPrints()
        {
            static std::vector<SpellPrint> const prints = WarriorPrints(
            {
// 1719: 72 fields, fnv 143c83cc
{ 1719, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 6935797710467368132 }, { "eff0.EffectSpellClassMask.Flags2", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 87 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 77 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 5 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 871: 26 fields, fnv 97c2b77b
{ 871, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 20230: 26 fields, fnv 33087cbd
{ 20230, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 98836: 26 fields, fnv ba87eed9
{ 98836, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1853 `warrior-disciplines-excluded`: a level 85 human warrior in Battle Stance, taught Recklessness, Retaliation
         * and Shield Wall, with a Camel three yards ahead. The client data gives each of the three the exclusion of
         * Disciplines Excluded (98836, 12 s): none of them can be cast while it stands. Each cast has its spell's cooldown taken
         * off by call first, and each step is 2.5 s from the one before, so the refusal read is the exclusion's alone.
         * Shield Wall needs a
         * shield, so the stage gives him the one-hander and shield first (INVALID when they did not equip). Steps:
         *  - Recklessness, then Retaliation and Shield Wall (the two refused); his three auras and the exclusion taken off by call;
         *  - Retaliation, then Recklessness and Shield Wall (refused); the same taken off;
         *  - Shield Wall, then Recklessness and Retaliation (refused); then the exclusion's duration, read first, is cut to one
         *    second by call and run out in a wait, and Recklessness is cast again: accepted.
         * The retail 4.3.4 sniff (build 15595, 2012-05-28) puts 98836 on in the same millisecond as 7 of 7 Recklessness and 2 of 2
         * Retaliation casts; the 4.3.4 client data excludes 98836 on exactly these three spells (the ruling that Shield Wall puts
         * it on too is the plan's).
         *
         * `disciplines`: `r=<words>,t=<words>,s=<words>,excl=<98836 held after each first cast>,after=<word>,max=<98836's maximum
         * duration>` with a word `ok` for an accepted cast, `refused` for a cast refused for his aura state, `none` for no cast.
         * OK at `r=ok/refused/refused,t=ok/refused/refused,s=ok/refused/refused,excl=1/1/1,after=ok,max=12000`. The master puts
         * nothing on and accepts every cast: BUG.
         */
        class WarriorDisciplinesExcluded : public WarriorProofScenario
        {
        public:
            WarriorDisciplinesExcluded() : WarriorProofScenario("warrior-disciplines-excluded", 1853, "disciplines") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kRecklessness, kRetaliation, kShieldWall }; }

            void AfterStage(Player& p) override
            {
                m_shield = GiveOneHandAndShield(p);
                m_rec.Note(std::string("his one-hander and shield: ") + (m_shield ? "equipped" : "not equipped"));
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps(kSteps);
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps[k] = Wait(k == kPrep || k == kEnd ? kShortMs : kStepMs);
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return DisciplinesPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps || !p)
                {
                    return;
                }
                Mark(st, k, atRead);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                uint32 const spell = SpellOf(k);
                if (atRead)
                {
                    reads["held"] = spell ? Holds(p, spell) : 0;
                    reads["excl"] = Holds(p, kExcluded);
                    return;
                }
                if (spell)
                {
                    p->Casting().RemoveSpellCooldown(spell, true);
                    reads["cast"] = int64(CastAsHandler(p, spell, p, uint8(k + 1)));
                    m_rec.Note("his cast of " + U(spell) + ": spell " + U(uint32(reads["cast"])) + ", Disciplines Excluded held " +
                               U(uint32(Holds(p, kExcluded))));
                }
                else if (k == kReset1 || k == kReset2)
                {
                    for (uint32 aura : { kRecklessness, kRetaliation, kShieldWall, kExcluded })
                    {
                        p->Auras().RemoveAurasDueToSpell(aura);
                    }
                    m_rec.Note("his three disciplines and the exclusion taken off by call");
                }
                else if (k == kExpire)
                {
                    SpellAuraHolder* holder = p->Auras().GetSpellAuraHolder(kExcluded);
                    reads["max"] = holder ? int64(holder->GetAuraMaxDuration()) : -1;
                    m_rec.Note("Disciplines Excluded's maximum duration " + std::to_string(reads["max"]) + " ms; cut to one second by call");
                    if (holder)
                    {
                        holder->SetAuraMaxDuration(1000);
                        holder->SetAuraDuration(1000);
                    }
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(kSteps) + ")";
                }
                if (!m_shield)
                {
                    return "INVALID(his one-hander and shield did not equip, and Shield Wall needs a shield)";
                }
                std::string const r = Word(st, kR1) + "/" + Word(st, kR2) + "/" + Word(st, kR3);
                std::string const t = Word(st, kT1) + "/" + Word(st, kT2) + "/" + Word(st, kT3);
                std::string const s = Word(st, kS1) + "/" + Word(st, kS2) + "/" + Word(st, kS3);
                std::string const excl = U(uint32(std::max<int64>(Kept(st, kR1, "excl"), 0))) + "/" +
                                         U(uint32(std::max<int64>(Kept(st, kT1, "excl"), 0))) + "/" +
                                         U(uint32(std::max<int64>(Kept(st, kS1, "excl"), 0)));
                int64 const maxMs = Kept(st, kExpire, "max");
                std::string const value = "r=" + r + ",t=" + t + ",s=" + s + ",excl=" + excl + ",after=" + Word(st, kAfter) +
                                          ",max=" + std::to_string(maxMs);
                bool const ok = value == "r=ok/refused/refused,t=ok/refused/refused,s=ok/refused/refused,excl=1/1/1,after=ok,max=12000";
                std::string const detail =
                    "Recklessness (1719), Retaliation (20230) and Shield Wall (871) each put Disciplines Excluded (98836, 12 s) on him and the "
                    "client data excludes it on the three, so while it stands the other two are refused for his aura state and, once it "
                    "has run out, accepted; the master puts nothing on";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            bool m_shield = false;

            /// The steps, in order.
            enum : uint32
            {
                kPrep,
                kR1, kR2, kR3, kReset1,
                kT1, kT2, kT3, kReset2,
                kS1, kS2, kS3, kExpire, kAfter,
                kEnd,
                kSteps
            };

            static constexpr uint32 kRecklessness = 1719;
            static constexpr uint32 kRetaliation = 20230;
            static constexpr uint32 kShieldWall = 871;
            static constexpr uint32 kExcluded = 98836;
            static constexpr uint32 kShortMs = 500;
            static constexpr uint32 kStepMs = 2500;

            /// The spell step k casts; 0 for a step that casts none.
            static uint32 SpellOf(uint32 k)
            {
                switch (k)
                {
                    case kR1: case kT2: case kS2: case kAfter:  return kRecklessness;
                    case kR2: case kT1: case kS3:               return kRetaliation;
                    case kR3: case kT3: case kS1:               return kShieldWall;
                    default:                                    return 0;
                }
            }

            /// How step k's cast read: `refused` for a refusal for his aura state, `refused:<name>` for any other, `ok` when the
            /// spell's aura stands at the read, `none` otherwise.
            std::string Word(St const& st, uint32 k) const
            {
                int32 const result = CastFailedResult(k, SpellOf(k));
                if (result >= 0)
                {
                    return result == SPELL_FAILED_CASTER_AURASTATE ? std::string("refused") : "refused:" + RefusalName(result);
                }
                return Kept(st, k, "held") == 1 ? "ok" : "none";
            }
        };
    }

    void RegisterWarriorDisciplinesExcludedScenarios(Runner& r)
    {
        r.Register(new WarriorDisciplinesExcluded());
    }
}
