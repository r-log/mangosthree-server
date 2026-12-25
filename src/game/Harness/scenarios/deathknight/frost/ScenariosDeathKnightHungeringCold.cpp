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

#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosDeathKnightHungeringCold.cpp
 * @brief Hungering Cold (2303): Frost Fever on every enemy frozen, and no disease's damage ends the freeze.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2303 `deathknight-hungering-cold`: a level 85 human death knight with a two-hander, the Camel ahead and two
         * more 4 yards to each side of it. Every roll is forced to hit. Step 1 casts Hungering Cold 49203, triggered;
         * its read counts the Camels it froze (`frozen`) and those of them with his Frost Fever 55095 (`fever`). Step 2
         * takes all off, puts his Frost Fever on the first Camel and his Blood Plague 55078 on the second, and casts it
         * again. Step 3 makes each disease tick once by call, on its Camel, and strikes the third with a white swing:
         * `frozen` or `thawed` for each.
         *
         * OK at `frozen=3,fever=3,fevertick=frozen,plaguetick=frozen,swing=thawed`.
         */
        class DeathKnightHungeringCold : public DeathKnightProofScenario
        {
        public:
            DeathKnightHungeringCold()
                : DeathKnightProofScenario("deathknight-hungering-cold", 2303, "hungeringCold") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kCold }; }

            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { 0.0f, 4.0f }, { 0.0f, -4.0f } };
            }

            std::vector<Step> Steps() const override
            {
                return { WaitRead(2500, 2000), WaitRead(2500, 2000), WaitRead(2500, 1500) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 49203: 26 fields, fnv 808856bd
{ 49203, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 55095: 49 fields, fnv 2afaf84b
{ 55095, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1050924810 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 342 }, { "eff1.EffectBasePoints", -20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 8 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 55078: 49 fields, fnv 4d09f4ba
{ 55078, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1053407838 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                std::vector<Creature*> camels;
                for (size_t n = 0; n < st.targets.size(); ++n)
                {
                    if (Creature* c = Get(st.targets[n]))
                    {
                        camels.push_back(c);
                    }
                }
                if (!p || camels.size() != kCamels)
                {
                    return;
                }
                if (atRead)
                {
                    if (k == 0)
                    {
                        for (Creature* c : camels)
                        {
                            bool const frozen = c->Auras().HasAura(kCold);
                            m_frozen += frozen ? 1 : 0;
                            m_fever += frozen && c->Auras().GetSpellAuraHolder(kFrostFever, p->GetObjectGuid()) ? 1 : 0;
                        }
                    }
                    return;
                }
                if (k == 0)
                {
                    m_armed = GiveTwoHander(*p) != NULL;
                    Freeze(*p, camels, false);
                }
                else if (k == 1)
                {
                    Freeze(*p, camels, true);
                }
                else
                {
                    m_stood = true;
                    for (Creature* c : camels)
                    {
                        m_stood = m_stood && c->Auras().HasAura(kCold);
                    }
                    ArmHits(*p);
                    m_ticked = Tick(*p, *camels[0], kFrostFever) && Tick(*p, *camels[1], kBloodPlague);
                    m_feverTick = State(*camels[0]);
                    m_plagueTick = State(*camels[1]);
                    Force(*p, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Hit);
                    StrikeAt(*p, camels[2]);
                    m_swing = State(*camels[2]);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || !m_armed)
                {
                    return "BUG(a step did not run or a Camel was not spawned)";
                }
                if (!m_stood || !m_ticked)
                {
                    return "INVALID(a freeze or a disease did not stand before the ticks)";
                }
                std::string const value = "frozen=" + std::to_string(m_frozen) + ",fever=" + std::to_string(m_fever) +
                                          ",fevertick=" + m_feverTick + ",plaguetick=" + m_plagueTick +
                                          ",swing=" + m_swing;
                bool const ok = m_frozen == 3 && m_fever == 3 && m_feverTick == "frozen" &&
                                m_plagueTick == "frozen" && m_swing == "thawed";
                std::string const detail = "Hungering Cold infects all it freezes with Frost Fever, and damage other "
                                           "than a disease's ends the freeze";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kCold = 49203;
            static constexpr uint32 kFrostFever = 55095;
            static constexpr uint32 kBloodPlague = 55078;
            static constexpr uint32 kCamelHealth = 1000000;
            static constexpr uint32 kRolls = 16;
            static constexpr size_t kCamels = 3;
            static constexpr size_t kSteps = 3;

            static void ArmHits(Player const& p)
            {
                DropForced();
                for (uint32 n = 0; n < kRolls; ++n)
                {
                    Force(p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::MagicResist, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::PartialResist, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                }
            }

            /// The Camels cleaned, the two diseases put on the first two when asked, then Hungering Cold.
            static void Freeze(Player& p, std::vector<Creature*> const& camels, bool diseased)
            {
                for (Creature* c : camels)
                {
                    for (uint32 spell : { kCold, kFrostFever, kBloodPlague })
                    {
                        c->Auras().RemoveAurasDueToSpell(spell);
                    }
                    c->Auras().ClearDiminishings();
                    c->SetMaxHealth(kCamelHealth);
                    c->SetHealth(kCamelHealth);
                }
                ArmHits(p);
                if (diseased)
                {
                    p.CastSpell(camels[0], kFrostFever, true);
                    p.CastSpell(camels[1], kBloodPlague, true);
                }
                ReadyCast(p, kCold);
                p.CastSpell(&p, kCold, true);
            }

            /// One tick of his `disease` on `camel`, by call; false when he has none on it.
            static bool Tick(Player& p, Creature& camel, uint32 disease)
            {
                SpellAuraHolder* holder = camel.Auras().GetSpellAuraHolder(disease, p.GetObjectGuid());
                Aura* aura = holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
                if (!aura)
                {
                    return false;
                }
                aura->UpdateAura(uint32(aura->GetModifier()->periodictime));
                return true;
            }

            static std::string State(Creature const& camel)
            {
                return camel.Auras().HasAura(kCold) ? "frozen" : "thawed";
            }

            uint32 m_frozen = 0;
            uint32 m_fever = 0;
            std::string m_feverTick;
            std::string m_plagueTick;
            std::string m_swing;
            bool m_armed = false;
            bool m_stood = false;
            bool m_ticked = false;
        };
    }

    void RegisterDeathKnightHungeringColdScenarios(Runner& r)
    {
        r.Register(new DeathKnightHungeringCold());
    }
}
