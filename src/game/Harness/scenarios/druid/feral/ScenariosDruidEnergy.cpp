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

#include "Harness/scenarios/druid/DruidScenarioHelpers.h"

#include <cmath>
#include <string>
#include <vector>

/**
 * @file ScenariosDruidEnergy.cpp
 * @brief Energy: haste (2381), the refund of an avoided ability (2382) and what a cast soon after a tick can spend
 * (2383).
 */

namespace Harness
{
    namespace
    {
        constexpr uint32 kClaw = 1082;
        constexpr uint32 kRip = 1079;
        constexpr uint32 kSwipeCat = 62078;
        constexpr uint32 kBloodlust = 2825;

        /// What a druid holds (DruidPrints) with Cat Form and its passive, the three cat strikes, Bloodlust and Sated.
        std::vector<SpellPrint> EnergyPrints()
        {
            return DruidPrints({
// 768: 72 fields, fnv 1e7e342b
{ 768, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 23 }, { "eff2.EffectAuraPeriod", 5000 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 3025: 26 fields, fnv 1b2f1172
{ 3025, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1082: 72 fields, fnv b51d471c
{ 1082, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBasePoints", 27 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 80 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 77 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1066057859 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 1079: 72 fields, fnv b2ae7100
{ 1079, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.EffectPointsPerResource", 1082130432 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 2 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 6 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 62078: 26 fields, fnv e346741a
{ 62078, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 340 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 14 }, { "eff0.EffectRealPointsPerLevel", 1082570834 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 2825: 72 fields, fnv 9585b365
{ 2825, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 192 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 61 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 12 }, { "eff1.ImplicitTarget_0", 56 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 65 }, { "eff2.EffectBasePoints", 30 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRadiusIndex_0", 12 }, { "eff2.ImplicitTarget_0", 56 }, { "eff2.EffectIndex", 2 } } },
// 57724: 26 fields, fnv f73d524f
{ 57724, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
        }

        /**
         * S2381 `druid-energy-haste`: a cat and a level 85 rogue in his group. Two steps, each with the energy of both
         * set to 0 and their regeneration timers started anew, read 7 s later (three ticks of 2 s): without haste, then
         * under Bloodlust (2825, aura 192: 30%).
         *
         * `druid=<e>/<e>,rogue=<e>/<e>,druidField=<f>/<f>,rogueField=<f>/<f>`: the energy of each read and the client's
         * PLAYER_FIELD_MOD_HASTE_REGEN times 10000. OK at `druid=60/77,rogue=60/77` with fields `10000/7692`: 10 a
         * second times melee haste, and 1 / that haste in the field. The first 100 ms under Bloodlust still count at the
         * old speed, the one his client had until the field came (1 + 24.7 + 26 + 26). BUG on a tree that gives 20 a tick whatever the
         * haste (`60/60`) and writes no field (`0/0`).
         */
        class DruidEnergyHaste : public DruidProofScenario
        {
        public:
            DruidEnergyHaste() : DruidProofScenario("druid-energy-haste", 2381, "energyHaste") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return std::vector<Step>(kSteps, WaitRead(kEveryMs, kReadAtMs));
            }

            std::vector<SpellPrint> Prints() const override { return EnergyPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || !p)
                {
                    return;
                }
                if (atRead)
                {
                    if (m_rogue)
                    {
                        Read(st, k, "druid", *p);
                        Read(st, k, "rogue", *m_rogue);
                    }
                    if (k + 1 == kSteps)
                    {
                        GroupBreak(*p);
                    }
                    return;
                }
                if (k == 0)
                {
                    m_cat = EnterForm(*p, kCat);
                    m_rogue = FriendCaster(CLASS_ROGUE);
                }
                if (!m_rogue)
                {
                    return;
                }
                if (k == 1)
                {
                    p->CastSpell(p, kBloodlust, true);
                    if (!m_rogue->Auras().HasAura(kBloodlust))
                    {
                        m_rogue->CastSpell(m_rogue, kBloodlust, true);
                    }
                    m_lusted = p->Auras().HasAura(kBloodlust) && m_rogue->Auras().HasAura(kBloodlust);
                }
                for (Player* one : { p, m_rogue })
                {
                    SetEnergy(*one, 0);
                    one->setRegenTimer(REGEN_TIME_FULL);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || !m_cat || !m_rogue || !m_lusted)
                {
                    return "INVALID(a step did not run, or no cat, no rogue or no Bloodlust on both)";
                }
                std::string const energy = "druid=" + Both(st, "druidEnergy") + ",rogue=" + Both(st, "rogueEnergy");
                std::string const fields =
                    "druidField=" + Both(st, "druidField") + ",rogueField=" + Both(st, "rogueField");
                bool const ok = energy == "druid=60/77,rogue=60/77" &&
                                fields == "druidField=10000/7692,rogueField=10000/7692";
                return energy + "," + fields + (ok ? "(OK: " : "(BUG: ") +
                       "energy comes back at 10 a second times melee haste, and the client is told the haste)";
            }

        private:
            static constexpr uint32 kEveryMs = 7200;
            static constexpr uint32 kReadAtMs = 7000;
            static constexpr size_t kSteps = 2;

            Player* m_rogue = NULL;
            bool m_cat = false;
            bool m_lusted = false;

            /// The energy of `who` and his haste field, kept under `name`.
            void Read(St& st, uint32 k, std::string const& name, Player& who)
            {
                int64 const energy = who.GetPower(POWER_ENERGY);
                int64 const field = int64(std::floor(who.GetFloatValue(PLAYER_FIELD_MOD_HASTE_REGEN) * 10000.0f + 0.5f));
                st.seen[k].reads[name + "Energy"] = energy;
                st.seen[k].reads[name + "Field"] = field;
                m_rec.Note(name + " after step " + U(k) + ": energy " + std::to_string(energy) + ", haste field " +
                           std::to_string(field));
            }

            static std::string Both(St const& st, char const* name)
            {
                return Slashed({ Kept(st, 0, name), Kept(st, 1, name) });
            }
        };

        /**
         * S2382 `druid-avoided-energy`: a cat at the Camel with 100 energy before each cast, the hit result forced, his
         * energy read right after the cast: Claw (40) dodged, then parried; Rip (30) dodged with 3 combo points; Claw
         * landing; Swipe (Cat) (45) dodged.
         *
         * `dodge=<e>,parry=<e>,rip=<e>+<combo>,hit=<e>,swipe=<e>`. OK at `dodge=92,parry=92,rip=94+3,hit=60,swipe=55`:
         * an avoided ability with SPELL_ATTR_EX_DISCOUNT_POWER_ON_MISS costs a fifth and a finisher keeps its combo
         * points; Swipe (Cat) lacks the attribute and pays in full. BUG on a tree where an avoided ability pays in full.
         */
        class DruidAvoidedEnergy : public DruidProofScenario
        {
        public:
            DruidAvoidedEnergy() : DruidProofScenario("druid-avoided-energy", 2382, "avoidedEnergy") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kClaw, kRip, kSwipeCat }; }

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override { return EnergyPrints(); }

            bool TakesDamage() const override { return true; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                m_cat = EnterForm(*p, kCat);
                m_casts = 0;
                std::string const dodge = Strike(*p, *camel, kClaw, Combat::ForcedOutcome::Dodge);
                std::string const parry = Strike(*p, *camel, kClaw, Combat::ForcedOutcome::Parry);
                SetCombo(*p, *camel, 3);
                std::string const rip = Strike(*p, *camel, kRip, Combat::ForcedOutcome::Dodge);
                std::string const combo = std::to_string(uint32(p->GetComboPoints()));
                std::string const hit = Strike(*p, *camel, kClaw, Combat::ForcedOutcome::Hit);
                std::string const swipe = Strike(*p, *camel, kSwipeCat, Combat::ForcedOutcome::Dodge);
                m_value = "dodge=" + dodge + ",parry=" + parry + ",rip=" + rip + "+" + combo + ",hit=" + hit +
                          ",swipe=" + swipe;
                m_rec.Note(m_value);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || !m_cat || m_casts != kCasts)
                {
                    return "INVALID(the step did not run, he is not in Cat Form, or a cast was refused)";
                }
                bool const ok = m_value == "dodge=92,parry=92,rip=94+3,hit=60,swipe=55";
                return m_value + (ok ? "(OK: " : "(BUG: ") +
                       "an avoided energy ability gives 80% back when the client data says so)";
            }

        private:
            static constexpr uint32 kActMs = 1500;
            static constexpr size_t kSteps = 1;
            static constexpr uint32 kCasts = 5;

            std::string m_value;
            uint32 m_casts = 0;
            bool m_cat = false;

            /// `spell` cast as a player casts it at the Camel from 100 energy with the hit result `hit`; the energy left.
            std::string Strike(Player& p, Creature& camel, uint32 spell, Combat::ForcedOutcome hit)
            {
                ReadyAgain(p, spell);
                SetEnergy(p, 100);
                size_t const from = m_rec.Packets().size();
                ArmStrike(p, hit);
                p.CastSpell(&camel, spell, false);
                DropForced();
                m_casts += CastsSince(m_rec, from, p, spell);
                return std::to_string(p.GetPower(POWER_ENERGY));
            }
        };

        /**
         * S2383 `druid-energy-at-cast`: a cat holding 37 energy with the regeneration timer started anew, casts Claw
         * (40) at the Camel some 300 ms later, when his client's bar shows 40, and waits for the next tick.
         *
         * `cast=<ok|nopower>,tick=<energy>`. OK at `cast=ok,tick=17`: the time since the tick is paid at the cast, and
         * the tick pays the other 1700 ms and nothing twice. BUG on a tree that pays nothing until 500 ms have passed,
         * which refuses the cast and pays the whole tick (`cast=nopower,tick=57`).
         */
        class DruidEnergyAtCast : public DruidProofScenario
        {
        public:
            DruidEnergyAtCast() : DruidProofScenario("druid-energy-at-cast", 2383, "energyAtCast") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kClaw }; }

            std::vector<Step> Steps() const override
            {
                return { WaitRead(kCastAfterMs, kReadAtMs), WaitRead(kActMs, kTickReadMs) };
            }

            std::vector<SpellPrint> Prints() const override { return EnergyPrints(); }

            bool TakesDamage() const override { return true; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || !p || !camel)
                {
                    return;
                }
                if (atRead)
                {
                    m_tick = p->GetPower(POWER_ENERGY);     // the last read, after the tick, stands
                    return;
                }
                if (k == 0)
                {
                    m_cat = EnterForm(*p, kCat);
                    SetEnergy(*p, 37);
                    p->setRegenTimer(REGEN_TIME_FULL);
                    return;
                }
                m_since = REGEN_TIME_FULL - p->GetRegenTimer();
                ReadyAgain(*p, kClaw);
                size_t const from = m_rec.Packets().size();
                ArmStrike(*p, Combat::ForcedOutcome::Hit);
                p->CastSpell(camel, kClaw, false);
                DropForced();
                m_cast = CastsSince(m_rec, from, *p, kClaw) ? "ok" : "nopower";
                m_rec.Note("Claw " + U(m_since) + " ms after the tick: " + m_cast + ", energy left " +
                           U(p->GetPower(POWER_ENERGY)));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || !m_cat || m_since >= REGEN_TIME_PRECISE)
                {
                    return "INVALID(a step did not run, he is not in Cat Form, or the cast came 500 ms or more "
                           "after the tick)";
                }
                std::string const value = "cast=" + m_cast + ",tick=" + U(m_tick);
                return value + (value == "cast=ok,tick=17" ? "(OK: " : "(BUG: ") +
                       "what the client's bar shows can be spent, once)";
            }

        private:
            static constexpr uint32 kCastAfterMs = 300;
            static constexpr uint32 kReadAtMs = 200;
            static constexpr uint32 kActMs = 2500;
            static constexpr uint32 kTickReadMs = 2300;     ///< past the tick 1700 ms after the cast, before the next one
            static constexpr size_t kSteps = 2;

            std::string m_cast = "none";
            uint32 m_since = 0;
            uint32 m_tick = 0;
            bool m_cat = false;
        };
    }

    void RegisterDruidEnergyScenarios(Runner& r)
    {
        r.Register(new DruidEnergyHaste());
        r.Register(new DruidAvoidedEnergy());
        r.Register(new DruidEnergyAtCast());
    }
}
