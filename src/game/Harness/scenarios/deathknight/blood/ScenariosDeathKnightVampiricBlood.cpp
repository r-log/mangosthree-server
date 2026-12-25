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

#include "Harness/scenarios/deathknight/DeathKnightScenarioHelpers.h"
#include "entities/creature/Pet.h"

#include <string>
#include <vector>

/**
 * @file ScenariosDeathKnightVampiricBlood.cpp
 * @brief Vampiric Blood and the auras that share its icon (2311).
 */

namespace Harness
{
    namespace
    {
        /// The spells the scenario below stages (Spell.dbc).
        constexpr uint32 kVampiricBlood = 55233;
        constexpr uint32 kBloodArmor = 70654;           ///< tier 10's armor on Blood Tap
        constexpr uint32 kHemorrhageBleed = 89775;
        constexpr uint32 kVampiricBrood = 105588;
        constexpr uint32 kBloodShield = 77535;
        constexpr uint32 kDarkSuccor = 101568;
        constexpr uint32 kRuneWeapon = 49028;
        constexpr uint32 kRuneWeaponParry = 81256;
        constexpr uint32 kRuneWeaponEntry = 27893;

        // --- 2311 --------------------------------------------------------------------------------------------------

        /**
         * S2311 `deathknight-vampiric-blood-stands`: five pairs of one icon, each put on him with the aura named first
         * already held, and read in the same act: `yes` when he holds both. `tap` and `bleed` start from Vampiric
         * Blood 55233 and add 70654 and the Camel's Hemorrhage bleed 89775; `brood` is a friend's 105588 and then his
         * own 55233, in that order because the client's data keeps 105588 off a unit that holds 55233; `shield` is
         * 77535 then 101568; `weapon` is 49028 then 81256, and the rune weapon 49028 summons ends after it.
         */
        class DeathKnightVampiricBloodStands : public DeathKnightProofScenario
        {
        public:
            DeathKnightVampiricBloodStands()
                : DeathKnightProofScenario("deathknight-vampiric-blood-stands", 2311, "deathknightVampiricBlood") {}

        protected:
            bool TakesDamage() const override { return true; }      // the bleed

            void AfterStage(Player& p) override
            {
                m_staged = GiveTwoHander(p) != NULL;                // 49028 asks for a melee weapon
            }

            std::vector<Step> Steps() const override
            {
                return std::vector<Step>(kSteps, Wait(kEveryMs));
            }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 55233: 49 fields, fnv b4ba733b
{ 55233, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 118 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 34 }, { "eff1.EffectBasePoints", 15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 70654: 26 fields, fnv a82a3b22
{ 70654, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 89775: 26 fields, fnv 0b36fab2
{ 89775, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.EffectSpellClassMask.Flags", 1126033369589759 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 105588: 49 fields, fnv 731a6bee
{ 105588, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 118 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 34 }, { "eff1.EffectBasePoints", 7 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 12 }, { "eff1.ImplicitTarget_0", 56 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 77535: 26 fields, fnv fdcdaf3e
{ 77535, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 101568: 26 fields, fnv 36630506
{ 101568, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 2305843009213693952 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 49028: 72 fields, fnv ff3d2417
{ 49028, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 27893 }, { "eff0.EffectMiscValue_1", 208 }, { "eff0.EffectRadiusIndex_0", 7 }, { "eff0.ImplicitTarget_0", 64 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 50707 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 1206 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 4 }, { "eff2.EffectBasePoints", 10 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 1206: not in Spell.dbc (the trigger 49028 names)
{ 1206, { { "absent", 1 } } },
// 81256: 49 fields, fnv 2ead2985
{ 81256, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 47 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }

                for (uint32 spell : { kVampiricBlood, kBloodArmor, kHemorrhageBleed, kVampiricBrood, kBloodShield,
                                      kDarkSuccor, kRuneWeapon, kRuneWeaponParry })
                {
                    p->Auras().RemoveAurasDueToSpell(spell);
                }

                uint32 first = kVampiricBlood;
                uint32 second = 0;
                if (k == 2)
                {
                    first = kVampiricBrood;
                }
                else if (k == 3)
                {
                    first = kBloodShield;
                }
                else if (k == 4)
                {
                    first = kRuneWeapon;
                }

                ReadyAgain(*p, kVampiricBlood);         // its 60 s cooldown outlasts the steps
                if (k == 2)
                {
                    if (Player* other = FriendCaster(CLASS_WARRIOR))
                    {
                        other->CastSpell(p, first, true);
                    }
                }
                else
                {
                    p->CastSpell(k == 4 ? static_cast<Unit*>(camel) : p, first, true);
                }
                bool const staged = p->Auras().HasAura(first);

                switch (k)
                {
                    case 0:
                        second = kBloodArmor;
                        p->CastSpell(p, second, true);
                        break;
                    case 1:
                        second = kHemorrhageBleed;
                        EnemyCastsAt(*camel, *p, second);
                        break;
                    case 2:
                        second = kVampiricBlood;
                        p->CastSpell(p, second, true);
                        break;
                    case 3:
                        second = kDarkSuccor;
                        p->CastSpell(p, second, true);
                        break;
                    default:
                        second = kRuneWeaponParry;
                        p->CastSpell(p, second, true);
                        break;
                }

                m_staged = m_staged && staged && p->Auras().HasAura(second);
                m_both[k] = Word(p->Auras().HasAura(first) && p->Auras().HasAura(second));

                if (k == 2)
                {
                    GroupBreak(*p);
                }
                if (k == 4)
                {
                    camel->Auras().RemoveAurasDueToSpell(kRuneWeapon);
                    for (Pet* weapon : GuardiansOf(*p, kRuneWeaponEntry))
                    {
                        weapon->Unsummon(PET_SAVE_AS_DELETED, p);
                    }
                }
                p->Auras().RemoveAurasDueToSpell(first);
                p->Auras().RemoveAurasDueToSpell(second);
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
                    return "INVALID(an aura of a pair did not land)";
                }
                std::string const value = "tap=" + m_both[0] + ",bleed=" + m_both[1] + ",brood=" + m_both[2] +
                                          ",shield=" + m_both[3] + ",weapon=" + m_both[4];
                bool const ok = value == "tap=yes,bleed=yes,brood=yes,shield=yes,weapon=yes";
                return value + (ok ? "(OK: " : "(BUG: ") + "each pair of one icon stands together)";
            }

        private:
            static constexpr size_t kSteps = 5;
            static constexpr uint32 kEveryMs = 1500;

            std::string m_both[kSteps];
            bool m_staged = true;
        };
    }

    void RegisterDeathKnightVampiricBloodScenarios(Runner& r)
    {
        r.Register(new DeathKnightVampiricBloodStands());
    }
}
