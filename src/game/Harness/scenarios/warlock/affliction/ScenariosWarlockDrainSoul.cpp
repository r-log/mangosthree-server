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

#include "Harness/StagedWarlockScenario.h"
#include "Harness/scenarios/warlock/WarlockScenarioHelpers.h"
#include "entities/player/inventory/InventoryMgr.h"

#include <cstdio>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarlockDrainSoul.cpp
 * @brief Drain Soul's scenario: the Soul Shards a Drain Soul and a Shadowburn kill give at three Camels, with Glyph
 * of Drain Soul. Orders 1301 and 1372 (the haste tick count).
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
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
                    reads["marker"] = target && target->Auras().HasAura(kMarker) ? 1 : 0;
                    reads["items"] = items;
                    m_rec.Note("his shards " + U(Shards(*p)) + ", his 6265 items " + U(uint64(items)) + "; the Camel " +
                               (target && target->IsAlive() ? "alive" : "dead") + ", its marker " +
                               (target && target->Auras().HasAura(kMarker) ? "on" : "off"));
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
                reads["markerRead"] = target && target->Auras().HasAura(kMarker) ? 1 : 0;
                reads["channelRead"] = target && target->Auras().HasAura(kDrainSoul) ? 1 : 0;
                reads["itemsRead"] = items;
                m_rec.Note("his shards " + U(Shards(*p)) + ", his mana " + U(p->GetPower(POWER_MANA)) + ", his 6265 items " +
                           U(uint64(items)) + "; the Camel " + (target && target->IsAlive() ? "alive" : "dead") + ", its marker " +
                           (target && target->Auras().HasAura(kMarker) ? "on" : "off") + ", its Drain Soul " +
                           (target && target->Auras().HasAura(kDrainSoul) ? "on" : "off"));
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

        /**
         * S1372 `warlock-drain-haste`: Drain Soul (1120: 15,000 ms, a tick every 3,000 ms) and Drain Life (689: 3,000 ms, a
         * tick every 1,000 ms) at the Camel ten yards ahead, by a level 85 human warlock with no talents, spell power
         * 1000 and no crit (23434 at -100), once with no haste and once with 2178 haste rating put on him by call as an
         * item's rating is (CR_HASTE_MELEE, CR_HASTE_RANGED and CR_HASTE_SPELL: 2178 / 128.05716 rating a percent at level
         * 85, gtCombatRatings, is 17.0076 percent). His mana is set to its maximum before each cast; the Camel's health to
         * its maximum before each Drain Soul. A channel is cast at the next update and a step starts 300 ms after a
         * multiple of 2 s, so each step lasts a whole number of seconds. Steps, each a wait whose act is named:
         *  1. at 0.3 s: Drain Soul at the Camel with no haste; the step lasts 16 s;
         *  2. at 16.3 s: his health to half, then Drain Life; 4 s;
         *  3. at 20.3 s: the haste rating put on him, then Drain Soul again; 18 s;
         *  4. at 38.3 s: his health to half, then Drain Life under the haste; 4 s;
         *  5. at 42.3 s: the step marks the end.
         * The ticks are the periodic logs of the spell in the step's windows.
         *
         * `drainhaste`: `drainhaste=haste=<his haste in hundredths of a percent>,soul=<ticks at no haste>/<ticks hasted>,
         * life=<ticks at no haste>/<ticks hasted>`. OK at `soul=5/6,life=3/3` with the haste between 1695 and 1710
         * hundredths: Drain Soul's period is hasted and its duration is kept to whole hasted periods (Attr5 0x2000
         * "haste affects periodic", no Attr8 0x20000), 15,000 / 3,000 is 5 ticks and 15,000 / 2,564 rounds to 6 periods
         * (the issue's claim: "5 ticks below 10% haste, 6 at 17%, a measured test of 2011"; `SpellRules.cpp` HastedDuration
         * with `PeriodicTiming.cpp` HastedPeriod), while Drain Life's duration is the hasted one (Attr8 0x20000) and keeps its
         * three ticks (the claim: "Drain Life never does"; `SpellAuras.cpp` HastedPeriodAndDuration holds the unhasted tick
         * count). The master reads the same pipeline: the line is a proof of the head's count, the same on both trees.
         */
        class WarlockDrainHaste : public WarlockDotsScenario
        {
        public:
            WarlockDrainHaste() : WarlockDotsScenario("warlock-drain-haste", 1372, "drainhaste") {}

        protected:
            std::vector<uint32> Spells() const override { return { kDrainLife, kDrainSoul }; }
            int32 SpellPower() const override { return kSpellPower; }
            bool Heals() const override { return true; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kSoulMs), Wait(kLifeMs), Wait(kHastedSoulMs), Wait(kLifeMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return {
                    // 689: 49 fields, fnv 77210027
                    { 689, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1040455827 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 1120: 49 fields, fnv 5d0fcd98
                    { 1120, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1052870967 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 25 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
                    // 89653: 26 fields, fnv d429812f
                    { 89653, { { "eff0.present", 1 }, { "eff0.Effect", 136 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 8796093022208 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 13843: 49 fields, fnv c66a1548
                    { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 23434: 26 fields, fnv 6bb46cc2
                    { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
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
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                if (k == kHastedSoul)
                {
                    p->ApplyRatingMod(CR_HASTE_MELEE, kHasteRating, true);
                    p->ApplyRatingMod(CR_HASTE_RANGED, kHasteRating, true);
                    p->ApplyRatingMod(CR_HASTE_SPELL, kHasteRating, true);
                    float const castHaste = p->GetFloatValue(UNIT_MOD_CAST_HASTE);
                    reads["haste"] = castHaste > 0.0f ? int64((1.0 / double(castHaste) - 1.0) * 10000.0 + 0.5) : -1;
                    m_rec.Note("his haste rating " + U(uint32(kHasteRating)) + " put on him by call: cast haste " + std::to_string(castHaste) + ", " +
                               std::to_string(reads["haste"]) + " hundredths of a percent");
                }
                if (k == kSoul || k == kHastedSoul)
                {
                    camel->SetHealth(camel->GetMaxHealth());
                    reads["cast"] = int64(CastAsHandler(p, kDrainSoul, camel, uint8(k + 1)));
                    m_rec.Note("the Camel's health set to its maximum by call; he casts Drain Soul: cast " + U(uint32(reads["cast"])));
                }
                else if (k == kLife || k == kHastedLife)
                {
                    p->SetHealth(p->GetMaxHealth() / 2);
                    reads["cast"] = int64(CastAsHandler(p, kDrainLife, camel, uint8(k + 1)));
                    m_rec.Note("his health set to half by call; he casts Drain Life: cast " + U(uint32(reads["cast"])));
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                bool ran = true;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    ran = ran && Kept(st, k, "ran") == 1 && Kept(st, k, "read") == 1;
                }
                ran = ran && Kept(st, kSoul, "cast") == int64(kDrainSoul) && Kept(st, kHastedSoul, "cast") == int64(kDrainSoul) &&
                      Kept(st, kLife, "cast") == int64(kDrainLife) && Kept(st, kHastedLife, "cast") == int64(kDrainLife);
                uint32 const soul = uint32(TickAmounts(kSoul, kDrainSoul).size());
                uint32 const hastedSoul = uint32(TickAmounts(kHastedSoul, kDrainSoul).size());
                uint32 const life = uint32(TickAmounts(kLife, kDrainLife).size());
                uint32 const hastedLife = uint32(TickAmounts(kHastedLife, kDrainLife).size());
                int64 const haste = Kept(st, kHastedSoul, "haste");
                bool const hasted = haste >= 1695 && haste <= 1710;
                bool const ok = ran && hasted && soul == 5 && hastedSoul == 6 && life == 3 && hastedLife == 3;
                std::string const value = "drainhaste=haste=" + std::to_string(haste) + ",soul=" + U(soul) + "/" + U(hastedSoul) + ",life=" + U(life) + "/" + U(hastedLife);
                std::string const detail =
                    "Drain Soul (" + U(kDrainSoul) + ") ticks 5 times at no haste and 6 times at 17 percent haste (its period is hasted and its duration is whole "
                    "hasted periods: 15000 / 2564 rounds to 6), and Drain Life (" + U(kDrainLife) + ") keeps its 3 ticks, the haste shortening its duration and "
                    "its period together";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kDrainLife = 689;
            static constexpr uint32 kDrainSoul = 1120;
            static constexpr int32 kSpellPower = 1000;
            static constexpr int32 kHasteRating = 2178;         ///< 17.0076 percent at level 85: 2178 / 128.05716
            static constexpr uint32 kSoulMs = 16000;
            static constexpr uint32 kLifeMs = 4000;
            static constexpr uint32 kHastedSoulMs = 18000;      ///< the hasted channel is 15384 ms
            static constexpr uint32 kEndMs = 2000;
            static constexpr size_t kSteps = 5;
            static constexpr uint32 kSoul = 0;
            static constexpr uint32 kLife = 1;
            static constexpr uint32 kHastedSoul = 2;
            static constexpr uint32 kHastedLife = 3;
        };
    }

    void RegisterWarlockDrainSoulScenarios(Runner& r)
    {
        r.Register(new WarlockShardKills());
        r.Register(new WarlockDrainHaste());
    }
}
