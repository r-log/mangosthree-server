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
#include <initializer_list>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarlockConflagrate.cpp
 * @brief The warlock's Immolate-fire scenarios, orders 1355 to 1357 and 1383: Conflagrate's hit from the tick of the caster's own
 * Immolate, the same with a hasted Immolate and the aura state Shadowflame's damage over time no longer gives, and
 * Shadowflame's snare with its glyph and the Nightmare of Improved Fear; and 1383, Conflagrate after a refresh.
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
         * call), the Camel six yards ahead (where Shadowflame's cone of 10 yards reaches it), the fixture's reads, and steps
         * that are waits whose acts are in ReadOwn.
         *
         * The numbers a leaf of the head reckons are typed here as local constants quoting their source, so that the file
         * builds on the master too: the share of the Immolate Conflagrate deals (60, the base points of the second effect of
         * 17962), the ticks of a whole Immolate (its whole duration over the period its third effect ticks at), and the
         * durations of Shadowflame's damage over time, its snare and Nightmare.
         */
        class WarlockConflagrateScenario : public StagedWarlockScenario
        {
        public:
            WarlockConflagrateScenario(char const* name, int order, char const* ownCategory)
                : StagedWarlockScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kBane = 10938;              ///< the Talent.dbc id of Bane (17788 at its first rank): Destruction's first talent
            static constexpr uint32 kFieryApocalypse = 77220;   ///< Destruction's mastery: +1.35 percent a point to fire damage, 10 at 8 points
            static constexpr uint32 kCataclysm = 84739;         ///< the Destruction passive of 25 percent to fire damage
            static constexpr uint32 kPrecision = 13843;         ///< +6% spell hit, put on him by call so that a hit cannot miss
            static constexpr uint32 kImmolate = 348;
            static constexpr uint32 kConflagrate = 17962;
            static constexpr uint32 kGlyphOfConflagrate = 56235;
            static constexpr uint32 kShadowflame = 47897;
            static constexpr uint32 kShadowflameDot = 47960;
            static constexpr uint32 kGlyphOfShadowflame = 63310;
            static constexpr uint32 kShadowsnare = 63311;
            static constexpr uint32 kFear = 5782;
            static constexpr uint32 kImprovedFear = 53759;      ///< Improved Fear rank 2: its dummy aura holds the 1 that names Nightmare's second rank
            static constexpr uint32 kNightmare = 60947;
            static constexpr int32 kSpellPower = 3000;
            static constexpr int64 kShare = 60;                 ///< 17962's second effect: the percent of the Immolate its hit deals
            static constexpr float kTargetYards = 6.0f;
            static constexpr int64 kSlackMs = 700;              ///< the time between a step's act and its read is 300 ms; a refresh would show the whole duration

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return { { kBane, 0 } };
            }
            int32 SpellPower() const override { return kSpellPower; }
            float TargetDistance() const override { return kTargetYards; }

            /// Precision and the crit aura put on him, and his Destruction passives noted.
            void AfterStage(Player& p) override
            {
                PutAura(&p, kPrecision);
                int32 points = -kCritAuraPoints;
                p.CastCustomSpell(&p, kCritAura, &points, NULL, NULL, true);
                m_rec.Note("Precision (" + U(kPrecision) + ") put on him by call; his spell crit taken to none by " + U(kCritAura) +
                           " at -100: " + (p.Auras().HasAura(kCritAura) ? "held" : "not held"));
                for (uint32 passive : { kFieryApocalypse, kCataclysm })
                {
                    Aura const* aura = p.Auras().GetAura(passive, EFFECT_INDEX_0);
                    m_rec.Note("his " + U(passive) + ": " + HolderOf(&p, passive) + ", amount " +
                               std::to_string(aura ? int64(aura->GetModifier()->m_amount) : int64(-1)));
                }
                m_rec.Note("his fire spell power " + std::to_string(p.Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_FIRE)));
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

            /// 1 when `unit` holds `spell` put on by `caster`, else 0.
            static int64 HoldsOf(Unit* unit, uint32 spell, ObjectGuid const& caster)
            {
                return unit && unit->Auras().GetSpellAuraHolder(spell, caster) ? 1 : 0;
            }

            /// The whole duration of the holder of `spell` that `caster` put on `unit`, in ms; -1 when there is none.
            static int64 WholeOf(Unit* unit, uint32 spell, ObjectGuid const& caster)
            {
                SpellAuraHolder* holder = unit ? unit->Auras().GetSpellAuraHolder(spell, caster) : NULL;
                return holder ? int64(holder->GetAuraMaxDuration()) : -1;
            }

            /// What the warlock's Immolate on `camel` holds, kept in `reads` under `key`.tick (the third effect's amount,
            /// which holds the caster's done side), `key`.period (the ms it ticks at, his haste in it), `key`.whole and
            /// `key`.left (the holder's whole duration and time left, ms) and `key`.held; -1 for what a missing holder or
            /// aura lacks. Noted as `when` says.
            void ReadImmolate(std::map<std::string, int64>& reads, Player* p, Unit* camel, std::string const& key, char const* when)
            {
                SpellAuraHolder* holder = camel->Auras().GetSpellAuraHolder(kImmolate, p->GetObjectGuid());
                Aura* aura = holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_2) : NULL;
                reads[key + ".held"] = holder ? 1 : 0;
                reads[key + ".tick"] = aura ? int64(aura->GetModifier()->m_amount) : -1;
                reads[key + ".period"] = aura ? int64(aura->GetModifier()->periodictime) : -1;
                reads[key + ".whole"] = holder ? int64(holder->GetAuraMaxDuration()) : -1;
                reads[key + ".left"] = holder ? int64(holder->GetAuraDuration()) : -1;
                m_rec.Note(std::string("his Immolate on the Camel ") + when + ": " + (holder ? "held" : "not held") + "; its third effect's amount " +
                           std::to_string(reads[key + ".tick"]) + ", ticking every " + std::to_string(reads[key + ".period"]) + " ms, " +
                           std::to_string(reads[key + ".left"]) + " of " + std::to_string(reads[key + ".whole"]) + " ms left; the Camel's Conflagrate state " +
                           (camel->Auras().HasAuraState(AURA_STATE_CONFLAGRATE) ? "set" : "not set"));
            }

            /// What Immolate's tick should be, from the client's data and the spell power read: the base its scaling row gives at
            /// level 85 (the third effect's coefficient 0.439 of gtSpellScaling's warlock value at level 85, 962.33563: 422) and
            /// `spellPower` at the effect's coefficient 0.176, each cut to a whole number, times Fiery Apocalypse's 10 and
            /// Cataclysm's 25 percent, cut as the engine cuts the done side of a periodic amount. Noted, never judged.
            static int64 DerivedTick(int32 spellPower)
            {
                int32 const part = int32(float(spellPower) * 0.176f);
                float mod = 1.0f;
                mod *= (10 + 100.0f) / 100.0f;
                mod *= (25 + 100.0f) / 100.0f;
                return int64(float(422 + part) * mod);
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
                    // 348: 72 fields, fnv 2c9c775e
                    { 348, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1046562734 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 3 }, { "eff2.EffectAuraPeriod", 3000 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectBonusCoefficient", 1043609944 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                    // 17962: 49 fields, fnv 69d79856
                    { 17962, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 60 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 56235: 26 fields, fnv ef02ea34
                    { 56235, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -2000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 36028797018963968 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 47897: 26 fields, fnv 63b7e45f
                    { 47897, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1037100384 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.EffectRealPointsPerLevel", 1073741824 }, { "eff0.ImplicitTarget_0", 24 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 47960: 26 fields, fnv 6389e641
                    { 47960, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1045220557 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 63310: 26 fields, fnv eb3cd66f
                    { 63310, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", -70 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 23 }, { "eff0.EffectSpellClassMask.Flags", 281474976710656 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 63311: 26 fields, fnv 19564556
                    { 63311, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -70 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 5782: 72 fields, fnv 0a17642c
                    { 5782, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 7 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 31 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 26 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                    // 53759: 26 fields, fnv 8fa5fd15
                    { 53759, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.EffectSpellClassMask.Flags", 32768 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 60947: 26 fields, fnv 0e8d3a56
                    { 60947, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 4398046511104 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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
        };

        /**
         * S1355 `warlock-conflagrate-immolate`: Immolate (348) cast at the Camel six yards ahead by a level 85 human warlock
         * whose primary tree is Destruction (Bane, 17788, taught Fiery Apocalypse 77220 and Cataclysm 84739), 3000 spell
         * power, no haste, no crit and Precision; then Conflagrate (17962) at it, after the Immolate's first tick. His mana is
         * set to its maximum before each cast, which is the cast handler's (CastAsHandler). Steps, each a wait whose act is
         * named:
         *  1. at 0.3 s: Immolate at the Camel, a cast of 1.9 s (Bane rank 1), its first tick at about 5.2 s; the step lasts 6 s;
         *  2. at 6.3 s: the Immolate on the Camel read (the third effect's amount, its period, its whole duration, its time
         *     left, the Camel's Conflagrate state), then Conflagrate at the Camel, an instant cast; the step lasts 3 s;
         *  3. at 9.3 s: the Immolate read again; the step marks the end.
         *
         * `conflagrate`: `conflagrate=hit=<Conflagrate's damage log>,tick=<Immolate's first tick, the damage log>,ticks=<the
         * Immolate's whole duration over its period>,immolate=<kept or gone after the hit>,left=<ms left at the act>/<at the
         * read>`. OK when the hit is exactly three of the tick (the first tick is the amount the aura holds, with the caster's
         * done side taken at the apply, Fiery Apocalypse's 10 percent and Cataclysm's 25 in it: the second effect's 60 percent
         * of the five ticks of a whole Immolate, 15000 ms at one tick every 3000 ms), takes no done side a second time, and
         * leaves the Immolate on the Camel with its time left only run down by the 300 ms between the act and the read (the
         * client's text of Patch 4.0.1: "Instantly deals fire damage equal to 60% of your Immolate's periodic damage on the
         * target"; the glyph's redesign takes no consumption with it). The master adds four ticks to the base 1, multiplies the
         * sum by Cataclysm and the mastery again, and removes the Immolate: (1 + 4T) x 1.10 x 1.25 (BUG).
         */
        class WarlockConflagrateImmolate : public WarlockConflagrateScenario
        {
        public:
            WarlockConflagrateImmolate() : WarlockConflagrateScenario("warlock-conflagrate-immolate", 1355, "conflagrate") {}

        protected:
            std::vector<uint32> Spells() const override { return { kImmolate, kConflagrate }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kImmolateMs), Wait(kConflagrateMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = CommonPrints();
                std::vector<SpellPrint> more = PrintsOf({ kImmolate, kConflagrate });
                prints.insert(prints.end(), more.begin(), more.end());
                return prints;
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
                    if (k == kConflagrateStep)
                    {
                        ReadImmolate(reads, p, camel, "r", "after Conflagrate");
                    }
                    return;
                }
                reads["ran"] = 1;
                if (k == kImmolateStep)
                {
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    reads["cast"] = int64(CastAsHandler(p, kImmolate, camel, uint8(k + 1)));
                    m_rec.Note("he casts Immolate at the Camel: cast " + U(uint32(reads["cast"])));
                    return;
                }
                if (k == kConflagrateStep)
                {
                    ReadImmolate(reads, p, camel, "a", "before Conflagrate");
                    m_rec.Note("Immolate's tick from the client's data and his fire spell power " + std::to_string(p->Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_FIRE)) +
                               ": " + std::to_string(DerivedTick(p->Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_FIRE))));
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    reads["cast"] = int64(CastAsHandler(p, kConflagrate, camel, uint8(k + 1)));
                    m_rec.Note("he casts Conflagrate at the Camel: cast " + U(uint32(reads["cast"])));
                    return;
                }
                ReadImmolate(reads, p, camel, "a", "at the end");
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
                std::vector<uint32> const ticks = TickAmounts(kImmolateStep, kImmolate);
                std::vector<std::string> const hits = HitAmounts(kConflagrateStep, kConflagrate);
                bool const logged = !ticks.empty() && hits.size() == 1 && hits[0].find('c') == std::string::npos;
                int64 const tick = logged ? int64(ticks[0]) : 0;
                int64 const hit = logged ? std::atoll(hits[0].c_str()) : 0;
                int64 const live = Kept(st, kConflagrateStep, "a.tick");
                int64 const period = Kept(st, kConflagrateStep, "a.period");
                int64 const whole = Kept(st, kConflagrateStep, "a.whole");
                int64 const wholeTicks = period > 0 && whole > 0 ? whole / period : 0;
                int64 const before = Kept(st, kConflagrateStep, "a.left");
                int64 const after = Kept(st, kConflagrateStep, "r.left");
                bool const kept = Kept(st, kConflagrateStep, "r.held") == 1 && Kept(st, kEndStep, "a.held") == 1;
                bool const runDown = before > 0 && after > 0 && after <= before && before - after <= kSlackMs;
                bool const ok = ran && logged && tick > 0 && live == tick && wholeTicks == 5 && hit == tick * wholeTicks * kShare / 100 &&
                                hit == 3 * tick && kept && runDown;
                std::string const value = "conflagrate=hit=" + std::to_string(hit) + ",tick=" + std::to_string(tick) + ",ticks=" + std::to_string(wholeTicks) +
                                          ",immolate=" + (kept ? "kept" : "gone") + ",left=" + std::to_string(before) + "/" + std::to_string(after);
                std::string const detail =
                    "Conflagrate (" + U(kConflagrate) + ") deals 60 percent of the five ticks of the warlock's own Immolate (" + U(kImmolate) + ") as the first tick "
                    "landed, which holds his done side once and takes none a second time, and leaves the Immolate on the Camel with its time left only run down by "
                    "the time between the act and the read; the 3.3.5 code adds four ticks to the base 1, multiplies the sum by Cataclysm and the mastery again "
                    "and removes the Immolate";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kImmolateMs = 6000;         ///< the cast of 1.9 s, the first tick at about 5.2 s
            static constexpr uint32 kConflagrateMs = 3000;
            static constexpr uint32 kEndMs = 1000;
            static constexpr size_t kSteps = 3;
            static constexpr uint32 kImmolateStep = 0;
            static constexpr uint32 kConflagrateStep = 1;
            static constexpr uint32 kEndStep = 2;
        };

        /**
         * S1356 `warlock-conflagrate-hasted`: the same warlock with 2561 haste rating (2561 / 128.05716 rating a percent at
         * level 85, gtCombatRatings: 19.9989 percent, a cast haste of 0.83334), so that his Immolate (348) ticks every 2500 ms
         * for its whole 15000 ms (six ticks), and Glyph of Conflagrate (56235, GlyphProperties 273) on him; Camel A six yards
         * ahead and Camel B three yards across from it. His mana is set to its maximum before each cast. Steps, each a wait
         * whose act is named:
         *  1. at 0.3 s: Immolate at A, a cast of about 1.6 s; the step lasts 6 s;
         *  2. at 6.3 s: A's Immolate read, then Conflagrate at A; the step lasts 3 s;
         *  3. at 9.3 s: Shadowflame (47897) cast at B, a cone of 10 yards that strikes A as well; the step lasts 3 s;
         *  4. at 12.3 s: Conflagrate's cooldown taken off him by call (the stepped clock never runs out a cooldown), what B
         *     holds read (his Shadowflame's damage over time, no Immolate, the Conflagrate state), then Conflagrate at B; the
         *     step lasts 2.5 s;
         *  5. at 14.8 s: the step marks the end.
         *
         * `conflagrate`: `conflagrate=hit=<the damage log>,tick=<the first tick>,period=<ms>,whole=<ms>,ticks=<whole over
         * period>,shadowflameOnly=<refused as TARGET_AURASTATE, cast, or neither>`. OK when the hit is the tick times the six
         * ticks at 60 percent, cut (Warlock::ConflagrateDamage: 3.6 of the tick), his Immolate staying on A with the glyph or
         * without it, and the cast at B, which holds his Shadowflame's damage over time and no Immolate, is refused with
         * SPELL_FAILED_TARGET_AURASTATE (the client's data: TargetAuraState 14; Patch 4.0.1's text names Immolate alone). The
         * master hits for (1 + 4T) x 1.10 x 1.25 and lets the cast at B through, its mask taking Shadowflame's damage over
         * time for Immolate (BUG).
         */
        class WarlockConflagrateHasted : public WarlockConflagrateScenario
        {
        public:
            WarlockConflagrateHasted() : WarlockConflagrateScenario("warlock-conflagrate-hasted", 1356, "conflagrate") {}

        protected:
            int32 HasteRating() const override { return kHasteRating; }
            std::vector<uint32> Glyphs() const override { return { kGlyphOfConflagrateProperties }; }
            std::vector<uint32> Spells() const override { return { kImmolate, kConflagrate, kShadowflame }; }

            /// Camel B, three yards across from A.
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { 0.0f, kBesideYards } };
            }

            std::vector<Step> Steps() const override
            {
                return { WaitAt(kImmolateMs, kCamelA), WaitAt(kConflagrateMs, kCamelA), WaitAt(kShadowflameMs, kCamelB),
                         WaitAt(kRefusedMs, kCamelB), WaitAt(kEndMs, kCamelA) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = CommonPrints();
                std::vector<SpellPrint> more = PrintsOf({ kImmolate, kConflagrate, kGlyphOfConflagrate, kShadowflame, kShadowflameDot });
                prints.insert(prints.end(), more.begin(), more.end());
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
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
                    if (k == kConflagrateStep && a)
                    {
                        ReadImmolate(reads, p, a, "r", "after Conflagrate");
                    }
                    if (k == kShadowflameStep)
                    {
                        reads["dotB"] = HoldsOf(b, kShadowflameDot, own);
                        reads["dotA"] = HoldsOf(a, kShadowflameDot, own);
                        m_rec.Note("his Shadowflame's damage over time on B: " + std::string(reads["dotB"] ? "held" : "not held") + ", on A: " +
                                   (reads["dotA"] ? "held" : "not held"));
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
                    m_rec.Note("his cast haste " + std::to_string(Millionths(p->GetFloatValue(UNIT_MOD_CAST_HASTE))) + " millionths, his Glyph of Conflagrate (" +
                               U(kGlyphOfConflagrate) + "): " + (p->Auras().HasAura(kGlyphOfConflagrate) ? "held" : "not held"));
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    reads["cast"] = int64(CastAsHandler(p, kImmolate, a, uint8(k + 1)));
                    m_rec.Note("he casts Immolate at A: cast " + U(uint32(reads["cast"])));
                    return;
                }
                if (k == kConflagrateStep)
                {
                    ReadImmolate(reads, p, a, "a", "before Conflagrate");
                    m_rec.Note("Immolate's tick from the client's data and his fire spell power " + std::to_string(p->Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_FIRE)) +
                               ": " + std::to_string(DerivedTick(p->Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_FIRE))));
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    reads["cast"] = int64(CastAsHandler(p, kConflagrate, a, uint8(k + 1)));
                    m_rec.Note("he casts Conflagrate at A: cast " + U(uint32(reads["cast"])));
                    return;
                }
                if (k == kShadowflameStep)
                {
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    reads["cast"] = int64(CastAsHandler(p, kShadowflame, camel, uint8(k + 1)));
                    m_rec.Note("he casts Shadowflame at B: cast " + U(uint32(reads["cast"])));
                    return;
                }
                if (k == kRefusedStep)
                {
                    p->Casting().RemoveSpellCooldown(kConflagrate, true);
                    m_rec.Note(std::string("his Conflagrate's cooldown taken off by call: ") + (p->HasSpellCooldown(kConflagrate) ? "still on" : "off"));
                    reads["dotB"] = HoldsOf(b, kShadowflameDot, own);
                    reads["immolateB"] = HoldsOf(b, kImmolate, own);
                    reads["stateB"] = b->Auras().HasAuraState(AURA_STATE_CONFLAGRATE) ? 1 : 0;
                    m_rec.Note("B holds his Shadowflame's damage over time: " + std::string(reads["dotB"] ? "yes" : "no") + ", his Immolate: " +
                               (reads["immolateB"] ? "yes" : "no") + "; its Conflagrate state: " + (reads["stateB"] ? "set" : "not set"));
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    reads["cast"] = int64(CastAsHandler(p, kConflagrate, b, uint8(k + 1)));
                    m_rec.Note("he casts Conflagrate at B: cast " + U(uint32(reads["cast"])));
                    return;
                }
                ReadImmolate(reads, p, a, "a", "at the end");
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
                ran = ran && Kept(st, kImmolateStep, "cast") == int64(kImmolate) && Kept(st, kConflagrateStep, "cast") == int64(kConflagrate) &&
                      Kept(st, kShadowflameStep, "cast") == int64(kShadowflame) && Kept(st, kRefusedStep, "cast") == int64(kConflagrate);
                std::vector<uint32> const ticks = TickAmounts(kImmolateStep, kImmolate);
                std::vector<std::string> const hits = HitAmounts(kConflagrateStep, kConflagrate);
                bool const logged = !ticks.empty() && hits.size() == 1 && hits[0].find('c') == std::string::npos;
                int64 const tick = logged ? int64(ticks[0]) : 0;
                int64 const hit = logged ? std::atoll(hits[0].c_str()) : 0;
                int64 const live = Kept(st, kConflagrateStep, "a.tick");
                int64 const period = Kept(st, kConflagrateStep, "a.period");
                int64 const whole = Kept(st, kConflagrateStep, "a.whole");
                int64 const wholeTicks = period > 0 && whole > 0 ? whole / period : 0;
                bool const kept = Kept(st, kConflagrateStep, "r.held") == 1 && Kept(st, kEndStep, "a.held") == 1;
                CastPath const path = CastPathOf(kRefusedStep);
                bool const refused = path.failed == kConflagrate && path.result == int32(SPELL_FAILED_TARGET_AURASTATE) && !path.go;
                bool const cast = !path.failed && (path.go == kConflagrate || path.start == kConflagrate);
                bool const only = Kept(st, kRefusedStep, "dotB") == 1 && Kept(st, kRefusedStep, "immolateB") == 0 && Kept(st, kShadowflameStep, "dotB") == 1;
                bool const ok = ran && logged && tick > 0 && live == tick && period > 0 && whole % period == 0 && wholeTicks == 6 &&
                                hit == tick * wholeTicks * kShare / 100 && kept && refused && only;
                std::string const value = "conflagrate=hit=" + std::to_string(hit) + ",tick=" + std::to_string(tick) + ",period=" + std::to_string(period) +
                                          ",whole=" + std::to_string(whole) + ",ticks=" + std::to_string(wholeTicks) + ",shadowflameOnly=" +
                                          (refused ? "refused TARGET_AURASTATE" : cast ? "cast" : "neither");
                std::string const detail =
                    "with 2561 haste rating his Immolate (" + U(kImmolate) + ") ticks every 2500 ms for its whole 15000 ms, six ticks, and Conflagrate (" +
                    U(kConflagrate) + ") deals 60 percent of them (3.6 of the tick, cut), leaving the Immolate on the Camel with or without Glyph of Conflagrate (" +
                    U(kGlyphOfConflagrate) + "); at a Camel that holds his Shadowflame's damage over time (" + U(kShadowflameDot) + ") and no Immolate the cast is refused as "
                    "TARGET_AURASTATE (Patch 4.0.1's text names Immolate alone); the 3.3.5 code adds four ticks to the base 1, multiplies the sum by Cataclysm and the "
                    "mastery again, and takes Shadowflame's damage over time for an Immolate";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr int32 kHasteRating = 2561;         ///< 19.9989 percent at level 85: a cast haste of 100 / 119.9989, so the period 3000 ms -> 2500 ms
            static constexpr uint32 kGlyphOfConflagrateProperties = 273;   ///< the GlyphProperties id of the glyph whose spell is 56235 (a prime glyph)
            static constexpr float kBesideYards = 3.0f;
            static constexpr uint32 kImmolateMs = 6000;
            static constexpr uint32 kConflagrateMs = 3000;
            static constexpr uint32 kShadowflameMs = 3000;
            static constexpr uint32 kRefusedMs = 2500;
            static constexpr uint32 kEndMs = 1000;
            static constexpr size_t kSteps = 5;
            static constexpr uint32 kImmolateStep = 0;
            static constexpr uint32 kConflagrateStep = 1;
            static constexpr uint32 kShadowflameStep = 2;
            static constexpr uint32 kRefusedStep = 3;
            static constexpr uint32 kEndStep = 4;
            static constexpr uint32 kCamelA = 0;
            static constexpr uint32 kCamelB = 1;

            /// A wait of `ms` at the Camel of index `camel`.
            static Step WaitAt(uint32 ms, uint32 camel)
            {
                Step step = Wait(ms);
                step.target = camel;
                return step;
            }
        };

        /**
         * S1357 `warlock-shadowflame-glyph-fear`: the moved rules of the old warlock cases, whose lines stay the same on both
         * trees. The same warlock with Glyph of Shadowflame (63310, GlyphProperties 759) and Improved Fear's second rank
         * (53759, put on him by call: its talent is of the third tier of Affliction); Shadowflame (47897) cast at the Camel six
         * yards ahead, which stands in its cone of 10 yards; then Fear (5782) put on the Camel by call, as 1337 puts it, and taken
         * off by call as 1316 ends it (UnitAuras::RemoveAurasDueToSpell). His mana is set to its maximum before the cast. Steps, each a
         * wait whose act is named:
         *  1. at 0.3 s: Shadowflame at the Camel; read 0.3 s on: his damage over time (47960) on the Camel, put on by him, and
         *     its whole duration, Shadowsnare (63311) on the Camel, put on by him, and its whole duration; the step lasts 6.5 s;
         *  2. at 6.8 s: the same two holders read (the damage over time has run out at 6.3 s, which takes the snare with it),
         *     then his Fear on the Camel by call; the step lasts 2 s;
         *  3. at 8.8 s: the Camel's Fear taken off by call; read 0.3 s on: Nightmare (60947) on the Camel, put on by him, and its
         *     whole duration; the step lasts 1 s.
         *
         * `shadowflame`: `shadowflame=dot=<held 1 or 0>/<whole ms>,snare=<held>/<whole>,after=<dot held>/<snare held at the
         * second act>,nightmare=<held>/<whole>,hit=<Shadowflame's damage logs>`. OK at `dot=1/6000,snare=1/8000,after=0/0,
         * nightmare=1/5000` with one damage log of the hit (the client's data: the damage over time lasts 6 s, its snare 8 s,
         * Nightmare 5 s; the retail 4.3.4 sniff, build 15595, 2012-05-28, shows each snare removed in the packet that removes its
         * damage over time): the master's two warlock cases and the head's rows leave the same lines.
         */
        class WarlockShadowflameGlyphFear : public WarlockConflagrateScenario
        {
        public:
            WarlockShadowflameGlyphFear() : WarlockConflagrateScenario("warlock-shadowflame-glyph-fear", 1357, "shadowflame") {}

        protected:
            std::vector<uint32> Glyphs() const override { return { kGlyphOfShadowflameProperties }; }
            std::vector<uint32> Spells() const override { return { kShadowflame, kFear }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kShadowflameMs), Wait(kFearMs), Wait(kEndFearMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = CommonPrints();
                std::vector<SpellPrint> more = PrintsOf({ kShadowflame, kShadowflameDot, kGlyphOfShadowflame, kShadowsnare, kFear, kImprovedFear, kNightmare });
                prints.insert(prints.end(), more.begin(), more.end());
                return prints;
            }

            void AfterStage(Player& p) override
            {
                WarlockConflagrateScenario::AfterStage(p);
                PutAura(&p, kImprovedFear);
                m_rec.Note("Improved Fear (" + U(kImprovedFear) + ") put on him by call: " + (p.Auras().HasAura(kImprovedFear) ? "held" : "not held") +
                           "; his Glyph of Shadowflame (" + U(kGlyphOfShadowflame) + "): " + (p.Auras().HasAura(kGlyphOfShadowflame) ? "held" : "not held"));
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
                    if (k == kShadowflameStep)
                    {
                        ReadHolders(reads, camel, own, "r");
                    }
                    if (k == kNightmareStep)
                    {
                        reads["nightmare"] = HoldsOf(camel, kNightmare, own);
                        reads["nightmareWhole"] = WholeOf(camel, kNightmare, own);
                        reads["fearGone"] = camel->Auras().HasAura(kFear) ? 0 : 1;
                        m_rec.Note("the Camel's Nightmare (" + U(kNightmare) + ") put on by him: " + std::string(reads["nightmare"] ? "held" : "not held") +
                                   ", whole " + std::to_string(reads["nightmareWhole"]) + " ms; his Fear: " + (reads["fearGone"] ? "gone" : "still held"));
                    }
                    return;
                }
                reads["ran"] = 1;
                if (k == kShadowflameStep)
                {
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    reads["cast"] = int64(CastAsHandler(p, kShadowflame, camel, uint8(k + 1)));
                    m_rec.Note("he casts Shadowflame at the Camel: cast " + U(uint32(reads["cast"])));
                    return;
                }
                if (k == kFearStep)
                {
                    ReadHolders(reads, camel, own, "a");
                    // the Camel takes him as its victim first, so the Fear's end sends it after him and not home, where
                    // it would evade the Nightmare (1357's first runs: an evading Camel turned 60947 away on both trees)
                    reads["victim"] = camel->Combat().Attack(p, false) ? 1 : 0;
                    m_rec.Note(std::string("the Camel takes him as its victim: ") + (reads["victim"] ? "it does" : "refused"));
                    PutAura(camel, kFear, p);
                    reads["fear"] = camel->Auras().HasAura(kFear) ? 1 : 0;
                    m_rec.Note(std::string("his Fear put on the Camel by call: ") + (reads["fear"] ? "held" : "not held"));
                    return;
                }
                if (k == kNightmareStep)
                {
                    camel->Auras().RemoveAurasDueToSpell(kFear);
                    m_rec.Note(std::string("the Camel's Fear taken off by call: ") + (camel->Auras().HasAura(kFear) ? "still held" : "gone"));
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
                for (uint32 k : { kShadowflameStep, kFearStep, kNightmareStep })
                {
                    ran = ran && Kept(st, k, "read") == 1;
                }
                ran = ran && Kept(st, kShadowflameStep, "cast") == int64(kShadowflame) && Kept(st, kFearStep, "fear") == 1;
                std::vector<std::string> const hits = HitAmounts(kShadowflameStep, kShadowflame);
                int64 const dot = Kept(st, kShadowflameStep, "r.dot");
                int64 const dotWhole = Kept(st, kShadowflameStep, "r.dotWhole");
                int64 const snare = Kept(st, kShadowflameStep, "r.snare");
                int64 const snareWhole = Kept(st, kShadowflameStep, "r.snareWhole");
                int64 const dotAfter = Kept(st, kFearStep, "a.dot");
                int64 const snareAfter = Kept(st, kFearStep, "a.snare");
                int64 const nightmare = Kept(st, kNightmareStep, "nightmare");
                int64 const nightmareWhole = Kept(st, kNightmareStep, "nightmareWhole");
                std::string const value = "shadowflame=dot=" + std::to_string(dot) + "/" + std::to_string(dotWhole) + ",snare=" + std::to_string(snare) + "/" +
                                          std::to_string(snareWhole) + ",after=" + std::to_string(dotAfter) + "/" + std::to_string(snareAfter) + ",nightmare=" +
                                          std::to_string(nightmare) + "/" + std::to_string(nightmareWhole) + ",hit=" + std::to_string(hits.size());
                bool const ok = ran && hits.size() == 1 && dot == 1 && dotWhole == kDotMs && snare == 1 && snareWhole == kSnareMs && dotAfter == 0 && snareAfter == 0 &&
                                nightmare == 1 && nightmareWhole == kNightmareMs && Kept(st, kNightmareStep, "fearGone") == 1;
                std::string const detail =
                    "Shadowflame (" + U(kShadowflame) + ") strikes the Camel and leaves his damage over time (" + U(kShadowflameDot) + ", 6 s) on it; with Glyph of "
                    "Shadowflame (" + U(kGlyphOfShadowflame) + ") it lays Shadowsnare (" + U(kShadowsnare) + ", 8 s) on the Camel for him and takes it off with the "
                    "damage over time when that runs out (the retail 4.3.4 sniff, packets 103246 and 114973, shows each snare removed in the packet that removes its "
                    "damage over time); a Fear (" + U(kFear) + ") of his taken off a Camel leaves Nightmare (" + U(kNightmare) + ", 5 s) on it when he holds Improved Fear "
                    "rank 2 (" + U(kImprovedFear) + "); the same on the master and the head";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kGlyphOfShadowflameProperties = 759;   ///< the GlyphProperties id of the glyph whose spell is 63310 (a major glyph)
            static constexpr int64 kDotMs = 6000;               ///< 47960's duration in the client's data
            static constexpr int64 kSnareMs = 8000;             ///< 63311's
            static constexpr int64 kNightmareMs = 5000;         ///< 60947's
            static constexpr uint32 kShadowflameMs = 6500;
            static constexpr uint32 kFearMs = 2000;
            static constexpr uint32 kEndFearMs = 1000;
            static constexpr uint32 kEndMs = 500;
            static constexpr size_t kSteps = 4;
            static constexpr uint32 kShadowflameStep = 0;
            static constexpr uint32 kFearStep = 1;
            static constexpr uint32 kNightmareStep = 2;

            /// His damage over time and Shadowsnare on `camel`: held, and their whole durations, kept in `reads` under `key`.dot,
            /// `key`.dotWhole, `key`.snare and `key`.snareWhole, and noted.
            void ReadHolders(std::map<std::string, int64>& reads, Unit* camel, ObjectGuid const& own, std::string const& key)
            {
                reads[key + ".dot"] = HoldsOf(camel, kShadowflameDot, own);
                reads[key + ".dotWhole"] = WholeOf(camel, kShadowflameDot, own);
                reads[key + ".snare"] = HoldsOf(camel, kShadowsnare, own);
                reads[key + ".snareWhole"] = WholeOf(camel, kShadowsnare, own);
                m_rec.Note("the Camel's damage over time put on by him: " + std::string(reads[key + ".dot"] ? "held" : "not held") + ", whole " +
                           std::to_string(reads[key + ".dotWhole"]) + " ms; his Shadowsnare: " + (reads[key + ".snare"] ? "held" : "not held") + ", whole " +
                           std::to_string(reads[key + ".snareWhole"]) + " ms");
            }
        };

        /**
         * S1383 `warlock-conflagrate-refreshed-six-ticks`: Conflagrate after a refresh of Immolate that makes it tick six
         * times, by a level 85 Destruction warlock taught Immolate (348) and Conflagrate (17962), spell power 3000, Precision and
         * no crit, at the Camel six yards ahead. His Immolate is cast with no haste (a period of 3000 ms: five ticks of its
         * 15,000 ms), then 2561 haste rating is put on him by call as an item's rating is (CR_HASTE_MELEE, CR_HASTE_RANGED and
         * CR_HASTE_SPELL: 2561 / 128.05716 rating a percent at level 85 is 19.9989 percent, the rating 1356 stages), and
         * Immolate is cast again over the first, a refresh by the same caster (the new holder replaces the old and carries its time to the
         * next tick, which lengthens it: `UnitAuras.cpp` AddSpellAuraHolder, CarryPeriodicTimers), whose period is 2500 ms (3000 x 100 / 119.9989, rounded) for the 15,000 ms plus that carry (at
         * most the old period, 3000): six ticks. His mana is set to its maximum before each cast, which is the cast handler's (CastAsHandler). Steps, each
         * a wait whose act is named:
         *  1. at 0.3 s: Immolate with no haste; the step lasts 6 s, which holds its first tick at about 5.2 s;
         *  2. at 6.3 s: the Immolate's period and whole duration read, the haste rating put on him, then Immolate again; 6 s,
         *     which holds the first tick of the refreshed one;
         *  3. at 12.3 s: the refreshed Immolate's period and whole duration read, then Conflagrate; 3 s;
         *  4. at 15.3 s: the step marks the end.
         *
         * `refreshed`: `refreshed=before=<period>/<whole>,after=<period>/<whole>,tick=<the refreshed Immolate's first tick>,
         * hit=<the damage log of Conflagrate>`. OK at `before=3000/15000,after=2500/<15000 + the carry>` (a whole from 15000 up to but not
         * including 18000, six ticks) and a hit of the tick times six
         * ticks at 60 percent, within 2 (the Warlock issue: Conflagrate "deals 60% of the whole Immolate on the target (the
         * tick as it lands times the ticks of a whole Immolate, haste ticks included: 5 at no haste, 6 at 20%)"; the whole
         * Immolate's ticks are its whole duration over its period as the aura now holds them, `Conflagrate.cpp`
         * Warlock::WholeTicks). The master reads the same code (this wave changes no engine code): the line is the
         * same on both trees.
         */
        class WarlockConflagrateRefreshed : public WarlockScenarios::WarlockProofScenario
        {
        public:
            WarlockConflagrateRefreshed() : WarlockProofScenario("warlock-conflagrate-refreshed-six-ticks", 1383, "refreshed") {}

        protected:
            std::vector<uint32> Spells() const override { return { kImmolate, kConflagrate }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kImmolateMs), Wait(kImmolateMs), Wait(kConflagrateMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return PrintsWith({ kImmolate, kConflagrate });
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
                if (k == 1 || k == 2)
                {
                    SpellAuraHolder* holder = camel->Auras().GetSpellAuraHolder(kImmolate, p->GetObjectGuid());
                    Aura* tick = holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_2) : NULL;
                    reads["held"] = holder ? 1 : 0;
                    reads["period"] = tick ? int64(tick->GetModifier()->periodictime) : -1;
                    reads["whole"] = holder ? int64(holder->GetAuraMaxDuration()) : -1;
                    m_rec.Note("his Immolate on the Camel: " + std::string(reads["held"] ? "held" : "not held") + ", period " + std::to_string(reads["period"]) +
                               " ms, whole " + std::to_string(reads["whole"]) + " ms");
                }
                if (k == 1)
                {
                    p->ApplyRatingMod(CR_HASTE_MELEE, kHasteRating, true);
                    p->ApplyRatingMod(CR_HASTE_RANGED, kHasteRating, true);
                    p->ApplyRatingMod(CR_HASTE_SPELL, kHasteRating, true);
                    m_rec.Note("his haste rating " + U(uint32(kHasteRating)) + " put on him by call: cast haste " + std::to_string(p->GetFloatValue(UNIT_MOD_CAST_HASTE)));
                }
                if (k == kSteps - 1)
                {
                    return;
                }
                uint32 const spell = k == 2 ? kConflagrate : kImmolate;
                reads["cast"] = Cast(p, spell, camel, k);
                m_rec.Note("he casts spell " + U(spell) + " at the Camel: cast " + U(uint32(reads["cast"])));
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
                ran = ran && Kept(st, 0, "cast") == int64(kImmolate) && Kept(st, 1, "cast") == int64(kImmolate) && Kept(st, 2, "cast") == int64(kConflagrate) &&
                      Kept(st, 1, "held") == 1 && Kept(st, 2, "held") == 1;
                std::vector<uint32> const ticks = TickAmounts(1, kImmolate);
                std::vector<HitLog> const hits = HitLogs(2, kConflagrate);
                int64 const tick = ticks.empty() ? 0 : int64(ticks.front());
                int64 const hit = hits.size() == 1 ? int64(hits[0].damage) : -1;
                int64 const period = Kept(st, 2, "period");
                int64 const whole = Kept(st, 2, "whole");
                int64 const count = period > 0 && whole > 0 ? whole / period : 0;
                bool const ok = ran && Kept(st, 1, "period") == 3000 && Kept(st, 1, "whole") == 15000 && period == 2500 && whole >= 15000 && whole < 15000 + 3000 && count == 6 &&
                                tick > 0 && Within(hit, tick * count * kSharePercent / 100, 2);
                std::string const value = "refreshed=before=" + std::to_string(Kept(st, 1, "period")) + "/" + std::to_string(Kept(st, 1, "whole")) + ",after=" +
                                          std::to_string(period) + "/" + std::to_string(whole) + ",tick=" + std::to_string(tick) + ",hit=" + std::to_string(hit);
                std::string const detail =
                    "after Immolate (" + U(kImmolate) + ") is cast again under 19.9989 percent haste its holder ticks every 2500 ms for 15000 ms plus the carried time to its next tick (under 3000), six ticks, and Conflagrate (" +
                    U(kConflagrate) + ") hits for 60 percent of the six (the tick times 6 x 60 / 100, cut); the 3.3.5 code adds four ticks to a base of 1";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kImmolate = 348;
            static constexpr uint32 kConflagrate = 17962;
            static constexpr int32 kHasteRating = 2561;         ///< 19.9989 percent at level 85, as 1356 stages
            static constexpr int64 kSharePercent = 60;          ///< 17962's second effect: the percent of the Immolate its hit deals
            static constexpr uint32 kImmolateMs = 6000;
            static constexpr uint32 kConflagrateMs = 3000;
            static constexpr uint32 kEndMs = 500;
            static constexpr size_t kSteps = 4;
        };
    }

    void RegisterWarlockConflagrateScenarios(Runner& r)
    {
        r.Register(new WarlockConflagrateImmolate());
        r.Register(new WarlockConflagrateHasted());
        r.Register(new WarlockShadowflameGlyphFear());
        r.Register(new WarlockConflagrateRefreshed());
    }
}
