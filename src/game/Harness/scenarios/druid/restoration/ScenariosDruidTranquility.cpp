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

#include "Harness/AnnouncedCasts.h"
#include "Harness/scenarios/druid/DruidScenarioHelpers.h"
#include "maps/Map.h"

#include <string>
#include <vector>

/**
 * @file ScenariosDruidTranquility.cpp
 * @brief Whom a pulse of Tranquility heals (2420).
 */

namespace Harness
{
    namespace
    {
        constexpr uint32 kPulse = 44203;

        // --- 2420 --------------------------------------------------------------------------------------------------

        /**
         * S2420 `druid-tranquility`: a raid of seven, the druid at 90 percent of his health and six friends at 80, 70,
         * 60, 50, 40 and 30. One pulse (44203, triggered); then the lowest friend stands 35 yards behind him, the
         * health is set again and a second pulse follows. A member is healed when his health rose at the cast.
         *
         * `healed=<members the first pulse healed>,hot=<members holding its heal over time>,top=<yes when both of the
         * two healthiest were healed>,far=<yes when the second pulse reached 35 yards>`. OK at
         * `healed=5,hot=5,top=no,far=yes`: "the 5 lowest" (740's third effect), within the pulse's 40 yards. At the
         * base (BUG) `healed=7,hot=7,top=yes,far=no`: everybody within 30 yards.
         */
        class DruidTranquility : public DruidProofScenario
        {
        public:
            DruidTranquility() : DruidProofScenario("druid-tranquility", 2420, "druidTranquility") {}

        protected:
            DruidTranquility(char const* name, int order, char const* category)
                : DruidProofScenario(name, order, category) {}

            bool Heals() const override { return true; }

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 740: 72 fields, fnv 8f71b39c
{ 740, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 23 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 44203 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 35 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 23 }, { "eff1.EffectRadiusIndex_1", 23 }, { "eff1.ImplicitTarget_0", 29 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 5 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 44203: 49 fields, fnv 3f06c34a
{ 44203, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 351 }, { "eff0.EffectBonusCoefficient", 1053542056 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 10 }, { "eff0.EffectRadiusIndex_1", 23 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 30 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 8 }, { "eff1.EffectAuraPeriod", 2000 }, { "eff1.EffectBonusCoefficient", 1032536982 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_1", 23 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 30 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                std::vector<Player*> raid(1, p);
                for (uint32 n = 1; n < kRaid; ++n)
                {
                    Player* mate = FriendCaster(CLASS_PRIEST);
                    if (!mate)
                    {
                        return;
                    }
                    raid.push_back(mate);
                }

                std::vector<bool> const first = Pulse(*p, raid);
                uint32 healed = 0;
                uint32 held = 0;
                std::string who;
                for (size_t n = raid.size(); n-- > 0;)          // lowest first
                {
                    if (first[n])
                    {
                        ++healed;
                        who += (who.empty() ? "" : "+") + std::to_string(Percent(n));
                    }
                    held += raid[n]->Auras().GetSpellAuraHolder(kPulse, p->GetObjectGuid()) ? 1u : 0u;
                }
                bool const top = first[0] && first[1];

                Player* lowest = raid.back();
                float const x = P0.x - kFarYards;
                lowest->GetMap()->PlayerRelocation(lowest, x, P0.y, Ground(x, P0.y, P0.z), PlayerFacing());
                bool const reached = Pulse(*p, raid).back();
                GroupBreak(*p);

                m_value = "healed=" + std::to_string(healed) + ",hot=" + std::to_string(held) + ",top=" + Word(top) +
                          ",far=" + Word(reached);
                m_rec.Note(m_value + "; healed by percent of health: " + who);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the step did not run)";
                }
                if (m_value.empty())
                {
                    return "INVALID(a friend did not spawn)";
                }
                bool const ok = m_value == "healed=5,hot=5,top=no,far=yes";
                return m_value + (ok ? "(OK: " : "(BUG: ") +
                       "a pulse heals the five of the lowest health within 40 yards)";
            }

        private:
            static constexpr size_t kSteps = 1;
            static constexpr uint32 kRaid = 7;
            static constexpr uint32 kActMs = 1500;
            static constexpr float kFarYards = 35.0f;

            /// The health of member n of the raid as a percent: 90 for the druid, then 80 down to 30.
            static uint32 Percent(size_t n) { return uint32(90 - 10 * n); }

            /// The health of the raid set, one pulse, and which members' health rose.
            static std::vector<bool> Pulse(Player& p, std::vector<Player*> const& raid)
            {
                for (size_t n = 0; n < raid.size(); ++n)
                {
                    raid[n]->SetHealth(uint32(uint64(raid[n]->GetMaxHealth()) * Percent(n) / 100));
                }
                std::vector<uint32> before;
                for (Player* member : raid)
                {
                    before.push_back(member->GetHealth());
                }
                p.CastSpell(&p, kPulse, true);
                std::vector<bool> rose;
                for (size_t n = 0; n < raid.size(); ++n)
                {
                    rose.push_back(raid[n]->GetHealth() > before[n]);
                }
                return rose;
            }

            std::string m_value;
        };

        /**
         * S3772 `druid-tranquility-announced`: the stage of S2420 and the druid alone, channelling Tranquility (740,
         * 8 s, a pulse every 2 s). Each pulse (44203) is a triggered cast with no visual.
         *
         * `announced`: `casts=<SPELL_START>/<SPELL_GO> of 44203 in the channel,flags=<first start's>/<first
         * go's>,time=<first start's cast time>,count=<first start's cast count>/<first go's>`. OK at four starts and four
         * goes, one of each for each pulse, with the flags of a hidden cast (0xb and 0x109), no cast time and no cast
         * count; before such casts were announced `casts=0/0,flags=-/-,time=-,count=-/-` (BUG).
         */
        class DruidTranquilityAnnounced : public DruidTranquility
        {
        public:
            DruidTranquilityAnnounced() : DruidTranquility("druid-tranquility-announced", 3772, "announced") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kChannel }; }

            std::vector<Step> Steps() const override { return { Wait(kChannelMs), Wait(kReadMs) }; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= 2 || !Mark(st, k, atRead) || !p || atRead)
                {
                    return;
                }
                if (k == 1)                                     // the channel is over
                {
                    m_read = AnnouncedCasts(m_rec, m_from, kPulse);
                    return;
                }
                m_from = m_rec.Packets().size();
                st.seen[k].reads["cast"] = CastAsHandler(p, kChannel, p, 1) ? 1 : 0;
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, 2))
                {
                    return "BUG(the step did not run)";
                }
                if (Kept(st, 0, "cast") != 1)
                {
                    return "INVALID(the spellbook refused Tranquility)";
                }
                return m_read.Value() + (m_read.Hidden(kPulses) ? "(OK: " : "(BUG: ") +
                       "each pulse is announced once, hidden, with no cast time and no cast count)";
            }

        private:
            static constexpr uint32 kChannel = 740;
            static constexpr uint32 kPulses = 4;
            static constexpr uint32 kChannelMs = 9000;
            static constexpr uint32 kReadMs = 1500;

            size_t m_from = 0;
            AnnouncedCasts m_read;
        };
    }

    void RegisterDruidTranquilityScenarios(Runner& r)
    {
        r.Register(new DruidTranquility());
        r.Register(new DruidTranquilityAnnounced());
    }
}
