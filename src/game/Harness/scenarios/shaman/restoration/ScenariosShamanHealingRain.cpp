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

#include "scenarios/shaman/ShamanScenarioHelpers.h"

#include <cstdio>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanHealingRain.cpp
 * @brief Healing Rain (1662): the area that heals the allies in it every 2 s for 10 s.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Healing Rain (73920), its heal (73921) and Darkglow (75173), as prints.py writes them from the
        /// client data.
        std::vector<SpellPrint> const& HealingRainPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 73920: 49 fields, fnv 351054fa
                { 73920, { { "eff0.present", 1 }, { "eff0.Effect", 27 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.ImplicitTarget_0", 87 }, { "eff0.ImplicitTarget_1", 88 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 226 }, { "eff1.EffectAuraPeriod", 2000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 73921: 26 fields, fnv 3ff05ca7
                { 73921, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 1826 }, { "eff0.EffectBonusCoefficient", 1033610723 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 347 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.ImplicitTarget_0", 87 }, { "eff0.ImplicitTarget_1", 31 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 75173: 26 fields, fnv 1c8636fb
                { 75173, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 29 }, { "eff0.EffectBasePoints", 580 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1662 `shaman-healing-rain`: a level 85 dwarf shaman at 3000 spell power (the crit aura at -100) who knows Healing
         * Rain (73920) and seven level 85 human mages as his friends (the harness holds eight player guids, his the first),
         * each at half health before its step: friends 1 to 3 within 5 yards of both points, friends 4 to 7 13.6 yards or more
         * from the first point (outside its 10 yards) and within 7 yards of the second, 9 yards east of the first. Two steps
         * of 12.5 s, each casting Healing Rain at its point, triggered, at the step's start, and reading the heal logs of 73921
         * in its windows:
         *  1. the first point: friends 1 to 3 inside, 4 to 7 outside. Right after the cast Darkglow (75173, the tailoring
         *     cloak's Spirit proc, which shares Healing Rain's icon 2011) is put on him by call; Healing Rain's caster aura
         *     must stay beside it, or its ticks end;
         *  2. the second point: all seven inside (more than the six its text names; the falloff past six is not built).
         *
         * `healingRain`: `healingRain=first=<ticks of friends 1 to 7>,second=<ticks of friends 1 to 7>,healed=<friends healed in
         * step 2>,darkglow=<1 when both auras stood after the put>`. OK when each friend inside an area takes six heals (73920
         * ticks at the apply, Ex5 0x200, and every 2 s to its 10 s) and each friend outside none, Darkglow and Healing Rain's
         * aura stand together, and each heal of 73921 deals (its heal and what was absorbed, the heals that did not crit)
         * 73921's range of the client's rule, 0.752 x the level's scaling 1004.4879 less or plus half 0.173 of it, with 0.076
         * of his healing power through his done percents. If a spawn fails the line reads BUG (staging). The master has no row
         * on 73920's tick, and its icon rule takes the caster aura off for Darkglow: BUG at `first=0/0/0/0/0/0/0`.
         */
        class ShamanHealingRain : public ShamanProofScenario
        {
        public:
            ShamanHealingRain() : ShamanProofScenario("shaman-healing-rain", 1662, "healingRain") {}

        protected:
            std::vector<uint32> Spells() const override { return { kHealingRain }; }
            bool Heals() const override { return true; }

            /// The friends, spawned after the stage.
            void AfterStage(Player& p) override
            {
                ShamanProofScenario::AfterStage(p);
                m_friends.clear();
                for (size_t i = 0; i < kFriends; ++i)
                {
                    float const x = P0.x + Spot(i).first;
                    float const y = P0.y + Spot(i).second;
                    Load(x, y);
                    if (Player* mage = SpawnPlayer(x, y, Ground(x, y, P0.z), PlayerFacing(), CLASS_MAGE))
                    {
                        mage->SetLevel(kFriendLevel);
                        mage->InitStatsForLevel(true);
                        mage->SetHealth(mage->GetMaxHealth() / 2);
                        m_friends.push_back(mage->GetObjectGuid());
                    }
                }
                m_rec.Note(U(uint32(m_friends.size())) + " of " + U(uint32(kFriends)) + " friends spawned");
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kRainMs), Wait(kRainMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = PrintsFor({});
                prints.insert(prints.end(), HealingRainPrints().begin(), HealingRainPrints().end());
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    reads["read"] = 1;
                    return;
                }
                reads["ran"] = 1;
                reads["friends"] = m_friends.size() == kFriends ? 1 : 0;
                if (m_friends.size() != kFriends)
                {
                    m_rec.Note("the friends were not all spawned");
                    return;
                }
                for (size_t i = 0; i < kFriends; ++i)
                {
                    if (Player* mage = sPlayerRegistry.Find(m_friends[i]))
                    {
                        mage->SetHealth(mage->GetMaxHealth() / 2);
                    }
                }
                SpellEntry const* heal = sSpellStore.LookupEntry(kHeal);
                if (Player* mage = sPlayerRegistry.Find(m_friends[0]))
                {
                    if (heal)
                    {
                        reads["low"] = int64(p->SpellHealingBonusDone(mage, heal, ScaledLow(), HEAL));
                        reads["high"] = int64(p->SpellHealingBonusDone(mage, heal, ScaledHigh(), HEAL));
                    }
                    m_rec.Note("his healing power " + std::to_string(p->SpellBaseHealingBonusDone(SPELL_SCHOOL_MASK_NATURE)) +
                               "; the range of a heal " + std::to_string(Kept(st, k, "low")) + " to " + std::to_string(Kept(st, k, "high")) +
                               "; the friends' health " + U(mage->GetHealth()) + " of " + U(mage->GetMaxHealth()));
                }
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                p->RemoveSpellCooldown(kHealingRain, true);
                float const x = P0.x + (k == 0 ? kFirstPoint.first : kSecondPoint.first);
                float const y = P0.y + (k == 0 ? kFirstPoint.second : kSecondPoint.second);
                m_rec.Note(std::string("he casts Healing Rain at the ") + (k == 0 ? "first" : "second") + " point");
                p->CastSpell(x, y, Ground(x, y, P0.z), kHealingRain, true);
                if (k == 0)
                {
                    bool const rainBefore = p->HasAura(kHealingRain);
                    PutAura(p, kDarkglow, p);
                    reads["darkglow"] = rainBefore && p->HasAura(kHealingRain) && p->HasAura(kDarkglow) ? 1 : 0;
                    m_rec.Note("Darkglow (75173) put on him after the cast: Healing Rain's aura " + HolderOf(p, kHealingRain) +
                               " (held before the put: " + (rainBefore ? "yes" : "no") + "), Darkglow " + HolderOf(p, kDarkglow));
                }
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps) || Kept(st, 0, "friends") != 1)
                {
                    return "BUG(staging: the steps did not all run, or the friends were not all spawned)";
                }
                std::vector<Heal> const logs = HealLogs(st.player.GetRawValue());
                int64 const low = Kept(st, 0, "low");
                int64 const high = Kept(st, 0, "high");
                uint32 ticks[kSteps][kFriends] = {};
                bool rangeOk = low > 0 && high >= low;
                std::string amounts;
                for (size_t i = 0; i < kFriends; ++i)
                {
                    for (size_t h = 0; h < logs.size(); ++h)
                    {
                        if (logs[h].target != m_friends[i].GetRawValue() || logs[h].step >= kSteps)
                        {
                            continue;
                        }
                        ++ticks[logs[h].step][i];
                        if (!logs[h].crit)
                        {
                            rangeOk = rangeOk && logs[h].amount + kSlack >= low && logs[h].amount <= high + kSlack;
                        }
                        amounts += (amounts.empty() ? "" : ",") + U(uint32(i + 1)) + "@" + U(logs[h].step + 1) + "=" + std::to_string(logs[h].amount);
                    }
                }
                std::string first;
                std::string second;
                bool firstOk = true;
                bool secondOk = true;
                uint32 healed = 0;
                for (size_t i = 0; i < kFriends; ++i)
                {
                    first += (i ? "/" : "") + U(ticks[0][i]);
                    second += (i ? "/" : "") + U(ticks[1][i]);
                    firstOk = firstOk && ticks[0][i] == (i < kInsideFirst ? kTicks : 0u);
                    secondOk = secondOk && ticks[1][i] == kTicks;   // a positive spell cannot miss
                    healed += ticks[1][i] > 0 ? 1 : 0;
                }
                bool const darkglow = Kept(st, 0, "darkglow") == 1;
                bool const ok = firstOk && secondOk && darkglow && rangeOk;
                std::string const line = "first=" + first + ",second=" + second + ",healed=" + U(healed) + ",darkglow=" + U(darkglow ? 1 : 0);
                std::string const detail =
                    "Healing Rain (73920), cast at a point with friends 1 to 3 within 5 yards of it and 4 to 7 13.6 yards or more from it, heals each "
                    "of the three " + U(kTicks) + " times (its tick at the apply and one every 2 s to its 10 s) and the four outside never (" +
                    (firstOk ? "so it did" : "it did not") + "); Darkglow (75173), put on him after that cast, stood beside Healing Rain's aura: " +
                    (darkglow ? "yes" : "no") + "; cast at a second point 9 yards east with all seven within 7 yards of it (more than the six its "
                    "text names, the falloff not built), it heals each " + U(kTicks) + " times (" + (secondOk ? "so it did" : "it did not") + ", " +
                    U(healed) + " healed); each heal that did not crit dealt within " + std::to_string(low) + " to " + std::to_string(high) + " (" +
                    (rangeOk ? "all did" : "not all did") + "); the heals by friend and step: " + (amounts.empty() ? std::string("none") : amounts);
                return line + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kHealingRain = 73920;
            static constexpr uint32 kHeal = 73921;
            static constexpr uint32 kDarkglow = 75173;
            static constexpr uint32 kRainMs = 12500;
            static constexpr uint32 kSteps = 2;
            static constexpr uint32 kTicks = 6;                    ///< 73920's tick at the apply (Ex5 0x200) and every 2 s to its 10 s: six
            static constexpr uint32 kFriendLevel = 85;
            static constexpr size_t kFriends = 7;                  ///< the harness's eight player guids, his the first
            static constexpr size_t kInsideFirst = 3;              ///< friends 1 to 3 inside the first area; friends 4 to 7 outside it
            static constexpr int64 kSlack = 3;
            /// 73921's effect 0 as the client's scaling gives it (spell scaling class 7, coefficient 0.752, variance 0.173): the
            /// level 85 value of the class's table is 1004.4879, the base points are the coefficient times it and the roll is up
            /// to half the variance of that, either way.
            static constexpr float kLevelScale = 1004.4879f;
            static constexpr float kCoefficient = 0.752f;
            static constexpr float kVariance = 0.173f;

            /// The two points the areas are cast at, in yards from him (east, north).
            static constexpr std::pair<float, float> kFirstPoint = { 0.0f, 20.0f };
            static constexpr std::pair<float, float> kSecondPoint = { 9.0f, 20.0f };

            static int32 ScaledBase() { return int32(kCoefficient * kLevelScale); }
            static int32 ScaledRandom() { return int32(kCoefficient * kLevelScale * kVariance); }
            static int32 ScaledLow() { return ScaledBase() + (-ScaledRandom()) / 2; }
            static int32 ScaledHigh() { return ScaledBase() + ScaledRandom() / 2; }

            /// Where friend `i` stands, in yards from him (east, north): friends 1 to 3 within 5 yards of both points (3, 4.2
            /// and 4.2 from the first; 6, 6.7 and 6.7 from the second); friends 4 to 7 13.6 yards or more from the first point
            /// (14, 13.6, 13.6 and 16: outside its 10) and within 7 yards of the second (5, 5.7, 5.7 and 7). He stands 20 and 22
            /// yards from the two points.
            static std::pair<float, float> Spot(size_t i)
            {
                static float const spots[kFriends][2] = { { 3.0f, 20.0f }, { 3.0f, 23.0f }, { 3.0f, 17.0f },
                                                          { 14.0f, 20.0f }, { 13.0f, 24.0f }, { 13.0f, 16.0f }, { 16.0f, 20.0f } };
                return std::make_pair(spots[i][0], spots[i][1]);
            }

            std::vector<ObjectGuid> m_friends;

            /// One heal log of the heal: the 0-based step whose windows hold it, the unit healed, the heal with what was absorbed
            /// and whether it crit.
            struct Heal
            {
                uint32 step = 0;
                uint64 target = 0;
                int64 amount = 0;
                bool crit = false;
            };

            /// Every heal log of `self`'s 73921 in the steps' windows, in order.
            std::vector<Heal> HealLogs(uint64 self) const
            {
                std::vector<Heal> out;
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    unsigned int number = 0;
                    Trace::SpellHealLog log;
                    if (packets[i].opcode == SMSG_SPELLHEALLOG && !packets[i].payload.empty() &&
                        sscanf(packets[i].window.c_str(), "step%u", &number) == 1 && number > 0 &&
                        Trace::ReadSpellHealLog(&packets[i].payload[0], packets[i].payload.size(), log) && log.spell == kHeal &&
                        log.caster == self)
                    {
                        Heal heal;
                        heal.step = number - 1;
                        heal.target = log.target;
                        heal.amount = int64(log.heal) + int64(log.absorb);
                        heal.crit = log.critical != 0;
                        out.push_back(heal);
                    }
                }
                return out;
            }
        };
    }

    void RegisterShamanHealingRainScenarios(Runner& r)
    {
        r.Register(new ShamanHealingRain());
    }
}
