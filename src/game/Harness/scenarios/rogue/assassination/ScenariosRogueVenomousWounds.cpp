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

#include "Harness/scenarios/rogue/RogueScenarioHelpers.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"

#include <initializer_list>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosRogueVenomousWounds.cpp
 * @brief The scenarios of Venomous Wounds: the wound and the energy of a bleed's tick (2967) and the energy of a
 * target that dies with Rupture on it (2968).
 */

namespace Harness
{
    namespace
    {
        constexpr uint32 kGarrote = 703;
        constexpr uint32 kGarroteSilence = 1330;
        constexpr uint32 kRupture = 1943;
        constexpr uint32 kDeadlyDose = 2818;
        constexpr uint32 kCripplingDose = 3409;
        constexpr uint32 kWounds = 79134;
        constexpr uint32 kVenomousWound = 79136;
        constexpr uint32 kVim = 51637;

        /// `amounts` added up.
        int64 SumOf(std::vector<int64> const& amounts)
        {
            int64 sum = 0;
            for (int64 amount : amounts)
            {
                sum += amount;
            }
            return sum;
        }

        /**
         * S2967 `rogue-venomous-wounds`: a rogue with rank 2 of the talent, 10000 attack power, the Camel without
         * armour, the talent's chance forced. One tick each of Rupture with his Deadly Poison, of Garrote with it, of
         * Rupture on a Camel without poison, with another rogue's Deadly Poison alone and with his Crippling Poison
         * alone. Each part is the energy and the Venomous Wound damage of that tick: 10 and 675 + 0.176 x 10000.
         */
        class RogueVenomousWounds : public RogueProofScenario
        {
        public:
            RogueVenomousWounds() : RogueProofScenario("rogue-venomous-wounds", 2967, "rogueVenomousWounds") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kAssassination, { kWounds });
            }

            std::vector<uint32> KitSpells() const override { return { kStealth, kGarrote, kRupture }; }

            bool TakesDamage() const override { return true; }

