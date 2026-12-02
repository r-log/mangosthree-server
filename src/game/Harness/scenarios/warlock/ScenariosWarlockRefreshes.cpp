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

#include <algorithm>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarlockRefreshes.cpp
 * @brief The warlock's refresh scenarios, orders 1328 and 1329: Everlasting Affliction's refresh of Corruption (at
 * Drain Life's hit and at each damaging tick of Drain Soul, Shadow Bolt refreshing nothing) and Pandemic's refresh of
 * Unstable Affliction (at each damaging tick of Drain Soul at a victim below 25% of its health). Neither file nor
 * scenario names a warlock header, a leaf or a hook-context method: the scenarios read what the engine holds (a holder's
 * time left and whole duration, the time to its aura's next tick) and judge it against the client's own numbers.
 */

namespace Harness
{
    namespace
    {
        /**
         * What the two scenarios share: a level 85 human warlock with Improved Life Tap (talent 11110, so that
         * Affliction is his primary tree, which teaches Unstable Affliction and brings Shadow Mastery, 87339), Precision
         * (13843, put on him by call, so that no hit can miss) and a crit aura (23434) at -100 put on him by call, so
         * that no tick or hit crits. His haste is none: Corruption lasts its 18 s and ticks every 3 s, Unstable
         * Affliction its 15 s and every 3 s. He holds no Fel Armor, which would heal him for part of what he deals, and
         * no Dark Intent. Each scenario's steps are waits whose acts are in ReadOwn, so that a step may last as long as
         * its cast or its channel needs; a read of a holder on the Camel is its time left, its whole duration and the
         * time to its next tick (PeriodicOf), and its age is the whole duration less the time left, which a refresh makes
         * young again.
         */
        class WarlockRefreshScenario : public StagedWarlockScenario
        {
        public:
            WarlockRefreshScenario(char const* name, int order, char const* ownCategory)
                : StagedWarlockScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kPrecision = 13843;         ///< +6% spell hit, put on him by call so that a hit cannot miss
            static constexpr uint32 kImprovedLifeTap = 11110;   ///< an Affliction talent of the first tier
            static constexpr uint32 kShadowMastery = 87339;     ///< +30% Shadow damage done, which Affliction as his primary tree brings
            static constexpr uint32 kCorruption = 172;
            static constexpr uint32 kUnstableAffliction = 30108;
            static constexpr uint32 kShadowBolt = 686;
            static constexpr uint32 kDrainLife = 689;
            static constexpr uint32 kDrainSoul = 1120;
            static constexpr uint32 kEverlasting = 47203;       ///< Everlasting Affliction rank 3: a chance of 100 to refresh Corruption
            static constexpr uint32 kPandemic = 85100;          ///< Pandemic rank 2: a chance of 100 to refresh Unstable Affliction

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return { { kImprovedLifeTap, 0 } };
            }

            /// The talent whose passive aura he is given when the spells he is taught leave him without it; 0 for none.
            virtual uint32 PassiveTalent() const { return 0; }

            void AfterStage(Player& p) override
            {
                PutAura(&p, kPrecision);
                int32 points = -kCritAuraPoints;
                p.CastCustomSpell(&p, kCritAura, &points, NULL, NULL, true);
                m_rec.Note("Precision (" + U(kPrecision) + ") put on him by call; his crit aura (" + U(kCritAura) + ") at " + std::to_string(points) +
                           " by call: " + (p.HasAura(kCritAura) ? "held" : "not held") + "; Shadow Mastery (" + U(kShadowMastery) + "): " +
                           (p.HasAura(kShadowMastery) ? "held" : "not held"));
                if (uint32 const talent = PassiveTalent())
                {
                    bool const taught = p.HasAura(talent);
                    if (!taught)
                    {
                        PutAura(&p, talent);
                    }
                    m_rec.Note("his " + U(talent) + (taught ? " came with the spells he is taught" : " put on him by call") + ": " + HolderOf(&p, talent));
                }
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

            /// A holder of the warlock's on the Camel as a read keeps it: whether it is held, its whole duration, its
            /// time left and the time to its next tick.
            struct Dot
            {
                bool held = false;
                int64 whole = 0;
                int64 left = 0;
                int64 timer = 0;
                int64 period = 0;

                /// The time since the holder was made or refreshed: its whole duration less its time left.
                int64 Age() const { return whole - left; }
            };

            /// `spell`'s holder on `camel`.
            static Dot ReadDot(Unit* camel, uint32 spell)
            {
                Dot dot;
                int32 period = 0, timer = 0, duration = 0, whole = 0;
                if (PeriodicOf(camel, spell, period, timer, duration, whole))
                {
                    dot.held = true;
                    dot.whole = whole;
                    dot.left = duration;
                    dot.timer = timer;
                    dot.period = period;
                }
                return dot;
            }

            /// The read of `spell`'s holder on `camel` kept in step k's reads under `prefix`, and noted.
            void KeepDot(St& st, uint32 k, std::string const& prefix, Unit* camel, uint32 spell)
            {
                Dot const dot = ReadDot(camel, spell);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads[prefix + ".held"] = dot.held ? 1 : 0;
                reads[prefix + ".whole"] = dot.whole;
                reads[prefix + ".left"] = dot.left;
                reads[prefix + ".timer"] = dot.timer;
                reads[prefix + ".period"] = dot.period;
                m_rec.Note(prefix + ": the Camel's " + U(spell) + (dot.held ? ", whole " + std::to_string(dot.whole) + " ms, left " +
                           std::to_string(dot.left) + " ms, " + std::to_string(dot.timer) + " ms to its next tick of " + std::to_string(dot.period)
                                                                  : std::string(" is not held")));
            }

            /// The read of `spell`'s holder kept in step k under `prefix`; a holder not held when none was kept.
            static Dot KeptDot(St const& st, uint32 k, char const* prefix)
            {
                std::string const key = prefix;
                Dot dot;
                dot.held = Kept(st, k, (key + ".held").c_str()) == 1;
                dot.whole = Kept(st, k, (key + ".whole").c_str());
                dot.left = Kept(st, k, (key + ".left").c_str());
                dot.timer = Kept(st, k, (key + ".timer").c_str());
                dot.period = Kept(st, k, (key + ".period").c_str());
                return dot;
            }

            /// `value` to the nearest 100 ms, the way the record prints a time.
            static int64 Round(int64 value)
            {
                return value >= 0 ? (value + 50) / 100 * 100 : -((-value + 50) / 100 * 100);
            }

            /// Whether a refresh at a damaging tick of Drain Soul shows in `dot`, read within a second of it: the holder is
            /// young (its age under a second) and its whole duration is `base` plus the time its next tick had when the
            /// refresh came, a time within one period that the time to that tick at the read names to within 900 ms (the
            /// read comes that long or less after the refresh).
            static bool Refreshed(Dot const& dot, int64 base)
            {
                int64 const carry = dot.whole - base;
                return dot.held && dot.Age() <= 1000 && carry > 0 && carry <= dot.period && carry - dot.timer >= 0 && carry - dot.timer <= 900;
            }

            /// The prints of every spell the two scenarios reach: the dots, the drains and the bolt, the two talents and the
            /// scripts' spells, Shadow Mastery, Improved Life Tap, Precision and the crit aura.
            static std::vector<SpellPrint> RefreshPrints()
            {
                return {
                    // 172: 49 fields, fnv d737c349
                    { 172, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1043609944 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 689: 49 fields, fnv 77210027
                    { 689, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1040455827 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 89653: 26 fields, fnv d429812f
                    { 89653, { { "eff0.present", 1 }, { "eff0.Effect", 136 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 8796093022208 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 686: 26 fields, fnv 6ec63164
                    { 686, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1061226021 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 1120: 49 fields, fnv 5d0fcd98
                    { 1120, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1052870967 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 25 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
                    // 30108: 49 fields, fnv b5d76f6a
                    { 30108, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 3 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectBasePoints", 110 }, { "eff1.EffectBonusCoefficient", 1045220557 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 47203: 49 fields, fnv d133a6ed
                    { 47203, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 47422 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 7 }, { "eff1.EffectSpellClassMask.Flags", 141905719459842 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 47422: 26 fields, fnv c8898861
                    { 47422, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 85100: 49 fields, fnv 3d781a84
                    { 85100, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 68719477762 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -500 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 21 }, { "eff1.EffectSpellClassMask.Flags", 2207618466816 }, { "eff1.EffectSpellClassMask.Flags2", 2560 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 92931: 26 fields, fnv c8898861
                    { 92931, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 87339: 26 fields, fnv d2f9b333
                    { 87339, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 32 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 18182: 26 fields, fnv 9082b969
                    { 18182, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 262144 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 13843: 49 fields, fnv c66a1548
                    { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 23434: 26 fields, fnv 6bb46cc2
                    { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }
        };

        /**
         * S1328 `warlock-everlasting-refresh`: Everlasting Affliction rank 3 (47203, a chance of 100 and a proc at the
         * cast's hit of Drain Life, Drain Soul's out of the world's row since 22.16.026), Corruption (172) at the Camel
         * ten yards ahead by a level 85 human warlock with no haste (18 s whole, a tick every 3 s) and no spell power;
         * his mana is set to its maximum before each cast and his health to half before Drain Life (so that no heal is
         * cut by his full health), which makes it a scenario that heals. A channel is cast at the next update, so each
         * step is long enough for its ticks. Steps, each a wait whose act is named; Corruption ticks at about 3.3 s and
         * every 3 s after it:
         *  1. at 0.3 s: Corruption at the Camel;                                       the step lasts 4 s;
         *  2. at 4.3 s: Corruption read (about 2 s to its next tick), his health to half, then Drain Life at the Camel,
         *     a channel of 3 s with a tick every second whose hit procs Everlasting Affliction; read 0.3 s after;
         *                                                                              the step lasts 4 s;
         *  3. at 8.3 s: Corruption read (4 s old), then Shadow Bolt at the Camel (1.7 s and its flight);
         *                                                                              the step lasts 4.4 s;
         *  4. at 12.7 s: Corruption read, then Drain Soul at the Camel, a channel of 15 s with a tick every 3 s; read 0.3
         *     s after, at its hit;                                                    the step lasts 3.6 s;
         *  5. at 16.3 s: Corruption read, after the first tick of Drain Soul;         the step lasts 3 s;
         *  6. at 19.3 s: Corruption read, after its second tick;                      the step lasts 1 s;
         *  7. at 20.3 s: the channel ended by call.
         *
         * `everlasting`: `everlasting=life=<whole>/<carry>/<due>/<left of it>,shadowbolt=<what its age gained>,
         * soul=<what the age gained at the hit>/<age after the first tick>:<carry>/<age after the second tick>:<carry>`,
         * the times to the nearest 100 ms. OK when a Drain Life cast at a Corruption 2 s from its next tick makes the
         * Corruption last its 18 s again after that tick (the whole duration 18 s plus the time to the tick, which the
         * read before the cast names: within 300 ms, the cast and its hit being within 300 ms of each other), with a
         * time left within 300 ms of it, and no second refresh at its ticks; a Shadow Bolt at the Corruption 4 s after
         * that refresh leaves its age growing by the 4.4 s that passed (nothing refreshed it); a Drain Soul does not
         * refresh it at its hit (the age grows by the 0.3 s) and refreshes it after each of its first two ticks (the age
         * under a second, the whole duration 18 s plus the time to the next tick the refresh found, which the time to that
         * tick at the read names within 900 ms). The master's script refreshed by the holder's maximum and carried no
         * tick (the whole duration stays 18 s: BUG), and at world 22.16.026 neither Shadow Bolt nor Drain Soul's hit
         * procs the talent, and nothing refreshes at Drain Soul's ticks (BUG): the Shadow Bolt line is unchanged.
         */
        class WarlockEverlastingRefresh : public WarlockRefreshScenario
        {
        public:
            WarlockEverlastingRefresh() : WarlockRefreshScenario("warlock-everlasting-refresh", 1328, "everlasting") {}

        protected:
            std::vector<uint32> Spells() const override { return { kCorruption, kDrainLife, kDrainSoul, kShadowBolt, kEverlasting }; }
            uint32 PassiveTalent() const override { return kEverlasting; }
            bool Heals() const override { return true; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kCorruptionMs), Wait(kLifeMs), Wait(kBoltMs), Wait(kSoulMs), Wait(kFirstTickMs), Wait(kSecondTickMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override { return RefreshPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    if (k == kCorruption0 || k == kLife || k == kSoul)
                    {
                        KeepDot(st, k, "post", camel, kCorruption);
                    }
                    return;
                }
                reads["ran"] = 1;
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                if (k == kCorruption0)
                {
                    reads["passive"] = p->HasAura(kEverlasting) ? 1 : 0;
                    reads["cast"] = int64(CastAsHandler(p, kCorruption, camel, uint8(k + 1)));
                    m_rec.Note("he casts Corruption: cast " + U(uint32(reads["cast"])) + "; his " + U(kEverlasting) + " " + HolderOf(p, kEverlasting));
                }
                else if (k == kLife)
                {
                    KeepDot(st, k, "pre", camel, kCorruption);
                    p->SetHealth(p->GetMaxHealth() / 2);
                    reads["cast"] = int64(CastAsHandler(p, kDrainLife, camel, uint8(k + 1)));
                    m_rec.Note("his health " + U(p->GetHealth()) + " of " + U(p->GetMaxHealth()) + " set to half by call; he casts Drain Life: cast " +
                               U(uint32(reads["cast"])));
                }
                else if (k == kBolt)
                {
                    KeepDot(st, k, "pre", camel, kCorruption);
                    reads["cast"] = int64(CastAsHandler(p, kShadowBolt, camel, uint8(k + 1)));
                    m_rec.Note("he casts Shadow Bolt: cast " + U(uint32(reads["cast"])));
                }
                else if (k == kSoul)
                {
                    KeepDot(st, k, "pre", camel, kCorruption);
                    reads["cast"] = int64(CastAsHandler(p, kDrainSoul, camel, uint8(k + 1)));
                    m_rec.Note("he casts Drain Soul: cast " + U(uint32(reads["cast"])));
                }
                else if (k == kFirstTick || k == kSecondTick)
                {
                    KeepDot(st, k, "tick", camel, kCorruption);
                }
                else if (k == kEnd)
                {
                    p->InterruptNonMeleeSpells(false);
                    reads["ended"] = camel->HasAura(kDrainSoul) ? 0 : 1;
                    m_rec.Note(std::string("his channel ended by call: ") + (reads["ended"] ? "the Camel no longer holds Drain Soul" : "the Camel still holds Drain Soul"));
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
                Dot const first = KeptDot(st, kCorruption0, "post");
                ran = ran && Kept(st, kCorruption0, "cast") == int64(kCorruption) && Kept(st, kCorruption0, "passive") == 1 &&
                      Kept(st, kLife, "cast") == int64(kDrainLife) && Kept(st, kBolt, "cast") == int64(kShadowBolt) &&
                      Kept(st, kSoul, "cast") == int64(kDrainSoul) && first.held && first.whole == 6 * kCorruptionPeriod &&
                      first.period == kCorruptionPeriod;

                // Drain Life at a Corruption about 2 s from its next tick: the whole duration again after that tick.
                Dot const before = KeptDot(st, kLife, "pre");
                Dot const after = KeptDot(st, kLife, "post");
                Dot const later = KeptDot(st, kBolt, "pre");
                int64 const lifeCarry = later.whole - first.whole;
                bool const life = before.held && after.held && later.held && before.whole == first.whole && lifeCarry >= before.timer - 600 &&
                                  lifeCarry <= before.timer && later.Age() > after.Age();

                // Shadow Bolt 4 s on: nothing refreshes the Corruption, whose age grows by what passed.
                Dot const boltBefore = KeptDot(st, kBolt, "pre");
                Dot const boltAfter = KeptDot(st, kSoul, "pre");
                int64 const boltGain = boltAfter.Age() - boltBefore.Age();
                bool const bolt = boltBefore.held && boltAfter.held && boltGain >= int64(kBoltMs) - 400;

                // Drain Soul: none at its hit, one after each of its first two ticks.
                Dot const hitBefore = KeptDot(st, kSoul, "pre");
                Dot const hitAfter = KeptDot(st, kSoul, "post");
                Dot const tick1 = KeptDot(st, kFirstTick, "tick");
                Dot const tick2 = KeptDot(st, kSecondTick, "tick");
                int64 const hitGain = hitAfter.Age() - hitBefore.Age();
                bool const atHit = hitBefore.held && hitAfter.held && hitGain >= 200;
                bool const soul = atHit && Refreshed(tick1, first.whole) && Refreshed(tick2, first.whole);

                bool const ok = ran && life && bolt && soul;
                std::string const value = "everlasting=life=" + std::to_string(Round(after.whole)) + "/" + std::to_string(Round(lifeCarry)) + "/" +
                                          std::to_string(Round(before.timer)) + "/" + std::to_string(Round(after.left)) + ",shadowbolt=" +
                                          std::to_string(Round(boltGain)) + ",soul=" + std::to_string(Round(hitGain)) + "/" +
                                          std::to_string(Round(tick1.Age())) + ":" + std::to_string(Round(tick1.whole - first.whole)) + "/" +
                                          std::to_string(Round(tick2.Age())) + ":" + std::to_string(Round(tick2.whole - first.whole));
                std::string const detail =
                    "a Drain Life (" + U(kDrainLife) + ") at the Camel's Corruption (" + U(kCorruption) + ") two seconds from its next tick makes it last its " +
                    "18 s again after that tick (the whole duration 18 s plus the time to the tick, within 600 ms of the read before the cast), with no "
                    "second refresh at the channel's ticks; a Shadow Bolt (" + U(kShadowBolt) + ") four seconds on refreshes nothing; a Drain Soul (" + U(kDrainSoul) +
                    ") refreshes it after each damaging tick and not at its hit, the whole duration being 18 s plus the time to the next tick the refresh " +
                    "found; the 3.3.5 code refreshed by the holder's maximum and carried no tick, and nothing refreshes at Drain Soul's ticks";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr int32 kCorruptionPeriod = 3000;    ///< Corruption's period, the client's: its 18 s are six of them
            static constexpr uint32 kCorruptionMs = 4000;       ///< the first step: Corruption cast, its tick at about 3.3 s passed by the next step's act
            static constexpr uint32 kLifeMs = 4000;             ///< Drain Life's channel of 3 s and the Corruption's tick at about 6.3 s
            static constexpr uint32 kBoltMs = 4400;             ///< Shadow Bolt's 1.7 s and flight, and the ticks at about 9.3 s and 12.3 s
            static constexpr uint32 kSoulMs = 3600;             ///< to 16.3 s, 0.5 s after the first tick of Drain Soul
            static constexpr uint32 kFirstTickMs = 3000;        ///< to 19.3 s, 0.5 s after its second tick
            static constexpr uint32 kSecondTickMs = 1000;
            static constexpr uint32 kEndMs = 1000;
            static constexpr size_t kSteps = 7;
            static constexpr uint32 kCorruption0 = 0;
            static constexpr uint32 kLife = 1;
            static constexpr uint32 kBolt = 2;
            static constexpr uint32 kSoul = 3;
            static constexpr uint32 kFirstTick = 4;
            static constexpr uint32 kSecondTick = 5;
            static constexpr uint32 kEnd = 6;
        };

        /**
         * S1329 `warlock-pandemic`: Pandemic rank 2 (85100: a chance of 100), Unstable Affliction (30108) at the Camel
         * ten yards ahead by a level 85 human warlock with no haste (15 s whole, a tick every 3 s) and no spell power, then
         * Drain Soul (1120) at the Camel with its health set to 20% of its maximum, below the 25% of the spell's third
         * effect. His mana is set to its maximum before each cast. Unstable Affliction is cast for 1.5 s and ticks at about
         * 4.8 s and every 3 s after it; Drain Soul ticks every 3 s from about 9.3 s, about 1.5 s from each of its ticks.
         * Steps, each a wait whose act is named:
         *  1. at 0.3 s: Unstable Affliction at the Camel;                               the step lasts 6 s;
         *  2. at 6.3 s: the word and the tick of his Unstable Affliction read, his spell power raised by 1000 by call, the
         *     Camel's health set to 20%, then Drain Soul at the Camel; read 0.3 s after;
         *                                                                              the step lasts 3.4 s;
         *  3. at 9.7 s: Unstable Affliction read, after the first tick of Drain Soul; the step lasts 3 s;
         *  4. at 12.7 s: read, after the second tick;                                  the step lasts 3 s;
         *  5. at 15.7 s: read, after the third tick, then the Camel's health set to 30%, above the 25%;
         *                                                                              the step lasts 3 s;
         *  6. at 18.7 s: read, after the fourth tick, which finds the Camel at 30%;    the step lasts 1 s;
         *  7. at 19.7 s: the channel ended by call.
         *
         * `pandemic`: `pandemic=ua=<whole>/<carry>/<due>/<left>,ticks=<age>:<carry>/<age>:<carry>/<age>:<carry>,
         * above=<the age after the fourth tick>,word=<the word before>/<its rise after each of the three ticks>,
         * tick=<the tick before>/<the tick after the first>`, the times to the nearest 100 ms. OK when, after each of the
         * first three ticks of Drain Soul (the Camel at 20%), Unstable Affliction is young (its age under a second) and its
         * whole duration is its 15 s plus the time its next tick had when the refresh came (the time to that tick at the
         * read plus the time since the refresh, within 900 ms), its word has risen by 1,800 (9 x 0.2 x the 1,000 spell
         * power he gained after the cast: the backlash reckoned again, within two points) and its tick has risen; and
         * after the fourth (the Camel at 30%) it is not refreshed: its age is the time since the third refresh, over 3 s.
         * The master has no refresh: the whole duration stays 15 s, the age grows, the word is not kept and the tick does
         * not rise (BUG), and the holder is gone at its 15 s, before the fourth tick's read.
         */
        class WarlockPandemicRefresh : public WarlockRefreshScenario
        {
        public:
            WarlockPandemicRefresh() : WarlockRefreshScenario("warlock-pandemic", 1329, "pandemic") {}

        protected:
            std::vector<uint32> Spells() const override { return { kUnstableAffliction, kDrainSoul, kPandemic }; }

            /// The word of the periodic effect of the warlock's Unstable Affliction on the Camel (the backlash a dispel
            /// of it will cast, which the holder keeps there where the engine's own legacy case keeps none: 0) and the
            /// aura's amount (a tick), kept in step k's reads as `word` and `amount`; -1 for no holder.
            void KeepWord(St& st, uint32 k, Creature* camel, Player* p)
            {
                SpellAuraHolder* holder = camel->GetSpellAuraHolder(kUnstableAffliction, p->GetObjectGuid());
                Aura* aura = holder ? holder->GetAuraByEffectIndex(kPeriodic) : NULL;
                st.seen[k].reads["word"] = holder ? int64(holder->ScriptWord(kPeriodic)) : -1;
                st.seen[k].reads["amount"] = aura ? int64(aura->GetModifier()->m_amount) : -1;
                m_rec.Note("the word of his " + U(kUnstableAffliction) + " " + std::to_string(st.seen[k].reads["word"]) + ", its tick " +
                           std::to_string(st.seen[k].reads["amount"]) + " (-1 for none)");
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kAfflictionMs), Wait(kSoulMs), Wait(kThirdMs), Wait(kThirdMs), Wait(kThirdMs), Wait(kLastMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override { return RefreshPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    if (k == kAffliction)
                    {
                        KeepDot(st, k, "post", camel, kUnstableAffliction);
                    }
                    return;
                }
                reads["ran"] = 1;
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                if (k == kAffliction)
                {
                    reads["pandemic"] = p->HasSpell(kPandemic) ? 1 : 0;
                    reads["cast"] = int64(CastAsHandler(p, kUnstableAffliction, camel, uint8(k + 1)));
                    m_rec.Note(std::string("he knows Pandemic (") + U(kPandemic) + "): " + (reads["pandemic"] ? "yes" : "no") + "; he casts Unstable Affliction: cast " +
                               U(uint32(reads["cast"])));
                }
                else if (k == kSoul)
                {
                    KeepDot(st, k, "pre", camel, kUnstableAffliction);
                    KeepWord(st, k, camel, p);
                    p->ApplySpellPowerBonus(kExtraPower, true);
                    m_rec.Note("his spell power raised by " + std::to_string(kExtraPower) + " by call, after the Unstable Affliction was made");
                    camel->SetHealth(camel->GetMaxHealth() * kLowPercent / 100);
                    reads["camelHealth"] = camel->GetHealth();
                    reads["camelMax"] = camel->GetMaxHealth();
                    reads["cast"] = int64(CastAsHandler(p, kDrainSoul, camel, uint8(k + 1)));
                    m_rec.Note("the Camel's health " + U(camel->GetHealth()) + " of " + U(camel->GetMaxHealth()) + " set to " + U(kLowPercent) +
                               "% by call; he casts Drain Soul: cast " + U(uint32(reads["cast"])));
                }
                else if (k == kFirst || k == kSecond || k == kThird || k == kFourth)
                {
                    KeepDot(st, k, "tick", camel, kUnstableAffliction);
                    KeepWord(st, k, camel, p);
                    if (k == kThird)
                    {
                        camel->SetHealth(camel->GetMaxHealth() * kHighPercent / 100);
                        reads["camelHealth"] = camel->GetHealth();
                        reads["camelMax"] = camel->GetMaxHealth();
                        m_rec.Note("the Camel's health " + U(camel->GetHealth()) + " of " + U(camel->GetMaxHealth()) + " set to " + U(kHighPercent) +
                                   "% by call, between two ticks of the channel");
                    }
                }
                else if (k == kEnd)
                {
                    p->InterruptNonMeleeSpells(false);
                    reads["ended"] = camel->HasAura(kDrainSoul) ? 0 : 1;
                    m_rec.Note(std::string("his channel ended by call: ") + (reads["ended"] ? "the Camel no longer holds Drain Soul" : "the Camel still holds Drain Soul"));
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
                Dot const first = KeptDot(st, kSoul, "pre");
                ran = ran && Kept(st, kAffliction, "pandemic") == 1 && Kept(st, kAffliction, "cast") == int64(kUnstableAffliction) &&
                      Kept(st, kSoul, "cast") == int64(kDrainSoul) && first.held && first.whole == kWholeMs && first.period == kPeriodMs;

                // After each of the first three ticks (the Camel at 20%) the dot is refreshed; after the fourth (30%) it is not.
                Dot const tick1 = KeptDot(st, kFirst, "tick");
                Dot const tick2 = KeptDot(st, kSecond, "tick");
                Dot const tick3 = KeptDot(st, kThird, "tick");
                Dot const tick4 = KeptDot(st, kFourth, "tick");
                bool const refreshed = Refreshed(tick1, first.whole) && Refreshed(tick2, first.whole) && Refreshed(tick3, first.whole);
                bool const above = tick4.held && tick4.Age() >= 3000;

                // The refresh re-reads his numbers: the word his Unstable Affliction keeps rises by what the spell power he
                // gained adds to the backlash (within two points: the fraction is cut off), and the tick rises with it.
                int64 const word0 = Kept(st, kSoul, "word");
                int64 const amount0 = Kept(st, kSoul, "amount");
                bool reread = word0 > 0 && amount0 > 0;
                for (uint32 k = kFirst; k <= kThird; ++k)
                {
                    int64 const gain = Kept(st, k, "word") - word0;
                    reread = reread && gain >= kBacklashGain - 2 && gain <= kBacklashGain + 2 && Kept(st, k, "amount") > amount0;
                }

                bool const ok = ran && refreshed && above && reread;
                std::string const value = "pandemic=ua=" + std::to_string(Round(tick1.whole)) + "/" + std::to_string(Round(tick1.whole - first.whole)) + "/" +
                                          std::to_string(Round(tick1.timer)) + "/" + std::to_string(Round(tick1.left)) + ",ticks=" +
                                          std::to_string(Round(tick1.Age())) + ":" + std::to_string(Round(tick1.whole - first.whole)) + "/" +
                                          std::to_string(Round(tick2.Age())) + ":" + std::to_string(Round(tick2.whole - first.whole)) + "/" +
                                          std::to_string(Round(tick3.Age())) + ":" + std::to_string(Round(tick3.whole - first.whole)) + ",above=" +
                                          (tick4.held ? std::to_string(Round(tick4.Age())) : std::string("none")) + ",word=" +
                                          std::to_string(word0) + "/" + std::to_string(Kept(st, kFirst, "word") - word0) + "/" +
                                          std::to_string(Kept(st, kSecond, "word") - word0) + "/" + std::to_string(Kept(st, kThird, "word") - word0) +
                                          ",tick=" + std::to_string(amount0) + "/" + std::to_string(Kept(st, kFirst, "amount"));
                std::string const detail =
                    "each damaging tick of Drain Soul (" + U(kDrainSoul) + ") at the Camel below 25% of its health, with Pandemic (" + U(kPandemic) +
                    ") at its chance of 100, refreshes his Unstable Affliction (" + U(kUnstableAffliction) + "): the whole duration 15 s plus the time to its next tick " +
                    "at the refresh, its age under a second after the tick, the word that keeps the backlash a dispel casts and the tick both reckoned again "
                    "with the spell power he gained after the cast (nine times 0.2 of it more in the word); a tick at the Camel at 30% refreshes nothing; "
                    "the 3.3.5 code has no such refresh";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr int32 kWholeMs = 15000;            ///< Unstable Affliction's duration, the client's
            static constexpr int32 kPeriodMs = 3000;            ///< and its period
            static constexpr SpellEffectIndex kPeriodic = EFFECT_INDEX_1;   ///< its periodic damage effect, whose word keeps the backlash
            static constexpr int32 kExtraPower = 1000;          ///< the spell power he gains after the Unstable Affliction is made
            /// The backlash gained by that spell power: nine times 0.2, the coefficient of the periodic effect, of it.
            static constexpr int64 kBacklashGain = 1800;
            static constexpr uint32 kLowPercent = 20;           ///< under the 25% of Drain Soul's third effect
            static constexpr uint32 kHighPercent = 30;          ///< over it
            static constexpr uint32 kAfflictionMs = 6000;       ///< Unstable Affliction's 1.5 s cast, and its ticks at about 4.8 s
            static constexpr uint32 kSoulMs = 3400;             ///< to 9.7 s, 0.4 s after the first tick of Drain Soul
            static constexpr uint32 kThirdMs = 3000;            ///< one tick of Drain Soul
            static constexpr uint32 kLastMs = 1000;
            static constexpr uint32 kEndMs = 1000;
            static constexpr size_t kSteps = 7;
            static constexpr uint32 kAffliction = 0;
            static constexpr uint32 kFirst = 2;
            static constexpr uint32 kSecond = 3;
            static constexpr uint32 kThird = 4;
            static constexpr uint32 kFourth = 5;
            static constexpr uint32 kEnd = 6;
            static constexpr uint32 kSoul = 1;
        };
    }

    void RegisterWarlockRefreshesScenarios(Runner& r)
    {
        r.Register(new WarlockEverlastingRefresh());
        r.Register(new WarlockPandemicRefresh());
    }
}
