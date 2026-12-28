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
#include "Harness/scenarios/warlock/WarlockSpecProofHelpers.h"

#include <cstdio>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarlockSeedOfCorruption.cpp
 * @brief Seed of Corruption's scenario: a Seed cast with Soulburn up and overwritten by the next Seed before any
 * detonation. Orders 1332 and 1436 (the threshold is flat).
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1332 `warlock-seed-overwritten`: a Seed of Corruption cast with Soulburn up and overwritten by his next Seed
         * (a plain one, with no Soulburn) before any detonation leaves the mark on him, and the detonation of the second
         * pays; then a plain Seed, with no mark, detonates and pays nothing. The same warlock and Camels as 1331. Steps,
         * each a wait whose act is named:
         *  1. at 0.3 s: Soulburn (3 shards to 2);                                                      the step lasts 1 s;
         *  2. at 1.3 s: the first Seed at A, Soulburn up;                                              the step lasts 3.2 s;
         *  3. at 4.5 s: the first Seed has landed (read), then the second Seed at A, with Soulburn gone; the step lasts 3.2 s;
         *  4. at 7.7 s: the second Seed has landed and replaced the first (its time left read, the mark still held, the
         *     shards still 2), then Shadow Bolt at A, A's health set to its maximum by call first;    the step lasts 4.5 s;
         *  5. at 12.2 s: the second Seed's detonation read (the mark gone, the shards, the Corruptions, the damage logs);
         *     then, as setup: his Corruption taken off A, B and C by call, his shards set to 2 by call, a third Seed at A,
         *     plain, no mark;                                                                           the step lasts 3.2 s;
         *  6. at 15.4 s: the third Seed has landed (read), then Shadow Bolt at A;                    the step lasts 4.5 s;
         *  7. at 19.9 s: the third Seed's detonation read, 1 s before the end.
         *
         * `seedoverwritten=first=<1 when he holds 93313>/<his shards>` at step 3's act, `second=<1 when he holds 93313>/<the
         * Seed's time left on A, to the nearest second>/<his shards>` at step 4's act, `after=<damage logs of 27285 in step
         * 4's windows>/<1 when he holds 93313>/<his shards>/<his Corruption on A, B, C>` at step 5's act and `plain=<damage
         * logs of 27285 in step 6's windows>/<1 when he holds 93313>/<his shards>/<his Corruption on A, B, C>` at step 7's
         * act. OK at `first=1/2,second=1/20/2,after=3/0/3/111,plain=3/0/2/000`: the replaced Seed paid nothing and left the
         * mark (the second Seed's time left is a fresh holder's: 18 s, plus the first Seed's time to its next tick, about
         * 2.7 s, that the engine carries into the new holder, less the 0.9 s or so since it landed, to the nearest second),
         * the second Seed's detonation gives the shard back and spreads the Corruption, and the third's, with no mark, pays
         * nothing (shards still 2 where they were set, no Corruption on any Camel). The master casts no 93313, so the second
         * detonation pays nothing: `first=0/2,second=0/20/2,after=3/0/2/000,plain=3/0/2/000` (BUG; the plain line is a proof
         * line that reads the same on both).
         */
        class WarlockSeedOverwritten : public WarlockSoulburnSeedScenario
        {
        public:
            WarlockSeedOverwritten() : WarlockSoulburnSeedScenario("warlock-seed-overwritten", 1332, "overwritten") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kSoulburnMs), Wait(kFirstMs), Wait(kSecondMs), Wait(kBoltMs), Wait(kThirdMs), Wait(kPlainBoltMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override { return SeedPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    return;
                }
                reads["ran"] = 1;
                ObjectGuid const own = p->GetObjectGuid();
                if (k == kSoulburnStep)
                {
                    reads["cast"] = Cast(p, kSoulburn, p, k);
                    m_rec.Note("he casts Soulburn: cast " + U(uint32(reads["cast"])));
                }
                else if (k == kFirstStep)
                {
                    KeepState(st, k, "pre.", p);
                    reads["cast"] = Cast(p, kSeed, camel, k);
                    m_rec.Note("he casts the first Seed of Corruption at A: cast " + U(uint32(reads["cast"])));
                }
                else if (k == kSecondStep)
                {
                    KeepState(st, k, "first.", p);
                    reads["cast"] = Cast(p, kSeed, camel, k);
                    m_rec.Note("he casts the second Seed of Corruption at A, with Soulburn " + std::string(Holds(p, kSoulburn) ? "held" : "gone") + ": cast " +
                               U(uint32(reads["cast"])));
                }
                else if (k == kBoltStep || k == kPlainBoltStep)
                {
                    KeepState(st, k, k == kBoltStep ? "second." : "third.", p);
                    reads["left"] = LeftOn(camel, kSeed);
                    reads["threshold"] = ThresholdOn(camel, own);
                    camel->SetHealth(camel->GetMaxHealth());
                    reads["cast"] = Cast(p, kShadowBolt, camel, k);
                    m_rec.Note("the Seed's time left on A is " + std::to_string(reads["left"]) + " ms (-1 for none), its threshold " + std::to_string(reads["threshold"]) +
                               "; A's health set to its maximum by call; he casts Shadow Bolt at A: cast " + U(uint32(reads["cast"])));
                }
                else if (k == kThirdStep)
                {
                    KeepState(st, k, "after.", p);
                    reads["hits"] = int64(HitAmounts(kBoltStep, kDetonation).size());
                    reads["bolt"] = FirstHit(kBoltStep, kShadowBolt);
                    reads["alive"] = camel->IsAlive() ? 1 : 0;
                    m_rec.Note("the detonation's damage logs in step 4's windows: " + std::to_string(reads["hits"]) + "; the Shadow Bolt's hit " + std::to_string(reads["bolt"]) +
                               " (-1 for none); A " + (reads["alive"] ? "alive" : "dead"));
                    for (uint32 camelIndex : { kCamelA, kCamelB, kCamelC })
                    {
                        Unit* const unit = Get(st.targets[camelIndex]);
                        if (unit)
                        {
                            unit->Auras().RemoveAurasByCasterSpell(kCorruption, own);
                        }
                    }
                    StageShards(*p, 2);
                    m_rec.Note("his Corruption taken off A, B and C by call; his shards set to " + U(Shards(*p)) + " by call");
                    reads["cast"] = Cast(p, kSeed, camel, k);
                    m_rec.Note("he casts a third Seed of Corruption at A, with no Soulburn and no mark: cast " + U(uint32(reads["cast"])));
                }
                else
                {
                    KeepState(st, k, "plain.", p);
                    reads["hits"] = int64(HitAmounts(kPlainBoltStep, kDetonation).size());
                    reads["bolt"] = FirstHit(kPlainBoltStep, kShadowBolt);
                    reads["alive"] = camel->IsAlive() ? 1 : 0;
                    m_rec.Note("the detonation's damage logs in step 6's windows: " + std::to_string(reads["hits"]) + "; the Shadow Bolt's hit " + std::to_string(reads["bolt"]) +
                               " (-1 for none); A " + (reads["alive"] ? "alive" : "dead"));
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
                    ran = ran && Kept(st, k, "ran") == 1;
                }
                ran = ran && Kept(st, kSoulburnStep, "cast") == int64(kSoulburn) && Kept(st, kFirstStep, "cast") == int64(kSeed) &&
                      Kept(st, kSecondStep, "cast") == int64(kSeed) && Kept(st, kBoltStep, "cast") == int64(kShadowBolt) &&
                      Kept(st, kThirdStep, "cast") == int64(kSeed) && Kept(st, kPlainBoltStep, "cast") == int64(kShadowBolt) &&
                      Kept(st, kThirdStep, "alive") == 1 && Kept(st, kEndStep, "alive") == 1;

                // The setup: Soulburn held for the first Seed and gone for the second, and the first Seed landed before the second.
                bool const setup = Kept(st, kFirstStep, "pre.soulburn") == 1 && Kept(st, kFirstStep, "pre.mark") == 0 &&
                                   Kept(st, kSecondStep, "first.seed") == 1 && Kept(st, kSecondStep, "first.soulburn") == 0 &&
                                   Kept(st, kSecondStep, "first.shards") == 2;

                int64 const firstMark = Kept(st, kSecondStep, "first.mark");
                int64 const firstShards = Kept(st, kSecondStep, "first.shards");
                int64 const secondMark = Kept(st, kBoltStep, "second.mark");
                int64 const secondShards = Kept(st, kBoltStep, "second.shards");
                int64 const secondLeft = Kept(st, kBoltStep, "left");
                int64 const hits = Kept(st, kThirdStep, "hits");
                int64 const afterMark = Kept(st, kThirdStep, "after.mark");
                int64 const afterShards = Kept(st, kThirdStep, "after.shards");
                std::string const afterCorruptions = std::to_string(Kept(st, kThirdStep, "after.cA")) + std::to_string(Kept(st, kThirdStep, "after.cB")) +
                                                      std::to_string(Kept(st, kThirdStep, "after.cC"));
                int64 const plainHits = Kept(st, kEndStep, "hits");
                int64 const plainMark = Kept(st, kEndStep, "plain.mark");
                int64 const plainShards = Kept(st, kEndStep, "plain.shards");
                std::string const plainCorruptions = std::to_string(Kept(st, kEndStep, "plain.cA")) + std::to_string(Kept(st, kEndStep, "plain.cB")) +
                                                      std::to_string(Kept(st, kEndStep, "plain.cC"));

                // The second Seed replaced the first: its holder is a fresh one, 18 s and the first Seed's carried time
                // to its next tick (up to 3 s) less the time since it landed; the first's own would be near 14 s.
                bool const replaced = Kept(st, kBoltStep, "second.seed") == 1 && secondLeft >= 16500 && secondLeft <= 21000;
                bool const detonated = Kept(st, kThirdStep, "after.seed") == 0 && hits == 3 && Kept(st, kEndStep, "plain.seed") == 0 && plainHits == 3;
                bool const over = Kept(st, kBoltStep, "threshold") > 0 && Kept(st, kThirdStep, "bolt") > Kept(st, kBoltStep, "threshold");
                bool const ok = ran && setup && replaced && detonated && over && firstMark == 1 && firstShards == 2 && secondMark == 1 && secondShards == 2 &&
                                afterMark == 0 && afterShards == 3 && afterCorruptions == "111" && plainMark == 0 && plainShards == 2 && plainCorruptions == "000";

                std::string const value = "seedoverwritten=first=" + std::to_string(firstMark) + "/" + std::to_string(firstShards) + ",second=" + std::to_string(secondMark) +
                                          "/" + std::to_string((secondLeft + 500) / 1000) + "/" + std::to_string(secondShards) + ",after=" + std::to_string(hits) + "/" +
                                          std::to_string(afterMark) + "/" + std::to_string(afterShards) + "/" + afterCorruptions + ",plain=" + std::to_string(plainHits) +
                                          "/" + std::to_string(plainMark) + "/" + std::to_string(plainShards) + "/" + plainCorruptions;
                std::string const detail =
                    "a Soulburned Seed of Corruption (" + U(kSeed) + ") that his next Seed replaces before it detonates leaves the hidden self aura " + U(kMark) +
                    " on him, so the detonation of the second Seed gives the Soul Shard back and puts his Corruption (" + U(kCorruption) + ") on the three Camels; a " +
                    "plain Seed, with no mark, detonates and pays nothing; the 3.3.5 code puts no mark on him, so no detonation pays";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kSoulburnMs = 1000;         ///< Soulburn at 0.3 s
            static constexpr uint32 kFirstMs = 3200;            ///< the first Seed at 1.3 s, landed by 4.5 s
            static constexpr uint32 kSecondMs = 3200;           ///< the second Seed at 4.5 s, landed by 7.7 s
            static constexpr uint32 kBoltMs = 4500;             ///< the Shadow Bolt at 7.7 s (3 s and the flight), landed by 12.2 s
            static constexpr uint32 kThirdMs = 3200;            ///< the third Seed at 12.2 s, landed by 15.4 s
            static constexpr uint32 kPlainBoltMs = 4500;        ///< the Shadow Bolt at 15.4 s, landed by 19.9 s
            static constexpr uint32 kEndMs = 1000;
            static constexpr size_t kSteps = 7;
            static constexpr uint32 kSoulburnStep = 0;
            static constexpr uint32 kFirstStep = 1;
            static constexpr uint32 kSecondStep = 2;
            static constexpr uint32 kBoltStep = 3;
            static constexpr uint32 kThirdStep = 4;
            static constexpr uint32 kPlainBoltStep = 5;
            static constexpr uint32 kEndStep = 6;
        };
        /**
         * S1436 `warlock-seed-threshold-flat`: the detonation threshold of Seed of Corruption (27243: its second effect is a dummy
         * aura whose amount is the damage the seeded unit may take; the client's row holds 1 base point and a bonus coefficient of
         * 0.1716; `spell_info.py 27243`) read on a Seed cast at the Camel six yards ahead by a level 85 human warlock with 3000
         * spell power and then, after the Seed is taken off and 3000 more spell power is put on him by call
         * (Player::ApplySpellPowerBonus, as the stage's own spell power is), on a second Seed. His mana is set to its maximum and
         * the Camel's health to its maximum before each cast. Steps, each a wait whose act is named:
         *  1. at 0.3 s: Seed of Corruption; the step lasts 4.0 s, which ends before the Seed's first tick (about 5.5 s) so that
         *     no damage has yet come off the threshold;
         *  2. at 4.3 s: the first Seed's threshold and his spell power read, the Seed taken off, 3000 spell power put on him,
         *     then Seed again; 4.0 s;
         *  3. at 8.3 s: the second Seed's threshold and his spell power read; the step marks the end.
         *
         * `seedflat`: `seedflat=threshold=<the first Seed's>/<the second's>,spellpower=<his before>/<after>`. OK when the two
         * thresholds are equal and above 0 and his spell power grew by 3000: issue #913's claim is "Seed of Corruption's
         * detonation threshold (a flat amount, as every source reads it)"; the data's coefficient would scale it with spell
         * power, so a threshold that grows with it is a BUG against the claim (what the line reads is whether the engine
         * gives the dummy effect that coefficient). Unit: points of damage. The master
         * reads the same row: the line is the same on both trees.
         */
        class WarlockSeedThresholdFlat : public WarlockSpecProofScenario
        {
        public:
            WarlockSeedThresholdFlat() : WarlockSpecProofScenario("warlock-seed-threshold-flat", 1436, "seedflat") {}

        protected:
            std::vector<uint32> Spells() const override { return { kSeed }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kRunMs), Wait(kRunMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return StagePrints({
                    // 27243: 49 fields, fnv 9711ed91
                    { 27243, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1050253722 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1043314665 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 27285: 26 fields, fnv 05a2c036
                    { 27285, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1047180136 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 18 }, { "eff0.ImplicitTarget_0", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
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
                if (k > 0)
                {
                    reads["threshold"] = AmountOf(camel, kSeed, p->GetObjectGuid(), EFFECT_INDEX_1);
                    reads["power"] = int64(p->Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_SHADOW));
                    m_rec.Note("the Seed's threshold on the Camel " + std::to_string(reads["threshold"]) + " (-9999 for no Seed of his); his shadow spell power " + std::to_string(reads["power"]));
                }
                if (k == kEnd)
                {
                    return;
                }
                if (k == kSecond)
                {
                    camel->Auras().RemoveAurasDueToSpell(kSeed);
                    p->ApplySpellPowerBonus(kMoreSpellPower, true);
                    m_rec.Note("the Seed taken off; " + std::to_string(kMoreSpellPower) + " spell power put on him by call");
                }
                camel->SetHealth(camel->GetMaxHealth());
                reads["cast"] = Cast(p, kSeed, camel, k);
                m_rec.Note("he casts Seed of Corruption: cast " + U(uint32(reads["cast"])));
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                int64 const first = Kept(st, kSecond, "threshold"), second = Kept(st, kEnd, "threshold");
                int64 const before = Kept(st, kSecond, "power"), after = Kept(st, kEnd, "power");
                bool const cast = Kept(st, kFirst, "cast") == int64(kSeed) && Kept(st, kSecond, "cast") == int64(kSeed);
                bool const ok = cast && first > 0 && first == second && after - before == kMoreSpellPower;
                std::string const value = "seedflat=threshold=" + std::to_string(first) + "/" + std::to_string(second) + ",spellpower=" + std::to_string(before) + "/" + std::to_string(after);
                std::string const detail =
                    "Seed of Corruption's (" + U(kSeed) + ") detonation threshold is the same flat amount at 3000 and at 6000 spell power";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kSeed = 27243;
            static constexpr int32 kMoreSpellPower = 3000;
            static constexpr uint32 kRunMs = 4000;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kFirst = 0;
            static constexpr uint32 kSecond = 1;
            static constexpr uint32 kEnd = 2;
            static constexpr size_t kSteps = 3;
        };

        /**
         * S3021 `warlock-seed-detonation-caster`: who casts a Seed of Corruption's detonation (27285). The warlock of the
         * Seed scenarios (3000 spell power, three Camels, B and C 8 yards to either side of A) casts Seed of Corruption at A;
         * when it has landed, its threshold (the amount of its second effect's aura) is set to 1 by call, so that his next
         * damage on A, a Shadow Bolt, detonates it.
         *
         * `detonation`: `detonation=caster=<the caster SMSG_SPELL_GO of 27285 names: self, or target for the seeded unit>,
         * hits=<the damage logs of 27285 he dealt>`. OK at `caster=self,hits=3`. The base names the seeded unit, with the
         * warlock as the original caster: `caster=target,hits=3` (BUG).
         */
        class WarlockSeedDetonationCaster : public WarlockSoulburnSeedScenario
        {
        public:
            WarlockSeedDetonationCaster() : WarlockSoulburnSeedScenario("warlock-seed-detonation-caster", 3021, "detonation") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kLandMs), Wait(kBoltWaitMs), Wait(kLastMs) };
            }

            std::vector<SpellPrint> Prints() const override { return SeedPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kDetonationSteps || atRead)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["ran"] = 1;
                if (k == 0)
                {
                    reads["cast"] = Cast(p, kSeed, camel, k);
                    m_rec.Note("he casts Seed of Corruption at A: cast " + U(uint32(reads["cast"])));
                }
                else if (k == kBoltAt)
                {
                    SpellAuraHolder* holder = camel->Auras().GetSpellAuraHolder(kSeed, p->GetObjectGuid());
                    Aura* dummy = holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_1) : NULL;
                    reads["seeded"] = dummy ? 1 : 0;
                    if (dummy)
                    {
                        dummy->GetModifier()->m_amount = 1;
                    }
                    camel->SetHealth(camel->GetMaxHealth());
                    reads["cast"] = Cast(p, kShadowBolt, camel, k);
                    m_rec.Note(std::string("A ") + (dummy ? "holds his Seed, its threshold set to 1 by call" : "holds no Seed of his") +
                               "; he casts Shadow Bolt at A: cast " + U(uint32(reads["cast"])));
                }
            }

            std::string Own(St const& st) const override
            {
                if (Kept(st, 0, "ran") != 1 || Kept(st, 1, "ran") != 1 || Kept(st, 2, "ran") != 1)
                {
                    return "BUG(the steps did not all run)";
                }
                std::string caster = "none";
                size_t hits = 0;
                for (uint32 k = 0; k < kDetonationSteps; ++k)
                {
                    hits += HitAmounts(k, kDetonation).size();
                    std::vector<std::string> const windows = StepWindows(k);
                    for (size_t w = 0; w < windows.size(); ++w)
                    {
                        std::vector<Recorder::Seen const*> const gos = m_rec.SeenIn(windows[w], SMSG_SPELL_GO);
                        for (size_t i = 0; i < gos.size(); ++i)
                        {
                            std::string text;
                            uint32 spell = 0;
                            if (gos[i]->payload.empty() ||
                                !Trace::DecodeSpellCast(true, &gos[i]->payload[0], gos[i]->payload.size(), m_rec.Roles(), text) ||
                                sscanf(text.c_str(), "spell=%u", &spell) != 1 || spell != kDetonation)
                            {
                                continue;
                            }
                            size_t const at = text.find(" caster=");
                            if (at != std::string::npos)
                            {
                                caster = text.substr(at + 8, text.find(' ', at + 8) - at - 8);
                            }
                        }
                    }
                }
                std::string const value = "detonation=caster=" + caster + ",hits=" + U(uint32(hits));
                bool const ok = Kept(st, kBoltAt, "seeded") == 1 && caster == "self" && hits == 3;
                std::string const detail =
                    "Seed of Corruption's detonation (" + U(kDetonation) + ") is the warlock's cast, as retail's packets name him, and hits the seeded unit and the "
                    "two beside it";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kLandMs = 3000;       ///< the Seed's 2 s cast and its flight
            static constexpr uint32 kBoltWaitMs = 4500;   ///< Shadow Bolt's 3 s cast and its flight
            static constexpr uint32 kLastMs = 600;
            static constexpr uint32 kBoltAt = 1;
            static constexpr size_t kDetonationSteps = 3;
        };
    }

    void RegisterWarlockSeedOfCorruptionScenarios(Runner& r)
    {
        r.Register(new WarlockSeedOverwritten());
        r.Register(new WarlockSeedThresholdFlat());
        r.Register(new WarlockSeedDetonationCaster());
    }
}
