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
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarlockDrainTalents.cpp
 * @brief The warlock's drain talents, orders 1335 to 1337: Death's Embrace's damage (a bolt and a damage over time read at
 * the target's health when they are cast or applied), its heal on Drain Life (the warlock's own health), and Soul
 * Siphon's count of his own Affliction effects on the target when a Drain Life begins. Neither file nor scenario names a
 * warlock header, a leaf or a hook-context method: the scenarios read what the engine holds (the multiplier Unit::
 * SpellDamageBonusDone gives, the Camels' holders, the damage, tick and heal logs) and judge it against the client's own
 * numbers.
 */

namespace Harness
{
    namespace
    {
        /**
         * What the three scenarios share: a level 85 human warlock with Improved Life Tap (talent 11110, so that Affliction is
         * his primary tree, which brings Shadow Mastery, 87339), spell power 3000, Precision (13843, put on him by call, so
         * that no hit can miss) and his spell crit taken to none by Increased Critical Spell (23434, at -100, by call); no Fel
         * Armor, which would heal him for part of what he deals. The talent a scenario stages is taught to him as a spell, and
         * put on him by call when learning it left him without its passive aura. Steps are waits whose acts are in ReadOwn, so
         * that a step may last as long as its cast, its flight or its ticks need.
         */
        class WarlockDrainTalentsScenario : public StagedWarlockScenario
        {
        public:
            WarlockDrainTalentsScenario(char const* name, int order, char const* ownCategory)
                : StagedWarlockScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kPrecision = 13843;         ///< +6% spell hit, put on him by call so that a hit cannot miss
            static constexpr uint32 kImprovedLifeTap = 11110;   ///< an Affliction talent of the first tier
            static constexpr uint32 kShadowMastery = 87339;     ///< +30% Shadow damage done, which Affliction as his primary tree brings
            static constexpr uint32 kDeathsEmbrace = 47200;     ///< Death's Embrace rank 3: +12% Shadow damage at a target at or below 25%, +3% to Drain Life's heal
            static constexpr uint32 kSoulSiphon = 17805;        ///< Soul Siphon rank 2: +6% for each of his Affliction effects on the target, up to +18%
            static constexpr uint32 kShadowBolt = 686;
            static constexpr uint32 kCorruption = 172;
            static constexpr uint32 kUnstableAffliction = 30108;
            static constexpr uint32 kBaneOfAgony = 980;
            static constexpr uint32 kCurseOfExhaustion = 18223;
            static constexpr uint32 kCurseOfWeakness = 702;
            static constexpr uint32 kFear = 5782;
            static constexpr uint32 kGlyphOfFear = 56244;       ///< keeps Fear's root, so that a feared Camel stands where it is
            static constexpr uint32 kDrainLife = 689;
            static constexpr uint32 kHeal = 89653;              ///< Drain Life's heal: 2% of his maximum health
            static constexpr int32 kSpellPower = 3000;
            static constexpr float kBesideYards = 8.0f;         ///< B and C stand this many yards to either side of A

            static constexpr uint32 kCamelA = 0;
            static constexpr uint32 kCamelB = 1;
            static constexpr uint32 kCamelC = 2;

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return { { kImprovedLifeTap, 0 } };
            }

            int32 SpellPower() const override { return kSpellPower; }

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

            /// 1 when `unit` holds the aura `spell` cast by `caster`, else 0.
            static int64 HoldsOwn(Unit const* unit, uint32 spell, ObjectGuid caster)
            {
                return unit && unit->GetSpellAuraHolder(spell, caster) ? 1 : 0;
            }

            /// Whether `got` is within two points of `want`: the fraction of an amount is cut off along the way, once in
            /// the engine and once in the judge's own ratio.
            static bool Near(int64 got, int64 want)
            {
                return got + 2 >= want && got <= want + 2;
            }

            /// `amounts` joined by `+`; `none` for no amount.
            static std::string Joined(std::vector<uint32> const& amounts)
            {
                std::string out;
                for (size_t i = 0; i < amounts.size(); ++i)
                {
                    out += (i ? "+" : "") + U(amounts[i]);
                }
                return out.empty() ? std::string("none") : out;
            }

            /// A wait of `ms` at the Camel of index `camel`.
            static Step WaitAt(uint32 ms, uint32 camel)
            {
                Step step = Wait(ms);
                step.target = camel;
                return step;
            }

            /// His cast of `spell` at `target` as the cast handler takes it (CastAsHandler), his mana set to its maximum first;
            /// the spell it answered.
            int64 Cast(Player* p, uint32 spell, Unit* target, uint32 k)
            {
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                return int64(CastAsHandler(p, spell, target, uint8(k + 1)));
            }

            /// `unit`'s health set to `percent` of its maximum by call, the fraction cut off.
            static void SetHealthPercentOf(Unit* unit, uint32 percent)
            {
                unit->SetHealth(unit->GetMaxHealth() * percent / 100);
            }

            /// The amounts of the heals of `spell` about him in step k's windows, in order.
            std::vector<uint32> HealAmounts(uint32 k, uint32 spell) const
            {
                std::vector<uint32> amounts;
                std::vector<std::string> const windows = StepWindows(k);
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    Trace::SpellHealLog log;
                    if (packets[i].opcode == SMSG_SPELLHEALLOG && !packets[i].payload.empty() &&
                        std::find(windows.begin(), windows.end(), packets[i].window) != windows.end() &&
                        Trace::ReadSpellHealLog(&packets[i].payload[0], packets[i].payload.size(), log) &&
                        log.spell == spell && log.target == m_rec.Roles().self)
                    {
                        amounts.push_back(log.heal);
                    }
                }
                return amounts;
            }

            /// The fingerprints of every spell the three scenarios stage or reach.
            static std::vector<SpellPrint> DrainTalentsPrints()
            {
                return {
                    // 686: 26 fields, fnv 6ec63164
                    { 686, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1061226021 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 172: 49 fields, fnv d737c349
                    { 172, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1043609944 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 47200: 49 fields, fnv 051d370d
                    { 47200, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 6916 }, { "eff0.EffectSpellClassMask.Flags", 8 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 112 }, { "eff1.EffectBasePoints", 12 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 6917 }, { "eff1.EffectSpellClassMask.Flags", 1575681767515267 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 87339: 26 fields, fnv d2f9b333
                    { 87339, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 32 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 13843: 49 fields, fnv c66a1548
                    { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 23434: 26 fields, fnv 6bb46cc2
                    { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 18182: 26 fields, fnv 9082b969
                    { 18182, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 262144 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 689: 49 fields, fnv 77210027
                    { 689, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1040455827 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 89653: 26 fields, fnv d429812f
                    { 89653, { { "eff0.present", 1 }, { "eff0.Effect", 136 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 8796093022208 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 17805: 49 fields, fnv 56348f74
                    { 17805, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 8 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 112 }, { "eff1.EffectBasePoints", 18 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 4993 }, { "eff1.EffectSpellClassMask.Flags", 16392 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 30108: 49 fields, fnv b5d76f6a
                    { 30108, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 3 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectBasePoints", 110 }, { "eff1.EffectBonusCoefficient", 1045220557 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 980: 49 fields, fnv 1bdfccfd
                    { 980, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 7 }, { "eff0.EffectBonusCoefficient", 1035221336 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 18223: 26 fields, fnv 0f8f87b6
                    { 18223, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 702: 26 fields, fnv 8231c667
                    { 702, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 5782: 72 fields, fnv 0a17642c
                    { 5782, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 7 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 31 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 26 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                    // 56244: 26 fields, fnv e75946ea
                    { 56244, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 4398046511104 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 1120: 49 fields, fnv 5d0fcd98
                    { 1120, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1052870967 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 25 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
                    // 48181: 72 fields, fnv 4258b409
                    { 48181, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 271 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags", 1181116023818 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                };
            }
        };

        /**
         * S1335 `warlock-deaths-embrace-damage`: Death's Embrace rank 3 (47200: +12% Shadow damage done to a target at or below
         * 25% of its health), a Shadow Bolt (686) at Camel A at 30% of its health, then at 25%, and a Corruption (172)
         * applied at A at 30% and read after A has been taken to 20% by call, against a Corruption applied at Camel B at 20%.
         * The Shadow Bolt rolls its base at each cast (the scaling row's variance: Unit::CalculateSpellDamage, which
         * `BaseBand` reckons the band of), so each hit is judged in its own band and the two hits are not compared with each
         * other: the done multiplier the engine gives the bolt (Unit::SpellDamageBonusDone, read by call at the Camel's health
         * of the step, at the step's read, with and without a large amount, so that its spell power part and its
         * multiplier come apart) is read at full health, at 30% and at 25%, and the hit is the base roll times it plus the
         * spell power part. A Corruption ticks the same amount every tick, so the two Corruptions are compared with each
         * other. Steps, each a wait whose act is named:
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
                        a->RemoveAurasByCasterSpell(kCorruption, own);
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

            /// The done step of Shadow Bolt for `amount` as it would be dealt to `camel` now: Unit::SpellDamageBonusDone.
            static int64 Done(Player* p, Creature* camel, uint32 amount)
            {
                SpellEntry const* bolt = sSpellStore.LookupEntry(kShadowBolt);
                return bolt ? int64(p->SpellDamageBonusDone(camel, bolt, amount, SPELL_DIRECT_DAMAGE, 1)) : -1;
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

            /// The band the Shadow Bolt's base rolls in at `level`, as Unit::CalculateSpellDamage reckons it: the scaling row's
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
                    reads["talent"] = p->HasAura(kDeathsEmbrace) ? 1 : 0;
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

        /**
         * S1337 `warlock-soul-siphon`: Soul Siphon rank 2 (17805: 6% more for each of his Affliction effects on the target,
         * up to 18%) and Drain Life (689) cast at a Camel that holds some of his effects, put on it by call (PutAura, the
         * effect's holder with its caster, no cast): the first tick of each Drain Life compared with the first tick of the one
         * at the clean Camel. The channel's done step is taken once, when its aura is applied, so every tick of one drain is the
         * same amount. Camel A is the target of the first four, B, a clean Camel to its side, of the fifth, and C, to the other
         * side, is another caster. Steps, each a wait whose act is named, where the Camel's health is set to its maximum, his
         * holders on the Camels taken off, the step's effects put on and Drain Life cast at the step's Camel; each step lasts
         * 4 s, a channel of 3 s with a tick every second:
         *  1. at 0.3 s: none, Drain Life at A;
         *  2. at 4.3 s: his Corruption (172) and Unstable Affliction (30108) on A;
         *  3. at 8.3 s: his Corruption, Unstable Affliction, Bane of Agony (980) and Curse of Exhaustion (18223) on A, four
         *     effects, one beyond the cap (Haunt, a fifth kind of the list, raises the drain's damage taken by 20% itself
         *     and is a unit test's);
         *  4. at 12.3 s: his Corruption on A and Curse of Weakness (702) of Camel C: another caster's effect beside his own;
         *  5. at 16.3 s: his Fear (5782) on B, which stands in place with Glyph of Fear (56244) put on him by call, Drain Life
         *     at B;
         *  6. at 20.3 s: nothing done; the step marks the end.
         *
         * `soulsiphon=clean=<the first tick at the clean Camel>,own2=<the ratio to it, in hundredths>,own4=<ratio>,other=<ratio>,
         * fear=<ratio>`. OK at `own2=112,own4=118,other=106,fear=106` with every drain's ticks equal (the text: "an
         * additional 6% for each of your Affliction effects on the target, up to a maximum of 18%"; each of his own, one
         * for each spell, Fear among them; another caster's not counted): the head's `other` is his Corruption alone, 106.
         * The master counts every holder of a warlock spell in its 3.3.5 mask whoever cast it, so Camel C's Curse of Weakness
         * counts beside his Corruption, and reckons the step through Unit::CalculateSpellDamage, which gives 7 at level 85
         * where the client's value is 6: `own2=114,own4=118,other=114,fear=107` (BUG; the box's master run).
         */
        class WarlockSoulSiphon : public WarlockDrainTalentsScenario
        {
        public:
            WarlockSoulSiphon() : WarlockDrainTalentsScenario("warlock-soul-siphon", 1337, "soulsiphon") {}

        protected:
            uint32 PassiveTalent() const override { return kSoulSiphon; }
            std::vector<uint32> Spells() const override { return { kDrainLife, kSoulSiphon }; }
            bool Heals() const override { return true; }

            /// B and C: eight yards to either side of A, the same distance ahead of him.
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { 0.0f, kBesideYards }, { 0.0f, -kBesideYards } };
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kDrainMs), Wait(kDrainMs), Wait(kDrainMs), Wait(kDrainMs), WaitAt(kDrainMs, kCamelB), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override { return DrainTalentsPrints(); }

            void AfterStage(Player& p) override
            {
                WarlockDrainTalentsScenario::AfterStage(p);
                PutAura(&p, kGlyphOfFear);
                m_rec.Note("Glyph of Fear (" + U(kGlyphOfFear) + ") put on him by call: " + (p.HasAura(kGlyphOfFear) ? "held" : "not held"));
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || atRead)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["ran"] = 1;
                if (k == kEnd)
                {
                    return;
                }
                ObjectGuid const own = p->GetObjectGuid();
                Creature* const a = Get(st.targets[kCamelA]);
                Creature* const b = Get(st.targets[kCamelB]);
                Creature* const c = Get(st.targets[kCamelC]);

                // Every Camel clean and at full health, then the step's effects.
                for (Creature* unit : { a, b, c })
                {
                    if (unit)
                    {
                        for (uint32 spell : { kCorruption, kUnstableAffliction, kBaneOfAgony, kCurseOfExhaustion, kFear })
                        {
                            unit->RemoveAurasByCasterSpell(spell, own);
                        }
                        if (c)
                        {
                            unit->RemoveAurasByCasterSpell(kCurseOfWeakness, c->GetObjectGuid());
                        }
                        unit->SetHealth(unit->GetMaxHealth());
                    }
                }
                p->SetHealth(p->GetMaxHealth() / 2);
                int64 staged = 0;
                if (k == kTwo || k == kFour)
                {
                    PutAura(camel, kCorruption, p);
                    PutAura(camel, kUnstableAffliction, p);
                    staged += HoldsOwn(camel, kCorruption, own) + HoldsOwn(camel, kUnstableAffliction, own);
                }
                if (k == kFour)
                {
                    PutAura(camel, kBaneOfAgony, p);
                    PutAura(camel, kCurseOfExhaustion, p);
                    staged += HoldsOwn(camel, kBaneOfAgony, own) + HoldsOwn(camel, kCurseOfExhaustion, own);
                }
                if (k == kOther)
                {
                    PutAura(camel, kCorruption, p);
                    PutAura(camel, kCurseOfWeakness, c);
                    staged += HoldsOwn(camel, kCorruption, own) + HoldsOwn(camel, kCurseOfWeakness, c ? c->GetObjectGuid() : ObjectGuid());
                }
                if (k == kFearStep)
                {
                    PutAura(camel, kFear, p);
                    staged += HoldsOwn(camel, kFear, own);
                }
                reads["staged"] = staged;
                reads["talent"] = p->HasAura(kSoulSiphon) ? 1 : 0;
                reads["cast"] = Cast(p, kDrainLife, camel, k);
                m_rec.Note("the Camel's effects put on by call and held: " + std::to_string(staged) + "; he holds Soul Siphon (" + U(kSoulSiphon) + "): " +
                           (reads["talent"] ? "yes" : "no") + "; he casts Drain Life at the Camel: cast " + U(uint32(reads["cast"])));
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
                for (uint32 k = 0; k < kEnd; ++k)
                {
                    ran = ran && Kept(st, k, "cast") == int64(kDrainLife) && Kept(st, k, "talent") == 1;
                }

                // The effects were on the Camels as each Drain Life began: none, two, four, two (one of them another caster's), one.
                bool const staged = Kept(st, kClean, "staged") == 0 && Kept(st, kTwo, "staged") == 2 && Kept(st, kFour, "staged") == 4 &&
                                    Kept(st, kOther, "staged") == 2 && Kept(st, kFearStep, "staged") == 1;

                // Each Drain Life's ticks: at least two that dealt damage (a channel of 3 s ticks every second), all the same.
                // A tick an absorb on the Camel took whole deals 0 and is left out (the box's runs: the Feared Camel's second
                // tick, on both builds).
                int64 first[kEnd] = { 0 };
                bool ticks = true;
                for (uint32 k = 0; k < kEnd; ++k)
                {
                    std::vector<uint32> amounts;
                    for (uint32 amount : TickAmounts(k, kDrainLife))
                    {
                        if (amount > 0)
                        {
                            amounts.push_back(amount);
                        }
                    }
                    first[k] = amounts.empty() ? int64(-1) : int64(amounts[0]);
                    ticks = ticks && amounts.size() >= 2 && amounts[0] > 0;
                    for (size_t i = 1; i < amounts.size(); ++i)
                    {
                        ticks = ticks && amounts[i] == amounts[0];
                    }
                }
                auto ratio = [&](uint32 k)
                {
                    return first[kClean] > 0 ? (first[k] * 100 + first[kClean] / 2) / first[kClean] : int64(-1);
                };
                int64 const step = DataPercent(kSoulSiphon, EFFECT_INDEX_0);
                int64 const cap = DataPercent(kSoulSiphon, EFFECT_INDEX_1);
                auto wanted = [&](int64 effects) { return 100 + (effects * step < cap ? effects * step : cap); };
                bool const ok = ran && staged && ticks && step > 0 && cap > 0 && Near(ratio(kClean), 100) && Near(first[kTwo], first[kClean] * wanted(2) / 100) &&
                                Near(first[kFour], first[kClean] * wanted(4) / 100) && Near(first[kOther], first[kClean] * wanted(1) / 100) &&
                                Near(first[kFearStep], first[kClean] * wanted(1) / 100);

                std::string const value = "soulsiphon=clean=" + std::to_string(first[kClean]) + ",own2=" + std::to_string(ratio(kTwo)) + ",own4=" + std::to_string(ratio(kFour)) +
                                          ",other=" + std::to_string(ratio(kOther)) + ",fear=" + std::to_string(ratio(kFearStep));
                std::string const detail =
                    "with Soul Siphon rank 2 (" + U(kSoulSiphon) + ") a Drain Life (" + U(kDrainLife) + ") begun at a Camel holding two of his effects (Corruption " + U(kCorruption) +
                    ", Unstable Affliction " + U(kUnstableAffliction) + ") deals 12% more per tick than at a clean one, four of them (Bane of Agony " + U(kBaneOfAgony) +
                    ", Curse of Exhaustion " + U(kCurseOfExhaustion) + " beside them) 18%, the cap, his Corruption beside another caster's Curse of Weakness (" +
                    U(kCurseOfWeakness) + ") 6%, only his own counting, and his Fear (" + U(kFear) + ") 6%; the 3.3.5 code counts the other caster's too";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kDrainMs = 4000;           ///< a channel of 3 s and its ticks at 1 s, 2 s and 3 s
            static constexpr uint32 kEndMs = 1000;
            static constexpr size_t kSteps = 6;
            static constexpr uint32 kClean = 0;
            static constexpr uint32 kTwo = 1;
            static constexpr uint32 kFour = 2;
            static constexpr uint32 kOther = 3;
            static constexpr uint32 kFearStep = 4;
            static constexpr uint32 kEnd = 5;

            /// The percent effect `index` of `spell` holds in the client's data; 0 when the data lacks it.
            static int32 DataPercent(uint32 spell, SpellEffectIndex index)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                return info ? info->CalculateSimpleValue(index) : 0;
            }
        };
    }

    void RegisterWarlockDrainTalentsScenarios(Runner& r)
    {
        r.Register(new WarlockDeathsEmbraceDamage());
        r.Register(new WarlockDeathsEmbraceHeal());
        r.Register(new WarlockSoulSiphon());
    }
}
