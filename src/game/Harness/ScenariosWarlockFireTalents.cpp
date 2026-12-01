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
#include <cstdlib>
#include <initializer_list>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarlockFireTalents.cpp
 * @brief The warlock's fire-talent scenarios, orders 1358 to 1360: Fire and Brimstone on Incinerate and Chaos Bolt at an
 * Immolated Camel, Searing Pain under Soulburn with Improved Searing Pain, and Glyph of Shadowburn's reset.
 *
 * Neither file nor scenario names a warlock header, a leaf or a hook-context method: the scenarios read what the engine
 * holds (the multiplier Unit::SpellDamageBonusDone gives, the Camel's and his holders, the cooldown store, the damage and
 * cast logs) and judge it against the client's own numbers, typed here as local constants quoting their source.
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
         * call), the Camel six yards ahead, the fixture's reads, and steps that are waits whose acts are in ReadOwn. A talent
         * of the fire tiers (Fire and Brimstone is of the fifth, Improved Searing Pain of the second) cannot be the first
         * talent learned (Player::LearnTalent asks for the points of the tiers below it first), so a scenario that stages
         * one teaches it to him as a spell and puts its passive aura on him by call when learning left him without it, as
         * the drain-talent scenarios do.
         *
         * The numbers a leaf of the head reckons are typed here as local constants quoting their source: the percent of
         * Fire and Brimstone's third rank (47268 effect 0: 15), Fiery Apocalypse's 10 (a whole percent at 8 points) and
         * Cataclysm's 25 (84739 effect 0), Searing Pain's 100 under Soulburn (its text), Improved Searing Pain's 40 and 25
         * (17929 effect 0 and 17927 effect 1), the buff's +50 and 6000 ms (79440), the glyph's 20 and its 6 s (the text) and
         * Incinerate's sixth (its text, "$/6;s1").
         */
        class WarlockFireTalentsScenario : public StagedWarlockScenario
        {
        public:
            WarlockFireTalentsScenario(char const* name, int order, char const* ownCategory)
                : StagedWarlockScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kBane = 10938;              ///< the Talent.dbc id of Bane (17788 at its first rank): Destruction's first talent
            static constexpr uint32 kFieryApocalypse = 77220;   ///< Destruction's mastery: +1.35 percent a point to fire damage, 10 at 8 points
            static constexpr uint32 kCataclysm = 84739;         ///< the Destruction passive of 25 percent to fire damage
            static constexpr uint32 kPrecision = 13843;         ///< +6% spell hit, put on him by call so that a hit cannot miss
            static constexpr uint32 kImmolate = 348;
            static constexpr uint32 kIncinerate = 29722;
            static constexpr uint32 kChaosBolt = 50796;
            static constexpr uint32 kFireAndBrimstone = 47268;  ///< rank 3: +15 percent to Incinerate and Chaos Bolt at a target that holds the caster's Immolate
            static constexpr uint32 kSearingPain = 5676;
            static constexpr uint32 kImprovedSearingPain = 17929;   ///< rank 2: +40 percent crit chance on Searing Pain at or below 25 percent health
            static constexpr uint32 kSoulburn = 74434;
            static constexpr uint32 kSoulburnDummy = 93312;
            static constexpr uint32 kSoulburnSearingPain = 79440;   ///< +50 percent crit chance on Searing Pain for 6 s
            static constexpr uint32 kShadowburn = 17877;
            static constexpr uint32 kShadowburnMarker = 29341;
            static constexpr uint32 kGlyphOfShadowburn = 56229;
            static constexpr uint32 kGlyphOfShadowburnProperties = 287;     ///< the GlyphProperties id of the glyph whose spell is 56229 (a prime glyph)
            static constexpr int32 kSpellPower = 3000;
            static constexpr float kTargetYards = 6.0f;
            static constexpr int64 kCataclysmPercent = 125;     ///< Cataclysm: 25 percent, as a factor in hundredths
            static constexpr int64 kBrimstonePercent = 115;     ///< Fire and Brimstone's third rank: 15 percent, as a factor in hundredths
            static constexpr uint32 kProbe = 1000000;           ///< the damage the multiplier is read on: its millionths are the answer less the spell-power part

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return { { kBane, 0 } };
            }
            int32 SpellPower() const override { return kSpellPower; }
            float TargetDistance() const override { return kTargetYards; }

            /// The talent whose passive aura he is given when the spells he is taught leave him without it; 0 for none.
            virtual uint32 PassiveTalent() const { return 0; }

            /// Precision and the crit aura put on him, his Destruction passives and the talent's aura noted.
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
                if (uint32 const talent = PassiveTalent())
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

            /// 1 when `unit` holds `spell`, else 0.
            static int64 Holds(Unit* unit, uint32 spell)
            {
                return unit && unit->GetSpellAuraHolder(spell) ? 1 : 0;
            }

            /// Whether `got` is within `slack` of `want`.
            static bool Within(int64 got, int64 want, int64 slack)
            {
                return got + slack >= want && got <= want + slack;
            }

            /// The band the effect 0 base of `info` rolls in at `level`, as Unit::CalculateSpellDamage reckons it: the
            /// scaling row's coefficient times the gtSpellScaling value of its class and level, its integer, then half of
            /// the same product times the row's variance (its integer) either side. Above the row's cast-time and nerf
            /// levels only, where the scaling multiplier is 1; `refusal` says why otherwise.
            static void BaseBand(SpellEntry const* info, uint32 level, int32& low, int32& high, std::string& refusal)
            {
                SpellScalingEntry const* scaling = info->GetSpellScaling();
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
                    // 47268: 49 fields, fnv 7a74fce6
                    { 47268, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 24 }, { "eff0.EffectSpellClassMask.Flags", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 7 }, { "eff1.EffectSpellClassMask.Flags", 36028797018963968 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 29722: 26 fields, fnv f51bca66
                    { 29722, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1057618919 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 348: 72 fields, fnv 2c9c775e
                    { 348, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1046562734 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 3 }, { "eff2.EffectAuraPeriod", 3000 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectBonusCoefficient", 1043609944 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                    // 50796: 26 fields, fnv d1954466
                    { 50796, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 836 }, { "eff0.EffectBonusCoefficient", 1059112092 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 225 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 17929: 26 fields, fnv 97ee205d
                    { 17929, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 256 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 5676: 26 fields, fnv 8f9d19b4
                    { 5676, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1052870967 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 74434: 49 fields, fnv c32df9e6
                    { 74434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 550292684800 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 332 }, { "eff1.EffectBasePoints", 89420 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 10 }, { "eff1.EffectSpellClassMask.Flags", 8 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 93312: 26 fields, fnv 4d8bc7ed
                    { 93312, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 8589935616 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 79440: 26 fields, fnv f0f32b60
                    { 79440, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 256 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 56229: 26 fields, fnv 1b37d45a
                    { 56229, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7917 }, { "eff0.EffectSpellClassMask.Flags", 128 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 17877: 49 fields, fnv 57f634b6
                    { 17877, { { "eff0.present", 1 }, { "eff0.Effect", 64 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 29341 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1065822978 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1067030938 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 29341: 26 fields, fnv 7ffdbc53
                    { 29341, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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

            /// The prints every scenario has: the staging set, Precision and the crit aura.
            static std::vector<SpellPrint> CommonPrints()
            {
                return PrintsOf({ 17788, kFieryApocalypse, kCataclysm, kPrecision, kCritAura });
            }

            /// `base` and `more`, each in AllPrints' order.
            static std::vector<SpellPrint> PrintsWith(std::initializer_list<uint32> more)
            {
                std::vector<SpellPrint> prints = CommonPrints();
                std::vector<SpellPrint> const extra = PrintsOf(more);
                prints.insert(prints.end(), extra.begin(), extra.end());
                return prints;
            }

            /// A wait of `ms`.
            static Step WaitMs(uint32 ms)
            {
                return Wait(ms);
            }

            /// The word the cast of step `k` of `spell` comes to: `cast` when its spell went and nothing failed, `notReady`
            /// when the client was told SPELL_FAILED_NOT_READY, `refused<n>` for another refusal, `none` otherwise.
            std::string CastWord(uint32 k, uint32 spell) const
            {
                CastPath const path = CastPathOf(k);
                if (path.failed)
                {
                    return path.failed == spell && path.result == int32(SPELL_FAILED_NOT_READY) ? "notReady" : "refused" + std::to_string(path.result);
                }
                return path.go == spell ? "cast" : "none";
            }
        };

        /**
         * S1358 `warlock-fire-and-brimstone`: Fire and Brimstone's third rank (47268, taught as a spell, its aura put on him
         * by call) and a Destruction warlock with 3000 spell power (Bane, Fiery Apocalypse 10 and Cataclysm 25, so that
         * every fire hit takes x 1.10 x 1.25) cast Incinerate (29722) at the Camel six yards ahead, then Immolate (348),
         * then Incinerate again and Chaos Bolt (50796, taught as a spell) at the Camel that holds his Immolate. His mana is
         * set to its maximum before each cast. Steps, each a wait whose act is named:
         *  1. at 0.3 s: the Camel's multiplier and the spell-power part read for Incinerate, then Incinerate at the Camel,
         *     which holds no Immolate (a cast of 2.5 s and a flight of 0.3 s); the step lasts 4 s;
         *  2. at 4.3 s: Immolate at the Camel (a cast of about 2 s, on the Camel at about 6.3 s); the step lasts 4 s;
         *  3. at 8.3 s: the multiplier and the part read again, the Camel holding his Immolate, then Incinerate; the step
         *     lasts 4 s;
         *  4. at 12.3 s: the same for Chaos Bolt (2.5 s and 0.3 s); the step lasts 4 s;
         *  5. at 16.3 s: the step marks the end.
         * A hit's multiplier is read where the engine reckons it (Unit::SpellDamageBonusDone at a probe of 1,000,000 less its
         * value at 0: the millionths of the done multiplier, the rank's dummy-aura row among them), and the hit, less the
         * spell-power part read at its act, is judged in the band of the base's roll (the scaling row's variance, as 1313
         * does, within a point), times that multiplier, with Incinerate's sixth added to both ends at the Immolated Camel.
         * A roll cannot tell a 15 percent step from a variance on one hit, so the multiplier decides.
         *
         * `fireBrimstone`: `fireBrimstone=incinerate=<the hit at the clean Camel>/<the hit at the Immolated one>,chaosBolt=<its
         * hit>,factors=<the three multipliers, in thousandths>`. OK when the clean Camel's multiplier holds at least
         * Cataclysm's 25 (x 1.25: the stage teaches no Mastery passive, 86478, so Fiery Apocalypse holds 0 points and the
         * box reads x 1.25; with mastery it is more) and the Immolated Camel's is the clean one x 1.15, each hit lies in its
         * band at its multiplier, and the Camel held his Immolate at steps 3 and 4 and none at step 1 (the client's text:
         * "Increases the damage done by your Incinerate and Chaos Bolt spells to targets afflicted by your Immolate by
         * $s1%"; Patch 4.3.0: 5, 10 and 15). The master reads the talent's dummy aura and raises neither spell, so its
         * multiplier at the Immolated Camel is the clean one (BUG; the master run read 1250/1250/1250).
         */
        class WarlockFireAndBrimstone : public WarlockFireTalentsScenario
        {
        public:
            WarlockFireAndBrimstone() : WarlockFireTalentsScenario("warlock-fire-and-brimstone", 1358, "firebrimstone") {}

        protected:
            uint32 PassiveTalent() const override { return kFireAndBrimstone; }
            std::vector<uint32> Spells() const override { return { kImmolate, kIncinerate, kChaosBolt, kFireAndBrimstone }; }

            std::vector<Step> Steps() const override
            {
                return { WaitMs(kBoltMs), WaitMs(kImmolateMs), WaitMs(kBoltMs), WaitMs(kBoltMs), WaitMs(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return PrintsWith({ kFireAndBrimstone, kIncinerate, kImmolate, kChaosBolt });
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
                uint32 spell = 0;
                switch (k)
                {
                    case kCleanStep:
                    case kImmolatedStep:    spell = kIncinerate; break;
                    case kImmolateStep:     spell = kImmolate; break;
                    case kBoltStep:         spell = kChaosBolt; break;
                    default:                break;
                }
                if (!spell)
                {
                    return;
                }
                if (spell != kImmolate)
                {
                    ReadDone(reads, p, camel, spell);
                }
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                reads["cast"] = int64(CastAsHandler(p, spell, camel, uint8(k + 1)));
                m_rec.Note("he casts " + U(spell) + " at the Camel: cast " + U(uint32(reads["cast"])));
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
                ran = ran && Kept(st, kCleanStep, "cast") == int64(kIncinerate) && Kept(st, kImmolateStep, "cast") == int64(kImmolate) &&
                      Kept(st, kImmolatedStep, "cast") == int64(kIncinerate) && Kept(st, kBoltStep, "cast") == int64(kChaosBolt);
                std::vector<std::string> const clean = HitAmounts(kCleanStep, kIncinerate);
                std::vector<std::string> const immolated = HitAmounts(kImmolatedStep, kIncinerate);
                std::vector<std::string> const bolt = HitAmounts(kBoltStep, kChaosBolt);
                bool const logged = clean.size() == 1 && immolated.size() == 1 && bolt.size() == 1 && clean[0].find('c') == std::string::npos &&
                                    immolated[0].find('c') == std::string::npos && bolt[0].find('c') == std::string::npos;
                int64 const hit0 = logged ? std::atoll(clean[0].c_str()) : 0;
                int64 const hit1 = logged ? std::atoll(immolated[0].c_str()) : 0;
                int64 const hitC = logged ? std::atoll(bolt[0].c_str()) : 0;
                int64 const f0 = Kept(st, kCleanStep, "factor");
                int64 const f1 = Kept(st, kImmolatedStep, "factor");
                int64 const fC = Kept(st, kBoltStep, "factor");
                // the clean multiplier holds Cataclysm at least (and whatever mastery the stage gives: none, as staged); the
                // talent's step is judged against it
                int64 const leastClean = kCataclysmPercent * 10000;
                int64 const wantBrimstone = f0 * kBrimstonePercent / 100;
                bool const factors = f0 + kFactorSlack >= leastClean && Within(f1, wantBrimstone, kFactorSlack) &&
                                     Within(fC, wantBrimstone, kFactorSlack);
                bool const held = Kept(st, kCleanStep, "immolated") == 0 && Kept(st, kImmolatedStep, "immolated") == 1 && Kept(st, kBoltStep, "immolated") == 1;
                bool const banded = Kept(st, kCleanStep, "banded") == 1 && Kept(st, kBoltStep, "banded") == 1 && logged;
                int64 const lowI = Kept(st, kCleanStep, "bandLow");
                int64 const highI = Kept(st, kCleanStep, "bandHigh");
                int64 const lowB = Kept(st, kBoltStep, "bandLow");
                int64 const highB = Kept(st, kBoltStep, "bandHigh");
                // the base's band at the multiplier read, each end a point either side (the float product, then the cut)
                auto inBand = [](int64 plain, int64 low, int64 high, int64 factor)
                {
                    return plain + 3 >= low * factor / 1000000 && plain <= high * factor / 1000000 + 3;
                };
                bool const bands = banded && factors &&
                                   inBand(hit0 - Kept(st, kCleanStep, "part"), lowI, highI, f0) &&
                                   inBand(hit1 - Kept(st, kImmolatedStep, "part"), lowI + lowI / kSixthDivisor, highI + highI / kSixthDivisor, f1) &&
                                   inBand(hitC - Kept(st, kBoltStep, "part"), lowB, highB, fC);
                bool const ok = ran && logged && held && factors && bands;
                std::string const value = std::string("fireBrimstone=incinerate=") + (logged ? std::to_string(hit0) + "/" + std::to_string(hit1) : std::string("none")) +
                                          ",chaosBolt=" + (logged ? std::to_string(hitC) : std::string("none")) + ",factors=" + std::to_string(f0 / 1000) + "/" +
                                          std::to_string(f1 / 1000) + "/" + std::to_string(fC / 1000);
                std::string const detail =
                    "with Fire and Brimstone's third rank (" + U(kFireAndBrimstone) + ") the done multiplier of Incinerate (" + U(kIncinerate) + ") and Chaos Bolt (" + U(kChaosBolt) +
                    ") is 1.10 x 1.25 x 1.15 at a Camel that holds his Immolate (" + U(kImmolate) + ") and 1.10 x 1.25 at one that does not, each hit in the band of its base's roll at "
                    "that multiplier, Incinerate's sixth added at the Immolated Camel; the 3.3.5 code leaves the talent's damage half unread, so the multiplier is 1.375 at the "
                    "Immolated Camel too";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kBoltMs = 4000;            ///< a cast of 2.5 s and a flight of 0.3 s, then the margin
            static constexpr uint32 kImmolateMs = 4000;         ///< a cast of about 2 s, on the Camel at about 6.3 s
            static constexpr uint32 kEndMs = 1000;
            static constexpr size_t kSteps = 5;
            static constexpr uint32 kCleanStep = 0;
            static constexpr uint32 kImmolateStep = 1;
            static constexpr uint32 kImmolatedStep = 2;
            static constexpr uint32 kBoltStep = 3;
            static constexpr int64 kFactorSlack = 2000;         ///< millionths: the multiplier is read to a fifth of a thousandth
            static constexpr int32 kSixthDivisor = 6;           ///< Incinerate's "$/6;s1"

            /// What the engine holds for `spell` against the Camel at the act of its cast, kept in `reads` under `part` (the
            /// spell-power part with the done multiplier, as Unit::SpellDamageBonusDone gives it for a base of 0), `factor`
            /// (the done multiplier in millionths: the answer for a base of kProbe less `part`), `bandLow` and `bandHigh` (the
            /// roll of the base, 0 when the data gives none: `banded`) and `immolated` (1 when the Camel holds his Immolate), and
            /// noted.
            void ReadDone(std::map<std::string, int64>& reads, Player* p, Creature* camel, uint32 spell)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                int32 low = 0, high = 0;
                std::string refusal = "no spell row";
                if (info)
                {
                    refusal.clear();
                    BaseBand(info, p->getLevel(), low, high, refusal);
                }
                int64 const part = info ? int64(p->SpellDamageBonusDone(camel, info, 0, SPELL_DIRECT_DAMAGE)) : -1;
                int64 const probe = info ? int64(p->SpellDamageBonusDone(camel, info, kProbe, SPELL_DIRECT_DAMAGE)) : -1;
                reads["part"] = part;
                reads["factor"] = info ? probe - part : -1;
                reads["bandLow"] = low;
                reads["bandHigh"] = high;
                reads["banded"] = refusal.empty() ? 1 : 0;
                reads["immolated"] = camel->GetSpellAuraHolder(kImmolate, p->GetObjectGuid()) ? 1 : 0;
                m_rec.Note("his " + U(spell) + " against the Camel, which " + (reads["immolated"] ? "holds" : "holds no") + " Immolate of his: the spell-power part " +
                           std::to_string(part) + ", the done multiplier " + std::to_string(reads["factor"]) + " millionths (1.10 x 1.25 is 1375000), the base rolls in " +
                           (refusal.empty() ? std::to_string(low) + ".." + std::to_string(high) : "no band (" + refusal + ")"));
            }
        };

        /**
         * S1359 `warlock-searing-pain-soulburn`: Improved Searing Pain's second rank (17929, taught as a spell, its aura put
         * on him by call) and a Destruction warlock with three Soul Shards cast Soulburn (74434) at himself, then Searing
         * Pain (5676, a cast of 1.5 s) at the Camel six yards ahead, at full health, then again; then ten Searing Pains at
         * the Camel with its health set to 20 percent by call before each. His mana is set to its maximum before each cast,
         * and his fire crit chance set to exactly 0 by call before each Searing Pain: the staged aura at -100 leaves his
         * chance at the intellect's share less 100 (about -90), which Soulburn's 100 would bring to 10, not to a sure crit,
         * and `Unit::IsSpellCrit` adds the hook's 100 to the field before the spell modifiers and rolls against what is left.
         * Steps, each a wait whose act is named; the state after a cast is read at the next step's act:
         *  1. at 0.3 s: Soulburn at himself; the step lasts 2 s;
         *  2. at 2.3 s: his Soulburn, its dummy (93312) and his crit chance read, then Searing Pain at the Camel under Soulburn
         *     (the hit at about 3.8 s); the step lasts 2.5 s;
         *  3. at 4.8 s: Soulburn, its dummy and the buff (79440: held, whole duration, time left) read, then Searing Pain;
         *     the step lasts 2 s;
         *  4. at 6.8 s: the buff read again, then the first of ten Searing Pains, each at the Camel's 20 percent; the steps
         *     last 2 s each;
         *  5. at 26.8 s: the buff read; the step marks the end.
         *
         * `searingPain`: `searingPain=soulburnCrit=<1 when the first hit is a crit>,consumed=<1 when 74434 and 93312 are gone
         * after it>,buff=<1 when 79440 is on him>/<its whole duration in ms; -1 for none>,crits=<the ten hits' crits>/<the ten
         * hits logged>`. OK when the first hit is a crit (the chance is 0 + 100 under Soulburn, a sure crit), Soulburn and its
         * dummy are gone after it, the buff is on him for 6000 ms and still there after the second Searing Pain (no charge: it
         * is not used up), and the ten hits are logged; the count of crits among the ten is printed and not judged (0 + 40 at
         * the Camel's 20 percent, 50 more while the buff holds: rolls). The client's text: "Soulburn: Increases the critical
         * effect chance of your next Searing Pain by 100%, and your subsequent Searing Pain casts by 50% for 6 sec"; the
         * hotfix of 2010-12-13: used up when it lands. The master reads none of it: no crit, Soulburn kept, no buff (BUG).
         */
        class WarlockSearingPainSoulburn : public WarlockFireTalentsScenario
        {
        public:
            WarlockSearingPainSoulburn() : WarlockFireTalentsScenario("warlock-searing-pain-soulburn", 1359, "searingpain") {}

        protected:
            uint32 PassiveTalent() const override { return kImprovedSearingPain; }
            std::vector<uint32> Spells() const override { return { kSearingPain, kSoulburn, kImprovedSearingPain }; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps = { WaitMs(kSoulburnMs), WaitMs(kFirstMs) };
                for (uint32 k = kSecondStep; k <= kLastTenStep; ++k)
                {
                    steps.push_back(WaitMs(kCastMs));
                }
                steps.push_back(WaitMs(kEndMs));
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                return PrintsWith({ kImprovedSearingPain, kSearingPain, kSoulburn, kSoulburnDummy, kSoulburnSearingPain });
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

                // what the casts before this step left on him
                reads["soulburn"] = Holds(p, kSoulburn);
                reads["dummy"] = Holds(p, kSoulburnDummy);
                SpellAuraHolder* buff = p->GetSpellAuraHolder(kSoulburnSearingPain);
                reads["buff"] = buff ? 1 : 0;
                reads["buffWhole"] = buff ? int64(buff->GetAuraMaxDuration()) : -1;
                m_rec.Note("his Soulburn (" + U(kSoulburn) + ") " + HolderOf(p, kSoulburn) + ", its dummy (" + U(kSoulburnDummy) + ") " + HolderOf(p, kSoulburnDummy) +
                           ", his buff (" + U(kSoulburnSearingPain) + ") " + HolderOf(p, kSoulburnSearingPain) + ", its whole duration " + std::to_string(reads["buffWhole"]) + " ms");

                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                if (k == kSoulburnStep)
                {
                    StageShards(*p, 3);
                    reads["cast"] = int64(CastAsHandler(p, kSoulburn, p, uint8(k + 1)));
                    reads["shards"] = int64(Shards(*p));
                    m_rec.Note("he casts Soulburn: spell " + U(uint32(reads["cast"])) + ", his shards " + U(Shards(*p)));
                    return;
                }
                if (k == kEndStep)
                {
                    return;
                }

                // a Searing Pain: his fire crit chance set to exactly 0 first; the Camel put at 20 percent for the ten
                float const sheet = p->GetFloatValue(PLAYER_SPELL_CRIT_PERCENTAGE1 + SPELL_SCHOOL_FIRE);
                p->SetFloatValue(PLAYER_SPELL_CRIT_PERCENTAGE1 + SPELL_SCHOOL_FIRE, 0.0f);
                reads["sheet"] = int64(sheet * 1000.0f);
                if (k >= kThirdStep)
                {
                    camel->SetHealth(camel->GetMaxHealth() * kLowPercent / 100);
                }
                m_rec.Note("his fire crit chance " + std::to_string(reads["sheet"]) + " thousandths of a percent, set to 0 by call; the Camel's health " +
                           U(camel->GetHealth()) + " of " + U(camel->GetMaxHealth()));
                reads["cast"] = int64(CastAsHandler(p, kSearingPain, camel, uint8(k + 1)));
                m_rec.Note("he casts Searing Pain at the Camel: cast " + U(uint32(reads["cast"])));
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
                ran = ran && Kept(st, kSoulburnStep, "cast") == int64(kSoulburn);
                for (uint32 k = kFirstStep; k <= kLastTenStep; ++k)
                {
                    ran = ran && Kept(st, k, "cast") == int64(kSearingPain);
                }
                bool const burned = Kept(st, kFirstStep, "soulburn") == 1 && Kept(st, kFirstStep, "dummy") == 1;
                std::vector<std::string> const first = HitAmounts(kFirstStep, kSearingPain);
                bool const logged = first.size() == 1;
                bool const crit = logged && first[0].find('c') != std::string::npos;
                bool const consumed = Kept(st, kSecondStep, "soulburn") == 0 && Kept(st, kSecondStep, "dummy") == 0;
                bool const buff = Kept(st, kSecondStep, "buff") == 1;
                int64 const whole = buff ? Kept(st, kSecondStep, "buffWhole") : -1;
                bool const stays = Kept(st, kThirdStep, "buff") == 1;
                uint32 crits = 0, hits = 0;
                for (uint32 k = kThirdStep; k <= kLastTenStep; ++k)
                {
                    for (std::string const& hit : HitAmounts(k, kSearingPain))
                    {
                        ++hits;
                        crits += hit.find('c') != std::string::npos ? 1 : 0;
                    }
                }
                bool const ok = ran && burned && logged && crit && consumed && buff && whole == kBuffMs && stays && hits == kTen;
                std::string const value = std::string("searingPain=soulburnCrit=") + (crit ? "1" : "0") + ",consumed=" + (consumed ? "1" : "0") + ",buff=" +
                                          (buff ? "1" : "0") + "/" + std::to_string(whole) + ",crits=" + U(crits) + "/" + U(hits);
                std::string const detail =
                    "with his chance at 0, Searing Pain (" + U(kSearingPain) + ") cast under Soulburn (" + U(kSoulburn) + ") crits for sure (0 + 100), uses Soulburn and its dummy (" +
                    U(kSoulburnDummy) + ") up once it has landed and leaves " + U(kSoulburnSearingPain) + " (+50 percent crit chance, 6000 ms, no charge) on him through the next Searing Pain; with "
                    "Improved Searing Pain's second rank (" + U(kImprovedSearingPain) + ") the ten at the Camel's 20 percent add 40 to the chance, and 50 while the buff holds, counted and "
                    "not judged; the 3.3.5 code reads none of it: no crit, Soulburn kept, no buff";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kSoulburnMs = 2000;
            static constexpr uint32 kFirstMs = 2500;            ///< a cast of 1.5 s, the hit at once, then the margin
            static constexpr uint32 kCastMs = 2000;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kSoulburnStep = 0;
            static constexpr uint32 kFirstStep = 1;
            static constexpr uint32 kSecondStep = 2;
            static constexpr uint32 kThirdStep = 3;             ///< the first of the ten at the Camel's 20 percent
            static constexpr uint32 kTen = 10;
            static constexpr uint32 kLastTenStep = kThirdStep + kTen - 1;
            static constexpr uint32 kEndStep = kLastTenStep + 1;
            static constexpr size_t kSteps = kEndStep + 1;
            static constexpr int64 kBuffMs = 6000;              ///< 79440's duration
            static constexpr uint32 kLowPercent = 20;           ///< the Camel's health for the ten: at or below Improved Searing Pain's 25 percent
        };

        /**
         * S1360 `warlock-glyph-of-shadowburn`: Glyph of Shadowburn (56229, GlyphProperties 287) on a Destruction warlock who
         * knows Shadowburn (17877, taught as a spell); the Camel six yards ahead, its health set to 19 percent by call before
         * each cast (a Camel under 20 percent is what Shadowburn is usable at; the state is set by call too, as Unit::Update
         * sets it on the next update, so that no regeneration tick falls between the setting and the hit, which an instant
         * cast lands at once). His mana is set to its maximum before each cast. Steps, each a wait whose act is named:
         *  1. at 0.3 s: Shadowburn at the Camel, which is alive after its hit (a cast of 0 s; no flight);          the step lasts 2.2 s;
         *  2. at 2.5 s: Shadowburn again, at once;                                                                   the step lasts 2.2 s;
         *  3. at 4.7 s: Shadowburn a third time;                                                                      the step lasts 1 s;
         *  4. at 5.7 s: the step marks the end.
         * At the read of each cast step, 0.3 s after its act, the cooldown of Shadowburn and the glyph's own (56229, kept in his
         * cooldown store under the glyph's id) are read yes or no (Player::HasSpellCooldown, never the end time), with the
         * Camel's state. The cooldown store runs on time(NULL), which the stepped clock does not advance: a cooldown the
         * glyph starts is still running at the end.
         *
         * `glyphShadowburn`: `glyphShadowburn=first=<cast>,reset=<1 when Shadowburn is not on cooldown after the first hit
         * while the glyph's is, the Camel alive>,second=<cast or notReady>,third=<cast or notReady>`. OK at `first=cast,reset=1,
         * second=cast,third=notReady`: the glyph resets Shadowburn's cooldown after a hit that leaves its target alive ("If your
         * Shadowburn fails to kill the target at or below 20% health, your Shadowburn's cooldown is instantly reset. This effect
         * has a 6 sec cooldown"), so the second cast is allowed and the third, inside the glyph's own six seconds, finds the
         * cooldown of the second still running. The master (the glyph's misc value 7917 read by a loop that matches no 4.3.4
         * aura) keeps the 15 s cooldown: `first=cast,reset=0,second=notReady,third=notReady` (BUG).
         */
        class WarlockGlyphOfShadowburn : public WarlockFireTalentsScenario
        {
        public:
            WarlockGlyphOfShadowburn() : WarlockFireTalentsScenario("warlock-glyph-of-shadowburn", 1360, "shadowburnglyph") {}

        protected:
            std::vector<uint32> Spells() const override { return { kShadowburn }; }
            std::vector<uint32> Glyphs() const override { return { kGlyphOfShadowburnProperties }; }

            std::vector<Step> Steps() const override
            {
                return { WaitMs(kCastMs), WaitMs(kCastMs), WaitMs(kLastMs), WaitMs(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return PrintsWith({ kGlyphOfShadowburn, kShadowburn, kShadowburnMarker });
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
                    if (k <= kThirdStep)
                    {
                        reads["cooldown"] = p->HasSpellCooldown(kShadowburn) ? 1 : 0;
                        reads["glyphCooldown"] = p->HasSpellCooldown(kGlyphOfShadowburn) ? 1 : 0;
                        reads["alive"] = camel->IsAlive() ? 1 : 0;
                        reads["marker"] = Holds(camel, kShadowburnMarker);
                        m_rec.Note(std::string("at the read: his Shadowburn is ") + (reads["cooldown"] ? "on cooldown" : "not on cooldown") + ", the glyph's own " +
                                   (reads["glyphCooldown"] ? "on cooldown" : "not on cooldown") + "; the Camel " + (reads["alive"] ? "alive" : "dead") + ", its health " +
                                   U(camel->GetHealth()) + "; the marker " + (reads["marker"] ? "held" : "not held"));
                    }
                    return;
                }
                reads["ran"] = 1;
                if (k > kThirdStep)
                {
                    return;
                }
                if (k == kFirstStep)
                {
                    reads["glyph"] = p->HasAura(kGlyphOfShadowburn) ? 1 : 0;
                    m_rec.Note("his Glyph of Shadowburn (" + U(kGlyphOfShadowburn) + "): " + HolderOf(p, kGlyphOfShadowburn));
                }
                camel->SetHealth(camel->GetMaxHealth() * kLowPercent / 100);
                camel->ModifyAuraState(AURA_STATE_HEALTHLESS_20_PERCENT, true);
                reads["cooldownBefore"] = p->HasSpellCooldown(kShadowburn) ? 1 : 0;
                reads["glyphBefore"] = p->HasSpellCooldown(kGlyphOfShadowburn) ? 1 : 0;
                m_rec.Note("the Camel's health " + U(camel->GetHealth()) + " of " + U(camel->GetMaxHealth()) + " by call, its 20 percent state set by call: " +
                           (camel->HasAuraState(AURA_STATE_HEALTHLESS_20_PERCENT) ? "set" : "not set") + "; his Shadowburn " +
                           (reads["cooldownBefore"] ? "on cooldown" : "not on cooldown") + ", the glyph's own " + (reads["glyphBefore"] ? "on cooldown" : "not on cooldown"));
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                reads["cast"] = int64(CastAsHandler(p, kShadowburn, camel, uint8(k + 1)));
                m_rec.Note("he casts Shadowburn at the Camel: cast " + U(uint32(reads["cast"])));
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
                for (uint32 k = kFirstStep; k <= kThirdStep; ++k)
                {
                    ran = ran && Kept(st, k, "cast") == int64(kShadowburn);
                }
                std::string const first = CastWord(kFirstStep, kShadowburn);
                std::string const second = CastWord(kSecondStep, kShadowburn);
                std::string const third = CastWord(kThirdStep, kShadowburn);
                std::vector<std::string> const hits = HitAmounts(kFirstStep, kShadowburn);
                bool const hit = hits.size() == 1;
                bool const glyph = Kept(st, kFirstStep, "glyph") == 1;
                bool const alive = Kept(st, kFirstStep, "alive") == 1;
                bool const reset = hit && alive && Kept(st, kFirstStep, "cooldown") == 0 && Kept(st, kFirstStep, "glyphCooldown") == 1;
                bool const secondHit = HitAmounts(kSecondStep, kShadowburn).size() == 1;
                bool const ok = ran && glyph && first == "cast" && hit && reset && second == "cast" && secondHit && third == "notReady" &&
                                Kept(st, kThirdStep, "cooldownBefore") == 1 && Kept(st, kThirdStep, "glyphBefore") == 1;
                std::string const value = "glyphShadowburn=first=" + first + ",reset=" + (reset ? "1" : "0") + ",second=" + second + ",third=" + third;
                std::string const detail =
                    "with Glyph of Shadowburn (" + U(kGlyphOfShadowburn) + ") a Shadowburn (" + U(kShadowburn) + ") that leaves the Camel alive has its cooldown reset at once and the glyph's own 6 s "
                    "(kept in his cooldown store under 56229) begun, so the second cast is allowed and the third, inside the 6 s, finds the second's 15 s cooldown running; the 3.3.5 loop "
                    "for the glyph's misc value 7917 matches no 4.3.4 aura, so the 15 s cooldown of the first stays and the second and third are refused";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kCastMs = 2200;             ///< past the global cooldown of 1.5 s
            static constexpr uint32 kLastMs = 1000;
            static constexpr uint32 kEndMs = 500;
            static constexpr size_t kSteps = 4;
            static constexpr uint32 kFirstStep = 0;
            static constexpr uint32 kSecondStep = 1;
            static constexpr uint32 kThirdStep = 2;
            static constexpr uint32 kLowPercent = 19;           ///< the Camel's health: under Shadowburn's 20 percent
        };
    }

    void RegisterWarlockFireTalentsScenarios(Runner& r)
    {
        r.Register(new WarlockFireAndBrimstone());
        r.Register(new WarlockSearingPainSoulburn());
        r.Register(new WarlockGlyphOfShadowburn());
    }
}
