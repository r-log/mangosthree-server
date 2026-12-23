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
#include "combat/ThreatManager.h"
#include "entities/creature/Pet.h"

#include <cmath>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarriorIntervene.cpp
 * @brief The scenario of a warrior's Intervene (1817): the protected friend's threat, the buff's charges and the speed.
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of Intervene (3411), its threat cut (59667) and Glyph of Intervene (58377), as prints.py writes
        /// them from the client data.
        std::vector<SpellPrint> const& IntervenePrints()
        {
            static std::vector<SpellPrint> const prints =
            {
// 3411: 49 fields, fnv 7404fbfc
{ 3411, { { "eff0.present", 1 }, { "eff0.Effect", 96 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 57 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 111 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 13 }, { "eff1.ImplicitTarget_0", 57 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 59667: 26 fields, fnv 2eddb9e4
{ 59667, { { "eff0.present", 1 }, { "eff0.Effect", 125 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 58377: 49 fields, fnv aa3cd70f
{ 58377, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 4 }, { "eff0.EffectSpellClassMask.Flags", 281474976710656 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 16384 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1817 `warrior-intervene`: a level 85 human warrior in Defensive Stance, taught Intervene (3411), the Camel
         * kCamelYards yards in front of him, and the friend he protects: a level 85 imp (416), his own pet, kFriendYards yards
         * in front of him and kBesideYards beside the Camel (the spell takes a member of his group or his own pet, and a group
         * would write its rows to the database; the pet is the friend the harness can stage with none). The Camel is given
         * kThreat threat on the friend by call. Two steps, kStepMs apart, each a wait whose act is his rage set to its maximum
         * and his Intervene at the friend through the cast handler's calls, the friend's threat on the Camel read before the
         * cast and right after it:
         *  1. as he is;
         *  2. the friend's buff of the first cast taken off, Glyph of Intervene (58377) put on him by call, he the caster, his
         *     cooldown of Intervene taken off by call, and the friend moved by call kFriendYards yards ahead of where the first
         *     charge left him (his own spline moves him, so the second charge would otherwise start at the friend's side and
         *     have no leg to read a speed from).
         *
         * The friend, his pet, ends with the last read (owner guid cleared, the pet guid, the removal), as the runner neither
         * despawns nor saves a pet.
         *
         * `intervene`: `threat=<the friend's threat on the Camel before the first cast>/<after it>,charges=<the buff's charges
         * on the friend after the first cast>/<after the second>,speed=<the first spline's yards a second>/<the second's>`, each
         * speed the 3D leg of the first SMSG_MONSTER_MOVE of his in the step's windows over its MoveTime, rounded; the threat in
         * whole points. Retail: Intervene cuts the friend's threat by 10 percent (the 4.3.4 client data: 59667, effect 125, minus
         * 10; the 4.3.4 spell text), the buff holds 1 charge and 2 with the glyph (58377), and the charge spells' splines run
         * at 22.9 to 28.1 yards a second, the median 27.7 (the retail 4.3.4 sniff, build 15595, 2012-05-28, the Charges of
         * packets 48621 to 48631). OK at `threat=1000/900,charges=1/2,speed=28/28` (the threat points are what AddThreat
         * leaves of kThreat, the cut a tenth of them; each speed within half a yard of 28).
         * Master reads `threat=1000/1000,charges=1/2,speed=24/24` (BUG): the cut is cast by nothing, and the charge runs at its
         * 24.
         */
        class WarriorIntervene : public WarriorMoveScenario
        {
        public:
            WarriorIntervene() : WarriorMoveScenario("warrior-intervene", 1817, "intervene") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kIntervene }; }
            float TargetDistance() const override { return kCamelYards; }

            void AfterStage(Player& p) override
            {
                m_friend = ObjectGuid();
                EnterStance(p, kDefensiveStance);
                SetRage(p, 1000);
                float const x = P0.x + kFriendYards;
                float const y = P0.y - kBesideYards;
                Pet* pet = BuildOwnedPet(&p, kImp, x, y, PlayerFacing());
                if (pet)
                {
                    m_friend = pet->GetObjectGuid();
                }
            }

            std::vector<Step> Steps() const override { return { Wait(kStepMs), Wait(kStepMs) }; }

            std::vector<SpellPrint> Prints() const override { return WarriorPrints(IntervenePrints()); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                Unit* friendUnit = m_friend ? p->GetMap()->GetUnit(m_friend) : NULL;
                if (!friendUnit)
                {
                    m_rec.Note("the friend (his pet) was not staged");
                    return;
                }
                if (atRead)
                {
                    reads["charges"] = Charges(friendUnit);
                    m_rec.Note("the friend's " + U(kIntervene) + ": " + HolderOf(friendUnit, kIntervene) + "; its threat on the Camel " +
                               std::to_string(Threat(camel, friendUnit)));
                    if (k + 1 == kSteps)
                    {
                        EndPet(p);
                    }
                    return;
                }
                if (k == 0)
                {
                    camel->Combat().AddThreat(friendUnit, kThreat);
                    camel->Combat().SetInCombatWith(friendUnit);
                    friendUnit->Combat().SetInCombatWith(camel);
                }
                else
                {
                    friendUnit->Auras().RemoveAurasDueToSpell(kIntervene);
                    float const x = p->Where().X() + kFriendYards * std::cos(p->Where().Facing());
                    float const y = p->Where().Y() + kFriendYards * std::sin(p->Where().Facing());
                    friendUnit->NearTeleportTo(x, y, Ground(x, y, p->Where().Z()), friendUnit->Where().Facing());
                    PutAura(p, kGlyph, p);
                    p->Casting().RemoveSpellCooldown(kIntervene, true);
                    m_rec.Note("the friend's " + U(kIntervene) + " taken off, Glyph of Intervene " + U(kGlyph) + " put on him by call, he the " +
                               "caster: " + HolderOf(p, kGlyph) + "; his cooldown of Intervene taken off by call; the friend moved " +
                               U(kFriendYards) + " yards ahead of him");
                }
                SetRage(*p, 1000);
                reads["threatBefore"] = Threat(camel, friendUnit);
                m_rec.Note("he is in " + StanceName(p->GetShapeshiftForm()) + " stance with " + U(p->GetPower(POWER_RAGE)) +
                           " rage; the friend's threat on the Camel " + std::to_string(reads["threatBefore"]) + "; his " + U(kIntervene) +
                           " at the friend");
                PlanExploration(st, friendUnit->Where().X(), friendUnit->Where().Y(), friendUnit->Where().Z());
                reads["cast"] = CastAsHandler(p, kIntervene, friendUnit, uint8(k + 1)) ? 1 : 0;
                reads["threatAfter"] = Threat(camel, friendUnit);
                m_rec.Note("the friend's threat on the Camel right after the cast " + std::to_string(reads["threatAfter"]));
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(kSteps) + ")";
                }
                MoveRead const first = MoveIn(0, st.player);
                MoveRead const second = MoveIn(1, st.player);
                int64 const before = Kept(st, 0, "threatBefore");
                int64 const after = Kept(st, 0, "threatAfter");
                int64 const secondBefore = Kept(st, 1, "threatBefore");
                int64 const secondAfter = Kept(st, 1, "threatAfter");
                std::string const value = "threat=" + std::to_string(before) + "/" + std::to_string(after) + ",charges=" +
                                          std::to_string(Kept(st, 0, "charges")) + "/" + std::to_string(Kept(st, 1, "charges")) +
                                          ",speed=" + WholeText(first.read, first.speed) + "/" + WholeText(second.read, second.speed);
                // the threat is cut by a tenth, the second cast's too (a tenth of what is left)
                bool const cut = Cut(before, after) && Cut(secondBefore, secondAfter) && std::llabs(secondBefore - after) <= 1;
                bool const ok = Kept(st, 0, "cast") == 1 && Kept(st, 1, "cast") == 1 && cut && Kept(st, 0, "charges") == 1 &&
                                Kept(st, 1, "charges") == 2 && first.read && second.read &&
                                Within(first.speed, kRetailSpeed, kSpeedSlack) && Within(second.speed, kRetailSpeed, kSpeedSlack);
                std::string const detail =
                    "Intervene lowers the friend's threat on the Camel by a tenth at each cast (the cut 59667 is cast by the friend), the "
                    "buff holds 1 charge and 2 with Glyph of Intervene, and the spline runs at 28 yards a second (within half a yard); the "
                    "second cast's threat read " + std::to_string(secondBefore) + "/" + std::to_string(secondAfter) + ", the splines " +
                    TenthsText(first.read, first.speed) + " and " + TenthsText(second.read, second.speed) + " yards a second";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kIntervene = 3411;
            static constexpr uint32 kGlyph = 58377;
            static constexpr uint32 kImp = 416;
            static constexpr float kThreat = 1000.0f;
            static constexpr float kCamelYards = 20.0f;
            static constexpr float kFriendYards = 20.0f;
            static constexpr float kBesideYards = 4.0f;
            static constexpr uint32 kStepMs = 2500;
            static constexpr uint32 kSteps = 2;
            static constexpr float kRetailSpeed = 28.0f;
            static constexpr float kSpeedSlack = 0.5f;

            ObjectGuid m_friend;    ///< the friend: his pet

            /// Ends his pet, the friend, in the order the other scenarios do (ScenariosControl.cpp's EndPet): the owner guid
            /// cleared first, then the pet guid, then the removal.
            void EndPet(Player* p)
            {
                Pet* pet = p->GetPet();
                if (!pet)
                {
                    return;
                }
                pet->SetOwnerGuid(ObjectGuid());
                p->SetPet(NULL);
                pet->Unsummon(PET_SAVE_NOT_IN_SLOT);
                m_rec.Note("his pet ended");
            }

            /// The friend's threat on the Camel, in whole points; -1 when the Camel keeps none.
            static int64 Threat(Creature* camel, Unit* friendUnit)
            {
                return int64(std::lround(camel->Combat().GetThreatManager().getThreat(friendUnit)));
            }

            /// Whether `after` is `before` less a tenth, to a point (the threat is a float the line rounds).
            static bool Cut(int64 before, int64 after)
            {
                return before > 0 && std::llabs(after * 10 - before * 9) <= 10;
            }

            /// The charges of the friend's holder of Intervene; -1 when there is none.
            static int64 Charges(Unit* friendUnit)
            {
                SpellAuraHolder* holder = friendUnit->Auras().GetSpellAuraHolder(kIntervene);
                return holder ? int64(holder->GetAuraCharges()) : -1;
            }
        };
    }

    void RegisterWarriorInterveneScenarios(Runner& r)
    {
        r.Register(new WarriorIntervene());
    }
}
