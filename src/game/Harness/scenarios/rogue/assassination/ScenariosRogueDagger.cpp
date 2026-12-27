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

#include <array>
#include <cstdlib>
#include <string>
#include <vector>

/**
 * @file ScenariosRogueDagger.cpp
 * @brief The scenario of the dagger bonuses (2864): Ambush and Hemorrhage with a dagger, and Mutilate on a poisoned
 * target.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2864 `rogue-dagger`: a level 85 orc rogue with no talents. One step, the Camel's armour 0, his weapon damage
         * held to one value and every strike a plain hit: Ambush from behind with the dagger and with a sword in the
         * main hand, Hemorrhage with the dagger, and Mutilate on a clean Camel and on one with Crippling Poison (3409).
         *
         * `ambush=<dagger>/<sword>,hemo=<n>,mutilate=<n>,points=<n>`: Ambush and Hemorrhage as thousandths of the
         * strike reckoned from his own fields without any dagger bonus; the main hand of Mutilate on the poisoned Camel
         * as thousandths of that on the clean one; his combo points after Hemorrhage. OK is
         * `ambush=1447/1000,hemo=1450,mutilate=1000,points=1`, each share within 2 for whole-number cuts.
         */
        class RogueDagger : public RogueProofScenario
        {
        public:
            RogueDagger() : RogueProofScenario("rogue-dagger", 2864, "rogueDagger") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<uint32> KitSpells() const override
            {
                return { kStealth, kAmbush, kHemorrhage, kMutilate };
            }

            bool TakesDamage() const override { return true; }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(0, {
// 8676: 72 fields, fnv b0596f6b
{ 8676, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 28 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 90 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1068624773 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 80 }, { "eff2.EffectBasePoints", 2 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 16511: 72 fields, fnv fce42816
{ 16511, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 97 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1066443735 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 255 }, { "eff2.EffectBasePoints", 30 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 15 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 1329: 72 fields, fnv 42b3cdd0
{ 1329, { { "eff0.present", 1 }, { "eff0.Effect", 80 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 5374 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 27576 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 5374: 49 fields, fnv 6c957d7e
{ 5374, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 44 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 75 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1068054348 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 27576: 49 fields, fnv 6c957d7e
{ 27576, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 44 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 75 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1068054348 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 3409: 26 fields, fnv 19564556
{ 3409, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -70 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1784: 72 fields, fnv 675dbb43
{ 1784, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 30 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 16 }, { "eff1.EffectBasePoints", 40 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1084227584 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 129 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 98877: 26 fields, fnv fcb99c41
{ 98877, { { "eff0.present", 1 }, { "eff0.Effect", 176 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    });
            }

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
                if (atRead)
                {
                    Judge(*p);
                    return;
                }
                camel->SetMaxHealth(kCamelHealth);
                camel->SetHealth(kCamelHealth);

                // Ambush, the dagger in the main hand and then a sword
                m_cast[0] = Stab(*p, *camel, 0);
                p->Combat().CombatStop(true);
                m_sword = GiveWeapon(*p, kSword) != NULL;
                m_cast[1] = Stab(*p, *camel, 1);
                p->Combat().CombatStop(true);
                GiveWeapon(*p, kDagger);

                // Hemorrhage with the dagger
                Ready(*p, *camel, kHemorrhage);
                SetCombo(*p, *camel, 0);
                m_strike[2] = Reckon(*p, *camel, kHemorrhage);
                m_from[2] = m_rec.Packets().size();
                ArmStrike(*p, Combat::ForcedOutcome::Hit);
                m_cast[2] = Strike(*p, *camel, kHemorrhage);
                m_points = p->GetComboPoints();

                // Mutilate on the clean Camel, then on the poisoned one
                m_cast[3] = Cut(*p, *camel, 3);
                DropForced();
                ArmPoison(*p, Combat::ForcedOutcome::Hit);
                p->CastSpell(camel, kCripplingPoison, true);
                m_poisoned = camel->Auras().HasAura(kCripplingPoison);
                m_cast[4] = Cut(*p, *camel, 4);
                camel->Auras().RemoveAurasDueToSpell(kCripplingPoison);
                DropForced();
                p->Combat().CombatStop(true);
                camel->Combat().CombatStop(true);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the step did not run)";
                }
                bool cast = true;
                for (SpellCastResult result : m_cast)
                {
                    cast = cast && result == SPELL_CAST_OK;
                }
                bool hit = true;
                for (int64 amount : m_amount)
                {
                    hit = hit && amount > 0;
                }
                if (!cast || !hit || !m_sword || !m_poisoned)
                {
                    return "INVALID(" + m_value + ": a cast was refused, a strike is missing, or no sword or poison)";
                }
                bool const ok = Near(Share(0), 1447) && Near(Share(1), 1000) && Near(Share(2), 1450) &&
                                Near(Mutilate(), 1000) && m_points == 1;
                std::string const detail = "Ambush does 44.7% more and Hemorrhage 45% more with a dagger, Mutilate no "
                                           "more on a poisoned target, and Hemorrhage gives one point";
                return m_value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// A cooldown-free cast of `spell` with 100 energy and his weapon damage held.
            static void Ready(Player& p, Creature& camel, uint32 spell)
            {
                ReadyAgain(p, spell);
                HoldWeaponDamage(p, BASE_ATTACK);
                HoldWeaponDamage(p, OFF_ATTACK);
                NoArmor(camel);
            }

            /// Ambush from behind out of Stealth, a plain hit; `n` is 0 for the dagger, 1 for the sword.
            SpellCastResult Stab(Player& p, Creature& camel, uint32 n)
            {
                EnterStealth(p);
                Ready(p, camel, kAmbush);
                PlaceBehind(p, camel, TargetDistance());
                m_strike[n] = Reckon(p, camel, kAmbush);
                m_from[n] = m_rec.Packets().size();
                ArmStrike(p, Combat::ForcedOutcome::Hit);
                return Strike(p, camel, kAmbush);
            }

            /// Mutilate, its one roll and no critical strike of either hand; `n` is the slot of the main hand's damage
            /// line.
            SpellCastResult Cut(Player& p, Creature& camel, uint32 n)
            {
                Ready(p, camel, kMutilate);
                m_from[n] = m_rec.Packets().size();
                DropForced();
                for (uint32 roll = 0; roll < kMutilateRolls; ++roll)
                {
                    Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                }
                return Strike(p, camel, kMutilate);
            }

            /// The strike of `spell` with the main hand as his own fields give it, without a dagger bonus: the weapon
            /// effects in their order over the normalized weapon damage, as the weapon damage handler reckons them.
            static int64 Reckon(Player& p, Creature& camel, uint32 spell)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                if (!info)
                {
                    return 0;
                }
                float share = 1.0f;
                int32 fixed = 0;
                for (int i = 0; i < MAX_EFFECT_INDEX; ++i)
                {
                    SpellEffectEntry const* effect = info->GetSpellEffect(SpellEffectIndex(i));
                    if (!effect)
                    {
                        continue;
                    }
                    int32 const value = p.Combat().CalculateSpellDamage(&camel, info, SpellEffectIndex(i));
                    if (effect->Effect == SPELL_EFFECT_NORMALIZED_WEAPON_DMG)
                    {
                        fixed += value;
                    }
                    else if (effect->Effect == SPELL_EFFECT_WEAPON_PERCENT_DAMAGE)
                    {
                        share *= float(value) / 100.0f;
                        fixed = int32(fixed * share);
                    }
                }
                int32 const power = p.Combat().SpellBonusWithCoeffs(info, 0, 0, 0, SPELL_DIRECT_DAMAGE, true,
                                                                    SPELL_BONUS_KIND_DAMAGE);
                int32 bonus = fixed + int32(power * share);
                if (bonus)
                {
                    bonus = int32(bonus * p.GetModifierValue(UNIT_MOD_DAMAGE_MAINHAND, TOTAL_PCT));
                }
                float low = 0.0f;
                float high = 0.0f;
                static_cast<Unit&>(p).CalculateMinMaxDamage(BASE_ATTACK, true, low, high);
                return int64(bonus + int32(uint32(high) * share));
            }

            static int64 Thousandths(int64 amount, int64 of)
            {
                return of > 0 ? (amount * 1000 + of / 2) / of : -1;
            }

            static bool Near(int64 value, int64 wanted) { return std::llabs(value - wanted) <= 2; }

            /// Ambush with the dagger (0) and the sword (1) and Hemorrhage (2) against the reckoned strike.
            int64 Share(uint32 n) const { return Thousandths(m_amount[n], m_strike[n]); }

            /// The poisoned Mutilate against the clean one.
            int64 Mutilate() const { return Thousandths(m_amount[4], m_amount[3]); }

            /// The damage lines read and the value put together.
            void Judge(Player& p)
            {
                std::array<uint32, kStrikes> const spells =
                    { { kAmbush, kAmbush, kHemorrhage, kMutilateMain, kMutilateMain } };
                for (uint32 n = 0; n < kStrikes; ++n)
                {
                    std::vector<int64> const hits = DamagesSince(m_rec, m_from[n], p, spells[n]);
                    m_amount[n] = hits.empty() ? 0 : hits[0];
                }
                m_value = "ambush=" + std::to_string(Share(0)) + "/" + std::to_string(Share(1)) +
                          ",hemo=" + std::to_string(Share(2)) + ",mutilate=" + std::to_string(Mutilate()) +
                          ",points=" + std::to_string(m_points);
                m_rec.Note(m_value + "; damage " + Slashed(std::vector<int64>(m_amount.begin(), m_amount.end())) +
                           ", reckoned " + Slashed(std::vector<int64>(m_strike.begin(), m_strike.begin() + 3)));
            }

            static constexpr uint32 kActMs = 1500;
            static constexpr size_t kSteps = 1;
            static constexpr uint32 kStrikes = 5;
            static constexpr uint32 kAmbush = 8676;
            static constexpr uint32 kHemorrhage = 16511;
            static constexpr uint32 kMutilate = 1329;
            static constexpr uint32 kMutilateMain = 5374;
            static constexpr uint32 kCripplingPoison = 3409;
            static constexpr uint32 kMutilateRolls = 3;     ///< the cast, and the critical roll of each hand
            static constexpr uint32 kCamelHealth = 10000000;

            std::array<SpellCastResult, kStrikes> m_cast = { { SPELL_FAILED_UNKNOWN, SPELL_FAILED_UNKNOWN,
                SPELL_FAILED_UNKNOWN, SPELL_FAILED_UNKNOWN, SPELL_FAILED_UNKNOWN } };
            std::array<size_t, kStrikes> m_from = {};
            std::array<int64, kStrikes> m_amount = {};
            std::array<int64, kStrikes> m_strike = {};
            uint32 m_points = 0;
            bool m_sword = false;
            bool m_poisoned = false;
            std::string m_value;
        };
    }

    void RegisterRogueDaggerScenarios(Runner& r)
    {
        r.Register(new RogueDagger());
    }
}
