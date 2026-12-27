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

#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosRoguePoisonTalents.cpp
 * @brief The scenarios of the talents that work through the poisons: Vile Poisons (2969), Deadly Brew (2970) and
 * Master Poisoner (2971).
 */

namespace Harness
{
    namespace
    {
        /// What the three share: the poisons' spells, the Camel cleared of them and one white swing that poisons.
        class RoguePoisonTalentScenario : public RogueProofScenario
        {
        public:
            RoguePoisonTalentScenario(char const* name, int order, char const* ownCategory)
                : RogueProofScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kDeadlyDose = 2818;
            static constexpr uint32 kCripplingHit = 3409;
            static constexpr uint32 kMindHit = 5760;
            static constexpr uint32 kInstantHit = 8680;
            static constexpr uint32 kWoundHit = 13218;
            static constexpr uint32 kOtherCrippling = 44289;
            static constexpr uint32 kMasterDebuff = 93068;
            static constexpr uint32 kActMs = 2500;
            static constexpr uint32 kReadAtMs = 1500;

            static void Clear(Creature& camel)
            {
                for (uint32 spell : { kDeadlyDose, kCripplingHit, kMindHit, kWoundHit, kOtherCrippling,
                                      kMasterDebuff })
                {
                    camel.Auras().RemoveAurasDueToSpell(spell);
                }
            }

            /// `enchant` alone on the main hand and one white swing that lands, its poison's chance forced; the
            /// poison's hit is `hit`, and two more poisons that follow it land.
            void PoisonedSwing(Player& p, Creature& camel, uint32 enchant, uint32 poison, Combat::ForcedOutcome hit)
            {
                Clear(camel);
                NoPoison(p);
                PoisonWeapon(p, EQUIPMENT_SLOT_MAINHAND, enchant);
                ForceProcs(p, poison, true);
                ArmPoison(p, hit);
                ArmPoison(p, Combat::ForcedOutcome::Hit);
                ArmPoison(p, Combat::ForcedOutcome::Hit);
                m_from = m_rec.Packets().size();
                Swing(p, camel, BASE_ATTACK, Combat::ForcedOutcome::Hit);
            }

            /// Whether `poison` of the last swing is on the Camel; for Instant, whether its damage line came.
            bool Landed(Creature const& camel, uint32 poison) const
            {
                return poison == kInstantHit ? HitsSince(m_rec, m_from, kInstantHit) == 1 : Holds(&camel, poison) == 1;
            }

            size_t m_from = 0;
        };

        /**
         * S2969 `rogue-fan-poisons`: Instant Poison on the main hand, Deadly on the off hand, Crippling on the thrown
         * weapon, every chance and hit forced; Fan of Knives (51723) at two Camels with Vile Poisons (16515), then
         * without it. `instant` counts Instant's damage lines, `deadly` the Camels with a dose, `thrown` the Camels
         * with Crippling Poison, `bare` the first two without the talent.
         *
         * OK at `instant=2,deadly=2,thrown=2,bare=0/0`. BUG without the talent's part: `instant=0,deadly=0`.
         */
        class RogueFanPoisons : public RoguePoisonTalentScenario
        {
        public:
            RogueFanPoisons() : RoguePoisonTalentScenario("rogue-fan-poisons", 2969, "rogueFanPoisons") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kAssassination, { kVilePoisons });
            }

            std::vector<uint32> KitSpells() const override { return { kFanOfKnives }; }

