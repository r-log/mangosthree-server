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

#include <cstdlib>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarlockSoulburnSeed.cpp
 * @brief The warlock's Soulburn: Seed of Corruption scenarios, orders 1331 and 1332: a Seed cast with Soulburn up uses
 * Soulburn up as it begins and marks the warlock (the client's hidden self aura 93313), and the next detonation of one of
 * his Seeds gives him the shard back and spreads his Corruption to every enemy around the seeded unit; a Seed that is
 * overwritten before it detonates leaves the mark for the next one. Neither file nor scenario names a warlock header, a
 * leaf or a hook-context method: the scenarios read what the engine holds (the warlock's auras and shards, the Camels'
 * holders, the damage logs of the detonation) and judge it against the client's own numbers.
 */

namespace Harness
{
    namespace
    {
        /**
         * What the two scenarios share: a level 85 human warlock with Improved Life Tap (talent 11110, so that Affliction is
         * his primary tree, which brings Shadow Mastery, 87339), spell power 3000, his Soul Shards 3 by call and a crit aura
         * (23434) at -100 put on him by call, so that no hit or tick crits; no Fel Armor, which would heal him for part of
         * what he deals, no haste. The Soulburn: Seed of Corruption (86664), Soulburn (74434), Seed of Corruption (27243)
         * and Shadow Bolt (686) are taught to him. Three Camels (level 85), each holding Hit Me (100446) from its spawn so
         * that no cast at it can miss, whoever casts it (the detonation is cast by the seeded Camel): A ten yards ahead of
         * him, B and C eight yards to either side of A, so that both are inside the detonation's radius (15 yards, the
         * client's 27285 effect 0). Every step is a wait whose act is in ReadOwn, so that a step may last as long as its
         * cast and its flight need. A Seed of his lands about 2.4 s after its cast call (2 s and the flight of 10 yards at 28
         * yards a second), a Shadow Bolt about 3.5 s (its cast is 3 s at level 85: the client's 1.7 s is its base, which
         * lengthens with the caster's level; and the flight at 20 yards a second): at 3000 spell power one
         * Shadow Bolt takes more than the Seed's threshold (the aura's own amount, read at the landing), and the Seed's own
         * ticks (3 s apart from its landing) cannot take it alone before the Shadow Bolt lands, so the Shadow Bolt is the
         * hit that detonates the Seed whichever of the two lands first.
         */
        class WarlockSoulburnSeedScenario : public StagedWarlockScenario
        {
        public:
            WarlockSoulburnSeedScenario(char const* name, int order, char const* ownCategory)
                : StagedWarlockScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kImprovedLifeTap = 11110;   ///< an Affliction talent of the first tier
            static constexpr uint32 kShadowMastery = 87339;     ///< +30% Shadow damage done, which Affliction as his primary tree brings
            static constexpr uint32 kSoulburn = 74434;          ///< Soulburn: 15 s, 1 Soul Shard, 45 s cooldown
            static constexpr uint32 kSoulburnSeed = 86664;      ///< Soulburn: Seed of Corruption, a spell he learns, its effect a dummy
            static constexpr uint32 kMark = 93313;              ///< Soulburn Dummy: the hidden self aura with no duration a Soulburned Seed puts on him
            static constexpr uint32 kSeed = 27243;              ///< Seed of Corruption: 18 s, 2 s cast, speed 28, effect 1 the threshold
            static constexpr uint32 kDetonation = 27285;        ///< the Seed's detonation: damage within 15 yards of the seeded unit
            static constexpr uint32 kCorruption = 172;
            static constexpr uint32 kShadowBolt = 686;
            static constexpr uint32 kHitMe = 100446;            ///< +20% spell hit against its holder, which each Camel casts on itself
            static constexpr int32 kSpellPower = 3000;
            static constexpr float kBesideYards = 8.0f;         ///< B and C stand this many yards to either side of A

            static constexpr uint32 kCamelA = 0;
            static constexpr uint32 kCamelB = 1;
            static constexpr uint32 kCamelC = 2;

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return { { kImprovedLifeTap, 0 } };
            }

            std::vector<uint32> Spells() const override
            {
                return { kSoulburn, kSoulburnSeed, kSeed, kShadowBolt };
            }

            int32 SpellPower() const override { return kSpellPower; }
            uint32 TargetAura() const override { return kHitMe; }

            /// B and C: eight yards to either side of A, the same distance ahead of him.
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { 0.0f, kBesideYards }, { 0.0f, -kBesideYards } };
            }

            void AfterStage(Player& p) override
            {
                StageShards(p, 3);
                int32 points = -kCritAuraPoints;
                p.CastCustomSpell(&p, kCritAura, &points, NULL, NULL, true);
                m_rec.Note("his shards " + U(Shards(p)) + " of " + U(p.GetMaxPower(POWER_SOUL_SHARDS)) + " set by call; his crit aura (" + U(kCritAura) +
                           ") at " + std::to_string(points) + " by call: " + (p.HasAura(kCritAura) ? "held" : "not held") + "; Shadow Mastery (" +
                           U(kShadowMastery) + "): " + (p.HasAura(kShadowMastery) ? "held" : "not held") + "; he knows Soulburn: Seed of Corruption (" +
                           U(kSoulburnSeed) + "): " + (p.HasSpell(kSoulburnSeed) ? "yes" : "no"));
            }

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

            /// 1 when `unit` holds the aura `spell`, else 0.
            static int64 Holds(Unit const* unit, uint32 spell)
            {
                return unit && unit->HasAura(spell) ? 1 : 0;
            }

            /// 1 when `unit` holds the aura `spell` cast by `caster`, else 0.
            static int64 HoldsOwn(Unit const* unit, uint32 spell, ObjectGuid caster)
            {
                return unit && unit->GetSpellAuraHolder(spell, caster) ? 1 : 0;
            }

            /// The Seed's threshold on `camel`: the amount of the dummy aura of its second effect, the damage the unit may
            /// still take before the Seed detonates; -1 when it holds no Seed of his.
            static int64 ThresholdOn(Unit* camel, ObjectGuid caster)
            {
                SpellAuraHolder* holder = camel ? camel->GetSpellAuraHolder(kSeed, caster) : NULL;
                Aura* dummy = holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_1) : NULL;
                return dummy ? int64(dummy->GetModifier()->m_amount) : -1;
            }

            /// The time `spell`'s holder on `camel` has left, in ms; -1 when it holds none or its holder no periodic aura.
            static int64 LeftOn(Unit* camel, uint32 spell)
            {
                int32 period = 0, timer = 0, duration = 0, maxDuration = 0;
                return PeriodicOf(camel, spell, period, timer, duration, maxDuration) ? int64(duration) : -1;
            }

            /// The amount of the first damage log of `spell` in step k's windows; -1 when there is none.
            int64 FirstHit(uint32 k, uint32 spell) const
            {
                std::vector<std::string> const hits = HitAmounts(k, spell);
                return hits.empty() ? -1 : int64(std::atoll(hits[0].c_str()));
            }

            /// What the warlock holds and what the Camels hold of his, kept in step k's reads under `prefix`: his Soulburn
            /// and his mark, his shards, his Seed on A, his Corruption on A, B and C. Noted as yes or no.
            void KeepState(St& st, uint32 k, std::string const& prefix, Player* p)
            {
                std::map<std::string, int64>& reads = st.seen[k].reads;
                ObjectGuid const own = p->GetObjectGuid();
                Creature* const a = Get(st.targets[kCamelA]);
                Creature* const b = Get(st.targets[kCamelB]);
                Creature* const c = Get(st.targets[kCamelC]);
                reads[prefix + "soulburn"] = Holds(p, kSoulburn);
                reads[prefix + "mark"] = Holds(p, kMark);
                reads[prefix + "shards"] = int64(Shards(*p));
                reads[prefix + "seed"] = HoldsOwn(a, kSeed, own);
                reads[prefix + "cA"] = HoldsOwn(a, kCorruption, own);
                reads[prefix + "cB"] = HoldsOwn(b, kCorruption, own);
                reads[prefix + "cC"] = HoldsOwn(c, kCorruption, own);
                m_rec.Note(prefix + " his Soulburn (" + U(kSoulburn) + "): " + (reads[prefix + "soulburn"] ? "held" : "gone") + ", his mark (" + U(kMark) +
                           "): " + (reads[prefix + "mark"] ? "held" : "gone") + ", his shards " + U(uint32(reads[prefix + "shards"])) + ", his Seed on A: " +
                           (reads[prefix + "seed"] ? "held" : "not held") + ", his Corruption on A, B, C: " + U(uint32(reads[prefix + "cA"])) + "/" +
                           U(uint32(reads[prefix + "cB"])) + "/" + U(uint32(reads[prefix + "cC"])));
            }

            /// His cast of `spell` at `target` as the cast handler takes it (CastAsHandler), his mana set to its maximum first;
            /// the spell it answered.
            int64 Cast(Player* p, uint32 spell, Unit* target, uint32 k)
            {
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                return int64(CastAsHandler(p, spell, target, uint8(k + 1)));
            }

            /// The prints of every spell the two scenarios reach.
            static std::vector<SpellPrint> SeedPrints()
            {
                return {
                    // 74434: 49 fields, fnv c32df9e6
                    { 74434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 550292684800 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 332 }, { "eff1.EffectBasePoints", 89420 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 10 }, { "eff1.EffectSpellClassMask.Flags", 8 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 93312: 26 fields, fnv 4d8bc7ed
                    { 93312, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 8589935616 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 93313: 26 fields, fnv 4d8bc7ed
                    { 93313, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 8589935616 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 27243: 49 fields, fnv 9711ed91
                    { 27243, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1050253722 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1043314665 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 27285: 26 fields, fnv 05a2c036
                    { 27285, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1047180136 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 18 }, { "eff0.ImplicitTarget_0", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 87388: 26 fields, fnv ff3627c2
                    { 87388, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 172: 49 fields, fnv d737c349
                    { 172, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1043609944 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 87339: 26 fields, fnv d2f9b333
                    { 87339, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 32 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 86664: 26 fields, fnv 3bd88710
                    { 86664, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 8589935616 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 686: 26 fields, fnv 6ec63164
                    { 686, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1061226021 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 18182: 26 fields, fnv 9082b969
                    { 18182, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 262144 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 23434: 26 fields, fnv 6bb46cc2
                    { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 100446: 72 fields, fnv d831e1e8
                    { 100446, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 49 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 184 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 186 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                };
            }
        };

        /**
         * S1331 `warlock-soulburn-seed`: Soulburn, then a Seed of Corruption at Camel A with B and C eight yards to either
         * side of it, and a Shadow Bolt that takes the Seed over its threshold. Steps, each a wait whose act is named:
         *  1. at 0.3 s: Soulburn (3 shards to 2); read 0.3 s after;                                 the step lasts 1 s;
         *  2. at 1.3 s: the Seed at A (a cast of 2 s), Soulburn up; read 0.3 s after the cast call;  the step lasts 3.2 s;
         *  3. at 4.5 s: the Seed has landed (its holder and its mark read, its threshold read), the Camel's health set to
         *     its maximum by call, then Shadow Bolt at A (3 s and the flight), whose hit takes the Seed over its
         *     threshold;                                                                              the step lasts 4.5 s;
         *  4. at 9.0 s: the Seed gone, the mark, the shards, the Corruptions and the detonation's damage logs (which
         *     fell in step 3's windows) read, 1 s before the end.
         *
         * `soulburnseed=cast=<1 when he holds Soulburn>/<1 when he holds 93313>/<his shards>` read 0.3 s after the Seed's
         * cast call, `landed=<1 when A holds his Seed>/<1 when he holds 93313>` at step 3's act, `after=<the detonation's
         * damage logs of 27285 in step 3's windows>/<1 when he holds 93313>/<his shards>` at step 4's act, and
         * `corruption=<A><B><C>`, each 1 when the Camel holds his Corruption. OK at `cast=0/1/2,landed=1/1,after=3/0/3,
         * corruption=111` (the text: Soulburn is used up as the Seed begins and the client's 93313 marks him; the mark
         * stays through the landing; the detonation, which the Shadow Bolt starts, takes it, gives the shard back and puts
         * his Corruption on each of the three Camels, with three damage logs of the detonation). The master keeps Soulburn
         * up through the cast and the landing and casts no 93313, detonates at three targets and gives neither shard nor
         * Corruption: `cast=1/0/2,landed=1/0,after=3/0/2,corruption=000` (BUG).
         */
        class WarlockSoulburnSeed : public WarlockSoulburnSeedScenario
        {
        public:
            WarlockSoulburnSeed() : WarlockSoulburnSeedScenario("warlock-soulburn-seed", 1331, "soulburnseed") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kSoulburnMs), Wait(kSeedMs), Wait(kLandedMs), Wait(kEndMs) };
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
                    if (k == kSoulburnStep || k == kSeedStep)
                    {
                        KeepState(st, k, "read.", p);
                    }
                    return;
                }
                reads["ran"] = 1;
                if (k == kSoulburnStep)
                {
                    reads["cast"] = Cast(p, kSoulburn, p, k);
                    m_rec.Note("he casts Soulburn: cast " + U(uint32(reads["cast"])));
                }
                else if (k == kSeedStep)
                {
                    KeepState(st, k, "pre.", p);
                    reads["cast"] = Cast(p, kSeed, camel, k);
                    m_rec.Note("he casts Seed of Corruption at A: cast " + U(uint32(reads["cast"])));
                }
                else if (k == kLandedStep)
                {
                    KeepState(st, k, "landed.", p);
                    reads["threshold"] = ThresholdOn(camel, p->GetObjectGuid());
                    camel->SetHealth(camel->GetMaxHealth());
                    reads["cast"] = Cast(p, kShadowBolt, camel, k);
                    m_rec.Note("the Seed's threshold on A is " + std::to_string(reads["threshold"]) + " (-1 for no Seed); A's health set to its maximum by call; he casts Shadow Bolt at A: cast " +
                               U(uint32(reads["cast"])));
                }
                else
                {
                    KeepState(st, k, "after.", p);
                    reads["hits"] = int64(HitAmounts(kLandedStep, kDetonation).size());
                    reads["bolt"] = FirstHit(kLandedStep, kShadowBolt);
                    reads["alive"] = camel->IsAlive() ? 1 : 0;
                    m_rec.Note("the detonation's damage logs in step 3's windows: " + std::to_string(reads["hits"]) + "; the Shadow Bolt's hit " + std::to_string(reads["bolt"]) +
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
                ran = ran && Kept(st, kSoulburnStep, "cast") == int64(kSoulburn) && Kept(st, kSeedStep, "cast") == int64(kSeed) &&
                      Kept(st, kLandedStep, "cast") == int64(kShadowBolt) && Kept(st, kEndStep, "alive") == 1;

                // The Soulburn is a proof of the setup: held, and a shard paid for it.
                bool const setup = Kept(st, kSoulburnStep, "read.soulburn") == 1 && Kept(st, kSoulburnStep, "read.shards") == 2 &&
                                   Kept(st, kSeedStep, "pre.soulburn") == 1 && Kept(st, kSeedStep, "pre.mark") == 0;

                int64 const castSoulburn = Kept(st, kSeedStep, "read.soulburn");
                int64 const castMark = Kept(st, kSeedStep, "read.mark");
                int64 const castShards = Kept(st, kSeedStep, "read.shards");
                int64 const landedSeed = Kept(st, kLandedStep, "landed.seed");
                int64 const landedMark = Kept(st, kLandedStep, "landed.mark");
                int64 const hits = Kept(st, kEndStep, "hits");
                int64 const afterMark = Kept(st, kEndStep, "after.mark");
                int64 const afterShards = Kept(st, kEndStep, "after.shards");
                int64 const cA = Kept(st, kEndStep, "after.cA");
                int64 const cB = Kept(st, kEndStep, "after.cB");
                int64 const cC = Kept(st, kEndStep, "after.cC");
                int64 const threshold = Kept(st, kLandedStep, "threshold");
                int64 const bolt = Kept(st, kEndStep, "bolt");

                // The Shadow Bolt is the hit that took the Seed over its threshold: it is the larger of the two.
                bool const over = threshold > 0 && bolt > threshold;
                bool const detonated = Kept(st, kEndStep, "after.seed") == 0 && hits == 3;
                bool const ok = ran && setup && over && detonated && castSoulburn == 0 && castMark == 1 && castShards == 2 && landedSeed == 1 && landedMark == 1 &&
                                Kept(st, kLandedStep, "landed.soulburn") == 0 && afterMark == 0 && afterShards == 3 && cA == 1 && cB == 1 && cC == 1;

                std::string const value = "soulburnseed=cast=" + std::to_string(castSoulburn) + "/" + std::to_string(castMark) + "/" + std::to_string(castShards) +
                                          ",landed=" + std::to_string(landedSeed) + "/" + std::to_string(landedMark) + ",after=" + std::to_string(hits) + "/" +
                                          std::to_string(afterMark) + "/" + std::to_string(afterShards) + ",corruption=" + std::to_string(cA) + std::to_string(cB) +
                                          std::to_string(cC);
                std::string const detail =
                    "a Seed of Corruption (" + U(kSeed) + ") cast with Soulburn (" + U(kSoulburn) + ") up and Soulburn: Seed of Corruption (" + U(kSoulburnSeed) +
                    ") known uses Soulburn up as it begins and puts the hidden self aura " + U(kMark) + " on him, which stays through the landing; the detonation (" +
                    U(kDetonation) + "), here started by a Shadow Bolt (" + U(kShadowBolt) + ") over the Seed's threshold, takes the mark, gives the Soul Shard back and " +
                    "puts his Corruption (" + U(kCorruption) + ") on every enemy within 15 yards of the seeded Camel, the three Camels, whose three hits of the " +
                    "detonation follow; the 3.3.5 code keeps Soulburn up through the cast, puts no mark on him, and the detonation gives neither shard nor Corruption";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kSoulburnMs = 1000;         ///< Soulburn at 0.3 s, no cast time
            static constexpr uint32 kSeedMs = 3200;             ///< the Seed at 1.3 s: 2 s and the flight, landed by 4.5 s
            static constexpr uint32 kLandedMs = 4500;           ///< the Shadow Bolt at 4.5 s: 3 s and the flight, landed by 9.0 s
            static constexpr uint32 kEndMs = 1000;              ///< the Corruptions' first tick comes about 3 s after the detonation, after the end
            static constexpr size_t kSteps = 4;
            static constexpr uint32 kSoulburnStep = 0;
            static constexpr uint32 kSeedStep = 1;
            static constexpr uint32 kLandedStep = 2;
            static constexpr uint32 kEndStep = 3;
        };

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
                            unit->RemoveAurasByCasterSpell(kCorruption, own);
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
    }

    void RegisterWarlockSoulburnSeedScenarios(Runner& r)
    {
        r.Register(new WarlockSoulburnSeed());
        r.Register(new WarlockSeedOverwritten());
    }
}
