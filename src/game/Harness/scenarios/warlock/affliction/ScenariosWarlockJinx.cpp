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
#include "data/dbc/DBCStores.h"
#include "spells/pipeline/Spell.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarlockJinx.cpp
 * @brief The warlock's Jinx scenarios, orders 1338 and 1339: his Curse of the Elements casts a 3.5 s copy of itself at the
 * enemies around the cursed unit at each of its ticks (never at the cursed unit), and his Curse of Weakness puts a
 * percent more cost on the abilities of the power its target uses while it stands. Neither file nor scenario names a
 * warlock header, a leaf or a hook-context method: the scenarios read what the engine holds (the Camels' holders, the
 * cost the engine reckons for a rage ability) and judge it against the client's own numbers.
 */

namespace Harness
{
    namespace
    {
        /**
         * What the two scenarios share: a level 85 human warlock with Improved Life Tap (talent 11110, so that Affliction is
         * his primary tree, which brings Shadow Mastery, 87339); no Fel Armor, which would heal him for part of what he
         * deals, no haste, no spell power (nothing here deals damage). The talent the scenario stages (Jinx) is taught to him
         * as a spell and put on him by call when learning it left him without its passive aura; the curses he casts are
         * taught to him as well. The Camels (level 85) each hold Hit Me (100446) from their spawn, so that no cast at them can
         * miss, whoever casts it: A ten yards ahead of him, B beside it, and in 1338 C farther along the same line. Every
         * step is a wait whose act is in ReadOwn, so that a step may last as long as the ticks it waits for need.
         */
        class WarlockJinxScenario : public StagedWarlockScenario
        {
        public:
            WarlockJinxScenario(char const* name, int order, char const* ownCategory)
                : StagedWarlockScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kImprovedLifeTap = 11110;   ///< an Affliction talent of the first tier
            static constexpr uint32 kShadowMastery = 87339;     ///< +30% Shadow damage done, which Affliction as his primary tree brings
            static constexpr uint32 kJinx1 = 18179;             ///< Jinx rank 1: 20 yards, 5 percent, 15 targets
            static constexpr uint32 kJinx2 = 85479;             ///< Jinx rank 2: 40 yards, 10 percent
            static constexpr uint32 kElements = 1490;           ///< Curse of the Elements: a dummy tick every 2 s from its application
            static constexpr uint32 kTongues = 1714;            ///< Curse of Tongues: another curse, which takes the Elements' place
            static constexpr uint32 kWeakness = 702;            ///< Curse of Weakness
            static constexpr uint32 kSecondary1 = 85547;        ///< Jinx rank 1's curse: 3.5 s, 20 yards around a point
            static constexpr uint32 kSecondary2 = 86105;        ///< Jinx rank 2's curse: 3.5 s, 40 yards around a point
            static constexpr uint32 kRageAura = 85539;          ///< Jinx's cost aura for rage; 85540 energy, 85541 runic power, 85542 focus
            static constexpr uint32 kEnergyAura = 85540;
            static constexpr uint32 kRunicPowerAura = 85541;
            static constexpr uint32 kFocusAura = 85542;
            static constexpr uint32 kHeroicStrike = 78;         ///< a rage ability of the client's data (300 rage in its units), whose cost the engine reckons
            static constexpr uint32 kHitMe = 100446;            ///< +20% spell hit against its holder, which each Camel casts on itself
            static constexpr float kBesideYards = 8.0f;         ///< B stands this many yards to one side of A
            static constexpr float kFarYards = 25.0f;           ///< C stands this many yards to the other side of A

            static constexpr uint32 kCamelA = 0;
            static constexpr uint32 kCamelB = 1;
            static constexpr uint32 kCamelC = 2;

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return { { kImprovedLifeTap, 0 } };
            }

            uint32 TargetAura() const override { return kHitMe; }