            std::vector<Step> Steps() const override
            {
                return std::vector<Step>(kSteps, WaitRead(kActMs, kReadAtMs));
            }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(182, {
// 51723: 26 fields, fnv 3eabfb83
{ 51723, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 80 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 14 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 16515: 72 fields, fnv 9a4c65e2
{ 16515, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 36 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 68987920384 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 36 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 22 }, { "eff1.EffectSpellClassMask.Flags", 65536 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 4 }, { "eff2.EffectBasePoints", 100 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 28 }, { "eff2.EffectSpellClassMask.Flags", 65536 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 2818: 26 fields, fnv e625c1c4
{ 2818, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 3409: 26 fields, fnv 19564556
{ 3409, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -70 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 8680: 26 fields, fnv 03a8504e
{ 8680, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 5 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 14168: 26 fields, fnv c54111a9
{ 14168, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 524288 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || !p || !camel)
                {
                    return;
                }
                if (!atRead)
                {
                    Knives(*p, *camel, k);
                    return;
                }
                Creature* other = p->GetMap()->GetCreature(m_other);
                if (!other)
                {
                    m_staged = false;
                    return;
                }
                int64 const instant = HitsSince(m_rec, m_from, kInstantHit);
                int64 deadly = 0;
                int64 thrown = 0;
                for (Creature const* target : { camel, other })
                {
                    deadly += Doses(*target, kDeadlyDose, p->GetObjectGuid()) ? 1 : 0;
                    thrown += Holds(target, kCripplingHit);
                }
                DropForced();
                DropForcedProcs();
                if (k == 0)
                {
                    m_value = "instant=" + std::to_string(instant) + ",deadly=" + std::to_string(deadly) +
                              ",thrown=" + std::to_string(thrown);
                }
                else
                {
                    m_value += ",bare=" + Slashed({ instant, deadly });
                    m_staged = m_staged && thrown == 2;
                }
                m_rec.Note("step " + std::to_string(k) + ": instant " + std::to_string(instant) + ", deadly " +
                           std::to_string(deadly) + ", thrown " + std::to_string(thrown));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_staged)
                {
                    return "INVALID(a second Camel, the poisons on the weapons or Fan of Knives did not hold)";
                }
                bool const ok = m_value == "instant=2,deadly=2,thrown=2,bare=0/0";
                return m_value + (ok ? "(OK: " : "(BUG: ") +
                       "with Vile Poisons each target of Fan of Knives can get both weapons' poisons)";
            }

        private:
            static constexpr uint32 kFanOfKnives = 51723;
            static constexpr uint32 kVilePoisons = 16515;
            static constexpr uint32 kSteps = 2;
            static constexpr float kBeside = 3.0f;          ///< the second Camel's yards to his side

            void Knives(Player& p, Creature& camel, uint32 k)
            {
                if (k == 0)
                {
                    float const y = p.Where().Y() + kBeside;
                    float const x = p.Where().X() + TargetDistance();
                    Creature* other = SpawnTarget(kCamel, 85, x, y, Ground(x, y, P0.z), PlayerFacing());
                    m_other = other ? other->GetObjectGuid() : ObjectGuid();
                }
                else
                {
                    p.removeSpell(kVilePoisons, false, false);
                }
                Creature* other = p.GetMap()->GetCreature(m_other);
                if (!other)
                {
                    m_staged = false;
                    return;
                }
                Clear(camel);
                Clear(*other);
                m_staged = PoisonWeapon(p, EQUIPMENT_SLOT_MAINHAND, kInstant) &&
                           PoisonWeapon(p, EQUIPMENT_SLOT_OFFHAND, kDeadly) &&
                           PoisonWeapon(p, EQUIPMENT_SLOT_RANGED, kCrippling) && m_staged;
                ReadyAgain(p, kFanOfKnives);
                DropForced();
                DropForcedProcs();
                for (uint32 poison : { kInstantHit, kDeadlyDose, kCripplingHit })
                {
                    ForceProcs(p, poison, true);
                }
                ArmStrikes(p, Combat::ForcedOutcome::Hit, Combat::ForcedOutcome::Hit);
                for (uint32 n = 0; n < 6; ++n)      // three poisons a target
                {
                    ArmPoison(p, Combat::ForcedOutcome::Hit);
                }
                m_from = m_rec.Packets().size();
                SpellCastResult const result = Strike(p, p, kFanOfKnives);
                p.Combat().AttackStop();
                m_staged = m_staged && result == SPELL_CAST_OK;
                m_rec.Note("Fan of Knives: " + RefusalName(int32(result)));
            }

            ObjectGuid m_other;
            std::string m_value;
            bool m_staged = true;
        };

        /**
         * S2970 `rogue-deadly-brew`: Deadly Brew (51626); Instant, Wound, Mind-numbing and Deadly Poison, each alone on
         * the main hand and put on by one white swing. Each part names the Crippling Poison that stands on the Camel.
         *
         * OK at `instant=3409,wound=3409,mind=3409,deadly=none`: the poison of the item. BUG with the spell the client
         * never names: `44289` in the first three.
         */
        class RogueDeadlyBrew : public RoguePoisonTalentScenario
        {
        public:
            RogueDeadlyBrew() : RoguePoisonTalentScenario("rogue-deadly-brew", 2970, "rogueDeadlyBrew") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kAssassination, { 51626 });
            }

            std::vector<Step> Steps() const override
            {
                return std::vector<Step>(kSteps, WaitRead(kActMs, kReadAtMs));
            }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(182, {
// 51626: 26 fields, fnv bc55be24
{ 51626, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 18 }, { "eff0.EffectSpellClassMask.Flags", 68988035072 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 2818: 26 fields, fnv e625c1c4
{ 2818, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 3409: 26 fields, fnv 19564556
{ 3409, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -70 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5760: 26 fields, fnv 0299830b
{ 5760, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 216 }, { "eff0.EffectBasePoints", -30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 8680: 26 fields, fnv 03a8504e
{ 8680, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 5 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 13218: 49 fields, fnv ba656855
{ 13218, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 118 }, { "eff0.EffectBasePoints", -25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 17 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 44289: 26 fields, fnv 19564556
{ 44289, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -70 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 14168: 26 fields, fnv c54111a9
{ 14168, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 524288 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                static constexpr char const* kNames[] = { "instant", "wound", "mind", "deadly" };
                static constexpr uint32 kEnchants[] = { kInstant, kWound, kMindNumbing, kDeadly };
                static constexpr uint32 kPoisons[] = { kInstantHit, kWoundHit, kMindHit, kDeadlyDose };
                if (k >= kSteps || !Mark(st, k, atRead) || !p || !camel)
                {
                    return;
                }
                if (!atRead)
                {
                    DropForced();
                    DropForcedProcs();
                    PoisonedSwing(*p, *camel, kEnchants[k], kPoisons[k], Combat::ForcedOutcome::Hit);
                    return;
                }
                m_staged = m_staged && Landed(*camel, kPoisons[k]);
                char const* stands = Holds(camel, kCripplingHit) ? "3409"
                                     : Holds(camel, kOtherCrippling) ? "44289" : "none";
                DropForced();
                DropForcedProcs();
                m_value += (m_value.empty() ? "" : ",") + std::string(kNames[k]) + "=" + stands;
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_staged)
                {
                    return "INVALID(a swing did not put its own poison on the Camel)";
                }
                bool const ok = m_value == "instant=3409,wound=3409,mind=3409,deadly=none";
                return m_value + (ok ? "(OK: " : "(BUG: ") +
                       "Deadly Brew puts on the same Crippling Poison as the weapon does; Deadly starts none)";
            }

        private:
            static constexpr uint32 kSteps = 4;

            std::string m_value;
            bool m_staged = true;
        };

        /**
         * S2971 `rogue-master-poisoner`, a guard: Master Poisoner (58410); one white swing each with Deadly, Crippling,
         * Wound, Mind-numbing and Instant Poison, then a Deadly armed to miss, each part saying whether 93068 is on the
         * Camel; `taken` is what a friend's Fire Blast takes there with 93068 in thousandths of the same without it.
         *
         * OK and BUG alike at `deadly=yes,crippling=yes,wound=yes,mind=yes,instant=no,missed=no,taken=1080`.
         */
        class RogueMasterPoisoner : public RoguePoisonTalentScenario
        {
        public:
            RogueMasterPoisoner()
                : RoguePoisonTalentScenario("rogue-master-poisoner", 2971, "rogueMasterPoisoner") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kAssassination, { 58410 });
            }

            std::vector<Step> Steps() const override
            {
                return std::vector<Step>(kSteps, WaitRead(kActMs, kReadAtMs));
            }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(182, {
// 58410: 72 fields, fnv 46e1115a
{ 58410, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 23 }, { "eff0.EffectSpellClassMask.Flags", 2251799813685248 }, { "eff0.EffectTriggerSpell", 93068 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 246 }, { "eff1.EffectBasePoints", -50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 4 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 100 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 93068: 26 fields, fnv de363160
{ 93068, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.EffectSpellClassMask.Flags", 2251799813685248 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 2818: 26 fields, fnv e625c1c4
{ 2818, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 3409: 26 fields, fnv 19564556
{ 3409, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -70 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5760: 26 fields, fnv 0299830b
{ 5760, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 216 }, { "eff0.EffectBasePoints", -30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 8680: 26 fields, fnv 03a8504e
{ 8680, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 5 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 13218: 49 fields, fnv ba656855
{ 13218, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 118 }, { "eff0.EffectBasePoints", -25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 17 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 14168: 26 fields, fnv c54111a9
{ 14168, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 524288 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                static constexpr char const* kNames[] = { "deadly", "crippling", "wound", "mind", "instant", "missed" };
                static constexpr uint32 kEnchants[] = { kDeadly, kCrippling, kWound, kMindNumbing, kInstant, kDeadly };
                static constexpr uint32 kPoisons[] = { kDeadlyDose, kCripplingHit, kWoundHit, kMindHit, kInstantHit,
                                                       kDeadlyDose };
                if (k >= kSteps || !Mark(st, k, atRead) || !p || !camel)
                {
                    return;
                }
                bool const missed = k + 1 == kSteps;
                if (!atRead)
                {
                    DropForced();
                    DropForcedProcs();
                    PoisonedSwing(*p, *camel, kEnchants[k], kPoisons[k],
                                  missed ? Combat::ForcedOutcome::Miss : Combat::ForcedOutcome::Hit);
                    return;
                }
                m_staged = m_staged && Landed(*camel, kPoisons[k]) != missed;
                m_value += std::string(kNames[k]) + "=" + Word(Holds(camel, kMasterDebuff) == 1) + ",";
                DropForced();
                DropForcedProcs();
                if (missed)
                {
                    Taken(*p, *camel);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_staged || m_taken < 0)
                {
                    return "INVALID(a poison did not land or miss as armed, or there was no friend or debuff)";
                }
                std::string const value = m_value + "taken=" + std::to_string(m_taken);
                bool const ok =
                    value == "deadly=yes,crippling=yes,wound=yes,mind=yes,instant=no,missed=no,taken=1080";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "a poison that stays on the target raises the spell damage it takes by 8%)";
            }

        private:
            static constexpr uint32 kFireBlast = 2136;
            static constexpr uint32 kAsked = 10000;
            static constexpr uint32 kSteps = 6;

            /// What the Camel makes of 10000 points of a friend's Fire Blast without 93068 and with it.
            void Taken(Player& p, Creature& camel)
            {
                Player* mate = FriendCaster(CLASS_ROGUE);
                SpellEntry const* fire = sSpellStore.LookupEntry(kFireBlast);
                if (!mate || !fire)
                {
                    return;
                }
                Clear(camel);
                int64 const without = int64(camel.Combat().SpellDamageBonusTaken(mate, fire, kAsked,
                                                                                 SPELL_DIRECT_DAMAGE));
                ArmPoison(p, Combat::ForcedOutcome::Hit);
                p.CastSpell(&camel, kMasterDebuff, true);
                DropForced();
                if (without > 0 && Holds(&camel, kMasterDebuff) == 1)
                {
                    m_taken = int64(camel.Combat().SpellDamageBonusTaken(mate, fire, kAsked, SPELL_DIRECT_DAMAGE)) *
                              1000 / without;
                }
                GroupBreak(p);
            }

            std::string m_value;
            int64 m_taken = -1;
            bool m_staged = true;
        };
    }

    void RegisterRoguePoisonTalentsScenarios(Runner& r)
    {
        r.Register(new RogueFanPoisons());
        r.Register(new RogueDeadlyBrew());
        r.Register(new RogueMasterPoisoner());
    }
}