            std::vector<Step> Steps() const override
            {
                return { WaitRead(3500, kRuptureReadMs), WaitRead(4500, kGarroteReadMs),
                         WaitRead(3500, kRuptureReadMs), WaitRead(3500, kRuptureReadMs),
                         WaitRead(3500, kRuptureReadMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(kAssassination, {
// 98877: 26 fields, fnv fcb99c41
{ 98877, { { "eff0.present", 1 }, { "eff0.Effect", 176 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 703: 72 fields, fnv b1d1359e
{ 703, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 80 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 1330 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 1330: 26 fields, fnv ee01506c
{ 1330, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 27 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 9 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1784: 72 fields, fnv 675dbb43
{ 1784, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 30 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 16 }, { "eff1.EffectBasePoints", 40 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1084227584 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 129 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 1943: 26 fields, fnv 512a350a
{ 1943, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.EffectPointsPerResource", 1073741824 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 2818: 26 fields, fnv e625c1c4
{ 2818, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 3409: 26 fields, fnv 19564556
{ 3409, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -70 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 14168: 26 fields, fnv c54111a9
{ 14168, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 524288 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 79134: 49 fields, fnv e30177f5
{ 79134, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 12 }, { "eff0.EffectSpellClassMask.Flags", 2199023255552 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 79136: 26 fields, fnv 35fff313
{ 79136, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 51637: 26 fields, fnv 51549603
{ 51637, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.EffectSpellClassMask.Flags", 1048832 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || !p || !camel || k >= kSteps)
                {
                    return;
                }
                static constexpr char const* kNames[] = { "rupture", "garrote", "clean", "other", "crippling" };
                uint32 const bleed = k == kGarroteStep ? kGarrote : kRupture;
                if (atRead)
                {
                    DropForced();
                    DropForcedProcs();
                    m_staged = m_staged && !TicksSince(m_rec, m_from, *p, bleed).empty();
                    int64 const energy = SumOf(EnergizesSince(m_rec, m_from, *p, kVim));
                    int64 const damage = SumOf(DamagesSince(m_rec, m_from, *p, kVenomousWound));
                    std::string const part = std::string(kNames[k]) + "=" + std::to_string(energy) + "+" +
                                             std::to_string(damage);
                    m_value += (m_value.empty() ? "" : ",") + part;
                    m_rec.Note(part);
                    if (k + 1 == kSteps)
                    {
                        GroupBreak(*p);
                    }
                    return;
                }
                DropForced();
                DropForcedProcs();
                for (uint32 spell : { kGarrote, kGarroteSilence, kRupture, kDeadlyDose, kCripplingDose })
                {
                    camel->Auras().RemoveAurasDueToSpell(spell);
                }
                SetAttackPower(*p, 10000);
                m_staged = m_staged && NoArmor(*camel);
                if (bleed == kGarrote)
                {
                    m_staged = m_staged && EnterStealth(*p);
                    PlaceBehind(*p, *camel, 3.0f);
                }
                else
                {
                    PlaceTarget(*p, *camel, 3.0f);
                }
                ReadyAgain(*p, bleed);
                SetCombo(*p, *camel, bleed == kRupture ? 1 : 0);
                ArmStrike(*p, Combat::ForcedOutcome::Hit);
                m_staged = m_staged && Strike(*p, *camel, bleed) == SPELL_CAST_OK;
                // no white swing while the bleed runs
                p->Combat().AttackStop();
                LeaveStealth(*p);
                // the poison after the bleed, so that entering Stealth cannot end the combat it was cast in
                switch (k)
                {
                    case 0:
                    case kGarroteStep:
                        m_staged = m_staged && Poison(*p, *camel, kDeadlyDose);
                        break;
                    case kOtherStep:
                    {
                        Player* mate = FriendCaster(CLASS_ROGUE);
                        m_staged = m_staged && mate && Poison(*mate, *camel, kDeadlyDose);
                        break;
                    }
                    case kCripplingStep:
                        m_staged = m_staged && Poison(*p, *camel, kCripplingDose);
                        break;
                    default:
                        break;
                }
                DropForced();
                ForceProcs(*p, kWounds, true);
                for (uint32 n = 0; n < kRolls; ++n)
                {
                    ArmPoison(*p, Combat::ForcedOutcome::Hit);
                }
                m_from = m_rec.Packets().size();
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(staging: a step did not run)";
                }
                if (!m_staged)
                {
                    return "INVALID(a poison, a bleed or its tick did not come)";
                }
                bool const ok = m_value == "rupture=10+2435,garrote=10+2435,clean=0+0,other=0+0,crippling=10+2435";
                return m_value + (ok ? "(OK: " : "(BUG: ") + "a tick of his Rupture or Garrote on a target with a "
                       "poison of his gives 10 energy and wounds it)";
            }

        private:
            static constexpr uint32 kRuptureReadMs = 2600;  ///< past the first tick, at 2 s
            static constexpr uint32 kGarroteReadMs = 3600;  ///< past the first tick, at 3 s
            static constexpr uint32 kRolls = 8;
            static constexpr uint32 kGarroteStep = 1;
            static constexpr uint32 kOtherStep = 3;
            static constexpr uint32 kCripplingStep = 4;
            static constexpr size_t kSteps = 5;

            /// `dose` of `caster` on `camel`, cast without a weapon and its hit forced; true when it is there.
            static bool Poison(Player& caster, Creature& camel, uint32 dose)
            {
                ArmPoison(caster, Combat::ForcedOutcome::Hit);
                caster.CastSpell(&camel, dose, true);
                DropForced();
                return Doses(camel, dose, caster.GetObjectGuid()) > 0;
            }

            size_t m_from = 0;
            bool m_staged = true;
            std::string m_value;
        };

        /**
         * S2968 `rogue-venomous-refund`: rank 2 of the talent, no poison, a five point Rupture (16 s) on each of four
         * Camels and the tick's roll forced to fail. The first dies 5 s after it by the rogue's hand (11 s left), the
         * second the same by a friend's, the third with 1.5 s left; from the fourth the Rupture is taken off by call.
         * Each part is the energy that came: 10 for each full 2 s left.
         */
        class RogueVenomousRefund : public RogueProofScenario
        {
        public:
            RogueVenomousRefund() : RogueProofScenario("rogue-venomous-refund", 2968, "rogueVenomousRefund") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kAssassination, { kWounds });
            }

            std::vector<uint32> KitSpells() const override { return { kRupture }; }

            bool TakesDamage() const override { return true; }

            uint32 TargetCount() const override { return kCamels; }

            std::vector<Step> Steps() const override
            {
                return { At(Wait(5000), 0), At(Kill(2500), 0), At(Wait(5000), 1), At(Wait(2500), 1),
                         At(Wait(14500), 2), At(Kill(2500), 2), At(Wait(5000), 3), At(Wait(2500), 3) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(kAssassination, {
// 1943: 26 fields, fnv 512a350a
{ 1943, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.EffectPointsPerResource", 1073741824 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 14168: 26 fields, fnv c54111a9
{ 14168, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 524288 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 79134: 49 fields, fnv e30177f5
{ 79134, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 12 }, { "eff0.EffectSpellClassMask.Flags", 2199023255552 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 79136: 26 fields, fnv 35fff313
{ 79136, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 51637: 26 fields, fnv 51549603
{ 51637, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.EffectSpellClassMask.Flags", 1048832 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || !p || !camel || k >= kSteps)
                {
                    return;
                }
                static constexpr char const* kNames[] = { "own", "friend", "late", "taken" };
                uint32 const part = k / 2;
                bool const cast = k % 2 == 0;
                if (atRead)
                {
                    if (cast)
                    {
                        return;
                    }
                    DropForcedProcs();
                    std::string const text = std::string(kNames[part]) + "=" +
                                             std::to_string(SumOf(EnergizesSince(m_rec, m_from, *p, kVim)));
                    m_value += (m_value.empty() ? "" : ",") + text;
                    m_rec.Note(text);
                    if (k + 1 == kSteps)
                    {
                        GroupBreak(*p);
                    }
                    return;
                }
                if (cast)
                {
                    DropForced();
                    DropForcedProcs();
                    PlaceTarget(*p, *camel, 3.0f);
                    ReadyAgain(*p, kRupture);
                    SetCombo(*p, *camel, 5);
                    ForceProcs(*p, kWounds, false);
                    m_from = m_rec.Packets().size();
                    ArmStrike(*p, Combat::ForcedOutcome::Hit);
                    m_staged = m_staged && Strike(*p, *camel, kRupture) == SPELL_CAST_OK;
                    p->Combat().AttackStop();
                    DropForced();
                    m_staged = m_staged && Holds(camel, kRupture) == 1;
                    return;
                }
                if (part == kFriendPart)
                {
                    Player* mate = FriendCaster(CLASS_ROGUE);
                    m_staged = m_staged && mate && Holds(camel, kRupture) == 1;
                    if (mate)
                    {
                        mate->Combat().DealDamage(camel, camel->GetHealth(), NULL, DIRECT_DAMAGE,
                                                  SPELL_SCHOOL_MASK_NORMAL, NULL, false);
                    }
                }
                if (part == kTakenPart)
                {
                    m_staged = m_staged && Holds(camel, kRupture) == 1;
                    camel->Auras().RemoveAurasDueToSpell(kRupture);
                }
                else
                {
                    m_staged = m_staged && !camel->IsAlive();
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(staging: a step did not run)";
                }
                if (!m_staged)
                {
                    return "INVALID(a Rupture did not hold or a Camel did not die)";
                }
                bool const ok = m_value == "own=50,friend=50,late=0,taken=0";
                return m_value + (ok ? "(OK: " : "(BUG: ") + "a target that dies with his Rupture on it gives 10 "
                       "energy for each full 2 s left, whoever killed it)";
            }

        private:
            static constexpr uint32 kCamels = 4;
            static constexpr uint32 kFriendPart = 1;
            static constexpr uint32 kTakenPart = 3;
            static constexpr size_t kSteps = 8;

            /// `step` on the Camel of index `camel`.
            static Step At(Step step, uint32 camel)
            {
                step.target = camel;
                return step;
            }

            size_t m_from = 0;
            bool m_staged = true;
            std::string m_value;
        };
    }

    void RegisterRogueVenomousWoundsScenarios(Runner& r)
    {
        r.Register(new RogueVenomousWounds());
        r.Register(new RogueVenomousRefund());
    }
}
