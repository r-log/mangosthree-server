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

#include "scenarios/warrior/WarriorScenarioHelpers.h"

#include <cmath>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarriorSafeguard.cpp
 * @brief The scenario of Safeguard (1976): the damage cut its proc puts on the friend a warrior Intervenes at.
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of Safeguard's ranks (46945, 46949) and their buffs (46946, 46947), Intervene (3411), its
        /// threat cut (59667) and Glyph of Intervene (58377), as prints.py writes them from the client data; the
        /// Protection tree's own spells come from ProtectionPrints.
        std::vector<SpellPrint> const& SafeguardPrints()
        {
            static std::vector<SpellPrint> const prints = ProtectionPrints(
            {
// 46945: 26 fields, fnv a11b8d79
{ 46945, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 1024 }, { "eff0.EffectTriggerSpell", 46946 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 46949: 26 fields, fnv ced1074e
{ 46949, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 1024 }, { "eff0.EffectTriggerSpell", 46947 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 46946: 26 fields, fnv 312147ee
{ 46946, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 57 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 46947: 26 fields, fnv f209635b
{ 46947, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 57 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 3411: 49 fields, fnv 7404fbfc
{ 3411, { { "eff0.present", 1 }, { "eff0.Effect", 96 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 57 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 111 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 13 }, { "eff1.ImplicitTarget_0", 57 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 59667: 26 fields, fnv 2eddb9e4
{ 59667, { { "eff0.present", 1 }, { "eff0.Effect", 125 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 58377: 49 fields, fnv aa3cd70f
{ 58377, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 4 }, { "eff0.EffectSpellClassMask.Flags", 281474976710656 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 16384 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1976 `warrior-safeguard`: a level 85 human warrior in Defensive Stance, staged as a Protection warrior
         * (ProtectionPath(): Safeguard rank 2, 46949, is a talent of its sixth tier, which procs 46947 on his
         * Intervene), a one-hander and a shield in his hands, held in combat with a Camel three yards ahead, and the
         * friend he protects: a level 85 imp (416), his own pet, kFriendYards yards in front of him and kBesideYards
         * beside the Camel (the spell takes a member of his group or his own pet; a group would write its rows to
         * the database, and the pet is the friend the harness can stage with none). Three steps, the second and the
         * third acts of kStepMs, each reading the friend at its read:
         *  1. his Intervene (3411) at the friend through the cast handler's calls (his rage full, its cooldown and the
         *     global cooldown off first): the friend's Safeguard buff (46947: aura 87, misc 127, -30 for rank 2;
         *     6000 ms) and the charges of Intervene's buff (1);
         *  2. the friend's two buffs taken off, Glyph of Intervene (58377) put on him by call (he the caster), his
         *     cooldown taken off by call, the friend moved kFriendYards yards ahead of where the first charge left him
         *     (his own spline moves him), and the second Intervene: the buff's charges (2 with the glyph's +1).
         *
         * The friend, his pet, ends with the last read (owner guid cleared, the pet guid, the removal), as the runner
         * neither despawns nor saves a pet.
         *
         * `safeguard`: `safeguard=<the buff's spell>/<its whole duration in ms>/<its amount>,charges=<the buff's
         * charges after the first cast>/<after the second>`. OK at `safeguard=46947/6000/-30,charges=1/2` on the head
         * and the master on world 22.16.043 (DB-WR6's proc row for 46945 and 46949 on Intervene's mask, 1024; on
         * 22.16.042 the row did not exist and the buff reads `safeguard=none/-1/0,charges=1/2` (BUG)). Intervene is
         * a positive spell with no damage class, so its hit on the friend carries the successful-positive-spell flag
         * and a proc row with a mask takes it.
         */
        class WarriorSafeguard : public WarriorProofScenario
        {
        public:
            WarriorSafeguard() : WarriorProofScenario("warrior-safeguard", 1976, "safeguard") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return ProtectionTalents(ProtectionPath());
            }

            // Block (107; taught at creation, listed so that a stage change cannot lose it) and Intervene
            std::vector<uint32> KitSpells() const override { return { kBlockSpell, kIntervene }; }

            float TargetDistance() const override { return kCamelYards; }

            void AfterStage(Player& p) override
            {
                m_friend = ObjectGuid();
                m_shield = GiveOneHandAndShield(p);
                m_stance = EnterStance(p, kDefensiveStance);
                SetRage(p, 0);
                float const x = P0.x + kFriendYards;
                float const y = P0.y - kBesideYards;
                Pet* pet = BuildOwnedPet(&p, kImp, x, y, PlayerFacing());
                if (pet)
                {
                    m_friend = pet->GetObjectGuid();
                }
                m_rec.Note(std::string("his one-hander and shield ") + (m_shield ? "held" : "not both held") +
                           ", Defensive Stance " + (m_stance ? "entered" : "not entered") + ", the friend (his pet) " +
                           (pet ? "staged" : "not staged"));
            }

            std::vector<Step> Steps() const override { return { Wait(kFirstMs), Wait(kStepMs), Wait(kStepMs) }; }

            std::vector<SpellPrint> Prints() const override { return SafeguardPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || !p || !camel || k == kStage)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                Unit* friendUnit = m_friend ? p->GetMap()->GetUnit(m_friend) : NULL;
                if (!friendUnit)
                {
                    m_rec.Note("the friend (his pet) was not staged");
                    return;
                }
                if (atRead)
                {
                    SpellAuraHolder* buff = friendUnit->GetSpellAuraHolder(kSafeguardBuff);
                    Aura const* effect = buff ? buff->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
                    reads["buff"] = buff ? int64(kSafeguardBuff) : 0;
                    reads["ms"] = buff ? int64(buff->GetAuraMaxDuration()) : -1;
                    reads["amount"] = effect ? int64(effect->GetModifier()->m_amount) : 0;
                    reads["charges"] = Charges(friendUnit);
                    m_rec.Note("the friend's Safeguard buff " + HolderOf(friendUnit, kSafeguardBuff) + ", Intervene's buff " +
                               HolderOf(friendUnit, kIntervene));
                    if (k + 1 == kSteps)
                    {
                        EndPet(p);
                    }
                    return;
                }
                if (k == kSecondStep)
                {
                    friendUnit->RemoveAurasDueToSpell(kIntervene);
                    friendUnit->RemoveAurasDueToSpell(kSafeguardBuff);
                    float const x = p->Where().X() + kFriendYards * std::cos(p->Where().Facing());
                    float const y = p->Where().Y() + kFriendYards * std::sin(p->Where().Facing());
                    friendUnit->NearTeleportTo(x, y, Ground(x, y, p->Where().Z()), friendUnit->Where().Facing());
                    PutAura(p, kGlyph, p);
                    m_rec.Note("the friend's buffs taken off, Glyph of Intervene " + U(kGlyph) + " put on him by call, he the "
                               "caster: " + HolderOf(p, kGlyph) + "; the friend moved " + U(kFriendYards) + " yards ahead of him");
                }
                HoldInCombat(*p, *camel);
                ReadyAgain(*p, kIntervene);
                SetRage(*p, kRage);
                PlanExploration(st, friendUnit->Where().X(), friendUnit->Where().Y(), friendUnit->Where().Z());
                reads["cast"] = int64(CastAsHandler(p, kIntervene, friendUnit, uint8(k + 1)));
                m_rec.Note("his Intervene at the friend: cast " + std::to_string(reads["cast"]));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                int64 const buff = Kept(st, kFirstStep, "buff");
                std::string const value = std::string("safeguard=") + (buff ? std::to_string(buff) : std::string("none")) + "/" +
                                          std::to_string(Kept(st, kFirstStep, "ms")) + "/" +
                                          std::to_string(Kept(st, kFirstStep, "amount")) + ",charges=" +
                                          std::to_string(Kept(st, kFirstStep, "charges")) + "/" +
                                          std::to_string(Kept(st, kSecondStep, "charges"));
                bool const staged = m_shield && m_stance && Kept(st, kFirstStep, "cast") == int64(kIntervene) &&
                                    Kept(st, kSecondStep, "cast") == int64(kIntervene) &&
                                    CastFailedResult(kFirstStep, kIntervene) < 0 && CastFailedResult(kSecondStep, kIntervene) < 0;
                if (!staged)
                {
                    return value + "(INVALID: his staging or one of the two casts did not hold; the notes name each read)";
                }
                bool const ok = buff == int64(kSafeguardBuff) && Kept(st, kFirstStep, "ms") == kBuffMs &&
                                Kept(st, kFirstStep, "amount") == kBuffAmount && Kept(st, kFirstStep, "charges") == 1 &&
                                Kept(st, kSecondStep, "charges") == 2;
                std::string const detail =
                    "Safeguard rank 2 (46949) procs 46947 on the friend at his Intervene (a positive spell, the proc row on "
                    "Intervene's mask): -30 damage taken (aura 87, misc 127) for 6000 ms; the buff holds 1 charge and 2 with "
                    "Glyph of Intervene (58377)";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The steps, in order.
            enum : uint32
            {
                kStage, kFirstStep, kSecondStep,
                kSteps
            };

            /// Ends his pet, the friend, in the order the other scenarios do: the owner guid cleared first, then
            /// the pet guid, then the removal.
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

            /// The charges of the friend's holder of Intervene; -1 when there is none.
            static int64 Charges(Unit* friendUnit)
            {
                SpellAuraHolder* holder = friendUnit->GetSpellAuraHolder(kIntervene);
                return holder ? int64(holder->GetAuraCharges()) : -1;
            }

            static constexpr uint32 kBlockSpell = 107;
            static constexpr uint32 kIntervene = 3411;              ///< its buff holds 1 charge
            static constexpr uint32 kSafeguardBuff = 46947;         ///< rank 2's buff: aura 87, misc 127, -30, 6000 ms
            static constexpr uint32 kGlyph = 58377;                 ///< Glyph of Intervene: +1 charge
            static constexpr uint32 kImp = 416;
            static constexpr int64 kBuffMs = 6000;
            static constexpr int64 kBuffAmount = -30;
            static constexpr uint32 kRage = 1000;
            static constexpr float kCamelYards = 20.0f;
            static constexpr float kFriendYards = 20.0f;
            static constexpr float kBesideYards = 4.0f;
            static constexpr uint32 kFirstMs = 600;
            static constexpr uint32 kStepMs = 2500;

            bool m_shield = false;
            bool m_stance = false;
            ObjectGuid m_friend;    ///< the friend: his pet
        };
    }

    void RegisterWarriorSafeguardScenarios(Runner& r)
    {
        r.Register(new WarriorSafeguard());
    }
}
