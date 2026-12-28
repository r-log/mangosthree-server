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

#include "Harness/scenarios/shaman/ShamanScenarioHelpers.h"
#include "Opcodes.h"
#include "data/world/ObjectMgr.h"
#include "entities/player/PlayerRegistry.h"

#include <cmath>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanHealingRain.cpp
 * @brief Healing Rain (1662): the area that heals the allies in it every 2 s for 10 s, in full up to six allies and
 * each for six N-ths of the tick with N past six, seen from the rain and not from the shaman.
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

        /// One heal log of the heal: the 0-based step whose windows hold it, the unit healed, the heal with what was absorbed
        /// and whether it crit.
        struct Heal
        {
            uint32 step = 0;
            uint64 target = 0;
            int64 amount = 0;
            bool crit = false;
        };

        /// Every heal log of `self`'s 73921 in the steps' windows, in order, out of `packets`.
        std::vector<Heal> HealLogs(std::vector<Recorder::Seen> const& packets, uint64 self)
        {
            std::vector<Heal> out;
            for (size_t i = 0; i < packets.size(); ++i)
            {
                unsigned int number = 0;
                Trace::SpellHealLog log;
                if (packets[i].opcode == SMSG_SPELLHEALLOG && !packets[i].payload.empty() &&
                    sscanf(packets[i].window.c_str(), "step%u", &number) == 1 && number > 0 &&
                    Trace::ReadSpellHealLog(&packets[i].payload[0], packets[i].payload.size(), log) && log.spell == 73921 &&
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

        /**
         * S1662 `shaman-healing-rain`: a level 85 dwarf shaman at 3000 spell power (the crit aura at -100) who knows Healing
         * Rain (73920) and seven level 85 human mages as his friends (the harness holds eight player guids, his the first),
         * each at half health before its step. Friends 1 to 3 stand within 5 yards of all three points, friends 4 to 7 13.6
         * yards or more from the first point (outside its 10 yards); the second point is 9 yards east of the first and
         * holds all seven; the third point is 5 yards east of the first, 9 yards or less from friends 1 to 6 and 11 yards from
         * friend 7. Three steps of 12.5 s, each casting Healing Rain at its point, triggered, at the step's start, and reading
         * the heal logs of 73921 in its windows:
         *  1. the first point: friends 1 to 3 inside (three allies: the whole tick each), 4 to 7 outside. Right after the
         *     cast Darkglow (75173, the tailoring cloak's Spirit proc, which shares Healing Rain's icon 2011) is put on him by
         *     call; Healing Rain's caster aura must stay beside it, or its ticks end;
         *  2. the second point: all seven inside, more than the six its text names: each friend takes 6 / 7 of the whole
         *     tick (the user's rule of 2026-12-04: the total spread over the allies past six, the crit and the taken side
         *     after it);
         *  3. the third point: friends 1 to 6 inside, six allies: the whole tick each, and friend 7 outside.
         *
         * The band is the engine's rule for a scaled heal (the effect's base points and die are ignored), reckoned in the act
         * from the client data: the scaled value `V` = the SpellScaling coefficient 0.752 times the level 85 value of the class's
         * scaling table (read from the table), `r` = the integer of `V` times the variance 0.173 and the roll `irand(-r, r) / 2`,
         * so the base runs from `V - r / 2` to `V + r / 2`; the spell power term is the effect's coefficient 0.076 times his read
         * healing power, as an integer; the sum goes through his healing-done percents (the product of his
         * SPELL_AURA_MOD_HEALING_DONE_PERCENT auras) and the percent his spell modifiers make of 100 for 73921 (both 1 and 100
         * on this stage), and the split's share (1 for three and six allies, 6 / 7 for seven) is the wanted rule itself, typed
         * here as 6 / n. A heal that did not crit lies within that band with three points of slack for the float rounding.
         *
         * `healingRain`: `healingRain=first=<ticks of friends 1 to 7>,second=<...>,third=<...>,healed=<friends healed in step
         * 2>,darkglow=<1 when both auras stood after the put>`. OK when each friend inside an area takes six heals (73920 ticks
         * at the apply, Ex5 0x200, and every 2 s to its 10 s) and each friend outside none, Darkglow and Healing Rain's aura
         * stand together, and each heal of 73921 that did not crit lies in its step's band. If a spawn fails the line reads BUG
         * (staging). The master has no row on 73920's tick, and its icon rule takes the caster aura off for Darkglow: BUG at
         * `first=0/0/0/0/0/0/0` before the world's rows; at world 036 the master heals each of seven in full: its ticks stand
         * and its step-2 amounts lie above the 6 / 7 band, so the line is BUG with the right counts and `rangeOk` false. The
         * head is OK.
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
                return { Wait(kRainMs), Wait(kRainMs), Wait(kRainMs) };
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
                KeepBand(*p, reads);
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                p->Casting().RemoveSpellCooldown(kHealingRain, true);
                std::pair<float, float> const point = PointOf(k);
                float const x = P0.x + point.first;
                float const y = P0.y + point.second;
                static char const* const names[kSteps] = { "first", "second", "third" };
                m_rec.Note(std::string("he casts Healing Rain at the ") + names[k] + " point");
                p->CastSpell(x, y, Ground(x, y, P0.z), kHealingRain, true);
                if (k == 0)
                {
                    bool const rainBefore = p->Auras().HasAura(kHealingRain);
                    PutAura(p, kDarkglow, p);
                    reads["darkglow"] = rainBefore && p->Auras().HasAura(kHealingRain) && p->Auras().HasAura(kDarkglow) ? 1 : 0;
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
                std::vector<Heal> const logs = HealLogs(m_rec.Packets(), st.player.GetRawValue());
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
                            // the whole tick's band times the share the step's count of allies leaves each (6 / n past six)
                            double const share = Share(logs[h].step);
                            int64 const stepLow = int64(double(low) * share);
                            int64 const stepHigh = int64(double(high) * share);
                            rangeOk = rangeOk && logs[h].amount + kSlack >= stepLow && logs[h].amount <= stepHigh + kSlack;
                        }
                        amounts += (amounts.empty() ? "" : ",") + U(uint32(i + 1)) + "@" + U(logs[h].step + 1) + "=" + std::to_string(logs[h].amount);
                    }
                }
                std::string counts[kSteps];
                bool stepOk[kSteps] = { true, true, true };
                uint32 healed = 0;
                for (uint32 s = 0; s < kSteps; ++s)
                {
                    for (size_t i = 0; i < kFriends; ++i)
                    {
                        counts[s] += (i ? "/" : "") + U(ticks[s][i]);
                        stepOk[s] = stepOk[s] && ticks[s][i] == (i < Inside(s) ? kTicks : 0u);   // a positive spell cannot miss
                        if (s == 1)
                        {
                            healed += ticks[s][i] > 0 ? 1 : 0;
                        }
                    }
                }
                bool const darkglow = Kept(st, 0, "darkglow") == 1;
                bool const ok = stepOk[0] && stepOk[1] && stepOk[2] && darkglow && rangeOk;
                std::string const line = "first=" + counts[0] + ",second=" + counts[1] + ",third=" + counts[2] + ",healed=" + U(healed) + ",darkglow=" + U(darkglow ? 1 : 0);
                std::string const detail =
                    "Healing Rain (73920), cast at a point with friends 1 to 3 within 5 yards of it and 4 to 7 13.6 yards or more from it, heals each "
                    "of the three " + U(kTicks) + " times (its tick at the apply and one every 2 s to its 10 s) and the four outside never (" +
                    (stepOk[0] ? "so it did" : "it did not") + "); Darkglow (75173), put on him after that cast, stood beside Healing Rain's aura: " +
                    (darkglow ? "yes" : "no") + "; cast at a second point 9 yards east with all seven within 7 yards of it, it heals each " + U(kTicks) +
                    " times (" + (stepOk[1] ? "so it did" : "it did not") + ", " + U(healed) + " healed), each for 6 / 7 of the whole tick; cast at a third "
                    "point 5 yards east of the first, with friends 1 to 6 within 9 yards and friend 7 at 11, it heals the six " + U(kTicks) + " times and the "
                    "seventh never (" + (stepOk[2] ? "so it did" : "it did not") + "), each for the whole tick; each heal that did not crit lay in its "
                    "step's band, the whole tick " + std::to_string(low) + " to " + std::to_string(high) + " (" + (rangeOk ? "all did" : "not all did") +
                    "); the heals by friend and step: " + (amounts.empty() ? std::string("none") : amounts);
                return line + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kHealingRain = 73920;
            static constexpr uint32 kHeal = 73921;
            static constexpr uint32 kDarkglow = 75173;
            static constexpr uint32 kRainMs = 12500;
            static constexpr uint32 kSteps = 3;
            static constexpr uint32 kTicks = 6;                    ///< 73920's tick at the apply (Ex5 0x200) and every 2 s to its 10 s: six
            static constexpr uint32 kFriendLevel = 85;
            static constexpr size_t kFriends = 7;                  ///< the harness's eight player guids, his the first
            static constexpr int64 kSlack = 3;
            /// Healing Rain's cap (73920, effect 0): the most allies healed in full, as the client's text names it ("beyond 6").
            static constexpr int64 kCap = 6;

            /// The two numbers of the SpellScaling class for 73921's effect 0 that the client data holds and the engine's rule
            /// reads: the class (7, the shaman's row of the scaling table).
            static constexpr uint32 kScalingClass = 7;

            /// The points the areas are cast at, in yards from him (east, north).
            static constexpr std::pair<float, float> kFirstPoint = { 0.0f, 20.0f };
            static constexpr std::pair<float, float> kSecondPoint = { 9.0f, 20.0f };
            static constexpr std::pair<float, float> kThirdPoint = { 5.0f, 20.0f };

            static std::pair<float, float> PointOf(uint32 k)
            {
                return k == 0 ? kFirstPoint : (k == 1 ? kSecondPoint : kThirdPoint);
            }

            /// How many of the friends, from the first, stand inside the area of step k: 3 for the first point, 7 for the
            /// second, 6 for the third.
            static size_t Inside(uint32 k)
            {
                return k == 0 ? 3 : (k == 1 ? 7 : 6);
            }

            /// The share of the whole tick each ally takes in step k: 1 for up to six allies, 6 / n for n allies past six.
            static double Share(uint32 k)
            {
                size_t const n = Inside(k);
                return int64(n) <= kCap ? 1.0 : double(kCap) / double(n);
            }

            /// Where friend `i` stands, in yards from him (east, north): friends 1 to 3 within 5 yards of all three points (3 to 5
            /// from the first, 6 to 7 from the second, 2 to 3.6 from the third); friends 4 to 7 13.6 yards or more from the first
            /// point (14, 13.6, 13.6 and 16: outside its 10), within 7 yards of the second (5, 5.7, 5.7 and 7); from the third
            /// friends 4 to 6 are 9, 8.9 and 8.9 yards (inside its 10) and friend 7 is 11 (outside). He stands 20, 22 and 21
            /// yards from the three points.
            static std::pair<float, float> Spot(size_t i)
            {
                static float const spots[kFriends][2] = { { 3.0f, 20.0f }, { 3.0f, 23.0f }, { 3.0f, 17.0f },
                                                          { 14.0f, 20.0f }, { 13.0f, 24.0f }, { 13.0f, 16.0f }, { 16.0f, 20.0f } };
                return std::make_pair(spots[i][0], spots[i][1]);
            }

            std::vector<ObjectGuid> m_friends;

            /// The band of one heal of 73921 that did not crit and was not split, as the engine's rule for a scaled effect gives it
            /// from the client data in the act: kept as `low` and `high`, with the terms (`scaled`, `roll`, `power`, `share`, the
            /// done percents' thousandths) beside it. 0 for a term the data does not give.
            void KeepBand(Player& p, std::map<std::string, int64>& reads)
            {
                SpellEntry const* heal = sSpellStore.LookupEntry(kHeal);
                SpellScalingEntry const* scaling = heal ? heal->GetSpellScaling() : NULL;
                SpellEffectEntry const* effect = heal ? heal->GetSpellEffect(EFFECT_INDEX_0) : NULL;
                GtSpellScalingEntry const* gt = scaling && int32(scaling->Class) > 0
                    ? sGtSpellScalingStore.LookupEntry((uint32(scaling->Class) - 1) * GT_MAX_LEVEL + p.getLevel() - 1) : NULL;
                reads["low"] = 0;
                reads["high"] = 0;
                if (!effect || !gt || int32(scaling->Class) != int32(kScalingClass))
                {
                    m_rec.Note("the heal's scaling or its table row is not in the data");
                    return;
                }
                float const scale = gt->value;
                int32 const scaled = int32(scaling->Coefficient[0] * scale);
                int32 const roll = int32(scaling->Coefficient[0] * scale * scaling->Variance[0]);
                int32 const power = p.Combat().SpellBaseHealingBonusDone(SPELL_SCHOOL_MASK_NATURE);
                int32 const share = int32(float(power) * effect->EffectBonusCoefficient);
                float done = 1.0f;
                UnitAuras::AuraList const& percents = p.Auras().GetAurasByType(SPELL_AURA_MOD_HEALING_DONE_PERCENT);
                for (UnitAuras::AuraList::const_iterator i = percents.begin(); i != percents.end(); ++i)
                {
                    done *= (100.0f + float((*i)->GetModifier()->m_amount)) / 100.0f;
                }
                float modified = 100.0f;
                if (SpellModMgr* mods = p.GetSpellMods())
                {
                    mods->ApplySpellMod(kHeal, SPELLMOD_DAMAGE, modified);
                }
                int32 const baseLow = scaled + (-roll) / 2;
                int32 const baseHigh = scaled + roll / 2;
                reads["scaled"] = scaled;
                reads["roll"] = roll;
                reads["power"] = power;
                reads["share"] = share;
                reads["doneThousandths"] = int64(std::lround(done * 1000.0f));
                reads["modPercent"] = int64(std::lround(modified));
                reads["low"] = int64(float(baseLow + share) * done * modified / 100.0f);
                reads["high"] = int64(float(baseHigh + share) * done * modified / 100.0f);
                m_rec.Note("his healing power " + std::to_string(power) + "; the scaled value " + std::to_string(scaled) + " (the class table's " +
                           std::to_string(int64(std::lround(scale * 10000.0f))) + " ten-thousandths times the coefficient), its roll " + std::to_string(roll) +
                           ", the spell power term " + std::to_string(share) + " (coefficient " + std::to_string(int64(std::lround(effect->EffectBonusCoefficient * 1000.0f))) +
                           " thousandths), his done percents " + std::to_string(reads["doneThousandths"]) + " thousandths, the modifiers' " +
                           std::to_string(reads["modPercent"]) + " percent; the whole tick's band " + std::to_string(reads["low"]) + " to " + std::to_string(reads["high"]));
            }
        };

        /**
         * S3027 `shaman-healing-rain-sight`: the shaman of S1662 on the plain, a pole beside him (the one of the Ring of
         * Frost scenario), and one friend, a level 85 human mage at half health, behind the pole from him. One step of
         * 12.5 s: Healing Rain cast at the friend's place, triggered.
         *
         * `rainsight`: `rainsight=sight=<he sees the friend>/<the rain's point sees him>,heals=<the friend's heals>`. OK at
         * `sight=0/1,heals=6`: the heal is seen from the rain, not from the shaman (era wiki, October 2011: "regardless of
         * line of sight or distance to the casting shaman"). BUG `sight=0/1,heals=0`.
         */
        class ShamanHealingRainSight : public ShamanProofScenario
        {
        public:
            ShamanHealingRainSight() : ShamanProofScenario("shaman-healing-rain-sight", 3027, "rainsight") {}

        protected:
            std::vector<uint32> Spells() const override { return { 73920 }; }
            bool Heals() const override { return true; }

            void AfterStage(Player& p) override
            {
                ShamanProofScenario::AfterStage(p);
                m_friend = ObjectGuid();
                float x = 0.0f;
                float y = 0.0f;
                Behind(x, y);
                Load(x, y);
                if (Player* mage = SpawnPlayer(x, y, Ground(x, y, P0.z), PlayerFacing(), CLASS_MAGE))
                {
                    mage->SetLevel(85);
                    mage->InitStatsForLevel(true);
                    mage->SetHealth(mage->GetMaxHealth() / 2);
                    m_friend = mage->GetObjectGuid();
                }
            }

            std::vector<Step> Steps() const override { return { Wait(kRainMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = PrintsFor({});
                prints.insert(prints.end(), HealingRainPrints().begin(), HealingRainPrints().end());
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                Player* mage = m_friend ? sPlayerRegistry.Find(m_friend) : NULL;
                if (k != 0 || !mage)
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
                float const x = mage->Where().X();
                float const y = mage->Where().Y();
                float const z = mage->Where().Z();
                reads["casterSees"] = HasLineOfSight(*mage, *p) ? 1 : 0;
                reads["pointSees"] = HasLineOfSight(*mage, Geometry::Vector3(x, y, z)) ? 1 : 0;
                mage->SetHealth(mage->GetMaxHealth() / 2);
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                p->CastSpell(x, y, z, 73920, true);
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, 1) || !m_friend)
                {
                    return "BUG(staging: the step did not run, or the friend was not spawned)";
                }
                uint32 heals = 0;
                std::vector<Heal> const logs = HealLogs(m_rec.Packets(), st.player.GetRawValue());
                for (size_t h = 0; h < logs.size(); ++h)
                {
                    heals += logs[h].target == m_friend.GetRawValue() ? 1 : 0;
                }
                int64 const casterSees = Kept(st, 0, "casterSees");
                int64 const pointSees = Kept(st, 0, "pointSees");
                std::string const value = "sight=" + std::to_string(casterSees) + "/" + std::to_string(pointSees) + ",heals=" + U(heals);
                bool const ok = casterSees == 0 && pointSees == 1 && heals == 6;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "a friend in Healing Rain but behind a pole from the shaman takes all six heals)";
            }

        private:
            static constexpr uint32 kRainMs = 12500;
            static constexpr float kPoleX = -3112.07f;              ///< the axis of a pole on the plain
            static constexpr float kPoleY = -234.49f;
            static constexpr float kBehindYards = 3.0f;             ///< the friend's yards beyond the pole's axis

            /// The point kBehindYards beyond the pole's axis on the line from him.
            static void Behind(float& x, float& y)
            {
                float const dx = kPoleX - P0.x;
                float const dy = kPoleY - P0.y;
                float const length = std::sqrt(dx * dx + dy * dy);
                x = kPoleX + kBehindYards * dx / length;
                y = kPoleY + kBehindYards * dy / length;
            }

            ObjectGuid m_friend;
        };

        /**
         * S3023 `shaman-healing-rain-newest`: two Healing Rain (73920) grounds standing at once, as after a cooldown reset.
         * The shaman of S1662 and two friends, level 85 mages: one at the first point, one at the second, 25 yards apart, each
         * at half health. Steps: the first cast at the first point (triggered); a second later, his cooldown removed by call,
         * the second cast at the second point; 12 s more.
         *
         * `rainground`: `rainground=old=<heals of the first friend after the second cast>,new=<heals of the second>`. OK at
         * `old=0` and `new` 5 or more (the recast keeps the tick's phase): the ticks go to the newest ground. The base ticks
         * at the older ground while it stands, `old=5,new=0` (BUG).
         */
        class ShamanHealingRainNewest : public ShamanProofScenario
        {
        public:
            ShamanHealingRainNewest() : ShamanProofScenario("shaman-healing-rain-newest", 3023, "rainground") {}

        protected:
            std::vector<uint32> Spells() const override { return { 73920 }; }
            bool Heals() const override { return true; }

            void AfterStage(Player& p) override
            {
                ShamanProofScenario::AfterStage(p);
                m_friends.clear();
                for (size_t i = 0; i < 2; ++i)
                {
                    float const x = P0.x + float(i) * kApart;
                    float const y = P0.y + kAhead;
                    Load(x, y);
                    if (Player* mage = SpawnPlayer(x, y, Ground(x, y, P0.z), PlayerFacing(), CLASS_MAGE))
                    {
                        mage->SetLevel(85);
                        mage->InitStatsForLevel(true);
                        mage->SetHealth(mage->GetMaxHealth() / 2);
                        m_friends.push_back(mage->GetObjectGuid());
                    }
                }
                m_rec.Note(U(uint32(m_friends.size())) + " of 2 friends spawned");
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(1000), Wait(12500) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = PrintsFor({});
                prints.insert(prints.end(), HealingRainPrints().begin(), HealingRainPrints().end());
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= 2)
                {
                    return;
                }
                if (atRead)
                {
                    st.seen[k].reads["read"] = 1;
                    return;
                }
                st.seen[k].reads["ran"] = 1;
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                p->Casting().RemoveSpellCooldown(73920, true);
                float const x = P0.x + float(k) * kApart;
                float const y = P0.y + kAhead;
                p->CastSpell(x, y, Ground(x, y, P0.z), 73920, true);
                m_rec.Note(std::string("he casts Healing Rain at the ") + (k ? "second" : "first") + " point");
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, 2) || m_friends.size() != 2)
                {
                    return "BUG(staging: the steps did not all run, or the friends were not all spawned)";
                }
                uint32 heals[2] = {};
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    unsigned int number = 0;
                    Trace::SpellHealLog log;
                    if (packets[i].opcode == SMSG_SPELLHEALLOG && !packets[i].payload.empty() &&
                        sscanf(packets[i].window.c_str(), "step%u", &number) == 1 && number == 2 &&
                        Trace::ReadSpellHealLog(&packets[i].payload[0], packets[i].payload.size(), log) && log.spell == 73921)
                    {
                        for (size_t f = 0; f < 2; ++f)
                        {
                            heals[f] += log.target == m_friends[f].GetRawValue() ? 1 : 0;
                        }
                    }
                }
                std::string const value = "rainground=old=" + U(heals[0]) + ",new=" + U(heals[1]);
                bool const ok = heals[0] == 0 && heals[1] >= 5;
                std::string const detail = "with two Healing Rain grounds standing, the ticks heal at the newest";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr float kApart = 25.0f;
            static constexpr float kAhead = 20.0f;

            std::vector<ObjectGuid> m_friends;
        };
    }

    void RegisterShamanHealingRainScenarios(Runner& r)
    {
        r.Register(new ShamanHealingRain());
        r.Register(new ShamanHealingRainNewest());
        r.Register(new ShamanHealingRainSight());
    }
}
