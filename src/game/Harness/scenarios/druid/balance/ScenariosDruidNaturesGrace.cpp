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

#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosDruidNaturesGrace.cpp
 * @brief Nature's Grace (2443): what starts it, its minute and the Eclipse that ends the minute.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2443 `druid-natures-grace`: a level 85 night elf druid of the Balance tree with Nature's Grace (61346) on
         * him. A Starfire (2912) forced to crit; then, the buff and its marker taken off by hand, a Moonfire (8921)
         * that does not crit and an Insect Swarm (5570) after it; then the buff taken off and a Moonfire again, within
         * the minute; then the bar set to 100 (Eclipse (Solar)) and an Insect Swarm.
         *
         * `starfire=<16886's amount after it>,moonfire=<16886's amount>:<whether 93432 stands beside it>,period=
         * <Moonfire's tick in ms>/<Insect Swarm's>,again=<16886's amount>,eclipse=<16886's amount>`, 0 for no buff. OK
         * at `starfire=0,moonfire=15:yes,period=2000/1739,again=0,eclipse=15`: only the named spells start it, the
         * DoT that starts it keeps its tick, the minute holds it back and an Eclipse ends the minute. BUG with the
         * talent's critical-strike row: `starfire=15,moonfire=0:no,period=2000/2000,again=0,eclipse=0`.
         */
        class DruidNaturesGrace : public DruidProofScenario
        {
        public:
            DruidNaturesGrace() : DruidProofScenario("druid-natures-grace", 2443, "druidNaturesGrace") {}

        protected:
            bool TakesDamage() const override { return true; }      // the Camel he damages may swing at him

            std::vector<uint32> KitSpells() const override { return { kStarfire, kMoonfire, kInsectSwarm }; }

            std::vector<std::pair<uint32, uint32> > Talents() const override { return TreeTalents(kBalance); }

            std::vector<Step> Steps() const override
            {
                return std::vector<Step>(kSteps, WaitRead(kStepMs, kReadMs));
            }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 61346: 26 fields, fnv 14ced8d6
{ 61346, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 231 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 16886 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 16886: 49 fields, fnv c35e8cdc
{ 16886, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 65 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 252201716588479079 }, { "eff0.EffectSpellClassMask.Flags2", 512 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 93432 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 93432: 26 fields, fnv 2e9c41ec
{ 93432, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 252201716588479079 }, { "eff0.EffectSpellClassMask.Flags2", 512 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 2912: 49 fields, fnv 509d745a
{ 2912, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1067290984 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 8921: 49 fields, fnv 1aa220b6
{ 8921, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1043878380 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1043878380 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 5570: 49 fields, fnv fd032c6a
{ 5570, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 24 }, { "eff0.EffectBonusCoefficient", 1040522936 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 271 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 5 }, { "eff1.EffectSpellClassMask.Flags2", 33554432 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 67484: 26 fields, fnv ba87eed9
{ 67484, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || !p || !camel)
                {
                    return;
                }
                if (atRead)
                {
                    Read(st, k, *p, *camel);
                    return;
                }
                camel->SetMaxHealth(kCamelHealth);
                camel->SetHealth(kCamelHealth);
                m_from = m_rec.Packets().size();
                switch (k)
                {
                    case 0:
                        p->CastSpell(p, kTalent, true);
                        Hit(*p, *camel, kStarfire, Combat::ForcedOutcome::Crit);
                        break;
                    case 1:
                        Hit(*p, *camel, kMoonfire, Combat::ForcedOutcome::Hit);
                        Hit(*p, *camel, kInsectSwarm, Combat::ForcedOutcome::Hit);
                        break;
                    case 2:
                        p->Auras().RemoveAurasDueToSpell(kBuff);
                        camel->Auras().RemoveAurasDueToSpell(kMoonfire);
                        Hit(*p, *camel, kMoonfire, Combat::ForcedOutcome::Hit);
                        break;
                    default:
                        p->Auras().RemoveAurasDueToSpell(kBuff);
                        camel->Auras().RemoveAurasDueToSpell(kInsectSwarm);
                        SetEclipse(*p, 100);
                        Hit(*p, *camel, kInsectSwarm, Combat::ForcedOutcome::Hit);
                        break;
                }
                st.seen[k].reads["staged"] = Holds(p, kTalent) && (k != 3 || Holds(p, kSolar)) ? 1 : 0;
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(staging: a step did not run)";
                }
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    if (Kept(st, k, "staged") != 1 || Kept(st, k, "landed") != 1)
                    {
                        return "INVALID(the talent or the Eclipse did not hold, or a cast did not land)";
                    }
                }
                auto read = [&st](uint32 k, char const* name) { return std::to_string(Kept(st, k, name)); };
                std::string const value = "starfire=" + read(0, "buff") + ",moonfire=" + read(1, "buff") + ":" +
                                          Word(Kept(st, 1, "marker") == 1) + ",period=" + read(1, "moonfire") + "/" +
                                          read(1, "swarm") + ",again=" + read(2, "buff") + ",eclipse=" +
                                          read(3, "buff");
                bool const ok = value == "starfire=0,moonfire=15:yes,period=2000/1739,again=0,eclipse=15";
                return value + (ok ? "(OK: " : "(BUG: ") + "a landed Moonfire or Insect Swarm starts Nature's Grace "
                       "once a minute, a critical Starfire does not, and an Eclipse ends the minute)";
            }

        private:
            static constexpr uint32 kStarfire = 2912;
            static constexpr uint32 kMoonfire = 8921;
            static constexpr uint32 kInsectSwarm = 5570;
            static constexpr uint32 kTalent = 61346;
            static constexpr uint32 kBuff = 16886;
            static constexpr uint32 kMarker = 93432;
            static constexpr uint32 kSolar = 48517;
            static constexpr uint32 kStepMs = 1500;
            static constexpr uint32 kReadMs = 900;
            static constexpr uint32 kCamelHealth = 1000000;
            static constexpr size_t kSteps = 4;

            size_t m_from = 0;

            /// A triggered cast of `spell` at the Camel that hits, its crit roll answering `crit`.
            static void Hit(Player& p, Creature& camel, uint32 spell, Combat::ForcedOutcome crit)
            {
                ReadyCast(p, spell);
                DropForced();
                Force(p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                Force(p, Combat::ForcedRoll::SpecialCrit, crit);
                p.CastSpell(&camel, spell, true);
            }

            /// The tick period in ms of his DoT `spell` on the Camel; 0 when there is none.
            static int64 Period(Player const& p, Unit const& camel, uint32 spell)
            {
                SpellAuraHolder const* holder = camel.Auras().GetSpellAuraHolder(spell, p.GetObjectGuid());
                Aura const* aura = holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
                return aura ? int64(aura->GetModifier()->periodictime) : 0;
            }

            void Read(St& st, uint32 k, Player& p, Creature& camel)
            {
                int32 const amount = AmountOf(p, kBuff, EFFECT_INDEX_0);
                st.seen[k].reads["buff"] = amount > 0 ? amount : 0;
                st.seen[k].reads["marker"] = Holds(&p, kMarker);
                st.seen[k].reads["moonfire"] = Period(p, camel, kMoonfire);
                st.seen[k].reads["swarm"] = Period(p, camel, kInsectSwarm);
                bool const landed = k == 0 ? HitsSince(m_rec, m_from, kStarfire) == 1
                                           : Period(p, camel, k == 2 ? kMoonfire : kInsectSwarm) > 0;
                st.seen[k].reads["landed"] = landed ? 1 : 0;
                if (k == 0)
                {
                    p.Auras().RemoveAurasDueToSpell(kBuff);
                    p.Auras().RemoveAurasDueToSpell(kMarker);
                }
            }
        };
    }

    void RegisterDruidNaturesGraceScenarios(Runner& r)
    {
        r.Register(new DruidNaturesGrace());
    }
}