            void AfterStage(Player& p) override
            {
                bool const taught = p.Auras().HasAura(kJinx2);
                if (!taught)
                {
                    PutAura(&p, kJinx2);
                }
                m_rec.Note("Shadow Mastery (" + U(kShadowMastery) + "): " + (p.Auras().HasAura(kShadowMastery) ? "held" : "not held") + "; his Jinx (" + U(kJinx2) +
                           (taught ? ") came with the spells he is taught: " : ") put on him by call: ") + HolderOf(&p, kJinx2));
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

            /// 1 when `unit` holds the aura `spell` cast by `caster`, else 0.
            static int64 HoldsOwn(Unit const* unit, uint32 spell, ObjectGuid caster)
            {
                return unit && unit->Auras().GetSpellAuraHolder(spell, caster) ? 1 : 0;
            }

            /// The whole duration, in ms, of `spell`'s holder on `unit` that `caster` cast; -1 when there is none.
            static int64 WholeOn(Unit const* unit, uint32 spell, ObjectGuid caster)
            {
                SpellAuraHolder const* holder = unit ? unit->Auras().GetSpellAuraHolder(spell, caster) : NULL;
                return holder ? int64(holder->GetAuraMaxDuration()) : -1;
            }

            /// The time, in ms, `spell`'s holder on `unit` that `caster` cast has left; -1 when there is none.
            static int64 LeftOn(Unit const* unit, uint32 spell, ObjectGuid caster)
            {
                SpellAuraHolder const* holder = unit ? unit->Auras().GetSpellAuraHolder(spell, caster) : NULL;
                return holder ? int64(holder->GetAuraDuration()) : -1;
            }

            /// The amount of the first aura of `spell`'s holder on `unit` that `caster` cast; -1 when there is none.
            static int64 AmountOn(Unit const* unit, uint32 spell, ObjectGuid caster)
            {
                SpellAuraHolder* holder = unit ? unit->Auras().GetSpellAuraHolder(spell, caster) : NULL;
                Aura* aura = holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
                return aura ? int64(aura->GetModifier()->m_amount) : -1;
            }

            /// "yes" or "no" for a 0 or 1 read.
            static std::string YesNo(int64 held)
            {
                return held == 1 ? "yes" : "no";
            }

            /// His cast of `spell` at `target` as the cast handler takes it (CastAsHandler), his mana set to its maximum first;
            /// the spell it answered.
            int64 Cast(Player* p, uint32 spell, Unit* target, uint32 k)
            {
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                return int64(CastAsHandler(p, spell, target, uint8(k + 1)));
            }

            /// The Camel of index `camel` in `st`.
            Creature* CamelOf(St const& st, uint32 camel)
            {
                return camel < st.targets.size() ? Get(st.targets[camel]) : NULL;
            }

            /// The fingerprints of every spell the two scenarios stage or reach.
            static std::vector<SpellPrint> JinxPrints()
            {
                return {
                    // 85479: 49 fields, fnv 2881a685
                    { 85479, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.EffectSpellClassMask.Flags", 32768 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 18179: 72 fields, fnv 8b55b8ce
                    { 18179, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.EffectSpellClassMask.Flags", 32768 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 15 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
                    // 1490: 72 fields, fnv 4bc3085d
                    { 1490, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 22 }, { "eff0.EffectBasePoints", -45 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 87 }, { "eff1.EffectBasePoints", 8 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 226 }, { "eff2.EffectAuraPeriod", 2000 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                    // 86105: 49 fields, fnv 61a71c12
                    { 86105, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.EffectRadiusIndex_1", 23 }, { "eff0.ImplicitTarget_0", 87 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 22 }, { "eff1.EffectBasePoints", -45 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.EffectRadiusIndex_1", 23 }, { "eff1.ImplicitTarget_0", 87 }, { "eff1.ImplicitTarget_1", 16 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 85547: 49 fields, fnv 450c2faa
                    { 85547, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 22 }, { "eff0.EffectBasePoints", -45 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.EffectRadiusIndex_1", 9 }, { "eff0.ImplicitTarget_0", 87 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 87 }, { "eff1.EffectBasePoints", 8 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.EffectRadiusIndex_1", 9 }, { "eff1.ImplicitTarget_0", 87 }, { "eff1.ImplicitTarget_1", 16 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 702: 26 fields, fnv 8231c667
                    { 702, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 1714: 49 fields, fnv 8c2ef312
                    { 1714, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 216 }, { "eff0.EffectBasePoints", -30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 75 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 8 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 85539: 26 fields, fnv 2b5931fc
                    { 85539, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 72 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectMiscValue_1", 2 }, { "eff0.EffectSpellClassMask.Flags", 32768 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 85540: 26 fields, fnv b701a006
                    { 85540, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 72 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectMiscValue_1", 8 }, { "eff0.EffectSpellClassMask.Flags", 32768 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 85541: 26 fields, fnv 325e67c6
                    { 85541, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 72 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectMiscValue_1", 64 }, { "eff0.EffectSpellClassMask.Flags", 32768 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 85542: 26 fields, fnv 64af021a
                    { 85542, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 72 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectMiscValue_1", 4 }, { "eff0.EffectSpellClassMask.Flags", 32768 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 87339: 26 fields, fnv d2f9b333
                    { 87339, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 32 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 18182: 26 fields, fnv 9082b969
                    { 18182, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 262144 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 100446: 72 fields, fnv d831e1e8
                    { 100446, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 49 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 184 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 186 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                    // 78: 49 fields, fnv 9ebf1251
                    { 78, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 60 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1056964608 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                };
            }
        };

        /**
         * S1338 `warlock-jinx-elements`: Jinx rank 2 (85479), Curse of the Elements at Camel A with B eight yards to one side of
         * it and C twenty-five yards to the other (both inside the 40 yards of rank 2's secondary, C outside the 20 of rank
         * 1's). Steps, each a wait whose act is named:
         *  1. at 0.3 s: the Elements at A (instant, a tick at its application); read 0.3 s after;           the step lasts 2 s;
         *  2. at 2.3 s: nothing; read 0.3 s after, the second tick (2 s after the first) having refreshed the secondaries; the
         *     step lasts 2 s;
         *  3. at 4.3 s: Curse of Tongues at A (the warlock's one-curse rule takes the Elements off A, so that its ticks
         *     stop); the step lasts 4 s, which holds the secondaries' own 3.5 s after the last tick;
         *  4. at 8.3 s: B and C read (the secondaries gone), then Jinx taken to rank 1 by call (the rank 2 aura off, 18179 on)
         *     and the Elements at A again (it takes Tongues' place); read 0.3 s after.
         *
         * `jinxelements=first=<A holds his Elements>/<B holds 86105>/<C holds 86105>/<A holds 86105>,whole=<B's 86105's whole
         * duration in ms>,refresh=<B's left above 3 s at the second read>/<C's>,tongues=<B holds 86105>/<C holds 86105>/<A holds
         * Tongues>/<A holds the Elements>,rank1=<B holds 85547>/<C holds 85547>/<A holds the Elements>`. OK at
         * `first=1/1/1/0,whole=3500,refresh=1/1,tongues=0/0/1/0,rank1=1/0/1` (the text: the Elements spread a 3.5 s copy of
         * themselves, refreshed by each tick, to the enemies around the cursed unit, 40 yards for rank 2 and 20 for rank 1,
         * the cursed unit never among them; the retail 4.3.4 sniff (build 15595, 2012-05-28) shows 86105 cast at a tick
         * of the Elements every 1,981 to 2,028 ms, the cursed unit never in the hit list, packets 129678, 147878, 162917,
         * 132211 and 148681; the copy ends by its own 3.5 s once the Elements are gone). The master has no row for the
         * talent: `first=1/0/0/0,whole=-1,refresh=0/0,tongues=0/0/1/0,rank1=0/0/1` (BUG).
         */
        class WarlockJinxElements : public WarlockJinxScenario
        {
        public:
            WarlockJinxElements() : WarlockJinxScenario("warlock-jinx-elements", 1338, "jinxelements") {}

        protected:
            std::vector<uint32> Spells() const override { return { kJinx2, kElements, kTongues }; }

            /// B beside A, C farther along the line across.
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { 0.0f, kBesideYards }, { 0.0f, -kFarYards } };
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kFirstMs), Wait(kRefreshMs), Wait(kTonguesMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override { return JinxPrints(); }

            /// What the Camels hold of the warlock's, kept in step k's reads under `prefix`: his Elements and Tongues on A, his
            /// two secondaries on A, B and C, the time each of B's and C's rank 2 copy has left.
            void KeepState(St& st, uint32 k, std::string const& prefix, Player* p)
            {
                std::map<std::string, int64>& reads = st.seen[k].reads;
                ObjectGuid const own = p->GetObjectGuid();
                Creature* const a = CamelOf(st, kCamelA);
                Creature* const b = CamelOf(st, kCamelB);
                Creature* const c = CamelOf(st, kCamelC);
                reads[prefix + "a1490"] = HoldsOwn(a, kElements, own);
                reads[prefix + "a1714"] = HoldsOwn(a, kTongues, own);
                reads[prefix + "a86105"] = HoldsOwn(a, kSecondary2, own);
                reads[prefix + "b86105"] = HoldsOwn(b, kSecondary2, own);
                reads[prefix + "c86105"] = HoldsOwn(c, kSecondary2, own);
                reads[prefix + "a85547"] = HoldsOwn(a, kSecondary1, own);
                reads[prefix + "b85547"] = HoldsOwn(b, kSecondary1, own);
                reads[prefix + "c85547"] = HoldsOwn(c, kSecondary1, own);
                reads[prefix + "bwhole"] = WholeOn(b, kSecondary2, own);
                reads[prefix + "bleft"] = LeftOn(b, kSecondary2, own);
                reads[prefix + "cleft"] = LeftOn(c, kSecondary2, own);
                m_rec.Note(prefix + " his Elements (" + U(kElements) + ") on A: " + YesNo(reads[prefix + "a1490"]) + ", his Tongues (" + U(kTongues) +
                           ") on A: " + YesNo(reads[prefix + "a1714"]) + "; his rank 2 copy (" + U(kSecondary2) + ") on A, B, C: " +
                           YesNo(reads[prefix + "a86105"]) + "/" + YesNo(reads[prefix + "b86105"]) + "/" + YesNo(reads[prefix + "c86105"]) +
                           ", his rank 1 copy (" + U(kSecondary1) + ") on A, B, C: " + YesNo(reads[prefix + "a85547"]) + "/" +
                           YesNo(reads[prefix + "b85547"]) + "/" + YesNo(reads[prefix + "c85547"]) + "; B's rank 2 copy left above 3 s: " +
                           YesNo(reads[prefix + "bleft"] > 3000 ? 1 : 0) + ", C's: " + YesNo(reads[prefix + "cleft"] > 3000 ? 1 : 0));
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
                    if (k == kFirstStep)
                    {
                        KeepState(st, k, "first.", p);
                    }
                    else if (k == kRefreshStep)
                    {
                        KeepState(st, k, "second.", p);
                    }
                    else if (k == kEndStep)
                    {
                        KeepState(st, k, "rank1.", p);
                    }
                    return;
                }
                reads["ran"] = 1;
                if (k == kFirstStep)
                {
                    KeepState(st, k, "pre.", p);
                    reads["cast"] = Cast(p, kElements, camel, k);
                    m_rec.Note("he casts Curse of the Elements at A: cast " + U(uint32(reads["cast"])));
                }
                else if (k == kTonguesStep)
                {
                    reads["cast"] = Cast(p, kTongues, camel, k);
                    m_rec.Note("he casts Curse of Tongues at A: cast " + U(uint32(reads["cast"])));
                }
                else if (k == kEndStep)
                {
                    KeepState(st, k, "gone.", p);
                    p->Auras().RemoveAurasDueToSpell(kJinx2);
                    PutAura(p, kJinx1);
                    reads["rank1"] = p->Auras().HasAura(kJinx1) && !p->Auras().HasAura(kJinx2) ? 1 : 0;
                    m_rec.Note("Jinx taken to rank 1 by call (" + U(kJinx2) + " off, " + U(kJinx1) + " on): " + YesNo(reads["rank1"]));
                    reads["cast"] = Cast(p, kElements, camel, k);
                    m_rec.Note("he casts Curse of the Elements at A again: cast " + U(uint32(reads["cast"])));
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
                ran = ran && Kept(st, kFirstStep, "cast") == int64(kElements) && Kept(st, kTonguesStep, "cast") == int64(kTongues) &&
                      Kept(st, kEndStep, "cast") == int64(kElements) && Kept(st, kEndStep, "rank1") == 1;

                // The setup: before the first cast the Camels hold none of his curses or copies.
                bool const setup = Kept(st, kFirstStep, "pre.a1490") == 0 && Kept(st, kFirstStep, "pre.b86105") == 0 &&
                                   Kept(st, kFirstStep, "pre.c86105") == 0 && Kept(st, kFirstStep, "pre.b85547") == 0;

                int64 const a1490 = Kept(st, kFirstStep, "first.a1490");
                int64 const b86105 = Kept(st, kFirstStep, "first.b86105");
                int64 const c86105 = Kept(st, kFirstStep, "first.c86105");
                int64 const a86105 = Kept(st, kFirstStep, "first.a86105");
                int64 const whole = Kept(st, kFirstStep, "first.bwhole");
                int64 const bLeft = Kept(st, kRefreshStep, "second.bleft");
                int64 const cLeft = Kept(st, kRefreshStep, "second.cleft");
                // The copy lasts 3.5 s; a second tick that refreshed it leaves more than 3 s a third of a second after it,
                // where a copy that was not refreshed has 1.2 s.
                int64 const bRefreshed = bLeft > 3000 && bLeft <= 3500 ? 1 : 0;
                int64 const cRefreshed = cLeft > 3000 && cLeft <= 3500 ? 1 : 0;
                int64 const goneB = Kept(st, kEndStep, "gone.b86105");
                int64 const goneC = Kept(st, kEndStep, "gone.c86105");
                int64 const goneTongues = Kept(st, kEndStep, "gone.a1714");
                int64 const goneElements = Kept(st, kEndStep, "gone.a1490");
                int64 const rankB = Kept(st, kEndStep, "rank1.b85547");
                int64 const rankC = Kept(st, kEndStep, "rank1.c85547");
                int64 const rankA = Kept(st, kEndStep, "rank1.a1490");

                bool const ok = ran && setup && a1490 == 1 && b86105 == 1 && c86105 == 1 && a86105 == 0 && whole == 3500 && bRefreshed == 1 &&
                                cRefreshed == 1 && goneB == 0 && goneC == 0 && goneTongues == 1 && goneElements == 0 && rankB == 1 && rankC == 0 &&
                                rankA == 1 && Kept(st, kEndStep, "rank1.a85547") == 0 && Kept(st, kEndStep, "rank1.b86105") == 0;

                std::string const value = "jinxelements=first=" + std::to_string(a1490) + "/" + std::to_string(b86105) + "/" + std::to_string(c86105) + "/" +
                                          std::to_string(a86105) + ",whole=" + std::to_string(whole) + ",refresh=" + std::to_string(bRefreshed) + "/" +
                                          std::to_string(cRefreshed) + ",tongues=" + std::to_string(goneB) + "/" + std::to_string(goneC) + "/" +
                                          std::to_string(goneTongues) + "/" + std::to_string(goneElements) + ",rank1=" + std::to_string(rankB) + "/" +
                                          std::to_string(rankC) + "/" + std::to_string(rankA);
                std::string const detail =
                    "with Jinx rank 2 (" + U(kJinx2) + ") his Curse of the Elements (" + U(kElements) + ") casts its copy (" + U(kSecondary2) +
                    ", 3.5 s) at each tick, the first at its application, on the enemies within 40 yards of the cursed Camel, the two Camels 8 and 25 yards " +
                    "from it and never the cursed Camel; each tick refreshes the copies; once Curse of Tongues (" + U(kTongues) + ") has taken the Elements' " +
                    "place the copies end by their own 3.5 s; with Jinx rank 1 (" + U(kJinx1) + ") the copy is " + U(kSecondary1) + ", within 20 yards, so " +
                    "that the Camel 8 yards away holds it and the one 25 yards away does not; the master has no row for the talent and casts no copy";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kFirstMs = 2000;            ///< the Elements at 0.3 s; the second tick follows 2 s after the first
            static constexpr uint32 kRefreshMs = 2000;          ///< read at 2.6 s, after the second tick
            static constexpr uint32 kTonguesMs = 4000;          ///< Tongues at 4.3 s; the last copy is cast by 4.4 s and ends by 7.9 s
            static constexpr uint32 kEndMs = 1000;              ///< B and C read at 8.3 s, rank 1 and the Elements again; read 0.3 s after
            static constexpr size_t kSteps = 4;
            static constexpr uint32 kFirstStep = 0;
            static constexpr uint32 kRefreshStep = 1;
            static constexpr uint32 kTonguesStep = 2;
            static constexpr uint32 kEndStep = 3;
        };

        /**
         * S1339 `warlock-jinx-weakness`: Jinx rank 2 (85479), Curse of Weakness at Camel A, whose power type is set to rage by
         * call (a human player of a rage class is friendly to the human warlock, which a harmful spell refuses, and the
         * fixture makes no unit of the other team); Camel B keeps the power it has (mana). Steps, each a wait whose act is
         * named:
         *  1. at 0.3 s: A's power type to rage by call, the cost of a rage ability (Heroic Strike, 78) as the engine reckons
         *     it for A read, then Weakness at A (instant); read 0.3 s after: his cost aura on A and its amount, the cost
         *     again;                                                                                       the step lasts 2 s;
         *  2. at 2.3 s: Weakness taken off A by call (the engine's removal), the aura and the cost read at once and 0.3 s
         *     after;                                                                                        the step lasts 2 s;
         *  3. at 4.3 s: Weakness at B; read 0.3 s after: Weakness on B and none of the four cost auras.
         *
         * `jinxweakness=rage=<A holds 85539>/<its amount>/<the other three cost auras A holds>,cost=<the cost after, in
         * percent of the cost before>/<after Weakness is gone>,mana=<B holds Weakness>/<the cost auras B holds>`. OK at
         * `rage=1/10/0,cost=110/100,mana=1/0` (the text: "your Curse of Weakness increases the target's energy, rage, focus
         * or runic power costs of abilities by 10% while active": the rage aura at the talent's 10, the engine's cost for
         * a rage ability 10% higher while it stands and as before once Weakness is gone, and no cost aura on a unit that
         * uses mana). The master has no row for the talent: `rage=0/-1/0,cost=100/100,mana=1/0` (BUG).
         */
        class WarlockJinxWeakness : public WarlockJinxScenario
        {
        public:
            WarlockJinxWeakness() : WarlockJinxScenario("warlock-jinx-weakness", 1339, "jinxweakness") {}

        protected:
            std::vector<uint32> Spells() const override { return { kJinx2, kWeakness }; }

            /// B beside A.
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { 0.0f, kBesideYards } };
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kWeaknessMs), Wait(kGoneMs), Wait(kManaMs) };
            }

            std::vector<SpellPrint> Prints() const override { return JinxPrints(); }

            /// The cost the engine reckons for Heroic Strike for `unit`; -1 when the client's data lacks the spell.
            static int64 CostFor(Unit* unit)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(kHeroicStrike);
                return info && unit ? int64(Spell::CalculatePowerCost(info, unit)) : -1;
            }

            /// `after` as a percent of `before`; -1 when there is no cost before.
            static int64 Percent(int64 before, int64 after)
            {
                return before > 0 && after >= 0 ? after * 100 / before : -1;
            }

            /// How many of the other three cost auras (energy, runic power, focus) `unit` holds from `caster`.
            static int64 OthersOn(Unit const* unit, ObjectGuid caster)
            {
                return HoldsOwn(unit, kEnergyAura, caster) + HoldsOwn(unit, kRunicPowerAura, caster) + HoldsOwn(unit, kFocusAura, caster);
            }

            /// What A and B hold of his Weakness and cost auras and what a rage ability costs A, kept in step k's reads under
            /// `prefix`.
            void KeepState(St& st, uint32 k, std::string const& prefix, Player* p)
            {
                std::map<std::string, int64>& reads = st.seen[k].reads;
                ObjectGuid const own = p->GetObjectGuid();
                Creature* const a = CamelOf(st, kCamelA);
                Creature* const b = CamelOf(st, kCamelB);
                reads[prefix + "aweak"] = HoldsOwn(a, kWeakness, own);
                reads[prefix + "arage"] = HoldsOwn(a, kRageAura, own);
                reads[prefix + "amount"] = AmountOn(a, kRageAura, own);
                reads[prefix + "aothers"] = OthersOn(a, own);
                reads[prefix + "acost"] = CostFor(a);
                reads[prefix + "bweak"] = HoldsOwn(b, kWeakness, own);
                reads[prefix + "bauras"] = HoldsOwn(b, kRageAura, own) + OthersOn(b, own);
                m_rec.Note(prefix + " Weakness (" + U(kWeakness) + ") on A: " + YesNo(reads[prefix + "aweak"]) + ", his rage aura (" + U(kRageAura) +
                           ") on A: " + YesNo(reads[prefix + "arage"]) + " at " + std::to_string(reads[prefix + "amount"]) + " (-1 for none), the other three on A: " +
                           U(uint32(reads[prefix + "aothers"])) + "; the cost of Heroic Strike (" + U(kHeroicStrike) + ") for A as a percent of its cost before: " +
                           std::to_string(Percent(Kept(st, kWeaknessStep, "cost0"), reads[prefix + "acost"])) + "; Weakness on B: " + YesNo(reads[prefix + "bweak"]) +
                           ", his cost auras on B: " + U(uint32(reads[prefix + "bauras"])));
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
                    if (k == kWeaknessStep)
                    {
                        KeepState(st, k, "read.", p);
                    }
                    else if (k == kGoneStep)
                    {
                        KeepState(st, k, "later.", p);
                    }
                    else if (k == kManaStep)
                    {
                        KeepState(st, k, "mana.", p);
                    }
                    return;
                }
                reads["ran"] = 1;
                if (k == kWeaknessStep)
                {
                    camel->SetPowerType(POWER_RAGE);
                    reads["cost0"] = CostFor(camel);
                    m_rec.Note("A's power type set to rage by call: " + std::string(camel->GetPowerType() == POWER_RAGE ? "rage" : "not rage") +
                               "; the cost of Heroic Strike (" + U(kHeroicStrike) + ") for A before the curse is " + (reads["cost0"] > 0 ? "above 0" : "not above 0"));
                    reads["cast"] = Cast(p, kWeakness, camel, k);
                    m_rec.Note("he casts Curse of Weakness at A: cast " + U(uint32(reads["cast"])));
                }
                else if (k == kGoneStep)
                {
                    camel->Auras().RemoveAurasDueToSpell(kWeakness);
                    KeepState(st, k, "gone.", p);
                    m_rec.Note("Weakness taken off A by call");
                }
                else if (k == kManaStep)
                {
                    Creature* const b = CamelOf(st, kCamelB);
                    if (!b)
                    {
                        m_rec.Note("Camel B did not spawn");
                        return;
                    }
                    b->SetPowerType(POWER_MANA);
                    reads["bmana"] = b->GetPowerType() == POWER_MANA ? 1 : 0;
                    reads["cast"] = Cast(p, kWeakness, b, k);
                    m_rec.Note("B's power type set to mana by call: " + YesNo(reads["bmana"]) + "; he casts Curse of Weakness at B: cast " + U(uint32(reads["cast"])));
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
                ran = ran && Kept(st, kWeaknessStep, "cast") == int64(kWeakness) && Kept(st, kManaStep, "cast") == int64(kWeakness) &&
                      Kept(st, kManaStep, "bmana") == 1;

                int64 const cost0 = Kept(st, kWeaknessStep, "cost0");
                int64 const weak = Kept(st, kWeaknessStep, "read.aweak");
                int64 const rage = Kept(st, kWeaknessStep, "read.arage");
                int64 const amount = Kept(st, kWeaknessStep, "read.amount");
                int64 const others = Kept(st, kWeaknessStep, "read.aothers");
                int64 const raised = Percent(cost0, Kept(st, kWeaknessStep, "read.acost"));
                int64 const gone = Kept(st, kGoneStep, "gone.arage");
                int64 const goneLater = Kept(st, kGoneStep, "later.arage");
                int64 const restored = Percent(cost0, Kept(st, kGoneStep, "later.acost"));
                int64 const restoredAtOnce = Percent(cost0, Kept(st, kGoneStep, "gone.acost"));
                int64 const manaWeak = Kept(st, kManaStep, "mana.bweak");
                int64 const manaAuras = Kept(st, kManaStep, "mana.bauras");

                bool const ok = ran && cost0 > 0 && weak == 1 && rage == 1 && amount == 10 && others == 0 && raised == 110 && gone == 0 && goneLater == 0 &&
                                restored == 100 && restoredAtOnce == 100 && Kept(st, kGoneStep, "gone.aweak") == 0 && manaWeak == 1 && manaAuras == 0;

                std::string const value = "jinxweakness=rage=" + std::to_string(rage) + "/" + std::to_string(amount) + "/" + std::to_string(others) + ",cost=" +
                                          std::to_string(raised) + "/" + std::to_string(restored) + ",mana=" + std::to_string(manaWeak) + "/" +
                                          std::to_string(manaAuras);
                std::string const detail =
                    "with Jinx rank 2 (" + U(kJinx2) + ") his Curse of Weakness (" + U(kWeakness) + ") on a unit that uses rage puts the rage cost aura (" +
                    U(kRageAura) + ") on it at the talent's 10, which makes the engine's cost of a rage ability (Heroic Strike, " + U(kHeroicStrike) + ") 10% higher; " +
                    "taking Weakness off takes the aura off and the cost is the plain one again; a unit that uses mana gets no cost aura; the master has no row for " +
                    "the talent and no aura";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kWeaknessMs = 2000;         ///< Weakness at A at 0.3 s; read 0.3 s after
            static constexpr uint32 kGoneMs = 2000;             ///< Weakness off A at 2.3 s; read at once and 0.3 s after
            static constexpr uint32 kManaMs = 1000;             ///< Weakness at B at 4.3 s; read 0.3 s after
            static constexpr size_t kSteps = 3;
            static constexpr uint32 kWeaknessStep = 0;
            static constexpr uint32 kGoneStep = 1;
            static constexpr uint32 kManaStep = 2;
        };
    }

    void RegisterWarlockJinxScenarios(Runner& r)
    {
        r.Register(new WarlockJinxElements());
        r.Register(new WarlockJinxWeakness());
    }
}
