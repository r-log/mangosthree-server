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

#include "StagedWarlockScenario.h"

#include <cstdio>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarlockShards.cpp
 * @brief The warlock's Soul Shard scenarios, orders 1300 and 1301: the shards Soul Harvest gives over its channel, and
 * the shards (and the glyph's mana) a kill under Drain Soul or within Shadowburn's five seconds gives.
 */

namespace Harness
{
    namespace
    {
        /**
         * What the two scenarios share: the Soul Shard spells' fingerprints and the reads of the shards. Each scenario
         * is a level 85 human warlock (StagedWarlockScenario) whose spell crit is taken to none by Increased Critical
         * Spell (23434) at -100, so no heal tick or hit crits.
         */
        class WarlockShardsScenario : public StagedWarlockScenario
        {
        public:
            WarlockShardsScenario(char const* name, int order) : StagedWarlockScenario(name, order, "shards") {}

        protected:
            std::vector<SpellPrint> Prints() const override
            {
                return {
                    // 79268: 72 fields, fnv eaefceaf
                    { 79268, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 226 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 20 }, { "eff1.EffectAuraPeriod", 1000 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
                    // 101976: 49 fields, fnv 29512ecd
                    { 101976, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 226 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 20 }, { "eff1.EffectAuraPeriod", 1000 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 101977: 26 fields, fnv ff3627c2
                    { 101977, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 1120: 49 fields, fnv 5d0fcd98
                    { 1120, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1052870967 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 25 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
                    // 79264: 26 fields, fnv a4190f4c
                    { 79264, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 58070: 26 fields, fnv 5e749bc5
                    { 58070, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 12 }, { "eff0.EffectSpellClassMask.Flags", 8 }, { "eff0.EffectSpellClassMask.Flags2", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 58068: 26 fields, fnv e2f36d6f
                    { 58068, { { "eff0.present", 1 }, { "eff0.Effect", 137 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 17877: 49 fields, fnv 57f634b6
                    { 17877, { { "eff0.present", 1 }, { "eff0.Effect", 64 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 29341 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1065822978 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1067030938 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 29341: 26 fields, fnv 7ffdbc53
                    { 29341, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 95810: 26 fields, fnv a4190f4c
                    { 95810, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 23434: 26 fields, fnv 6bb46cc2
                    { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 13843: 49 fields, fnv c66a1548
                    { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                };
            }

            /// No cast crits: his spell crit goes to none by Increased Critical Spell (23434) at -100.
            int32 NonCritAuraPoints() const override { return -kCritAuraPoints; }

            /// What ReadOwn kept of step k under `name`; -2 when the step was not read.
            static int64 Kept(St const& st, uint32 k, char const* name)
            {
                if (k >= st.seen.size())
                {
                    return -2;
                }
                std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
                return i == st.seen[k].reads.end() ? -2 : i->second;
            }

            /// The value of effect `index` of `spell` in the client's data; 0 when the store lacks the spell.
            static int32 DataValue(uint32 spell, SpellEffectIndex index)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                return info ? info->CalculateSimpleValue(index) : 0;
            }

            /// `amounts` ("1+1+1") with "none" for an empty one.
            static std::string OrNone(std::string const& amounts)
            {
                return amounts.empty() ? std::string("none") : amounts;
            }

            /// `shard` shards as the energize logs of `amounts` joined by `+` would show them: `count` logs of `shard`.
            static std::string Repeated(int32 shard, uint32 count)
            {
                std::string out;
                for (uint32 i = 0; i < count; ++i)
                {
                    out += (i ? "+" : "") + U(uint32(shard));
                }
                return out;
            }

            static constexpr uint32 kShardItem = 6265;      ///< the 3.3.5 Soul Shard item, which no 4.3.4 kill makes
        };

        /**
         * S1300 `warlock-soul-harvest`: Soul Harvest (79268) by a level 85 human warlock with no talents, his Soul
         * Shards at 0 and his health at half by call, out of combat. The spell is a channel of 9 s with a dummy tick
         * and a health tick (5% of his maximum) every second; it is cast at the next update, so the step is read at
         * 10 s, after the channel's end. Its text: "regenerating $o2% health and ${$101977m1*3} soul shards over $d".
         * Steps: 1. Soul Harvest, read kReadMs after it, past its ninth tick.
         *
         * `shards`: `shards=<his Soul Shards before the cast>><at the read>,energize=<the amounts of the 101977
         * SMSG_SPELLENERGIZELOG packets in the step's windows, joined by +>,heal=<health ticks of 79268 in the
         * windows> ticks +<the sum of their amounts as a whole percent of his maximum health>%`. OK at 0>3, three logs of
         * the energize's own value (1+1+1) and nine health ticks of 5% each, +45%; the master's tick heals as well
         * and gives no shard (BUG at 0>0 and none).
         */
        class WarlockSoulHarvest : public WarlockShardsScenario
        {
        public:
            WarlockSoulHarvest() : WarlockShardsScenario("warlock-soul-harvest", 1300) {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return std::vector<std::pair<uint32, uint32> >();
            }
            std::vector<uint32> Spells() const override { return { kSoulHarvest }; }
            bool Heals() const override { return true; }
            uint32 CastReadMs() const override { return kReadMs; }

            void AfterStage(Player& p) override
            {
                StageShards(p, 0);
                p.SetHealth(p.GetMaxHealth() / 2);
                m_rec.Note("his shards " + U(Shards(p)) + " of " + U(p.GetMaxPower(POWER_SOUL_SHARDS)) + " and his health " +
                           U(p.GetHealth()) + " of " + U(p.GetMaxHealth()) + " set by call");
            }

            std::vector<Step> Steps() const override
            {
                return { AuraCast(kSoulHarvest, kStepMs) };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*target*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (!atRead)
                {
                    reads["ran"] = 1;
                    reads["shardsBefore"] = Shards(*p);
                    reads["healthBefore"] = p->GetHealth();
                    reads["maxHealth"] = p->GetMaxHealth();
                    m_rec.Note("his shards " + U(Shards(*p)) + ", his health " + U(p->GetHealth()) + " of " + U(p->GetMaxHealth()) +
                               "; in combat: " + (p->IsInCombat() ? "yes" : "no"));
                    return;
                }
                reads["read"] = 1;
                reads["shardsAfter"] = Shards(*p);
                reads["healthAfter"] = p->GetHealth();
                m_rec.Note("his shards " + U(Shards(*p)) + ", his health " + U(p->GetHealth()) + " of " + U(p->GetMaxHealth()) +
                           "; his channel spell field " + U(p->GetUInt32Value(UNIT_CHANNEL_SPELL)));
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                const bool read = Kept(st, kCast, "ran") == 1 && Kept(st, kCast, "read") == 1;
                const int64 before = Kept(st, kCast, "shardsBefore");
                const int64 after = Kept(st, kCast, "shardsAfter");
                const int64 maxHealth = Kept(st, kCast, "maxHealth");

                // The energize logs of the shard in the step's windows: each of its own value, one for each third tick.
                const std::string energize = EnergizeAmounts(kCast, kShard);
                const int32 shardValue = DataValue(kShard, EFFECT_INDEX_0);
                const std::string wantEnergize = Repeated(shardValue, kShards);

                // The health ticks: the percent of his maximum health the data holds, nine of them, 45% in all.
                const std::vector<uint32> ticks = TickAmounts(kCast, kSoulHarvest);
                const uint32 percent = uint32(DataValue(kSoulHarvest, EFFECT_INDEX_1));
                uint64 sum = 0;
                bool exact = maxHealth > 0;
                for (uint32 tick : ticks)
                {
                    sum += tick;
                    exact = exact && tick == uint32(maxHealth) * percent / 100;
                }
                // their sum as a whole percent of his maximum health (each tick is cut to a whole number)
                const uint64 healed = maxHealth > 0 ? (sum * 100 + uint64(maxHealth) / 2) / uint64(maxHealth) : 0;

                const bool ok = read && before == 0 && after == int64(kShards) && energize == wantEnergize &&
                                ticks.size() == kTicks && exact && healed == uint64(kTicks) * percent;
                const std::string value = "shards=" + (read ? U(uint64(before)) + ">" + U(uint64(after)) : std::string("unread")) +
                                          ",energize=" + OrNone(energize) + ",heal=" + U(uint32(ticks.size())) + " ticks +" +
                                          U(healed) + "%";
                const std::string detail = U(kShard) + " once on the third, sixth and ninth tick of the dummy effect (" +
                                           OrNone(wantEnergize) + "), his shards 0 to " + U(uint32(kShards)) + " at the read, and " +
                                           U(uint32(kTicks)) + " health ticks of " + U(percent) + "% of his maximum health";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kSoulHarvest = 79268;
            static constexpr uint32 kShard = 101977;
            static constexpr uint32 kShards = 3;            ///< the shards a channel gives: "3 soul shards over 9 sec"
            static constexpr uint32 kTicks = 9;             ///< its ticks: 9 s at one a second
            static constexpr uint32 kReadMs = 10000;
            static constexpr uint32 kStepMs = 11000;
            static constexpr size_t kSteps = 1;
            static constexpr uint32 kCast = 0;
        };

        /**
         * S1301 `warlock-shard-kills`: a level 85 human warlock with Bane (Destruction as his primary tree), Drain Soul
         * (1120), Shadowburn (17877) and Glyph of Drain Soul (58070), spell power 3000, Precision (13843) so no cast
         * misses; three Camels (level 85, which yield experience to him) in a line across his front, ten yards ahead
         * and 15 yards apart. His shards are 0 by call. The Camels' health is set by call to what each step needs:
         * Camel A to 1% (kKillPct), which a tick of Drain Soul kills; Camels B and C to 15% (kBurnPct), under the 20%
         * that Shadowburn is usable below and above its own hit. Each Camel's health is set 1 s before the hit that
         * puts it in combat; out of combat a Camel regains a third of its maximum every 2 s from 200 ms after its
         * spawn, and no regeneration falls inside those windows (0.3-1.35 s, 12.3-13.3 s, 18.8-19.8 s).
         * Steps:
         *  1. Camel A at 1% of its health;
         *  2. Drain Soul at Camel A, his mana set to half by call right after the cast: the Camel dies under the
         *     channel, at the first tick (about 3 s) or the next;
         *  3. a wait, long after: his shards are read and set to 0 by call;
         *  4. Camel B at 15%;
         *  5. Shadowburn at Camel B (a hit under the Camel's health): its marker (29341) is on the Camel at the read;
         *  6. the Camel's health dealt to it by him as plain damage, 4.5 s after the cast, inside the marker's 5 s;
         *  7. Camel C at 15%, his shards set to 0 by call;
         *  8. Shadowburn at Camel C, its cooldown taken off him by call first: the Camel lives, and the marker runs
         *     out 5 s after the cast;
         *  9. Camel C at 100% of its health;
         * 10. Drain Soul at Camel C: the full channel of 15 s, which kills nothing;
         * 11. a wait after the channel's end.
         *
         * `shards`: `shards=<his shards read at step 3's act (after Camel A's death), at step 6's read (after Camel B's
         * death), at step 9's act (after Camel C's marker ran out) and at step 11's read (after the full channel)>,
         * mana=<the glyph's 58068 energize in step 2's windows: +10% when it is the data's percent of his maximum mana,
         * else its amount, none for no log>,items=<the 6265 items in his bags at step 11's read>`. OK at 3/3/0/0, +10%
         * and 0 with each of the grants in its own step (79264 once in step 2's windows, 95810 once in step 6's), none
         * in the windows of steps 8 and 10, the Camels' state as above (A and B dead; C alive, its marker gone at step
         * 9's act, its Drain Soul gone at step 11's read). The master gives no shard and no mana (BUG at 0/0/0/0 and
         * none); any item 6265 its 10% roll makes is counted in `items`, not judged there.
         */
        class WarlockShardKills : public WarlockShardsScenario
        {
        public:
            WarlockShardKills() : WarlockShardsScenario("warlock-shard-kills", 1301) {}

        protected:
            /// Bane's first rank (talent 10938, rank index 0): Destruction his primary tree. No holder of the tree's
            /// spells carries proc flags (the data holds none for Bane, Conflagrate or Cataclysm).
            std::vector<std::pair<uint32, uint32> > Talents() const override { return { { kBaneTalent, 0 } }; }
            std::vector<uint32> Spells() const override { return { kDrainSoul, kShadowburn }; }
            std::vector<uint32> Glyphs() const override { return { kGlyphOfDrainSoul }; }
            int32 SpellPower() const override { return kSpellPower; }
            uint32 CasterAura() const override { return kPrecision; }
            uint32 CastReadMs() const override { return kReadMs; }
            uint32 TargetCount() const override { return 3; }

            void AfterStage(Player& p) override
            {
                StageShards(p, 0);
                m_rec.Note("his shards " + U(Shards(p)) + " of " + U(p.GetMaxPower(POWER_SOUL_SHARDS)) + " set by call; mana " +
                           U(p.GetPower(POWER_MANA)) + " of " + U(p.GetMaxPower(POWER_MANA)));
            }

            std::vector<Step> Steps() const override
            {
                Step healthA = TargetHealth(kKillPct, kSetupMs);
                Step drainA = AuraCastAt(kDrainSoul, kCamelA, kDrainMs);
                drainA.killing = true;
                Step afterA = Wait(kSetupMs);
                afterA.target = kCamelA;
                Step healthB = TargetHealth(kBurnPct, kSetupMs);
                healthB.target = kCamelB;
                Step burnB = Cast(kShadowburn, false);
                burnB.target = kCamelB;
                burnB.everyMs = kBeforeMarkerEndMs;
                Step killB = Kill(kSetupMs);
                killB.target = kCamelB;
                Step healthC = TargetHealth(kBurnPct, kSetupMs);
                healthC.target = kCamelC;
                Step burnC = Cast(kShadowburn, false);
                burnC.target = kCamelC;
                burnC.clearCooldown = true;
                burnC.everyMs = kPastMarkerEndMs;
                Step fullC = TargetHealth(100, kSetupMs);
                fullC.target = kCamelC;
                Step drainC = AuraCastAt(kDrainSoul, kCamelC, kChannelMs);
                Step end = Wait(kSetupMs);
                end.target = kCamelC;
                return { healthA, drainA, afterA, healthB, burnB, killB, healthC, burnC, fullC, drainC, end };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                const int64 items = p->GetInventoryMgr().GetItemCount(kShardItem);
                if (!atRead)
                {
                    // right after the step acts: what the step before it left, then what the step sets by call
                    reads["ran"] = 1;
                    reads["shards"] = Shards(*p);
                    reads["dead"] = target && !target->IsAlive() ? 1 : 0;
                    reads["marker"] = target && target->HasAura(kMarker) ? 1 : 0;
                    reads["items"] = items;
                    m_rec.Note("his shards " + U(Shards(*p)) + ", his 6265 items " + U(uint64(items)) + "; the Camel " +
                               (target && target->IsAlive() ? "alive" : "dead") + ", its marker " +
                               (target && target->HasAura(kMarker) ? "on" : "off"));
                    if (k == kDrainA)
                    {
                        reads["maxMana"] = p->GetMaxPower(POWER_MANA);
                        p->SetPower(POWER_MANA, int32(p->GetMaxPower(POWER_MANA) / 2));
                        m_rec.Note("his mana set to half by call: " + U(p->GetPower(POWER_MANA)) + " of " + U(p->GetMaxPower(POWER_MANA)));
                    }
                    if (k == kAfterA || k == kHealthC)
                    {
                        StageShards(*p, 0);
                        m_rec.Note("his shards set to " + U(Shards(*p)) + " by call");
                    }
                    return;
                }
                reads["read"] = 1;
                reads["shardsRead"] = Shards(*p);
                reads["deadRead"] = target && !target->IsAlive() ? 1 : 0;
                reads["markerRead"] = target && target->HasAura(kMarker) ? 1 : 0;
                reads["channelRead"] = target && target->HasAura(kDrainSoul) ? 1 : 0;
                reads["itemsRead"] = items;
                m_rec.Note("his shards " + U(Shards(*p)) + ", his mana " + U(p->GetPower(POWER_MANA)) + ", his 6265 items " +
                           U(uint64(items)) + "; the Camel " + (target && target->IsAlive() ? "alive" : "dead") + ", its marker " +
                           (target && target->HasAura(kMarker) ? "on" : "off") + ", its Drain Soul " +
                           (target && target->HasAura(kDrainSoul) ? "on" : "off"));
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                // every step ran and was read: ReadOwn keeps "ran" right after a step acts and "read" at its read
                bool read = true;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    read = read && Kept(st, k, "ran") == 1 && Kept(st, k, "read") == 1;
                }

                const int64 afterA = Kept(st, kAfterA, "shards");
                const int64 afterB = Kept(st, kKillB, "shardsRead");
                const int64 afterC = Kept(st, kFullC, "shards");
                const int64 afterChannel = Kept(st, kEnd, "shardsRead");
                const int64 items = Kept(st, kEnd, "itemsRead");

                // The grants, by the energize logs in each step's windows (each spell is a triggered cast with no
                // visual, so it sends no SPELL_GO): 79264 once under Drain Soul, 95810 once at Shadowburn's kill.
                const std::string shardValue = U(uint32(DataValue(kDrainSoulShards, EFFECT_INDEX_0)));
                const std::string burnValue = U(uint32(DataValue(kBurnShards, EFFECT_INDEX_0)));
                const std::string drainGrant = EnergizeAmounts(kDrainA, kDrainSoulShards);
                const std::string drainOther = EnergizeAmounts(kDrainA, kBurnShards);
                const std::string burnGrant = EnergizeAmounts(kKillB, kBurnShards);
                const std::string burnOther = EnergizeAmounts(kKillB, kDrainSoulShards);
                std::string silent;
                for (uint32 k : { kBurnC, kFullC, kDrainC })
                {
                    silent += EnergizeAmounts(k, kDrainSoulShards) + EnergizeAmounts(k, kBurnShards) +
                              EnergizeAmounts(k, kGlyphMana);
                }

                // The glyph's mana: the data's percent of his maximum mana.
                const std::string mana = EnergizeAmounts(kDrainA, kGlyphMana);
                const int64 maxMana = Kept(st, kDrainA, "maxMana");
                const std::string wantMana = maxMana > 0 ? U(uint64(maxMana) * uint32(DataValue(kGlyphMana, EFFECT_INDEX_0)) / 100)
                                                         : std::string();
                const std::string manaText = mana.empty() ? std::string("none")
                                             : mana == wantMana ? "+" + U(uint32(DataValue(kGlyphMana, EFFECT_INDEX_0))) + "%"
                                                                : mana;

                const bool drainKill = Kept(st, kAfterA, "dead") == 1 && afterA == 3 && drainGrant == shardValue &&
                                       drainOther.empty() && mana == wantMana && !mana.empty();
                const bool burnKill = Kept(st, kBurnB, "markerRead") == 1 && Kept(st, kKillB, "deadRead") == 1 && afterB == 3 &&
                                      burnGrant == burnValue && burnOther.empty();
                const bool burnRanOut = Kept(st, kBurnC, "markerRead") == 1 && Kept(st, kBurnC, "deadRead") == 0 &&
                                        Kept(st, kFullC, "marker") == 0 && Kept(st, kFullC, "dead") == 0 && afterC == 0;
                const bool fullChannel = Kept(st, kDrainC, "channelRead") == 1 && Kept(st, kEnd, "channelRead") == 0 &&
                                         Kept(st, kEnd, "deadRead") == 0 && afterChannel == 0 && silent.empty();
                const bool ok = read && drainKill && burnKill && burnRanOut && fullChannel && items == 0;

                const std::string value = "shards=" + U(uint64(afterA)) + "/" + U(uint64(afterB)) + "/" + U(uint64(afterC)) + "/" +
                                          U(uint64(afterChannel)) + ",mana=" + manaText + ",items=" +
                                          (items >= 0 ? U(uint64(items)) : std::string("unread"));
                const std::string detail =
                    "shards after Camel A's death under Drain Soul (" + U(kDrainSoulShards) + " once, no " + U(kBurnShards) +
                    "), after Camel B's death within Shadowburn's 5 s (" + U(kBurnShards) + " once, no " + U(kDrainSoulShards) +
                    "), after Camel C's marker ran out and after Drain Soul's full channel at C (no grant in either); the glyph's " +
                    U(kGlyphMana) + " once, the data's percent of his maximum mana; no 6265 in his bags";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kBaneTalent = 10938;
            static constexpr uint32 kDrainSoul = 1120;
            static constexpr uint32 kShadowburn = 17877;
            static constexpr uint32 kMarker = 29341;
            static constexpr uint32 kDrainSoulShards = 79264;
            static constexpr uint32 kBurnShards = 95810;
            static constexpr uint32 kGlyphMana = 58068;
            static constexpr uint32 kGlyphOfDrainSoul = 478;    ///< GlyphProperties id of the glyph whose spell is 58070
            static constexpr uint32 kPrecision = 13843;
            static constexpr int32 kSpellPower = 3000;
            static constexpr uint32 kKillPct = 1;
            static constexpr uint32 kBurnPct = 15;
            static constexpr uint32 kCamelA = 0;
            static constexpr uint32 kCamelB = 1;
            static constexpr uint32 kCamelC = 2;
            static constexpr uint32 kReadMs = 4000;
            static constexpr uint32 kSetupMs = 1000;
            static constexpr uint32 kDrainMs = 10000;
            static constexpr uint32 kBeforeMarkerEndMs = 4500;
            static constexpr uint32 kPastMarkerEndMs = 6500;
            static constexpr uint32 kChannelMs = 16000;
            static constexpr size_t kSteps = 11;
            static constexpr uint32 kDrainA = 1;
            static constexpr uint32 kAfterA = 2;
            static constexpr uint32 kBurnB = 4;
            static constexpr uint32 kKillB = 5;
            static constexpr uint32 kHealthC = 6;
            static constexpr uint32 kBurnC = 7;
            static constexpr uint32 kFullC = 8;
            static constexpr uint32 kDrainC = 9;
            static constexpr uint32 kEnd = 10;
        };
    }

    void RegisterWarlockShardsScenarios(Runner& r)
    {
        r.Register(new WarlockSoulHarvest());
        r.Register(new WarlockShardKills());
    }
}
