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
#include "entities/player/PlayerRegistry.h"

#include <cmath>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarriorRampage.cpp
 * @brief The scenario of Rampage (1933): the critical strike chance it gives him and his party, and Battle Shout
 * standing beside it in either order.
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of Rampage (29801), Battle Shout (6673) and the rage it gives (92049), as prints.py writes
        /// them from the client data, besides the Fury path's (FuryPathPrints, which holds Rampage: printed once).
        std::vector<SpellPrint> const& RampagePrints()
        {
            static std::vector<SpellPrint> const prints = FuryPathPrints(
            {
// 29801: 49 fields, fnv f46d8c69
{ 29801, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 290 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 52 }, { "eff1.EffectBasePoints", 2 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 7 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 6673: 72 fields, fnv 70500e8d
{ 6673, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 29 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 10 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 29 }, { "eff1.EffectBasePoints", 15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectRadiusIndex_0", 10 }, { "eff1.ImplicitTarget_0", 56 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectBasePoints", 100 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 92049 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 92049: 49 fields, fnv 8989968c
{ 92049, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 200 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 94 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1933 `warrior-rampage`: a level 85 human warrior in Battle Stance staged as a Fury warrior (FuryPath(),
         * which holds Rampage, 29801), Battle Shout (6673) in his kit, and a level 85 priest four yards to his side in
         * his party (JoinParty). Rampage (a passive: effect 0 the raid's area aura 290, 5 critical strike chance within
         * 100 yards; effect 1 aura 52, 2 for him alone) is read from the critical strike chance field of each of them
         * (PLAYER_CRIT_PERCENTAGE, in hundredths of a percent). Six steps, each a wait whose act is:
         *  1. nothing (the party takes the area aura in the wait);
         *  2. the fields read with Rampage on him, then his Rampage taken off by call and his field read again;
         *  3. his friend's field read again (the area aura ends with the caster's holder);
         *  4. Rampage put back on him by call, he the caster, then Battle Shout cast at himself, his cooldown and the
         *     shouts' category taken off first: both stand on him (Rampage first, then the shout);
         *  5. both taken off, Battle Shout cast first and Rampage put on after it: both stand (the shout first);
         *  6. the group broken.
         *
         * `rampage`: `crit=<his drop>/<his friend's drop>,standing=<both held, Rampage first>/<both held, the shout
         * first>`, each drop the field with Rampage over the field without it, in hundredths. OK at
         * `crit=700/500,standing=1/1` on both trees. Rampage is a passive and Battle Shout is none: the stacking rule
         * lets a passive stand beside a spell that is not one before any family rule is reached, and the generic rule
         * would answer "stack" as well (Battle Shout's first effect applies an aura where Rampage's is the area aura),
         * so the warrior's icon rule for the pair (the icons 456 and 2006) was dead weight; WR23 takes it out and the
         * line reads the same.
         */
        class WarriorRampage : public WarriorPartyScenario
        {
        public:
            WarriorRampage() : WarriorPartyScenario("warrior-rampage", 1933, "rampage") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return FuryTalents(FuryPath()); }

            bool Heals() const override { return true; }

            std::vector<uint32> KitSpells() const override { return { kBattleShout }; }

            void AfterStage(Player& p) override
            {
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
                m_mate = ObjectGuid();
                if (Player* mate = JoinParty(p, kMateSide, kMateLevel))
                {
                    m_mate = mate->GetObjectGuid();
                }
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps(kSteps);
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps[k] = Wait(k == kEnd ? kShortMs : kStepMs);
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return RampagePrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                Player* mate = sPlayerRegistry.Find(m_mate);
                switch (k)
                {
                    case kStage:
                        reads["mate"] = mate ? 1 : 0;
                        reads["members"] = int64(PartyMembers(*p));
                        reads["held"] = Holds(p, kRampage);
                        m_rec.Note("the party holds " + std::to_string(reads["members"]) + " members, he holds Rampage: " + HolderOf(p, kRampage));
                        break;
                    case kWith:
                        reads["held"] = Holds(p, kRampage);
                        reads["mateHolds"] = Holds(mate, kRampage);
                        reads["his"] = CritOf(p);
                        reads["friend"] = CritOf(mate);
                        p->Auras().RemoveAurasDueToSpell(kRampage);
                        reads["heldOff"] = Holds(p, kRampage);
                        reads["hisOff"] = CritOf(p);
                        m_rec.Note("his critical strike chance " + std::to_string(reads["his"]) + " with Rampage and " +
                                   std::to_string(reads["hisOff"]) + " without it, his friend's " + std::to_string(reads["friend"]) +
                                   " (hundredths of a percent); Rampage on his friend: " + HolderOf(mate, kRampage));
                        break;
                    case kWithout:
                        reads["mateHolds"] = Holds(mate, kRampage);
                        reads["friend"] = CritOf(mate);
                        m_rec.Note("his friend's critical strike chance " + std::to_string(reads["friend"]) + " with Rampage off him; Rampage on "
                                   "his friend: " + HolderOf(mate, kRampage));
                        break;
                    case kRampageFirst:
                        PutAura(p, kRampage, p);
                        reads["rampage"] = Holds(p, kRampage);
                        Shout(*p, k, reads);
                        reads["both"] = Holds(p, kRampage) && Holds(p, kBattleShout) ? 1 : 0;
                        break;
                    case kShoutFirst:
                        p->Auras().RemoveAurasDueToSpell(kRampage);
                        p->Auras().RemoveAurasDueToSpell(kBattleShout);
                        Shout(*p, k, reads);
                        reads["shout"] = Holds(p, kBattleShout);
                        PutAura(p, kRampage, p);
                        reads["rampage"] = Holds(p, kRampage);
                        reads["both"] = Holds(p, kRampage) && Holds(p, kBattleShout) ? 1 : 0;
                        break;
                    default:
                        GroupBreak(p, { mate });
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                auto read = [&st](uint32 k, char const* name) { return Kept(st, k, name); };
                int64 const hisDrop = read(kWith, "his") - read(kWith, "hisOff");
                int64 const friendDrop = read(kWith, "friend") - read(kWithout, "friend");
                std::string const value = "crit=" + Drop(hisDrop, kHisCrit) + "/" + Drop(friendDrop, kFriendCrit) + ",standing=" +
                                          std::to_string(read(kRampageFirst, "both")) + "/" + std::to_string(read(kShoutFirst, "both"));
                bool const staged = read(kStage, "mate") == 1 && read(kStage, "members") == 2 && read(kStage, "held") == 1 &&
                                    read(kWith, "held") == 1 && read(kWith, "heldOff") == 0 && read(kWith, "mateHolds") == 1 &&
                                    read(kWithout, "mateHolds") == 0 && read(kRampageFirst, "rampage") == 1 && read(kShoutFirst, "shout") == 1 &&
                                    read(kShoutFirst, "rampage") == 1;
                if (!staged)
                {
                    return "INVALID(the friend was not in his party, Rampage was not on him from the staging or not on his friend while he "
                           "held it, or the shout or Rampage did not land by call: " + value + ")";
                }
                bool const ok = value == "crit=700/500,standing=1/1";
                std::string const detail =
                    "Rampage gives him 7 critical strike chance (the raid's 5 and his own 2) and a party member 5 while he holds it, and Battle "
                    "Shout stands on him beside it whichever of the two is on him first";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The steps, in order.
            enum : uint32
            {
                kStage, kWith, kWithout, kRampageFirst, kShoutFirst, kEnd,
                kSteps
            };

            static constexpr uint32 kRampage = 29801;
            static constexpr uint32 kBattleShout = 6673;
            /// Battle Shout's and Commanding Shout's shared category (60 s): taken off before a cast, with the spell's
            /// own.
            static constexpr uint32 kShoutCategory = 1261;
            static constexpr uint32 kMateLevel = 85;
            static constexpr float kMateSide = 4.0f;
            static constexpr uint32 kShortMs = 500;
            static constexpr uint32 kStepMs = 2500;
            /// Rampage's critical strike chance in hundredths: 5 for the raid (effect 0), 2 for him (effect 1).
            static constexpr int64 kFriendCrit = 500;
            static constexpr int64 kHisCrit = 700;

            ObjectGuid m_mate;      ///< the priest in his party

            /// `unit`'s critical strike chance field in hundredths of a percent; -1 for no unit.
            static int64 CritOf(Unit const* unit)
            {
                return unit ? int64(std::lround(double(unit->GetFloatValue(PLAYER_CRIT_PERCENTAGE)) * 100.0)) : -1;
            }

            /// A drop of `drop` hundredths as a line prints it: `want` when it is within one hundredth of it (the field
            /// is a float of whole hundredths, which the rounding of two fields can put one off), the drop otherwise.
            static std::string Drop(int64 drop, int64 want)
            {
                return std::to_string(std::llabs(drop - want) <= 1 ? want : drop);
            }

            /// His Battle Shout at himself in the act of step k, his cooldown and the shouts' category taken off first
            /// and his rage at 0, as the cast handler makes it; what it answered kept.
            void Shout(Player& p, uint32 k, std::map<std::string, int64>& reads)
            {
                p.Casting().RemoveSpellCooldown(kBattleShout, true);
                p.Casting().RemoveSpellCategoryCooldown(kShoutCategory, true);
                SetRage(p, 0);
                reads["cast"] = int64(CastAsHandler(&p, kBattleShout, &p, uint8(k + 1)));
                reads["shoutHeld"] = Holds(&p, kBattleShout);
            }
        };
    }

    void RegisterWarriorRampageScenarios(Runner& r)
    {
        r.Register(new WarriorRampage());
    }
}
