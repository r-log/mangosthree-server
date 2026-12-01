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
#include <initializer_list>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarlockDestructionProcs.cpp
 * @brief The warlock's Destruction proc-talent scenarios, orders 1361 to 1363: Shadow and Flame's debuff from a plain
 * Incinerate (the world's row, a proof line), Aftermath's daze from Conflagrate and its stun from the ticks of Rain of
 * Fire, and Improved Soul Fire's buff with Soul Leech's heal, mana and Replenishment from one Soul Fire.
 *
 * Neither file nor scenario names a warlock header or a leaf: the scenarios read what the engine holds (the holders on
 * the units, the damage, heal and energize logs, the cast log) and judge it against the client's own numbers, typed here as
 * local constants quoting their source.
 */

namespace Harness
{
    namespace
    {
        /**
         * What the three scenarios share: a level 85 human warlock whose primary tree is Destruction (Bane, 17788 rank 1,
         * the first talent staged, which teaches Fiery Apocalypse 77220 and Cataclysm 84739: +10 percent and +25 percent to
         * all fire damage, both printed, as 1313 prints Shadow Mastery), 3000 spell power, Precision (13843, put on him by
         * call, so that no hit can miss) and his spell crit taken to none by Increased Critical Spell (23434, at -100, by
         * call), the Camel six yards ahead, the fixture's reads, and steps that are waits whose acts are in ReadOwn. The
         * talent of a scenario is deeper in the tree than the first tier (Player::LearnTalent asks for five points a tier
         * first), so it is taught to him as a spell and its passive aura put on him by call when learning left him without
         * it, as the fire-talent scenarios do.
         *
         * The numbers a leaf of the head reckons are typed here as local constants quoting their source: the daze's 5,000 ms
         * (18118) and the stun's 2,000 ms (85387), Shadow and Flame's 30,000 ms (17800), Improved Soul Fire's 8 percent
         * (18120's first effect) and the buff's 20,000 ms (85383), Soul Leech's 4 percent (30295's first effect) and
         * Replenishment's 15,000 ms (57669).
         */
        class WarlockDestructionProcsScenario : public StagedWarlockScenario
        {
        public:
            WarlockDestructionProcsScenario(char const* name, int order, char const* ownCategory)
                : StagedWarlockScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kBane = 10938;              ///< the Talent.dbc id of Bane (17788 at its first rank): Destruction's first talent
            static constexpr uint32 kFieryApocalypse = 77220;   ///< Destruction's mastery: +1.35 percent a point to fire damage, 10 at 8 points
            static constexpr uint32 kCataclysm = 84739;         ///< the Destruction passive of 25 percent to fire damage
            static constexpr uint32 kPrecision = 13843;         ///< +6% spell hit, put on him by call so that a hit cannot miss
            static constexpr uint32 kImmolate = 348;
            static constexpr uint32 kConflagrate = 17962;
            static constexpr uint32 kIncinerate = 29722;
            static constexpr uint32 kSearingPain = 5676;
            static constexpr uint32 kSoulFire = 6353;
            static constexpr uint32 kRainOfFire = 5740;         ///< the channel: 8 s, a tick of 42223 every 2 s
            static constexpr uint32 kRainOfFireHit = 42223;     ///< the tick, cast by the channel's aura at each unit in its area
            static constexpr uint32 kShadowAndFlame = 17801;    ///< rank 3: its proc chance is 100, its first effect triggers 17800
            static constexpr uint32 kShadowAndFlameDebuff = 17800;  ///< +5 percent spell crit against the unit, 30,000 ms
            static constexpr uint32 kAftermath = 85114;         ///< rank 2: the daze at 100 percent, the stun at its second effect's 12
            static constexpr uint32 kDaze = 18118;              ///< Aftermath's daze: a 70 percent snare, 5,000 ms
            static constexpr uint32 kStun = 85387;              ///< Aftermath's stun: 2,000 ms
            static constexpr uint32 kImprovedSoulFire = 18120;  ///< rank 2: 8 percent at a proc chance of 100
            static constexpr uint32 kSoulFireBuff = 85383;      ///< +8 percent Fire and Shadow damage, 20,000 ms
            static constexpr uint32 kSoulLeech = 30295;         ///< rank 2: 4 percent at a proc chance of 100
            static constexpr uint32 kSoulLeechHeal = 30294;     ///< the heal of the maximum health and the energize of the maximum mana
            static constexpr uint32 kReplenishment = 57669;     ///< the mana regeneration of 15,000 ms the raid's lowest-mana members get
            static constexpr int32 kSpellPower = 3000;
            static constexpr float kTargetYards = 6.0f;
            static constexpr int64 kDebuffMs = 30000;           ///< 17800's duration
            static constexpr int64 kDazeMs = 5000;              ///< 18118's duration
            static constexpr int64 kBuffMs = 20000;             ///< 85383's duration
            static constexpr int64 kBuffPercent = 8;            ///< 18120's first effect: the buff's points
            static constexpr int64 kLeechPercent = 4;           ///< 30295's first effect: the percent of the maximum health and of the maximum mana
            static constexpr int64 kReplenishmentMs = 15000;    ///< 57669's duration
            static constexpr int64 kSlackMs = 700;              ///< the time between two acts is exact to a map update; a refresh would show the whole duration

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return { { kBane, 0 } };
            }
            int32 SpellPower() const override { return kSpellPower; }
            float TargetDistance() const override { return kTargetYards; }

            /// The talents whose passive auras he is given when the spells he is taught leave him without them.
            virtual std::vector<uint32> PassiveTalents() const { return std::vector<uint32>(); }

            /// Precision and the crit aura put on him, his Destruction passives and the talents' auras noted.
            void AfterStage(Player& p) override
            {
                PutAura(&p, kPrecision);
                int32 points = -kCritAuraPoints;
                p.CastCustomSpell(&p, kCritAura, &points, NULL, NULL, true);
                m_rec.Note("Precision (" + U(kPrecision) + ") put on him by call; his spell crit taken to none by " + U(kCritAura) +
                           " at -100: " + (p.HasAura(kCritAura) ? "held" : "not held"));
                for (uint32 passive : { kFieryApocalypse, kCataclysm })
                {
                    Aura const* aura = p.GetAura(passive, EFFECT_INDEX_0);
                    m_rec.Note("his " + U(passive) + ": " + HolderOf(&p, passive) + ", amount " +
                               std::to_string(aura ? int64(aura->GetModifier()->m_amount) : int64(-1)));
                }
                for (uint32 talent : PassiveTalents())
                {
                    bool const taught = p.HasAura(talent);
                    if (!taught)
                    {
                        PutAura(&p, talent);
                    }
                    m_rec.Note("his " + U(talent) + (taught ? " came with the spells he is taught" : " put on him by call") + ": " + HolderOf(&p, talent));
                }
                m_rec.Note("his fire spell power " + std::to_string(p.SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_FIRE)));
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

            /// What the holder of `spell` that `caster` put on `unit` holds, kept in `reads` under `key`.held (1 or 0),
            /// `key`.whole and `key`.left (its whole duration and the time left, ms) and `key`.amount (its first aura's
            /// amount); -1 for what a missing holder or aura lacks.
            static void ReadHolder(std::map<std::string, int64>& reads, Unit* unit, uint32 spell, ObjectGuid const& caster, std::string const& key)
            {
                SpellAuraHolder* holder = unit ? unit->GetSpellAuraHolder(spell, caster) : NULL;
                Aura* aura = holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
                reads[key + ".held"] = holder ? 1 : 0;
                reads[key + ".whole"] = holder ? int64(holder->GetAuraMaxDuration()) : -1;
                reads[key + ".left"] = holder ? int64(holder->GetAuraDuration()) : -1;
                reads[key + ".amount"] = aura ? int64(aura->GetModifier()->m_amount) : -1;
            }

            /// `value` of `whole`, in thousandths, rounded; 0 for a whole of 0.
            static int64 Permille(int64 value, int64 whole)
            {
                return whole > 0 ? (value * 1000 + whole / 2) / whole : 0;
            }

            /// Whether `got` is within `slack` of `want`.
            static bool Within(int64 got, int64 want, int64 slack)
            {
                return got + slack >= want && got <= want + slack;
            }

            /// Every fingerprint the three scenarios use, once, each as prints.py writes it from the client data.
            static std::vector<SpellPrint> const& AllPrints()
            {
                static std::vector<SpellPrint> const prints =
                {
                    // 17788: 26 fields, fnv 1f059552
                    { 17788, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 562949953421317 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 77220: 49 fields, fnv 918c3c52
                    { 77220, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBonusCoefficient", 1068289229 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 4 }, { "eff0.EffectSpellClassMask.Flags", 36311096629395716 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 135 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 84739: 26 fields, fnv c3c963f6
                    { 84739, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 13843: 49 fields, fnv c66a1548
                    { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 23434: 26 fields, fnv 6bb46cc2
                    { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 17801: 49 fields, fnv 168baee1
                    { 17801, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 17800 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 12 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 274877906945 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 17800: 26 fields, fnv 2f30f218
                    { 17800, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 179 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.EffectSpellClassMask.Flags", 1548112372433025 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 29722: 26 fields, fnv f51bca66
                    { 29722, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1057618919 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 5676: 26 fields, fnv 8f9d19b4
                    { 5676, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1052870967 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 85114: 49 fields, fnv a0aa2777
                    { 85114, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 18118 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 12 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 348: 72 fields, fnv 2c9c775e
                    { 348, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1046562734 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 3 }, { "eff2.EffectAuraPeriod", 3000 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectBonusCoefficient", 1043609944 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                    // 17962: 49 fields, fnv 69d79856
                    { 17962, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 60 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 18118: 26 fields, fnv 92502c6c
                    { 18118, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -70 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 5740: 49 fields, fnv 612fa75b
                    { 5740, { { "eff0.present", 1 }, { "eff0.Effect", 27 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1050119504 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.ImplicitTarget_0", 28 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 23 }, { "eff1.EffectAuraPeriod", 2000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 42223 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 42223: 26 fields, fnv dca791c5
                    { 42223, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1047770694 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.ImplicitTarget_0", 76 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 85387: 26 fields, fnv 3ae1ecc6
                    { 85387, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 18120: 26 fields, fnv 4a5233ff
                    { 18120, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 36592571606106980 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 85383: 26 fields, fnv 1fdc1e8d
                    { 85383, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 36 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 6353: 26 fields, fnv 0a86096e
                    { 6353, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1060756259 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 30295: 26 fields, fnv 2028d9df
                    { 30295, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 231 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 824633721729 }, { "eff0.EffectTriggerSpell", 30294 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 30294: 49 fields, fnv c2e6216e
                    { 30294, { { "eff0.present", 1 }, { "eff0.Effect", 136 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 824633721729 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 137 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 57669: 26 fields, fnv b2f8c526
                    { 57669, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 24 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
                return prints;
            }

            /// The fingerprints of `ids`, in AllPrints' order.
            static std::vector<SpellPrint> PrintsOf(std::initializer_list<uint32> ids)
            {
                std::vector<SpellPrint> out;
                for (SpellPrint const& print : AllPrints())
                {
                    for (uint32 id : ids)
                    {
                        if (id == print.spell)
                        {
                            out.push_back(print);
                        }
                    }
                }
                return out;
            }

            /// The prints every scenario has (the staging set, Precision and the crit aura) and `more`.
            static std::vector<SpellPrint> PrintsWith(std::initializer_list<uint32> more)
            {
                std::vector<SpellPrint> prints = PrintsOf({ 17788, kFieryApocalypse, kCataclysm, kPrecision, kCritAura });
                std::vector<SpellPrint> const extra = PrintsOf(more);
                prints.insert(prints.end(), extra.begin(), extra.end());
                return prints;
            }
        };

        /**
         * S1361 `warlock-shadow-and-flame-incinerate`: Shadow and Flame's third rank (17801: a proc chance of 100, its first
         * effect triggers 17800, a 5 percent spell-crit debuff of 30,000 ms) taught as a spell, its aura put on him by call
         * when learning left him without it, on a level 85 Destruction warlock (Bane, Fiery Apocalypse 10 and Cataclysm 25)
         * with Precision and his crit taken to none, so that his Incinerate (29722) is a plain hit: it procs the debuff, and
         * his Searing Pain (5676), which the proc row's mask does not name, does not refresh it. His mana is set to its
         * maximum before each cast, which is the cast handler's (CastAsHandler). Steps, each a wait whose act is named:
         *  1. at 0.3 s: the Camel's holders of 17800 read (none), then Incinerate at the Camel, a cast of 2.5 s and a flight
         *     of 0.3 s; the step lasts 4.0 s;
         *  2. at 4.3 s: the Camel's 17800 read (held, its whole duration, the time left), then Searing Pain at the Camel,
         *     a cast of 1.5 s; the step lasts 3.0 s;
         *  3. at 7.3 s: the Camel's 17800 read again; the step marks the end.
         *
         * `snf`: `snf=debuff=<1 when the Camel holds his 17800>/<its whole duration in ms>,afterSearingPain=<unchanged,
         * refreshed or gone>`. OK at `snf=debuff=1/30000,afterSearingPain=unchanged`: the Incinerate hit is a plain one (no
         * crit) and the Camel holds 17800 for 30000 ms when the Searing Pain is cast (Patch 4.0.6: Shadow and Flame "can now
         * proc from Incinerate"; the world's row, 22.16.028, names Shadow Bolt and Incinerate for any hit), and when the
         * Searing Pain has hit the time left has only run down by the 3.0 s between the two acts, as no refresh leaves it
         * (a refresh at the Searing Pain's hit would leave the debuff nearer its whole duration). The master at the same
         * world reads the same row: the line is a proof of the world's fix, the same on both trees.
         */
        class WarlockShadowAndFlameIncinerate : public WarlockDestructionProcsScenario
        {
        public:
            WarlockShadowAndFlameIncinerate() : WarlockDestructionProcsScenario("warlock-shadow-and-flame-incinerate", 1361, "snf") {}

        protected:
            std::vector<uint32> PassiveTalents() const override { return { kShadowAndFlame }; }
            std::vector<uint32> Spells() const override { return { kIncinerate, kSearingPain, kShadowAndFlame }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kIncinerateMs), Wait(kSearingPainMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return PrintsWith({ kIncinerate, kSearingPain, kShadowAndFlame, kShadowAndFlameDebuff });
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
                ObjectGuid const own = p->GetObjectGuid();
                if (k == kIncinerateStep)
                {
                    ReadHolder(reads, camel, kShadowAndFlameDebuff, own, "before");
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    reads["cast"] = int64(CastAsHandler(p, kIncinerate, camel, uint8(k + 1)));
                    m_rec.Note("his 17800 on the Camel before Incinerate: " + std::string(reads["before.held"] ? "held" : "not held") + "; he casts Incinerate at the Camel: cast " +
                               U(uint32(reads["cast"])));
                    return;
                }
                if (k == kSearingPainStep)
                {
                    ReadHolder(reads, camel, kShadowAndFlameDebuff, own, "a");
                    m_rec.Note("his 17800 on the Camel after Incinerate: " + std::string(reads["a.held"] ? "held" : "not held") + ", whole " +
                               std::to_string(reads["a.whole"]) + " ms, " + std::to_string(reads["a.left"]) + " ms left");
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    reads["cast"] = int64(CastAsHandler(p, kSearingPain, camel, uint8(k + 1)));
                    m_rec.Note("he casts Searing Pain at the Camel: cast " + U(uint32(reads["cast"])));
                    return;
                }
                ReadHolder(reads, camel, kShadowAndFlameDebuff, own, "b");
                m_rec.Note("his 17800 on the Camel after Searing Pain: " + std::string(reads["b.held"] ? "held" : "not held") + ", " + std::to_string(reads["b.left"]) + " ms left");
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
                ran = ran && Kept(st, kIncinerateStep, "cast") == int64(kIncinerate) && Kept(st, kSearingPainStep, "cast") == int64(kSearingPain);
                std::vector<std::string> const incinerate = HitAmounts(kIncinerateStep, kIncinerate);
                std::vector<std::string> const searing = HitAmounts(kSearingPainStep, kSearingPain);
                bool const plain = incinerate.size() == 1 && incinerate[0].find('c') == std::string::npos;
                bool const landed = searing.size() == 1;
                int64 const held = Kept(st, kSearingPainStep, "a.held");
                int64 const whole = Kept(st, kSearingPainStep, "a.whole");
                int64 const before = Kept(st, kSearingPainStep, "a.left");
                int64 const after = Kept(st, kEndStep, "b.left");
                int64 const gap = before - after;
                bool const none = Kept(st, kIncinerateStep, "before.held") == 0;
                bool const unchanged = Kept(st, kEndStep, "b.held") == 1 && before > 0 && after > 0 && gap >= kSearingPainMs - kSlackMs && gap <= kSearingPainMs + kSlackMs;
                bool const refreshed = Kept(st, kEndStep, "b.held") == 1 && after > 0 && !unchanged;
                bool const ok = ran && plain && landed && none && held == 1 && whole == kDebuffMs && unchanged;
                std::string const value = "snf=debuff=" + std::to_string(held) + "/" + std::to_string(whole) + ",afterSearingPain=" +
                                          (unchanged ? "unchanged" : refreshed ? "refreshed" : "gone");
                std::string const detail =
                    "with Shadow and Flame's third rank (" + U(kShadowAndFlame) + ") and a plain Incinerate (" + U(kIncinerate) + ", no crit) the Camel holds his " + U(kShadowAndFlameDebuff) +
                    " for 30000 ms, and his Searing Pain (" + U(kSearingPain) + "), which the world's proc row does not name, leaves its time left run down by the time between the acts, "
                    "as Patch 4.0.6 has it (Shadow and Flame \"can now proc from Incinerate\"); a proof of the world's row, the same on both trees";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kIncinerateMs = 4000;       ///< a cast of 2.5 s and a flight of 0.3 s, then the margin
            static constexpr uint32 kSearingPainMs = 3000;      ///< a cast of 1.5 s, then the margin; also the gap the debuff's time left is judged over
            static constexpr uint32 kEndMs = 500;
            static constexpr size_t kSteps = 3;
            static constexpr uint32 kIncinerateStep = 0;
            static constexpr uint32 kSearingPainStep = 1;
            static constexpr uint32 kEndStep = 2;
        };

        /**
         * S1362 `warlock-aftermath`: Aftermath's second rank (85114: the daze at the talent's own 100 percent, the stun at the
         * second effect's 12 percent) taught as a spell, its aura put on him by call when learning left him without it, on
         * the same warlock; Camel A six yards ahead and Camel B three yards across from it. His mana is set to its maximum
         * before each cast, which is the cast handler's (CastAsHandler). Steps, each a wait whose act is named:
         *  1. at 0.3 s: Immolate (348) at A, a cast of 1.9 s (Bane rank 1); the step lasts 4.5 s;
         *  2. at 4.8 s: A's Immolate read, then Conflagrate (17962) at A, an instant cast, whose hit procs the daze; the
         *     step's read, 0.3 s later, finds A's 18118 (held, its whole duration); the step lasts 6.2 s, so that the
         *     daze runs out (5 s) before the next;
         *  3. at 11.0 s: A's and B's 18118 read (gone), then Rain of Fire (5740) at A's place, a channel of 8 s with a tick of
         *     42223 every 2 s at each Camel in its area (a channel is cast at the next update, so its ticks are read at the
         *     next step); the step lasts 4.8 s, so that two ticks fall in it;
         *  4. at 15.8 s: A's and B's 18118 and 85387 read, then the channel ended by call (Unit::InterruptSpell), so that no
         *     third tick falls; the step lasts 0.7 s;
         *  5. at 16.5 s: the step marks the end.
         * Each Camel is in the fire's 8 yards, so each tick hits both: four hits of 42223 in the third step's windows.
         *
         * `aftermath`: `aftermath=conflagrateDaze=<1 when A holds the daze>/<its whole duration in ms>,rainDaze=<1 when either
         * Camel holds 18118 after the ticks>,stuns=<the SPELL_GO of 85387 in the third step's windows>/<the hits of 42223>`.
         * OK at `aftermath=conflagrateDaze=1/5000,rainDaze=0,stuns=<n>/4`: Conflagrate's hit gives A the 5,000 ms daze (the
         * talent's chance is 100), and no tick of Rain of Fire dazes (Patch 4.0.1: Aftermath "gives the warlock's Rain of Fire
         * a 6/12% chance to stun targets for 2 seconds"; the stun is rolled for each target of each tick, n of the four, a
         * count printed and not judged). The master, at world 22.16.028, reads the world's row, which names Rain of Fire's
         * tick and rolls at 100, so that the engine's own trigger of 18118 dazes each Camel at each tick, and nothing casts
         * the stun: `aftermath=conflagrateDaze=1/5000,rainDaze=1,stuns=0/4` (BUG).
         */
        class WarlockAftermath : public WarlockDestructionProcsScenario
        {
        public:
            WarlockAftermath() : WarlockDestructionProcsScenario("warlock-aftermath", 1362, "aftermath") {}

        protected:
            std::vector<uint32> PassiveTalents() const override { return { kAftermath }; }
            std::vector<uint32> Spells() const override { return { kImmolate, kConflagrate, kRainOfFire, kAftermath }; }

            /// Camel B, three yards across from A.
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { 0.0f, kBesideYards } };
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kImmolateMs), Wait(kConflagrateMs), Wait(kRainMs), Wait(kReadMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return PrintsWith({ kImmolate, kConflagrate, kRainOfFire, kRainOfFireHit, kAftermath, kDaze, kStun });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                Creature* const a = Get(st.targets[kCamelA]);
                Creature* const b = Get(st.targets[kCamelB]);
                ObjectGuid const own = p->GetObjectGuid();
                if (atRead)
                {
                    reads["read"] = 1;
                    if (k == kConflagrateStep)
                    {
                        ReadHolder(reads, a, kDaze, own, "d");
                        m_rec.Note("the daze on A after Conflagrate: " + std::string(reads["d.held"] ? "held" : "not held") + ", whole " + std::to_string(reads["d.whole"]) + " ms");
                    }
                    return;
                }
                reads["ran"] = 1;
                if (!a || !b)
                {
                    m_rec.Note("a Camel did not spawn");
                    return;
                }
                if (k == kImmolateStep)
                {
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    reads["cast"] = int64(CastAsHandler(p, kImmolate, a, uint8(k + 1)));
                    m_rec.Note("he casts Immolate at A: cast " + U(uint32(reads["cast"])));
                    return;
                }
                if (k == kConflagrateStep)
                {
                    ReadHolder(reads, a, kImmolate, own, "imm");
                    m_rec.Note("his Immolate on A before Conflagrate: " + std::string(reads["imm.held"] ? "held" : "not held"));
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    reads["cast"] = int64(CastAsHandler(p, kConflagrate, a, uint8(k + 1)));
                    m_rec.Note("he casts Conflagrate at A: cast " + U(uint32(reads["cast"])));
                    return;
                }
                if (k == kRainStep)
                {
                    ReadHolder(reads, a, kDaze, own, "ga");
                    ReadHolder(reads, b, kDaze, own, "gb");
                    m_rec.Note("the daze on A and on B before Rain of Fire: " + std::string(reads["ga.held"] ? "held" : "gone") + ", " + (reads["gb.held"] ? "held" : "gone"));
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    CastAtPoint(p, kRainOfFire, a->Where().X(), a->Where().Y(), a->Where().Z(), uint8(k + 1));
                    return;
                }
                if (k == kReadStep)
                {
                    ReadHolder(reads, a, kDaze, own, "ra");
                    ReadHolder(reads, b, kDaze, own, "rb");
                    ReadHolder(reads, a, kStun, own, "sa");
                    ReadHolder(reads, b, kStun, own, "sb");
                    m_rec.Note("after the ticks the daze on A and on B: " + std::string(reads["ra.held"] ? "held" : "not held") + ", " + (reads["rb.held"] ? "held" : "not held") +
                               "; the stun on A and on B: " + (reads["sa.held"] ? "held" : "not held") + ", " + (reads["sb.held"] ? "held" : "not held"));
                    p->InterruptSpell(CURRENT_CHANNELED_SPELL);
                    m_rec.Note("his Rain of Fire ended by call");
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
                ran = ran && Kept(st, kImmolateStep, "cast") == int64(kImmolate) && Kept(st, kConflagrateStep, "cast") == int64(kConflagrate);
                bool const prepared = Kept(st, kConflagrateStep, "imm.held") == 1 && Kept(st, kRainStep, "ga.held") == 0 && Kept(st, kRainStep, "gb.held") == 0;
                std::vector<std::string> const hit = HitAmounts(kConflagrateStep, kConflagrate);
                bool const landed = hit.size() == 1;
                int64 const dazeHeld = Kept(st, kConflagrateStep, "d.held");
                int64 const dazeWhole = Kept(st, kConflagrateStep, "d.whole");
                std::vector<std::string> const ticks = HitAmounts(kRainStep, kRainOfFireHit);
                int64 const rainDaze = Kept(st, kReadStep, "ra.held") == 1 || Kept(st, kReadStep, "rb.held") == 1 ? 1 : 0;
                int64 const stuns = std::count(st.seen[kRainStep].triggered.begin(), st.seen[kRainStep].triggered.end(), kStun);
                bool const rained = ticks.size() >= 2;
                bool const ok = ran && prepared && landed && dazeHeld == 1 && dazeWhole == kDazeMs && rained && rainDaze == 0;
                std::string const value = "aftermath=conflagrateDaze=" + std::to_string(dazeHeld) + "/" + std::to_string(dazeWhole) + ",rainDaze=" + std::to_string(rainDaze) +
                                          ",stuns=" + std::to_string(stuns) + "/" + std::to_string(ticks.size());
                std::string const detail =
                    "with Aftermath's second rank (" + U(kAftermath) + ") Conflagrate's hit (" + U(kConflagrate) + ") dazes the Camel (" + U(kDaze) + ", 5000 ms, at the talent's own "
                    "100 percent) and no tick of Rain of Fire (" + U(kRainOfFireHit) + ") dazes it: a tick rolls the stun (" + U(kStun) + ", 12 percent, 2000 ms, for each Camel it "
                    "hits; counted, not judged); the 3.3.5 code leaves the stun uncast, and the world's row, which names the tick, has the engine's own trigger of the daze "
                    "answer each tick";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr float kBesideYards = 3.0f;
            static constexpr uint32 kImmolateMs = 4500;         ///< a cast of 1.9 s, on the Camel at about 2.2 s
            static constexpr uint32 kConflagrateMs = 6200;      ///< the daze of 5 s runs out before the next step
            static constexpr uint32 kRainMs = 4800;             ///< the ticks at about 2.1 s and 4.1 s after the channel's cast at the next update
            static constexpr uint32 kReadMs = 700;
            static constexpr uint32 kEndMs = 500;
            static constexpr size_t kSteps = 5;
            static constexpr uint32 kImmolateStep = 0;
            static constexpr uint32 kConflagrateStep = 1;
            static constexpr uint32 kRainStep = 2;
            static constexpr uint32 kReadStep = 3;
            static constexpr uint32 kCamelA = 0;
            static constexpr uint32 kCamelB = 1;

            /// His cast of `spellId` at the point (x, y, z) as the cast handler starts a ground cast: the spellbook check,
            /// then a spell whose targets hold the point alone, started (Spell::SpellStart).
            void CastAtPoint(Player* p, uint32 spellId, float x, float y, float z, uint8 castCount)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spellId);
                if (!info || !p->HasActiveSpell(spellId))
                {
                    m_rec.Note("his spellbook refuses " + U(spellId));
                    return;
                }
                SpellCastTargets targets;
                targets.setDestination(x, y, z);
                Spell* spell = new Spell(p, info, false, p->GetObjectGuid(), NULL);
                spell->m_cast_count = castCount;
                spell->m_glyphIndex = 0;
                spell->SpellStart(&targets, NULL);
                char buf[160];
                snprintf(buf, sizeof(buf), "he casts %u at (%.2f, %.2f, %.2f), %.2f yards from him", spellId, x, y, z,
                         p->Where().DistanceTo(Geometry::Vector3(x, y, z)));
                m_rec.Note(buf);
            }
        };

        /**
         * S1363 `warlock-improved-soul-fire-soul-leech`: Improved Soul Fire's second rank (18120: 8 percent, a proc chance
         * of 100) and Soul Leech's second rank (30295: 4 percent of the maximum health and of the maximum mana, a chance of
         * 100) taught as spells, their auras put on him by call when learning left him without them, on the same warlock,
         * with Soul Fire (6353). His mana is set to its maximum before the cast, which is the cast handler's
         * (CastAsHandler); his health and his mana are set to half of their maxima by call just before it (setup). Steps,
         * each a wait whose act is named:
         *  1. at 0.3 s: his maxima read and his health and mana set to half, then Soul Fire at the Camel, a cast of 4.0 s and
         *     a flight of 0.3 s; the step lasts 5.0 s;
         *  2. at 5.3 s: what he holds of 85383 and of 57669 read; the step marks the end.
         * The heal and the energize are read as the logs of 30294 in the first step's windows (the heal about him, the
         * energize of his mana), which the regeneration of Replenishment and his own cannot blur.
         *
         * `isfleech`: `isf=buff=<85383's amount>/<its whole duration in ms>;leech=health=<the heal in thousandths of his
         * maximum health>,mana=<the energize in thousandths of his maximum mana>,replenishment=<1/ its whole duration in ms
         * when he holds 57669, else 0>`. OK at `isf=buff=8/20000;leech=health=40,mana=40,replenishment=1/15000`: Soul Fire's
         * hit puts the buff of the talent's 8 percent on him for 20000 ms (the client's text: "Increases your Fire and Shadow
         * damage done by $s1% for $85383d after you deal damage with Soul Fire"; the buff's first effect holds the points the
         * row hands it), heals him for 4 percent of his maximum health and gives him 4 percent of his maximum mana (the heal's
         * two effects, each the aura's 4, the fraction cut off as the engine cuts it: maximum x 4 / 100), and casts
         * Replenishment on him (15000 ms; alone in a group of one, as the engine's targeting leaves him). The master, at world
         * 22.16.028, reaches the talent's dummy aura in the legacy handler, which casts nothing, and Soul Leech's aura in the
         * engine's own handler, which hands the aura's value to the heal's first effect alone:
         * `isf=buff=none;leech=health=40,mana=0,replenishment=0` (BUG).
         */
        class WarlockImprovedSoulFireSoulLeech : public WarlockDestructionProcsScenario
        {
        public:
            WarlockImprovedSoulFireSoulLeech() : WarlockDestructionProcsScenario("warlock-improved-soul-fire-soul-leech", 1363, "isfleech") {}

        protected:
            std::vector<uint32> PassiveTalents() const override { return { kImprovedSoulFire, kSoulLeech }; }
            std::vector<uint32> Spells() const override { return { kSoulFire, kImprovedSoulFire, kSoulLeech }; }
            bool Heals() const override { return true; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kSoulFireMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return PrintsWith({ kSoulFire, kImprovedSoulFire, kSoulFireBuff, kSoulLeech, kSoulLeechHeal, kReplenishment });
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
                ObjectGuid const own = p->GetObjectGuid();
                if (k == kSoulFireStep)
                {
                    reads["maxHealth"] = int64(p->GetMaxHealth());
                    reads["maxMana"] = int64(p->GetMaxPower(POWER_MANA));
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    p->SetHealth(p->GetMaxHealth() / 2);
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA) / 2);
                    ReadHolder(reads, p, kSoulFireBuff, own, "before");
                    m_rec.Note("his health " + U(p->GetHealth()) + " of " + U(p->GetMaxHealth()) + " and mana " + U(p->GetPower(POWER_MANA)) + " of " +
                               U(p->GetMaxPower(POWER_MANA)) + " set to half by call; his 85383 before the cast: " + (reads["before.held"] ? "held" : "not held"));
                    reads["cast"] = int64(CastAsHandler(p, kSoulFire, camel, uint8(k + 1)));
                    m_rec.Note("he casts Soul Fire at the Camel: cast " + U(uint32(reads["cast"])));
                    return;
                }
                ReadHolder(reads, p, kSoulFireBuff, own, "isf");
                ReadHolder(reads, p, kReplenishment, own, "rep");
                m_rec.Note("after Soul Fire his 85383: " + std::string(reads["isf.held"] ? "held" : "not held") + ", amount " + std::to_string(reads["isf.amount"]) +
                           ", whole " + std::to_string(reads["isf.whole"]) + " ms; his 57669: " + (reads["rep.held"] ? "held" : "not held") + ", whole " +
                           std::to_string(reads["rep.whole"]) + " ms");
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
                ran = ran && Kept(st, kSoulFireStep, "cast") == int64(kSoulFire) && Kept(st, kSoulFireStep, "before.held") == 0;
                std::vector<std::string> const hit = HitAmounts(kSoulFireStep, kSoulFire);
                bool const landed = hit.size() == 1;
                int64 const maxHealth = Kept(st, kSoulFireStep, "maxHealth");
                int64 const maxMana = Kept(st, kSoulFireStep, "maxMana");
                std::vector<uint32> const heals = HealsOf(kSoulFireStep, kSoulLeechHeal);
                std::string const energize = EnergizeAmounts(kSoulFireStep, kSoulLeechHeal);
                bool const oneEnergize = energize.find('+') == std::string::npos;
                int64 const heal = heals.size() == 1 ? int64(heals[0]) : -1;
                int64 const mana = energize.empty() ? 0 : oneEnergize ? std::atoll(energize.c_str()) : -1;
                int64 const isfHeld = Kept(st, kEndStep, "isf.held");
                int64 const isfAmount = Kept(st, kEndStep, "isf.amount");
                int64 const isfWhole = Kept(st, kEndStep, "isf.whole");
                int64 const repHeld = Kept(st, kEndStep, "rep.held");
                int64 const repWhole = Kept(st, kEndStep, "rep.whole");
                bool const buffed = isfHeld == 1 && isfAmount == kBuffPercent && isfWhole == kBuffMs;
                bool const healed = heal >= 0 && Within(heal, maxHealth * kLeechPercent / 100, 1);
                bool const energized = mana == maxMana * kLeechPercent / 100;
                bool const replenished = repHeld == 1 && repWhole == kReplenishmentMs;
                bool const ok = ran && landed && buffed && healed && energized && replenished;
                std::string const value = std::string("isf=buff=") + (isfHeld == 1 ? std::to_string(isfAmount) + "/" + std::to_string(isfWhole) : std::string("none")) +
                                          ";leech=health=" + std::to_string(Permille(heal, maxHealth)) + ",mana=" + std::to_string(Permille(mana, maxMana)) +
                                          ",replenishment=" + (repHeld == 1 ? "1/" + std::to_string(repWhole) : std::string("0"));
                std::string const detail =
                    "Soul Fire (" + U(kSoulFire) + ") with Improved Soul Fire's second rank (" + U(kImprovedSoulFire) + ") puts the buff (" + U(kSoulFireBuff) + ") on him with the "
                    "talent's 8 percent for 20000 ms, and with Soul Leech's second rank (" + U(kSoulLeech) + ") the heal (" + U(kSoulLeechHeal) + ") restores 4 percent of his maximum "
                    "health and of his maximum mana (maximum x 4 / 100, cut) and Replenishment (" + U(kReplenishment) + ") lands on him for 15000 ms; the 3.3.5 code casts nothing for the "
                    "talent's dummy aura and hands the leech's value to the heal's first effect alone";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kSoulFireMs = 5000;         ///< a cast of 4.0 s and a flight of 0.3 s, then the margin
            static constexpr uint32 kEndMs = 500;
            static constexpr size_t kSteps = 2;
            static constexpr uint32 kSoulFireStep = 0;
            static constexpr uint32 kEndStep = 1;

            /// The heals of `spell` about him in step k's windows, in order: each heal with its overheal.
            std::vector<uint32> HealsOf(uint32 k, uint32 spell) const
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
                        amounts.push_back(log.heal + log.overheal);
                    }
                }
                return amounts;
            }
        };
    }

    void RegisterWarlockDestructionProcsScenarios(Runner& r)
    {
        r.Register(new WarlockShadowAndFlameIncinerate());
        r.Register(new WarlockAftermath());
        r.Register(new WarlockImprovedSoulFireSoulLeech());
    }
}
