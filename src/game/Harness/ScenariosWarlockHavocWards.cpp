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
 * @file ScenariosWarlockHavocWards.cpp
 * @brief The warlock's Bane of Havoc, ward and proc-filter scenarios, orders 1366 to 1368: Bane of Havoc's copy of his
 * damage onto the baned Camel (a direct hit and the ticks of a damage over time), Nether Ward through Fel Armor's
 * override with Nether Protection's buff for a hit the ward absorbed whole, and the four proc filters that moved out of the
 * engine's warlock arm (Consume Shadows, Decimation) as proof lines.
 *
 * Neither file nor scenario names a warlock header or a leaf: the scenarios read what the engine holds (the holders on
 * the units, the damage, tick and cast logs, the tracked single-target list) and judge it against the client's own
 * numbers, typed here as local constants quoting their source.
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
         * call), the Camel six yards ahead, the fixture's reads, and steps that are waits whose acts are in ReadOwn. A
         * talent beyond the first tier cannot be learned first (Player::LearnTalent asks for five points a tier first), so
         * the scenarios teach Bane of Havoc, Nether Ward, Nether Protection and Decimation to him as spells and put a
         * passive aura on him by call when learning left him without it, as the fire-talent scenarios do.
         *
         * The numbers a leaf of the head reckons are typed here as local constants quoting their source: Bane of Havoc's 15
         * percent (80240 effect 0) and the tracker's 300,000 ms (85466), the armors' own 6112 (687 and 28176 effect 2: no
         * spell) against the 6229 the retail sniff shows, Nether Ward's absorb 91711, Nether Protection's second rank 30
         * (30301 effect 0) and its buff's 12,000 ms (54372), Decimation's 10,000 ms (63167).
         */
        class WarlockHavocWardsScenario : public StagedWarlockScenario
        {
        public:
            WarlockHavocWardsScenario(char const* name, int order, char const* ownCategory)
                : StagedWarlockScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kBane = 10938;              ///< the Talent.dbc id of Bane (17788 at its first rank): Destruction's first talent
            static constexpr uint32 kFieryApocalypse = 77220;   ///< Destruction's mastery: +1.35 percent a point to fire damage, 10 at 8 points
            static constexpr uint32 kCataclysm = 84739;         ///< the Destruction passive of 25 percent to fire damage
            static constexpr uint32 kPrecision = 13843;         ///< +6% spell hit, put on him by call so that a hit cannot miss
            static constexpr uint32 kBaneOfHavoc = 80240;       ///< the bane: a dummy aura on the target, 300,000 ms, single-target (AttributesEx5 0x20)
            static constexpr uint32 kHavocTracker = 85466;      ///< the tracker the warlock casts at himself: a dummy aura, 300,000 ms, every damage event
            static constexpr uint32 kHavocCopy = 85455;         ///< the copy: fire damage cast at the baned unit
            static constexpr uint32 kBaneOfAgony = 980;
            static constexpr uint32 kIncinerate = 29722;
            static constexpr uint32 kImmolate = 348;
            static constexpr uint32 kSoulFire = 6353;
            static constexpr uint32 kFelArmor = 28176;
            static constexpr uint32 kNetherWardTalent = 91713; ///< the talent's passive aura: "Transforms your Shadow Ward into Nether Ward"
            static constexpr uint32 kNetherWard = 91711;        ///< Nether Ward's absorb: misc 126 (every magic school), 30,000 ms
            static constexpr uint32 kShadowWard = 6229;         ///< Shadow Ward: an absorb of the Shadow school alone (misc 32)
            static constexpr uint32 kNetherProtection = 30301;  ///< rank 2: the first effect holds 30, the world's row (a copy of rank 1's) a chance of 50
            static constexpr uint32 kProtectionFrost = 54372;   ///< Nether Protection's buff of the Frost school: -15 at its own, 12,000 ms
            static constexpr uint32 kFrostbolt = 116;           ///< the Camel's hit: Frost, 1.5 s at its own, here cast triggered
            static constexpr uint32 kDecimation = 63158;        ///< rank 2: the first effect triggers 63167, the second holds the percent, 25
            static constexpr uint32 kDecimationBuff = 63167;    ///< 10,000 ms
            static constexpr uint32 kConsumeShadows = 17767;    ///< the Voidwalker's channel: 6,000 ms, a heal and an energize every 2,000 ms, its proc effect casts 54501
            static constexpr uint32 kStealthDetection = 54501;  ///< the area aura of 6,000 ms the first tick casts
            static constexpr int32 kSpellPower = 3000;
            static constexpr float kTargetYards = 6.0f;
            static constexpr float kBesideYards = 3.0f;
            static constexpr int64 kHavocPercent = 15;          ///< 80240 effect 0: the percent of the damage that is copied
            static constexpr int64 kTrackerMs = 300000;         ///< 85466's duration (85468's is 30,000 and is not cast)
            static constexpr int64 kDataOverride = 6112;        ///< 687 and 28176 effect 2: the data's amount, which names no spell
            static constexpr int64 kProtectionPercent = 30;     ///< 30301 effect 0: the damage taken the buff takes off
            static constexpr int64 kProtectionMs = 12000;       ///< 54370 to 54375: the buff's duration
            static constexpr int64 kDecimationMs = 10000;       ///< 63167's duration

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

            /// The amount of `unit`'s aura of `spell` at effect `eff`; -1 for none.
            static int64 AmountAt(Unit* unit, uint32 spell, SpellEffectIndex eff)
            {
                Aura const* aura = unit ? unit->GetAura(spell, eff) : NULL;
                return aura ? int64(aura->GetModifier()->m_amount) : int64(-1);
            }

            /// The time left of any holder of `spell` on `unit`, whoever cast it; -1 for none.
            static int64 LeftOf(Unit* unit, uint32 spell)
            {
                SpellAuraHolder* holder = unit ? unit->GetSpellAuraHolder(spell) : NULL;
                return holder ? int64(holder->GetAuraDuration()) : int64(-1);
            }

            /// `damage` x 15 / 100, the fraction cut off: the copy's base points (80240 effect 0 is 15).
            static int64 Share(int64 damage)
            {
                return damage * kHavocPercent / 100;
            }

            /// One damage log of a spell: the damage that was dealt, whether it was a crit, the part absorbed, the part resisted.
            struct Log
            {
                uint32 damage;
                uint32 crit;
                uint32 absorb;
                uint32 resist;
            };

            /// The damage logs of `spell`, whoever dealt them, in step k's windows, in order.
            std::vector<Log> LogsOf(uint32 k, uint32 spell) const
            {
                std::vector<Log> logs;
                Trace::Roles const& roles = m_rec.Roles();
                for (std::string const& window : StepWindows(k))
                {
                    for (Recorder::Seen const* seen : m_rec.SeenIn(window, SMSG_SPELLNONMELEEDAMAGELOG))
                    {
                        if (seen->payload.empty())
                        {
                            continue;
                        }
                        std::vector<std::string> fields = Trace::CombatLogFields(SMSG_SPELLNONMELEEDAMAGELOG, &seen->payload[0], seen->payload.size(), roles);
                        Log log = { 0, 0, 0, 0 };
                        uint32 id = 0;
                        if (fields.size() == 1 &&
                            sscanf(fields[0].c_str(), "hit %*[a-z].hit.%u=%u/%u/%u/%u", &id, &log.damage, &log.crit, &log.absorb, &log.resist) == 5 &&
                            id == spell)
                        {
                            logs.push_back(log);
                        }
                    }
                }
                return logs;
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
                    // 80240: 26 fields, fnv 9089ac08
                    { 80240, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectBonusCoefficient", 1036831949 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 85466: 26 fields, fnv 91e2cc0e
                    { 85466, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 144115325783245409 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 85455: 26 fields, fnv 06309d7c
                    { 85455, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 29722: 26 fields, fnv f51bca66
                    { 29722, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1057618919 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 348: 72 fields, fnv 2c9c775e
                    { 348, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1046562734 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 3 }, { "eff2.EffectAuraPeriod", 3000 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectBonusCoefficient", 1043609944 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                    // 980: 49 fields, fnv 1bdfccfd
                    { 980, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 7 }, { "eff0.EffectBonusCoefficient", 1035221336 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 28176: 72 fields, fnv 19479195
                    { 28176, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 13 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 4295491592 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 332 }, { "eff2.EffectBasePoints", 6112 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags2", 2147483648 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                    // 91713: 26 fields, fnv 7dd35ba7
                    { 91713, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 997 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 91711: 49 fields, fnv d1de2cf8
                    { 91711, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 290 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 6229: 26 fields, fnv 073ce1e6
                    { 6229, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 32 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 30301: 49 fields, fnv e12eb7a6
                    { 30301, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 997 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 18 }, { "eff1.EffectSpellClassMask.Flags2", 536870912 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 54372: 26 fields, fnv 157c5ff7
                    { 54372, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -15 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 16 }, { "eff0.EffectSpellClassMask.Flags", 997 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 116: 72 fields, fnv e7ba11a7
                    { 116, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 17 }, { "eff1.EffectBonusCoefficient", 1064396915 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 3 }, { "eff1.EffectRealPointsPerLevel", 1056964608 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 118 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                    // 6353: 26 fields, fnv 0a86096e
                    { 6353, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1060756259 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 63158: 49 fields, fnv 93cdf285
                    { 63158, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectSpellClassMask.Flags", 67108864 }, { "eff0.EffectTriggerSpell", 63167 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 70368744177664 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 63167: 49 fields, fnv 6dbd521f
                    { 63167, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 549755813888 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 256 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 549755813888 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 17767: 72 fields, fnv 9d09daad
                    { 17767, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 20 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 42 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 54501 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 21 }, { "eff2.EffectAuraPeriod", 2000 }, { "eff2.EffectBasePoints", 10 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                    // 54501: 26 fields, fnv 4657a5e8
                    { 54501, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 17 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 10 }, { "eff0.EffectRadiusIndex_1", 10 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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
         * S1366 `warlock-bane-of-havoc`: Bane of Havoc (80240, taught as a spell: Destruction's fifth tier) on a level 85
         * Destruction warlock (Bane, Fiery Apocalypse 10, Cataclysm 25, 3000 spell power, Precision, no crit); Camel A six
         * yards ahead and Camel B three yards across from it. His mana is set to its maximum before each cast, which is the
         * cast handler's (CastAsHandler). Steps, each a wait whose act is named:
         *  1. at 0.3 s: Bane of Havoc at B (an instant cast); the step's read, 0.3 s later, finds the tracker (85466) on him,
         *     the bane on B and B in his tracked single-target list; the step lasts 2.2 s;
         *  2. at 2.5 s: Incinerate (29722) at A, a cast of 2.5 s and a flight of 0.3 s (the hit I at about 5.6 s); the step lasts
         *     4.0 s: B takes the copy, 85455;
         *  3. at 6.5 s: Immolate (348) at A, a cast of 1.9 s, its direct hit D at about 8.7 s and its ticks T at about 11.7 s
         *     and 14.7 s; the step lasts 9.0 s: B takes a copy of D and a copy of each tick;
         *  4. at 15.5 s: Bane of Agony (980) at B, an instant cast: it replaces the bane (the banes of one warlock do not stand
         *     together on a unit), so that 80240 and the tracker are gone at the step's read; the step lasts 2.2 s;
         *  5. at 17.7 s: the step marks the end.
         *
         * `havoc`: `havoc=tracker=<1 when he holds 85466>/<its whole duration in ms; -1 for none>,copy=<the damage of the 85455
         * log in the Incinerate step, `none` for no log>,ticks=<ticks of Immolate whose share B took as a copy>/<ticks of
         * Immolate>,afterAgony=<1 when B holds 80240>/<1 when he holds 85466>`. OK at `havoc=tracker=1/300000,copy=<I x 15 /
         * 100, the fraction cut>,ticks=2/2,afterAgony=0/0`: the bane puts the tracker on him for 300,000 ms; each damage event
         * of his to a unit other than B, a direct hit and each tick, gives B a copy of 15 percent of its final damage (the
         * client's text: "causing 15% of all damage done by the Warlock to other targets to also be dealt to the baned
         * target"; the copy is no crit, 85455 cannot crit, and takes no done bonus again); another bane on B takes both. The
         * master puts no tracker and casts no copy: `havoc=tracker=0/-1,copy=none,ticks=0/2,afterAgony=0/0` (BUG).
         */
        class WarlockBaneOfHavoc : public WarlockHavocWardsScenario
        {
        public:
            WarlockBaneOfHavoc() : WarlockHavocWardsScenario("warlock-bane-of-havoc", 1366, "havoc") {}

        protected:
            std::vector<uint32> Spells() const override { return { kBaneOfHavoc, kIncinerate, kImmolate, kBaneOfAgony }; }

            /// Camel B, three yards across from A.
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { 0.0f, kBesideYards } };
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kBaneMs), Wait(kIncinerateMs), Wait(kImmolateMs), Wait(kAgonyMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return PrintsWith({ kBaneOfHavoc, kHavocTracker, kHavocCopy, kIncinerate, kImmolate, kBaneOfAgony });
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
                    if (k == kBaneStep && b)
                    {
                        ReadHolder(reads, p, kHavocTracker, own, "trk");
                        ReadHolder(reads, b, kBaneOfHavoc, own, "bane");
                        reads["tracked"] = 0;
                        Unit::TrackedAuraTargetMap const& tracked = p->GetTrackedAuraTargets(TRACK_AURA_TYPE_SINGLE_TARGET);
                        for (Unit::TrackedAuraTargetMap::const_iterator i = tracked.begin(); i != tracked.end(); ++i)
                        {
                            if (i->first && i->first->ID == kBaneOfHavoc && i->second == b->GetObjectGuid())
                            {
                                reads["tracked"] = 1;
                            }
                        }
                        m_rec.Note("after Bane of Havoc: his tracker " + HolderOf(p, kHavocTracker) + ", whole " + std::to_string(reads["trk.whole"]) +
                                   " ms; B's bane " + HolderOf(b, kBaneOfHavoc) + "; B in his tracked single-target list: " + (reads["tracked"] ? "yes" : "no"));
                    }
                    if (k == kAgonyStep && b)
                    {
                        ReadHolder(reads, p, kHavocTracker, own, "agTrk");
                        ReadHolder(reads, b, kBaneOfHavoc, own, "agBane");
                        ReadHolder(reads, b, kBaneOfAgony, own, "agony");
                        m_rec.Note("after Bane of Agony at B: his tracker " + HolderOf(p, kHavocTracker) + "; B's bane " + HolderOf(b, kBaneOfHavoc) +
                                   "; B's Agony " + HolderOf(b, kBaneOfAgony));
                    }
                    return;
                }
                reads["ran"] = 1;
                if (!a || !b)
                {
                    m_rec.Note("a Camel did not spawn");
                    return;
                }
                if (k == kEndStep)
                {
                    return;
                }
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                switch (k)
                {
                    case kBaneStep:
                        reads["cast"] = int64(CastAsHandler(p, kBaneOfHavoc, b, uint8(k + 1)));
                        m_rec.Note("he casts Bane of Havoc at B: cast " + U(uint32(reads["cast"])));
                        break;
                    case kIncinerateStep:
                        reads["cast"] = int64(CastAsHandler(p, kIncinerate, a, uint8(k + 1)));
                        m_rec.Note("he casts Incinerate at A: cast " + U(uint32(reads["cast"])));
                        break;
                    case kImmolateStep:
                        reads["cast"] = int64(CastAsHandler(p, kImmolate, a, uint8(k + 1)));
                        m_rec.Note("he casts Immolate at A: cast " + U(uint32(reads["cast"])));
                        break;
                    case kAgonyStep:
                        reads["cast"] = int64(CastAsHandler(p, kBaneOfAgony, b, uint8(k + 1)));
                        m_rec.Note("he casts Bane of Agony at B: cast " + U(uint32(reads["cast"])));
                        break;
                    default:
                        break;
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
                ran = ran && Kept(st, kBaneStep, "cast") == int64(kBaneOfHavoc) && Kept(st, kIncinerateStep, "cast") == int64(kIncinerate) &&
                      Kept(st, kImmolateStep, "cast") == int64(kImmolate) && Kept(st, kAgonyStep, "cast") == int64(kBaneOfAgony);

                // the bane is on B and his own list names B; the tracker is the warlock's and whole
                int64 const trackerHeld = Kept(st, kBaneStep, "trk.held");
                int64 const trackerWhole = Kept(st, kBaneStep, "trk.whole");
                bool const baned = Kept(st, kBaneStep, "bane.held") == 1 && Kept(st, kBaneStep, "tracked") == 1;

                // Incinerate's hit at A, and the copy B takes: 15 percent of it, cut, no crit
                std::vector<Log> const hit = LogsOf(kIncinerateStep, kIncinerate);
                std::vector<Log> const copied = LogsOf(kIncinerateStep, kHavocCopy);
                bool const hitLogged = hit.size() == 1 && !hit[0].crit;
                bool const copyLogged = copied.size() == 1 && !copied[0].crit;
                bool const copyRight = hitLogged && copyLogged && int64(copied[0].damage) == Share(hit[0].damage);

                // Immolate's direct hit and its ticks at A, and the copies B takes: one of the hit, one of each tick
                std::vector<Log> const direct = LogsOf(kImmolateStep, kImmolate);
                std::vector<uint32> const ticks = TickAmounts(kImmolateStep, kImmolate);
                std::vector<Log> const copies = LogsOf(kImmolateStep, kHavocCopy);
                std::vector<int64> taken;
                for (Log const& log : copies)
                {
                    taken.push_back(int64(log.damage));
                }
                bool directCopied = false;
                if (direct.size() == 1)
                {
                    std::vector<int64>::iterator found = std::find(taken.begin(), taken.end(), Share(direct[0].damage));
                    if (found != taken.end())
                    {
                        taken.erase(found);
                        directCopied = true;
                    }
                }
                uint32 tickCopies = 0;
                for (uint32 tick : ticks)
                {
                    std::vector<int64>::iterator found = std::find(taken.begin(), taken.end(), Share(tick));
                    if (found != taken.end())
                    {
                        taken.erase(found);
                        ++tickCopies;
                    }
                }
                bool const ticksRight = ticks.size() == 2 && tickCopies == 2 && directCopied && copies.size() == 3;

                // another bane on B takes the bane and the tracker
                int64 const agBane = Kept(st, kAgonyStep, "agBane.held");
                int64 const agTrk = Kept(st, kAgonyStep, "agTrk.held");
                bool const replaced = agBane == 0 && agTrk == 0 && Kept(st, kAgonyStep, "agony.held") == 1;

                bool const ok = ran && baned && trackerHeld == 1 && trackerWhole == kTrackerMs && copyRight && ticksRight && replaced;
                std::string const value = std::string("havoc=tracker=") + std::to_string(trackerHeld) + "/" + std::to_string(trackerWhole) +
                                          ",copy=" + (copyLogged ? std::to_string(copied[0].damage) : std::string("none")) +
                                          ",ticks=" + std::to_string(tickCopies) + "/" + std::to_string(ticks.size()) +
                                          ",afterAgony=" + std::to_string(agBane) + "/" + std::to_string(agTrk);
                std::string const detail =
                    "with Bane of Havoc (" + U(kBaneOfHavoc) + ") on Camel B the warlock holds the tracker (" + U(kHavocTracker) + ") for 300000 ms, and each damage event of his at Camel A, "
                    "Incinerate's hit (" + U(kIncinerate) + ") and Immolate's hit and ticks (" + U(kImmolate) + "), gives B the copy (" + U(kHavocCopy) + ") of 15 percent of its final damage, "
                    "the fraction cut, no crit; Bane of Agony (" + U(kBaneOfAgony) + ") on B takes the bane and the tracker; the master casts no tracker and no copy";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kBaneMs = 2200;             ///< an instant cast and its global cooldown of 1.5 s, then the margin
            static constexpr uint32 kIncinerateMs = 4000;       ///< a cast of 2.5 s and a flight of 0.3 s, then the margin
            static constexpr uint32 kImmolateMs = 9000;         ///< a cast of 1.9 s, the ticks at about 5.2 s and 8.2 s after it starts
            static constexpr uint32 kAgonyMs = 2200;
            static constexpr uint32 kEndMs = 500;
            static constexpr size_t kSteps = 5;
            static constexpr uint32 kBaneStep = 0;
            static constexpr uint32 kIncinerateStep = 1;
            static constexpr uint32 kImmolateStep = 2;
            static constexpr uint32 kAgonyStep = 3;
            static constexpr uint32 kEndStep = 4;
            static constexpr uint32 kCamelA = 0;
            static constexpr uint32 kCamelB = 1;
        };

        /**
         * S1367 `warlock-nether-ward-protection`: Nether Ward (91713) and Nether Protection's second rank (30301), taught as
         * spells with their auras put on him by call when learning left him without them, with Fel Armor (28176) and Shadow
         * Ward (6229) taught too, on the same warlock; Camel A six yards ahead, Precision put on it by call so that its
         * Frostbolt cannot miss. His mana is set to its maximum before each cast. Steps, each a wait whose act is named:
         *  1. at 0.3 s: Fel Armor at himself (CastAsHandler, an instant cast); the step's read finds its third effect, the
         *     override of Shadow Ward, and its amount; the step lasts 2.2 s;
         *  2. at 2.5 s: Shadow Ward cast as the client casts it (CastAsClient: CMSG_CAST_SPELL of 6229, which the cast handler
         *     swaps for the spell the armor's override names); the cast's SMSG_SPELL_GO names the spell cast; the step's read
         *     finds the holders of 91711 and 6229 on him and the absorb Nether Ward holds; the step lasts 2.0 s;
         *  3. to 8. at 4.5 s and every 1.5 s: the Camel casts Frostbolt (116) at him, triggered, six times: its hit is the
         *     engine's, so its absorb and its procs are too; the step's read finds Nether Protection's buff (54372);
         *  9. at 13.5 s: the buff's amount and time left are read, and the ward's absorb left; the step lasts 0.8 s;
         * 10. at 14.3 s: his 91713 taken off by call, which the armor's amount follows (read at the step's read); the step
         *     lasts 0.8 s;
         * 11. at 15.1 s: his 91713 put on him again by call, the armor's amount read again at the read; the step lasts 0.8 s;
         * 12. at 15.9 s: the step marks the end.
         *
         * `netherWard`: `netherWard=override=<the amount of Fel Armor's third effect>,cast=<the spell of the cast of the
         * client's 6229>,absorbed=<the part of the first Frostbolt the ward took>,follows=<the amount after the talent was
         * taken off>/<the amount after it was put on again>;protection=<the casts of 54372 over the six Frostbolts>/6,amount=<the
         * buff's amount at the end, 0 for none>`. OK at `netherWard=override=91711,cast=91711,absorbed=<n>,follows=6229/
         * 91711;protection=<count>/6,amount=-30`: with Nether Ward the armor's override names Nether Ward's absorb (the data's
         * own 6112 names no spell, the retail sniff shows 6229 for a warlock without the talent), the client's cast of Shadow
         * Ward is swapped for it, the Camel's Frostbolt (Frost: the Shadow Ward absorbs none of it, Nether Ward every magic
         * school) is absorbed in full by it, and each hit it absorbs gives Nether Protection a chance (50 percent, counted and
         * not judged) to put 54372 on him for 12000 ms at the second rank's 30; the armor follows the talent when it is taken
         * off and put on with the armor up. The master, at world 22.16.028, keeps the data's 6112, casts the Shadow Ward
         * itself, which takes none of the Frost hit, and reaches its legacy handler for Nether Protection's dummy aura, which
         * casts nothing: `netherWard=override=6112,cast=6229,absorbed=0,follows=6112/6112;protection=0/6,amount=0` (BUG).
         */
        class WarlockNetherWardProtection : public WarlockHavocWardsScenario
        {
        public:
            WarlockNetherWardProtection() : WarlockHavocWardsScenario("warlock-nether-ward-protection", 1367, "wards") {}

        protected:
            std::vector<uint32> Spells() const override { return { kFelArmor, kShadowWard, kNetherWardTalent, kNetherProtection }; }
            std::vector<uint32> PassiveTalents() const override { return { kNetherWardTalent, kNetherProtection }; }
            bool TakesDamage() const override { return true; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps = { Wait(kArmorMs), Wait(kWardMs) };
                for (uint32 i = 0; i < kFrostbolts; ++i)
                {
                    steps.push_back(Wait(kBoltMs));
                }
                steps.push_back(Wait(kReadsMs));
                steps.push_back(Wait(kReadsMs));
                steps.push_back(Wait(kReadsMs));
                steps.push_back(Wait(kEndMs));
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                return PrintsWith({ kFelArmor, kNetherWardTalent, kNetherWard, kShadowWard, kNetherProtection, kProtectionFrost, kFrostbolt });
            }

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
                    reads["read"] = 1;
                    if (k == kArmorStep)
                    {
                        reads["override"] = AmountAt(p, kFelArmor, EFFECT_INDEX_2);
                        m_rec.Note("after Fel Armor: his " + U(kFelArmor) + " " + HolderOf(p, kFelArmor) + ", its override amount " + std::to_string(reads["override"]));
                    }
                    else if (k == kWardStep)
                    {
                        ReadHolder(reads, p, kNetherWard, own, "nw");
                        ReadHolder(reads, p, kShadowWard, own, "sw");
                        m_rec.Note("after the client's Shadow Ward: his " + U(kNetherWard) + " " + HolderOf(p, kNetherWard) + ", absorbing " + std::to_string(reads["nw.amount"]) +
                                   "; his " + U(kShadowWard) + " " + HolderOf(p, kShadowWard));
                    }
                    else if (k >= kFirstBoltStep && k < kFirstBoltStep + kFrostbolts)
                    {
                        ReadHolder(reads, p, kProtectionFrost, own, "pb");
                        m_rec.Note("after Frostbolt " + std::to_string(k - kFirstBoltStep + 1) + ": his " + U(kProtectionFrost) + " " + HolderOf(p, kProtectionFrost) + ", time left " +
                                   std::to_string(reads["pb.left"]) + " ms");
                    }
                    else if (k == kLoseStep || k == kRelearnStep)
                    {
                        reads["follow"] = AmountAt(p, kFelArmor, EFFECT_INDEX_2);
                        m_rec.Note(std::string(k == kLoseStep ? "after his 91713 was taken off" : "after his 91713 was put on again") + ": Fel Armor's override amount " +
                                   std::to_string(reads["follow"]));
                    }
                    return;
                }
                reads["ran"] = 1;
                if (!camel)
                {
                    m_rec.Note("the Camel did not spawn");
                    return;
                }
                if (k == kArmorStep)
                {
                    // the world's row of the second rank, which is a copy of the first rank's (the talent's ranks make the chain)
                    SpellProcEventEntry const* row = sSpellMgr.GetSpellProcEvent(kNetherProtection);
                    reads["row.flags"] = row ? int64(row->procFlags) : int64(-1);
                    reads["row.ex"] = row ? int64(row->procEx) : int64(-1);
                    reads["row.chance"] = row ? int64(row->customChance) : int64(-1);
                    m_rec.Note("the proc row of " + U(kNetherProtection) + ": flags " + std::to_string(reads["row.flags"]) + ", extra " + std::to_string(reads["row.ex"]) +
                               ", chance " + std::to_string(reads["row.chance"]));
                    PutAura(camel, kPrecision);
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    reads["cast"] = int64(CastAsHandler(p, kFelArmor, p, uint8(k + 1)));
                    m_rec.Note("Precision put on the Camel by call; he casts Fel Armor at himself: cast " + U(uint32(reads["cast"])) + "; his " + U(kNetherWardTalent) + " " +
                               HolderOf(p, kNetherWardTalent) + ", his " + U(kNetherProtection) + " " + HolderOf(p, kNetherProtection));
                }
                else if (k == kWardStep)
                {
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    reads["cast"] = int64(CastAsClient(p, kShadowWard, p, uint8(k + 1)));
                    m_rec.Note("he casts Shadow Ward as the client casts it: sent " + U(uint32(reads["cast"])));
                }
                else if (k >= kFirstBoltStep && k < kFirstBoltStep + kFrostbolts)
                {
                    camel->CastSpell(p, kFrostbolt, true);
                    m_rec.Note("the Camel casts Frostbolt at him, triggered; his health " + U(p->GetHealth()) + " of " + U(p->GetMaxHealth()));
                }
                else if (k == kEndStep)
                {
                    ReadHolder(reads, p, kProtectionFrost, own, "end");
                    ReadHolder(reads, p, kNetherWard, own, "ward");
                    m_rec.Note("at the end: his " + U(kProtectionFrost) + " " + HolderOf(p, kProtectionFrost) + ", amount " + std::to_string(reads["end.amount"]) + ", whole " +
                               std::to_string(reads["end.whole"]) + " ms; his " + U(kNetherWard) + " " + HolderOf(p, kNetherWard) + ", absorbing " + std::to_string(reads["ward.amount"]));
                }
                else if (k == kLoseStep)
                {
                    p->RemoveAurasDueToSpell(kNetherWardTalent);
                    m_rec.Note("his " + U(kNetherWardTalent) + " taken off by call: " + HolderOf(p, kNetherWardTalent));
                }
                else if (k == kRelearnStep)
                {
                    PutAura(p, kNetherWardTalent);
                    m_rec.Note("his " + U(kNetherWardTalent) + " put on him again by call: " + HolderOf(p, kNetherWardTalent));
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
                ran = ran && Kept(st, kArmorStep, "cast") == int64(kFelArmor) && Kept(st, kWardStep, "cast") == int64(kShadowWard);

                // the armor's override, and the spell the client's cast of Shadow Ward comes to
                int64 const armor = Kept(st, kArmorStep, "override");
                CastPath const path = CastPathOf(kWardStep);
                uint32 const cast = path.go ? path.go : path.start;
                bool const ward = Kept(st, kWardStep, "nw.held") == 1 && Kept(st, kWardStep, "sw.held") == 0;

                // the first Frostbolt of the six: absorbed in full by the ward
                std::vector<Log> const first = LogsOf(kFirstBoltStep, kFrostbolt);
                bool const logged = first.size() == 1;
                uint32 const absorbed = logged ? first[0].absorb : 0;
                bool const full = logged && first[0].damage == 0 && first[0].absorb > 0;

                // the armor follows the talent
                int64 const lost = Kept(st, kLoseStep, "follow");
                int64 const relearned = Kept(st, kRelearnStep, "follow");

                // Nether Protection: the casts of the buff, counted over the six Frostbolts, and its amount at the end
                uint32 casts = 0;
                for (uint32 k = kFirstBoltStep; k < kFirstBoltStep + kFrostbolts; ++k)
                {
                    casts += uint32(std::count(st.seen[k].triggered.begin(), st.seen[k].triggered.end(), kProtectionFrost));
                }
                int64 const amount = Kept(st, kEndStep, "end.amount");
                int64 const shown = Kept(st, kEndStep, "end.held") == 1 ? amount : 0;
                bool const buffRight = casts == 0 ? shown == 0 : shown == -kProtectionPercent && Kept(st, kEndStep, "end.whole") == kProtectionMs;

                // the second rank reads the first rank's row of the world (flags 664232: every damage taken; extra 16387: a normal
                // or critical hit, a hit that dealt no damage too; chance 50)
                bool const row = Kept(st, kArmorStep, "row.flags") == 664232 && Kept(st, kArmorStep, "row.ex") == 16387 && Kept(st, kArmorStep, "row.chance") == 50;

                bool const ok = ran && row && armor == int64(kNetherWard) && cast == kNetherWard && ward && full &&
                                lost == int64(kShadowWard) && relearned == int64(kNetherWard) && buffRight;
                std::string const value = std::string("netherWard=override=") + std::to_string(armor) + ",cast=" + std::to_string(cast) + ",absorbed=" + std::to_string(absorbed) +
                                          ",follows=" + std::to_string(lost) + "/" + std::to_string(relearned) + ";protection=" + std::to_string(casts) + "/" + std::to_string(kFrostbolts) +
                                          ",amount=" + std::to_string(shown);
                std::string const detail =
                    "with Nether Ward (" + U(kNetherWardTalent) + ") Fel Armor's override (" + U(kFelArmor) + ", its third effect) names Nether Ward's absorb (" + U(kNetherWard) + "; the data's own " +
                    U(uint32(kDataOverride)) + " names no spell, the retail sniff shows " + U(kShadowWard) + " without the talent), the client's cast of Shadow Ward is swapped for it, it absorbs the "
                    "Camel's Frostbolt (" + U(kFrostbolt) + ", Frost) in full, and Nether Protection's second rank (" + U(kNetherProtection) + ") puts the Frost buff (" + U(kProtectionFrost) +
                    ") on him at its 30 percent for 12000 ms, at its chance of 50 percent (counted over six hits, not judged); the armor follows the talent taken off and put on; the master "
                    "keeps the data's amount, casts Shadow Ward, which takes none of a Frost hit, and its legacy handler casts no buff for the talent's dummy aura";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kArmorMs = 2200;            ///< an instant cast and its global cooldown of 1.5 s, then the margin
            static constexpr uint32 kWardMs = 2000;
            static constexpr uint32 kBoltMs = 1500;             ///< the flight of the Frostbolt (28 yards a second over 6 yards) and its procs, then the margin
            static constexpr uint32 kReadsMs = 800;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kFrostbolts = 6;
            static constexpr size_t kSteps = 12;
            static constexpr uint32 kArmorStep = 0;
            static constexpr uint32 kWardStep = 1;
            static constexpr uint32 kFirstBoltStep = 2;
            static constexpr uint32 kEndStep = 8;
            static constexpr uint32 kLoseStep = 9;
            static constexpr uint32 kRelearnStep = 10;
        };

        /**
         * S1368 `warlock-moved-proc-filters` (proof lines, the same on both trees): the proc filters that moved out of the
         * engine's warlock arm to the rows of the Voidwalker's Consume Shadows (17767) and of Decimation (63158), on the same
         * warlock with Decimation's second rank taught as a spell and its aura put on him by call, and the Voidwalker made by
         * its summon (SummonDemon). Steps, each a wait whose act is named:
         *  1. at 0.3 s: the Voidwalker summoned; the step lasts 1.5 s;
         *  2. at 1.8 s: its health and mana set to half by call, then Consume Shadows (17767, a channel of 6 s with a tick every
         *     2 s) cast through the pet cast handler's calls (PetCastAsHandler); a channel is cast at the next update, so the
         *     reads that follow are its ticks; the step lasts 2.6 s;
         *  3. at 4.4 s, 4. at 6.4 s, 5. at 8.4 s (each 0.5 s after a tick): the time left of the stealth detection (54501) on
         *     the Voidwalker is read: it lands as an aura update with no SMSG_SPELL_GO, so the casts are counted from the
         *     reads, as the first holder and each read that did not fall by about the 2 s between reads (a cast at every
         *     tick reads the same time left three times, and counts three); the last of the three lasts 1.0 s and ends the
         *     Voidwalker;
         *  6. at 9.4 s: Soul Fire (6353) at Camel A at its full health, a cast of 4.0 s and a flight of 0.3 s; the step lasts 5.2 s;
         *  7. at 14.6 s: his 63167 read (none), the Camel's health set to 20 percent by call, Soul Fire again; the step lasts 5.2 s;
         *  8. at 19.8 s: his 63167 read (held, its whole duration); the step marks the end.
         *
         * `moved`: `moved=consumeShadows=<the casts of 54501>/3,decimation=<1 when he holds 63167 after the hit at full
         * health>/<1 when he holds it after the hit at 20 percent>`. OK, on both trees, at `moved=consumeShadows=1/3,
         * decimation=0/1`: the stealth detection is cast once, at the first of the three ticks (the check-proc row of 17767
         * lets a tick through only while the heal's tick count is 1 or less), and Decimation's 63167 (10,000 ms) comes with the
         * hit at a victim at or below the talent's 25 percent of its health and with none above (the check-proc row of
         * 63158). The engine's arm had both rules; the rows keep them.
         */
        class WarlockMovedProcFilters : public WarlockHavocWardsScenario
        {
        public:
            WarlockMovedProcFilters() : WarlockHavocWardsScenario("warlock-moved-proc-filters", 1368, "moved") {}

        protected:
            std::vector<uint32> Spells() const override { return { kSoulFire, kDecimation }; }
            std::vector<uint32> PassiveTalents() const override { return { kDecimation }; }
            bool Heals() const override { return true; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kSummonMs), Wait(kChannelMs), Wait(kTickMs), Wait(kTickMs), Wait(kLastTickMs), Wait(kSoulFireMs), Wait(kSoulFireMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = PrintsWith({ kSoulFire, kDecimation, kDecimationBuff, kConsumeShadows, kStealthDetection });
                AppendDemonPrints(prints, DEMON_VOIDWALKER);
                return prints;
            }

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
                    reads["read"] = 1;
                    return;
                }
                reads["ran"] = 1;
                if (!camel)
                {
                    m_rec.Note("the Camel did not spawn");
                    return;
                }
                Pet* pet = p->GetPet();
                if (k == kSummonStep)
                {
                    pet = SummonDemon(*p, DEMON_VOIDWALKER);
                    reads["made"] = pet && pet->GetEntry() == kVoidwalkerEntry ? 1 : 0;
                    m_rec.Note(std::string("the summon made ") + (reads["made"] ? "the Voidwalker" : "no such demon"));
                }
                else if (k == kChannelStep)
                {
                    if (!pet)
                    {
                        m_rec.Note("he has no Voidwalker; nothing is cast");
                        return;
                    }
                    if (!pet->HasSpell(kConsumeShadows))
                    {
                        pet->learnSpell(kConsumeShadows);
                    }
                    pet->SetHealth(pet->GetMaxHealth() / 2);
                    pet->SetPower(POWER_MANA, pet->GetMaxPower(POWER_MANA) / 2);
                    reads["cast"] = int64(PetCastAsHandler(p, pet, kConsumeShadows, NULL, uint8(k + 1)));
                    m_rec.Note("the Voidwalker's health " + U(pet->GetHealth()) + " of " + U(pet->GetMaxHealth()) + " set to half by call; the pet cast handler answers " +
                               std::to_string(reads["cast"]) + " (SPELL_CAST_OK, 255, is a cast made)");
                }
                else if (k == kFirstTickStep || k == kSecondTickStep || k == kThirdTickStep)
                {
                    int64 const onPet = LeftOf(pet, kStealthDetection);
                    int64 const onHim = LeftOf(p, kStealthDetection);
                    int64 const left = onPet > onHim ? onPet : onHim;
                    reads["left"] = left;
                    m_rec.Note("after the tick: the time left of " + U(kStealthDetection) + " on the Voidwalker or on him, " + std::to_string(left) + " ms; the Voidwalker's health " +
                               U(pet ? pet->GetHealth() : 0));
                    if (k == kThirdTickStep)
                    {
                        EndSummonedDemon(p);
                        m_rec.Note("the Voidwalker ended");
                    }
                }
                else if (k == kHighStep)
                {
                    camel->SetHealth(camel->GetMaxHealth());
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    reads["cast"] = int64(CastAsHandler(p, kSoulFire, camel, uint8(k + 1)));
                    m_rec.Note("the Camel's health set to its maximum by call; he casts Soul Fire at it: cast " + U(uint32(reads["cast"])));
                }
                else if (k == kLowStep)
                {
                    ReadHolder(reads, p, kDecimationBuff, own, "high");
                    camel->SetHealth(camel->GetMaxHealth() / 5);
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    reads["cast"] = int64(CastAsHandler(p, kSoulFire, camel, uint8(k + 1)));
                    m_rec.Note("after the hit at full health his " + U(kDecimationBuff) + " " + HolderOf(p, kDecimationBuff) + "; the Camel's health set to " + U(camel->GetHealth()) +
                               " of " + U(camel->GetMaxHealth()) + " by call; he casts Soul Fire at it: cast " + U(uint32(reads["cast"])));
                }
                else if (k == kEndStep)
                {
                    ReadHolder(reads, p, kDecimationBuff, own, "low");
                    m_rec.Note("after the hit at 20 percent his " + U(kDecimationBuff) + " " + HolderOf(p, kDecimationBuff) + ", whole " + std::to_string(reads["low.whole"]) + " ms");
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
                ran = ran && Kept(st, kSummonStep, "made") == 1 && Kept(st, kChannelStep, "cast") == 255 && Kept(st, kHighStep, "cast") == int64(kSoulFire) &&
                      Kept(st, kLowStep, "cast") == int64(kSoulFire);

                // the stealth detection's casts, from its time left at the three reads 2 s apart (it lands as an aura update
                // with no SMSG_SPELL_GO): the first holder counts one, and each later read that did not fall by at least half
                // the 2 s since the one before is a cast between them (a cast at every tick counts three)
                int64 const first = Kept(st, kFirstTickStep, "left");
                int64 const second = Kept(st, kSecondTickStep, "left");
                int64 const third = Kept(st, kThirdTickStep, "left");
                int64 const fell = int64(kTickMs) / 2;
                int64 casts = first >= 0 ? 1 : 0;
                casts += second >= 0 && second > first - fell ? 1 : 0;
                casts += third >= 0 && third > second - fell ? 1 : 0;

                // Decimation's buff after the hit at full health and after the hit at 20 percent
                int64 const high = Kept(st, kLowStep, "high.held");
                int64 const low = Kept(st, kEndStep, "low.held");
                int64 const whole = Kept(st, kEndStep, "low.whole");

                bool const ok = ran && casts == 1 && high == 0 && low == 1 && whole == kDecimationMs;
                std::string const value = std::string("moved=consumeShadows=") + std::to_string(casts) + "/3,decimation=" + std::to_string(high) + "/" + std::to_string(low);
                std::string const detail =
                    "the Voidwalker's Consume Shadows (" + U(kConsumeShadows) + ") casts the stealth detection (" + U(kStealthDetection) + ") once over its three ticks, at the first, and Decimation's "
                    "second rank (" + U(kDecimation) + ") gives the buff (" + U(kDecimationBuff) + ", 10000 ms) for a Soul Fire (" + U(kSoulFire) + ") that hits a Camel at 20 percent of its health and none "
                    "for one that hits it at full health; the rules of the engine's arm, moved to check-proc rows, a proof of the move, the same on both trees";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kSummonMs = 1500;
            static constexpr uint32 kChannelMs = 2600;          ///< the channel is cast at the next update; its first tick follows 2 s later
            static constexpr uint32 kTickMs = 2000;
            static constexpr uint32 kLastTickMs = 1000;
            static constexpr uint32 kSoulFireMs = 5200;         ///< a cast of 4.0 s and a flight of 0.3 s, then the margin
            static constexpr uint32 kEndMs = 500;
            static constexpr size_t kSteps = 8;
            static constexpr uint32 kSummonStep = 0;
            static constexpr uint32 kChannelStep = 1;
            static constexpr uint32 kFirstTickStep = 2;
            static constexpr uint32 kSecondTickStep = 3;
            static constexpr uint32 kThirdTickStep = 4;
            static constexpr uint32 kHighStep = 5;
            static constexpr uint32 kLowStep = 6;
            static constexpr uint32 kEndStep = 7;
        };
    }

    void RegisterWarlockHavocWardsScenarios(Runner& r)
    {
        r.Register(new WarlockBaneOfHavoc());
        r.Register(new WarlockNetherWardProtection());
        r.Register(new WarlockMovedProcFilters());
    }
}
