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

#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarlockDeathsEmbrace.cpp
 * @brief Death's Embrace's scenarios: its third rank (47200) raising a Shadow Bolt and a Corruption at a target at or
 * below 25 percent of its health, and the extra heal of a Drain Life at low health. Orders 1335 and 1336.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1335 `warlock-deaths-embrace-damage`: Death's Embrace rank 3 (47200: +12% Shadow damage done to a target at or below
         * 25% of its health), a Shadow Bolt (686) at Camel A at 30% of its health, then at 25%, and a Corruption (172)
         * applied at A at 30% and read after A has been taken to 20% by call, against a Corruption applied at Camel B at 20%.
         * The Shadow Bolt rolls its base at each cast (the scaling row's variance: UnitCombat::CalculateSpellDamage,
         * which `BaseBand` reckons the band of), so each hit is judged in its own band and the two hits are not
         * compared with each other: the done multiplier the engine gives the bolt (UnitCombat::SpellDamageBonusDone,
         * read by call at the Camel's health of the step, at the step's read, with and without a large amount, so that
         * its spell power part and its multiplier come apart) is read at full health, at 30% and at 25%, and the hit is
         * the base roll times it plus the spell power part. A Corruption ticks the same amount every tick, so the two
         * Corruptions are compared with each other. Steps, each a wait whose act is named:
         *  1. at 0.3 s: the multiplier read at A's full health, then A's health to 30% by call and Shadow Bolt at A;
         *     the step lasts 4.5 s, the hit in it (a cast of 3 s at level 85, the client's 1.7 s base lengthened with the
         *     caster's level, and the flight; A, out of combat until a hit, regains a third of its health at the 2.2 s
         *     pulse, so the hit lands at about 63% and is unraised on both; the 30% reading is the by-call multiplier's);
         *  2. at 4.8 s: A's health to 25% by call and Shadow Bolt at A; the step lasts 4.5 s;
         *  3. at 9.3 s: A's health to 30% by call and Corruption at A, which lands at once; the step lasts 1 s;
         *  4. at 10.3 s: A's health to 20% by call; the step lasts 6.5 s, which holds the first two ticks of A's
         *     Corruption (about 12.4 s and 15.4 s);
         *  5. at 16.8 s: A's Corruption taken off by call, B's health to 20% by call and Corruption at B; the step lasts 7 s,
         *     which holds its first two ticks (about 19.9 s and 22.9 s);
         *  6. at 23.8 s: nothing done; the step marks the end.
         *
         * `deathsembrace=bolt=<the hit at 30%>/<the hit at 25%>,mult=<the multiplier at 30%>/<at 25%, each in thousandths of the
         * multiplier at full health>,dot=<A's first tick>/<B's first tick>/<B's over A's, in hundredths>`. OK at
         * `mult=1000/1120`, each hit in its band and `dot=<A>/<B>/112` with both of A's ticks equal and both of B's (the text:
         * "Increases the damage done by your Shadow Spells by 12% when your target is at or below 25% health", read when
         * the spell is cast or the damage over time is applied: the retail 4.3.4 sniff (build 15595, 2012-05-28) shows no step
         * in a running Corruption as its target crosses 25%, packets 154883, 155498 and 156116): the bolt at 30% unraised, at
         * 25% raised, A's Corruption, applied at 30%, plain at 20%, B's, applied at 20%, 12% above it. The master raises
         * everything under 35% of health, a Corruption at each tick: `mult=1120/1120` and `dot=<A>/<A>/100` (BUG).
         */
        class WarlockDeathsEmbraceDamage : public WarlockDrainTalentsScenario
        {
        public:
            WarlockDeathsEmbraceDamage() : WarlockDrainTalentsScenario("warlock-deaths-embrace-damage", 1335, "deathsembrace") {}

        protected:
            uint32 PassiveTalent() const override { return kDeathsEmbrace; }
            std::vector<uint32> Spells() const override { return { kShadowBolt, kCorruption, kDeathsEmbrace }; }

            /// B: eight yards to the side of A, the same distance ahead of him.
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { 0.0f, kBesideYards } };
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kThirtyMs), Wait(kQuarterMs), Wait(kApplyMs), Wait(kFallMs), WaitAt(kSecondMs, kCamelB), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override { return DrainTalentsPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                ObjectGuid const own = p->GetObjectGuid();
                if (atRead)
                {
                    if (k == kThirty || k == kQuarter)
                    {
                        reads["done0"] = Done(p, camel, 0);
                        reads["done1"] = Done(p, camel, kBigAmount);
                        m_rec.Note("the Camel's health " + U(camel->GetHealth()) + " of " + U(camel->GetMaxHealth()) + ": the done step of " + U(kShadowBolt) +
                                   " gives " + std::to_string(reads["done0"]) + " for 0 and " + std::to_string(reads["done1"]) + " for " + U(kBigAmount));
                    }
                    return;
                }
                reads["ran"] = 1;
                if (k == kThirty)
                {
                    camel->SetHealth(camel->GetMaxHealth());
                    reads["full0"] = Done(p, camel, 0);
                    reads["full1"] = Done(p, camel, kBigAmount);
                    SetHealthPercentOf(camel, 30);
                    reads["cast"] = Cast(p, kShadowBolt, camel, k);
                    m_rec.Note("the done step of " + U(kShadowBolt) + " at the Camel's full health gives " + std::to_string(reads["full0"]) + " for 0 and " +
                               std::to_string(reads["full1"]) + " for " + U(kBigAmount) + "; its health set to " + U(camel->GetHealth()) + " of " +
                               U(camel->GetMaxHealth()) + " (30%) by call; he casts Shadow Bolt at A: cast " + U(uint32(reads["cast"])));
                }
                else if (k == kQuarter)
                {
                    SetHealthPercentOf(camel, 25);
                    reads["cast"] = Cast(p, kShadowBolt, camel, k);
                    m_rec.Note("A's health set to " + U(camel->GetHealth()) + " of " + U(camel->GetMaxHealth()) + " (25%) by call; he casts Shadow Bolt at A: cast " +
                               U(uint32(reads["cast"])));
                }
                else if (k == kApply)
                {
                    SetHealthPercentOf(camel, 30);
                    reads["cast"] = Cast(p, kCorruption, camel, k);
                    m_rec.Note("A's health set to " + U(camel->GetHealth()) + " of " + U(camel->GetMaxHealth()) + " (30%) by call; he casts Corruption at A: cast " +
                               U(uint32(reads["cast"])));
                }
                else if (k == kFall)
                {
                    reads["held"] = HoldsOwn(camel, kCorruption, own);
                    SetHealthPercentOf(camel, 20);
                    m_rec.Note("A holds his Corruption: " + std::string(reads["held"] ? "yes" : "no") + "; its health set to " + U(camel->GetHealth()) + " of " +
                               U(camel->GetMaxHealth()) + " (20%) by call");
                }
                else if (k == kSecond)
                {
                    Creature* const a = Get(st.targets[kCamelA]);
                    reads["heldA"] = HoldsOwn(a, kCorruption, own);
                    if (a)
                    {
                        a->Auras().RemoveAurasByCasterSpell(kCorruption, own);
                    }
                    SetHealthPercentOf(camel, 20);
                    reads["cast"] = Cast(p, kCorruption, camel, k);
                    m_rec.Note("A's Corruption (held: " + std::string(reads["heldA"] ? "yes" : "no") + ") taken off by call; B's health set to " + U(camel->GetHealth()) +
                               " of " + U(camel->GetMaxHealth()) + " (20%) by call; he casts Corruption at B: cast " + U(uint32(reads["cast"])));
                }
                else
                {
                    reads["alive"] = camel->IsAlive() ? 1 : 0;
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
                ran = ran && Kept(st, kThirty, "cast") == int64(kShadowBolt) && Kept(st, kQuarter, "cast") == int64(kShadowBolt) &&
                      Kept(st, kApply, "cast") == int64(kCorruption) && Kept(st, kSecond, "cast") == int64(kCorruption) &&
                      Kept(st, kFall, "held") == 1 && Kept(st, kSecond, "heldA") == 1;

                // The multiplier the engine gives the bolt at each step's health, in thousandths of the one at full health.
                int64 const full = Thousandths(Kept(st, kThirty, "full0"), Kept(st, kThirty, "full1"));
                int64 const at30 = Thousandths(Kept(st, kThirty, "done0"), Kept(st, kThirty, "done1"));
                int64 const at25 = Thousandths(Kept(st, kQuarter, "done0"), Kept(st, kQuarter, "done1"));
                int64 const rel30 = full > 0 ? (at30 * 1000 + full / 2) / full : -1;
                int64 const rel25 = full > 0 ? (at25 * 1000 + full / 2) / full : -1;

                // Each hit is the base roll (its band) times the multiplier plus the spell power part.
                int32 low = 0, high = 0;
                std::string refusal;
                BaseBand(sSpellStore.LookupEntry(kShadowBolt), 85, low, high, refusal);
                int64 const hit30 = FirstHit(kThirty, kShadowBolt);
                int64 const hit25 = FirstHit(kQuarter, kShadowBolt);
                bool const bands = refusal.empty() && InBand(hit30, low, high, Kept(st, kThirty, "done0"), at30) &&
                                   InBand(hit25, low, high, Kept(st, kQuarter, "done0"), at25);

                // The Corruption ticks: two in each step's windows, each the same as the other.
                std::vector<uint32> const a = TickAmounts(kFall, kCorruption);
                std::vector<uint32> const b = TickAmounts(kSecond, kCorruption);
                bool const ticks = a.size() == 2 && b.size() == 2 && a[0] > 0 && a[0] == a[1] && b[0] == b[1];
                int64 const ratio = ticks ? (int64(b[0]) * 100 + a[0] / 2) / a[0] : -1;
                bool const dots = ticks && Near(int64(b[0]), int64(a[0]) * 112 / 100);

                bool const ok = ran && bands && full > 0 && Near(rel30, 1000) && Near(rel25, 1120) && dots;
                std::string const value = "deathsembrace=bolt=" + std::to_string(hit30) + "/" + std::to_string(hit25) + ",mult=" + std::to_string(rel30) + "/" +
                                          std::to_string(rel25) + ",dot=" + (a.empty() ? std::string("none") : U(a[0])) + "/" +
                                          (b.empty() ? std::string("none") : U(b[0])) + "/" + std::to_string(ratio);
                std::string const detail =
                    "with Death's Embrace rank 3 (" + U(kDeathsEmbrace) + ") a Shadow Bolt (" + U(kShadowBolt) + ") takes the done multiplier of its target at full health at " +
                    "30% of its health and 12% more at 25% (\"at or below 25% health\"), each hit in its band (" + U(uint32(low)) + ".." + U(uint32(high)) + " base, bands " +
                    (bands ? "held" : refusal.empty() ? "missed" : refusal) + "), and a Corruption (" + U(kCorruption) + ") keeps the amount it was applied with: the one applied at " +
                    "30% ticks plain at 20%, the one applied at 20% ticks 12% above it (ratio 112); the 3.3.5 code raises at 35% and under it at each tick";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kBigAmount = 100000;       ///< the amount that puts the multiplier of the done step beside its spell power part
            static constexpr uint32 kThirtyMs = 4500;          ///< Shadow Bolt at 0.3 s: 3 s and the flight, landed by 4.8 s
            static constexpr uint32 kQuarterMs = 4500;         ///< Shadow Bolt at 4.8 s, landed by 9.3 s
            static constexpr uint32 kApplyMs = 1000;           ///< Corruption at 9.3 s, an instant cast
            static constexpr uint32 kFallMs = 6500;            ///< holds the first two ticks of A's Corruption
            static constexpr uint32 kSecondMs = 7000;          ///< holds the first two ticks of B's
            static constexpr uint32 kEndMs = 1000;
            static constexpr size_t kSteps = 6;
            static constexpr uint32 kThirty = 0;
            static constexpr uint32 kQuarter = 1;
            static constexpr uint32 kApply = 2;
            static constexpr uint32 kFall = 3;
            static constexpr uint32 kSecond = 4;

            /// The done step of Shadow Bolt for `amount` as it would be dealt to `camel` now: UnitCombat::SpellDamageBonusDone.
            static int64 Done(Player* p, Creature* camel, uint32 amount)
            {
                SpellEntry const* bolt = sSpellStore.LookupEntry(kShadowBolt);
                return bolt ? int64(p->Combat().SpellDamageBonusDone(camel, bolt, amount, SPELL_DIRECT_DAMAGE, 1)) : -1;
            }

            /// The multiplier of the done step in thousandths, from its read for 0 and for kBigAmount (the multiplier times
            /// kBigAmount is their difference): -1 for a read that was not made.
            static int64 Thousandths(int64 done0, int64 done1)
            {
                return done0 < 0 || done1 < done0 ? int64(-1) : (done1 - done0) / int64(kBigAmount / 1000);
            }

            /// The amount of the first damage log of `spell` in step k's windows; -1 when there is none.
            int64 FirstHit(uint32 k, uint32 spell) const
            {
                std::vector<std::string> const hits = HitAmounts(k, spell);
                return hits.empty() ? -1 : int64(std::atoll(hits[0].c_str()));
            }

            /// Whether `hit` lies in the band the base roll, from `low` to `high`, gives with the multiplier `thousandths` (its
            /// thousandths) and the spell power part `part` (the done step of 0), within two points.
            static bool InBand(int64 hit, int32 low, int32 high, int64 part, int64 thousandths)
            {
                if (hit < 0 || part < 0 || thousandths <= 0)
                {
                    return false;
                }
                int64 const least = int64(low) * thousandths / 1000 + part;
                int64 const most = int64(high) * thousandths / 1000 + part;
                return hit + 2 >= least && hit <= most + 2;
            }

            /// The band the Shadow Bolt's base rolls in at `level`, as UnitCombat::CalculateSpellDamage reckons it: the scaling row's
            /// coefficient times the gtSpellScaling value of its class and level, its integer, then half of the same product
            /// times the row's variance (its integer) either side. Above the row's cast-time and nerf levels only, where the
            /// scaling multiplier is 1; `refusal` says why otherwise.
            static void BaseBand(SpellEntry const* info, uint32 level, int32& low, int32& high, std::string& refusal)
            {
                SpellScalingEntry const* scaling = info ? info->GetSpellScaling() : NULL;
                if (!scaling || !scaling->Coefficient[0])
                {
                    refusal = "no SpellScaling row with an effect 0 coefficient";
                    return;
                }
                if (level < scaling->CastTimeMaxLevel || level < scaling->NerfMaxLevel)
                {
                    refusal = "level " + U(level) + " is below the scaling row's levels";
                    return;
                }
                uint32 const row = int32(scaling->Class) == -1 ? uint32(MAX_CLASSES - 1) : scaling->Class - 1;
                GtSpellScalingEntry const* gt = sGtSpellScalingStore.LookupEntry(row * GT_MAX_LEVEL + level - 1);
                if (!gt)
                {
                    refusal = "no gtSpellScaling value for class " + U(scaling->Class) + " at level " + U(level);
                    return;
                }
                int32 const points = int32(scaling->Coefficient[0] * gt->value);
                int32 const random = int32(scaling->Coefficient[0] * gt->value * scaling->Variance[0]);
                low = points - random / 2;
                high = points + random / 2;
            }
        };

        /**
         * S1336 `warlock-deaths-embrace-heal`: Drain Life (689) cast at Camel A by the warlock with Death's Embrace rank 3
         * (47200: "While at or below 25% health, your Drain Life heals an additional 3% of your total health") twice: with his
         * health at 10% by call, so that each of its three ticks reads him at or below 25% (10%, 15% and 20% before each
         * tick's heal), and with it at 50%, which no tick reads under 25%. Steps, each a wait whose act is named:
         *  1. at 0.3 s: his health to 10% of its maximum by call, then Drain Life at A, a channel of 3 s with a tick every
         *     second; the step lasts 4 s;
         *  2. at 4.3 s: his health to 50% by call, then Drain Life at A; the step lasts 4 s;
         *  3. at 8.3 s: nothing done; the step marks the end.
         * Each heal is the SMSG_SPELLHEALLOG of 89653 about him in its step's windows.
         *
         * `deathsembraceheal=low=<ticks of 689 in step 1>/<the heals joined by +>,half=<ticks in step 2>/<the heals joined by +>`.
         * OK when each heal of the first step is 5% of his maximum health, the fraction cut off (the heal's own 2% and the
         * talent's 3%, the first effects of 89653 and 47200: one heal of 5%, as the retail 4.3.4 sniff (build 15595, 2012-05-28)
         * shows a warlock at 3.9% of his health healed for 5.0% of it, packet 110922) and each of the second 2%, and each
         * step holds at least two ticks and as many heals. The master heals 2% in both: BUG at the first step's line.
         */
        class WarlockDeathsEmbraceHeal : public WarlockDrainTalentsScenario
        {
        public:
            WarlockDeathsEmbraceHeal() : WarlockDrainTalentsScenario("warlock-deaths-embrace-heal", 1336, "deathsembraceheal") {}

        protected:
            uint32 PassiveTalent() const override { return kDeathsEmbrace; }
            std::vector<uint32> Spells() const override { return { kDrainLife, kDeathsEmbrace }; }
            bool Heals() const override { return true; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kDrainMs), Wait(kDrainMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override { return DrainTalentsPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || atRead)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["ran"] = 1;
                if (k == kLow || k == kHalf)
                {
                    camel->SetHealth(camel->GetMaxHealth());
                    p->SetHealth(k == kLow ? p->GetMaxHealth() / 10 : p->GetMaxHealth() / 2);
                    reads["maxHealth"] = p->GetMaxHealth();
                    reads["health"] = p->GetHealth();
                    reads["talent"] = p->Auras().HasAura(kDeathsEmbrace) ? 1 : 0;
                    reads["cast"] = Cast(p, kDrainLife, camel, k);
                    m_rec.Note("his health " + U(p->GetHealth()) + " of " + U(p->GetMaxHealth()) + " set to " + (k == kLow ? "a tenth" : "half") +
                               " by call; he holds Death's Embrace (" + U(kDeathsEmbrace) + "): " + (reads["talent"] ? "yes" : "no") + "; he casts Drain Life at A: cast " +
                               U(uint32(reads["cast"])));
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
                ran = ran && Kept(st, kLow, "cast") == int64(kDrainLife) && Kept(st, kHalf, "cast") == int64(kDrainLife) && Kept(st, kLow, "talent") == 1;

                std::vector<uint32> const lowTicks = TickAmounts(kLow, kDrainLife);
                std::vector<uint32> const lowHeals = HealAmounts(kLow, kHeal);
                std::vector<uint32> const halfTicks = TickAmounts(kHalf, kDrainLife);
                std::vector<uint32> const halfHeals = HealAmounts(kHalf, kHeal);
                int64 const maxHealth = Kept(st, kLow, "maxHealth");
                uint32 const plain = uint32(DataPercent(kHeal));
                uint32 const raised = plain + uint32(DataPercent(kDeathsEmbrace));
                uint32 const lowWanted = maxHealth > 0 ? uint32(maxHealth) * raised / 100 : 0;
                uint32 const halfWanted = maxHealth > 0 ? uint32(maxHealth) * plain / 100 : 0;
                auto healed = [](std::vector<uint32> const& ticks, std::vector<uint32> const& heals, uint32 wanted)
                {
                    bool good = ticks.size() >= 2 && heals.size() == ticks.size() && wanted > 0;
                    for (size_t i = 0; good && i < heals.size(); ++i)
                    {
                        good = heals[i] == wanted;
                    }
                    return good;
                };

                bool const ok = ran && healed(lowTicks, lowHeals, lowWanted) && healed(halfTicks, halfHeals, halfWanted);
                std::string const value = "deathsembraceheal=low=" + U(uint32(lowTicks.size())) + "/" + Joined(lowHeals) + ",half=" + U(uint32(halfTicks.size())) + "/" +
                                          Joined(halfHeals);
                std::string const detail =
                    "with Death's Embrace rank 3 (" + U(kDeathsEmbrace) + ") and his health at or below 25% (10%, 15% and 20% before each tick's heal) each tick of Drain Life (" +
                    U(kDrainLife) + ") heals him through " + U(kHeal) + " for " + U(raised) + "% of his maximum health (" + U(lowWanted) + ", the fraction cut off: the heal's own " +
                    U(plain) + "% and the talent's " + U(raised - plain) + "%), and with his health at half each heals " + U(plain) + "% (" + U(halfWanted) +
                    "); the 3.3.5 code heals " + U(plain) + "% with the talent too";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kDrainMs = 4000;           ///< a channel of 3 s and its ticks at 1 s, 2 s and 3 s
            static constexpr uint32 kEndMs = 1000;
            static constexpr size_t kSteps = 3;
            static constexpr uint32 kLow = 0;
            static constexpr uint32 kHalf = 1;

            /// The percent the first effect of `spell` holds in the client's data; 0 when the data lacks it.
            static int32 DataPercent(uint32 spell)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                return info ? info->CalculateSimpleValue(EFFECT_INDEX_0) : 0;
            }
        };
    }

    void RegisterWarlockDeathsEmbraceScenarios(Runner& r)
    {
        r.Register(new WarlockDeathsEmbraceDamage());
        r.Register(new WarlockDeathsEmbraceHeal());
    }
}
