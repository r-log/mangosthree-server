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

#include <cstdlib>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosDeathKnightCinderglacier.cpp
 * @brief Cinderglacier's charges on casts that strike several enemies (2356).
 */

namespace Harness
{
    namespace
    {
        // --- 2356 --------------------------------------------------------------------------------------------------

        /**
         * S2356 `deathknight-cinderglacier-area`: three Camels and the buff 53386 put on him before each cast. Every
         * read but `last` is the charges he holds after one cast: `howling` after a Howling Blast that hits all three,
         * `boil` after a Blood Boil on all three (a guard, the same on both: the buff's class mask does not name Blood
         * Boil), `one` after an Icy Touch (a guard), `none` after a Howling Blast that misses all three (a guard) and
         * `absorbed` after one whose hits an absorb (91629) takes whole. `last`: with one charge left, the three hits
         * of a Howling Blast (the chosen Camel first) in percent of the same cast without the buff, attack power staged
         * to 100000.
         *
         * OK at `howling=1,boil=2,last=120/120/120,one=1,none=2,absorbed=1`: a cast is one attack. BUG
         * `howling=0,boil=2,last=120/100/100,one=1,none=2,absorbed=0` (every enemy hit takes a charge).
         */
        class DeathKnightCinderglacierArea : public DeathKnightProofScenario
        {
        public:
            DeathKnightCinderglacierArea()
                : DeathKnightProofScenario("deathknight-cinderglacier-area", 2356, "cinderglacierArea") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kHowlingBlast, kBloodBoil, kIcyTouch }; }

            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { 0.0f, kSideYards }, { 0.0f, -kSideYards } };
            }

            std::vector<Step> Steps() const override { return { Wait(kStepMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 53386: 26 fields, fnv a413ca29
{ 53386, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 48 }, { "eff0.EffectSpellClassMask.Flags", 1922032631591 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 49184: 72 fields, fnv e5f57413
{ 49184, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 150 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 14684919 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 197 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 17 }, { "eff1.EffectRadiusIndex_0", 13 }, { "eff1.EffectSpellClassMask.Flags", 12589815 }, { "eff1.ImplicitTarget_0", 53 }, { "eff1.ImplicitTarget_1", 16 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 50 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags", 4194437 }, { "eff2.EffectIndex", 2 } } },
// 48721: 26 fields, fnv 81296252
{ 48721, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 88 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 19 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.ImplicitTarget_0", 18 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 45477: 49 fields, fnv 9456ea33
{ 45477, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 126 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 11 }, { "eff0.EffectSpellClassMask.Flags", 14684919 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 12589815 }, { "eff1.EffectTriggerSpell", 55095 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 55095: 49 fields, fnv 2afaf84b
{ 55095, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1050924810 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 342 }, { "eff1.EffectBasePoints", -20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 8 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 91629: 26 fields, fnv a88e95e3
{ 91629, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 100000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || atRead || !p || !camel || st.targets.size() < kCamels)
                {
                    return;
                }
                std::vector<Creature*> camels;
                for (ObjectGuid const& guid : st.targets)
                {
                    Creature* one = Get(guid);
                    if (!one)
                    {
                        return;
                    }
                    one->SetMaxHealth(kCamelHealth);
                    one->SetHealth(kCamelHealth);
                    camels.push_back(one);
                }

                Buff(*p, 2);
                m_staged = Blast(*p, *camel, Combat::ForcedOutcome::Hit).size() == kCamels;
                m_howling = Charges(*p);

                Buff(*p, 2);
                size_t const boilFrom = m_rec.Packets().size();
                Cast(*p, *p, kBloodBoil, Combat::ForcedOutcome::Hit);
                m_staged = m_staged && HitLinesSince(m_rec, boilFrom, { kBloodBoil }).size() == kCamels;
                m_boil = Charges(*p);

                Buff(*p, 2);
                size_t const touchFrom = m_rec.Packets().size();
                Cast(*p, *camel, kIcyTouch, Combat::ForcedOutcome::Hit);
                m_staged = m_staged && HitLinesSince(m_rec, touchFrom, { kIcyTouch }).size() == 1;
                m_one = Charges(*p);

                Buff(*p, 2);
                m_staged = m_staged && Blast(*p, *camel, Combat::ForcedOutcome::Miss).empty();
                m_none = Charges(*p);

                for (Creature* one : camels)
                {
                    one->CastSpell(one, kAbsorb, true);
                    m_staged = m_staged && Holds(one, kAbsorb) == 1;
                }
                Buff(*p, 2);
                std::vector<HitLine> const taken = Blast(*p, *camel, Combat::ForcedOutcome::Hit);
                for (HitLine const& hit : taken)
                {
                    m_staged = m_staged && hit.amount == 0;
                }
                m_staged = m_staged && taken.size() == kCamels;
                m_absorbed = Charges(*p);
                for (Creature* one : camels)
                {
                    one->Auras().RemoveAurasDueToSpell(kAbsorb);
                }

                p->HandleStatModifier(UNIT_MOD_ATTACK_POWER, TOTAL_VALUE,
                                      float(kAttackPower) - p->GetTotalAttackPowerValue(BASE_ATTACK), true);
                p->Auras().RemoveAurasDueToSpell(kCinderglacier);
                std::vector<HitLine> const plain = Blast(*p, *camel, Combat::ForcedOutcome::Hit);
                Buff(*p, 1);
                std::vector<HitLine> const buffed = Blast(*p, *camel, Combat::ForcedOutcome::Hit);
                for (Creature* one : camels)
                {
                    uint64 const guid = one->GetObjectGuid().GetRawValue();
                    m_last += (m_last.empty() ? "" : "/") +
                              std::to_string(Percent(On(buffed, guid), On(plain, guid)));
                }
                m_staged = m_staged && plain.size() == kCamels && buffed.size() == kCamels;
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the step did not run)";
                }
                if (!m_staged)
                {
                    return "INVALID(a cast did not reach the Camels as staged, or the absorb did not hold)";
                }
                std::string const value = "howling=" + std::to_string(m_howling) + ",boil=" + std::to_string(m_boil) +
                                          ",last=" + m_last + ",one=" + std::to_string(m_one) +
                                          ",none=" + std::to_string(m_none) + ",absorbed=" + std::to_string(m_absorbed);
                bool const ok = value == "howling=1,boil=2,last=120/120/120,one=1,none=2,absorbed=1";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "a cast that strikes several enemies gives each the buff's damage and takes one charge)";
            }

        private:
            /// The buff 53386 put on him anew with `charges` charges.
            static void Buff(Player& p, uint8 charges)
            {
                p.Auras().RemoveAurasDueToSpell(kCinderglacier);
                PutAura(&p, kCinderglacier);
                if (SpellAuraHolder* holder = p.Auras().GetSpellAuraHolder(kCinderglacier))
                {
                    holder->SetAuraCharges(charges);
                }
            }

            static int64 Charges(Player const& p)
            {
                SpellAuraHolder const* holder = p.Auras().GetSpellAuraHolder(kCinderglacier);
                return holder ? int64(holder->GetAuraCharges()) : 0;
            }

            /// `spell` cast at `target`, `hit` armed for the hit roll of every Camel, no resist and no crit.
            void Cast(Player& p, Unit& target, uint32 spell, Combat::ForcedOutcome hit)
            {
                ReadyCast(p, spell);
                DropForced();
                for (uint32 n = 0; n < kCamels; ++n)
                {
                    Force(p, Combat::ForcedRoll::MagicHit, hit);
                    Force(p, Combat::ForcedRoll::MagicResist, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::PartialResist, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                }
                p.CastSpell(&target, spell, false);
                DropForced();
                p.Combat().AttackStop();
            }

            /// One Howling Blast at `camel`: its damage lines.
            std::vector<HitLine> Blast(Player& p, Creature& camel, Combat::ForcedOutcome hit)
            {
                size_t const from = m_rec.Packets().size();
                Cast(p, camel, kHowlingBlast, hit);
                return HitLinesSince(m_rec, from, { kHowlingBlast });
            }

            /// The amount of the line of `hits` on the unit `guid`; 0 when none is.
            static int64 On(std::vector<HitLine> const& hits, uint64 guid)
            {
                for (HitLine const& hit : hits)
                {
                    if (hit.target == guid)
                    {
                        return hit.amount;
                    }
                }
                return 0;
            }

            /// `amount` in percent of `whole`, rounded; a value one point from 100 or 120 reads as that number.
            static int64 Percent(int64 amount, int64 whole)
            {
                if (whole <= 0)
                {
                    return -1;
                }
                int64 const percent = (amount * 100 + whole / 2) / whole;
                for (int64 expected : { int64(100), int64(120) })
                {
                    if (std::llabs(percent - expected) <= 1)
                    {
                        return expected;
                    }
                }
                return percent;
            }

            static constexpr uint32 kCinderglacier = 53386;
            static constexpr uint32 kHowlingBlast = 49184;
            static constexpr uint32 kBloodBoil = 48721;
            static constexpr uint32 kIcyTouch = 45477;
            static constexpr uint32 kAbsorb = 91629;            ///< Shield of Bones: 100000 of every school
            static constexpr uint32 kAttackPower = 100000;
            static constexpr uint32 kCamelHealth = 50000000;
            static constexpr uint32 kCamels = 3;
            static constexpr uint32 kStepMs = 1500;
            static constexpr uint32 kSteps = 1;
            static constexpr float kSideYards = 4.0f;

            int64 m_howling = -1;
            int64 m_boil = -1;
            int64 m_one = -1;
            int64 m_none = -1;
            int64 m_absorbed = -1;
            std::string m_last;
            bool m_staged = false;
        };
    }

    void RegisterDeathKnightCinderglacierScenarios(Runner& r)
    {
        r.Register(new DeathKnightCinderglacierArea());
    }
}
