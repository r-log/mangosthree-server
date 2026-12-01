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
 * @file ScenariosWarlockImpTalents.cpp
 * @brief The warlock's Imp-talent scenarios, orders 1364 and 1365: Burning Embers' ember from the Imp's Firebolts and
 * Soul Fire, its refresh and its cap, and Empowered Imp's instant Soul Fire used up by the next one.
 *
 * Neither file nor scenario names a warlock header or a leaf: the scenarios read what the engine holds (the holders on the
 * units, the damage and tick logs, the cast log) and judge it against the client's own numbers, typed here as local
 * constants quoting their source, so that the file builds on master too.
 */

namespace Harness
{
    namespace
    {
        /**
         * What the two scenarios share: a level 85 human warlock whose primary tree is Destruction (Bane, 17788 rank 1, the
         * first talent staged, which teaches Fiery Apocalypse 77220 and Cataclysm 84739: +10 percent and +25 percent to all
         * fire damage, both printed, as 1313 prints Shadow Mastery), a known spell power, Precision (13843, put on him by
         * call, so that no hit can miss) and his spell crit taken to none by Increased Critical Spell (23434, at -100, by
         * call), the Camel six yards ahead, an Imp built for him (416, by PetEntry, that learns its spells as a summoned one
         * does: the Felhunter's staging of 1320), the fixture's reads, and steps that are waits whose acts are in ReadOwn.
         * The talent of a scenario is deeper in the tree than the first tier (Player::LearnTalent asks for five points a
         * tier first), so it is taught to him as a spell and its passive aura put on him by call when learning left him
         * without it, as the fire-talent scenarios do.
         *
         * The numbers a leaf of the head reckons are typed here as local constants quoting their source: the ember's 50
         * percent (85112's first effect), its seven ticks (85421's 7,000 ms over its 1,000 ms period), the 0.7 of the spell
         * power each rank allows ("$SP*0.7" of rank 1 and "$SP*1.4" of rank 2, the tooltip of 91986 and 85112), the
         * ember's 7,000 ms and Empowered Imp's buff of 8,000 ms (47283).
         */
        class WarlockImpTalentsScenario : public StagedWarlockScenario
        {
        public:
            WarlockImpTalentsScenario(char const* name, int order, char const* ownCategory)
                : StagedWarlockScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kBane = 10938;              ///< the Talent.dbc id of Bane (17788 at its first rank): Destruction's first talent
            static constexpr uint32 kFieryApocalypse = 77220;   ///< Destruction's mastery: +1.35 percent a point to fire damage, 10 at 8 points
            static constexpr uint32 kCataclysm = 84739;         ///< the Destruction passive of 25 percent to fire damage
            static constexpr uint32 kPrecision = 13843;         ///< +6% spell hit, put on a unit by call so that no hit can miss
            static constexpr uint32 kDenounce = 85509;          ///< aura 290 at -100 by the data: a unit that holds it causes no critical effect
            static constexpr uint32 kBurningEmbers = 85112;     ///< rank 2: 50 percent of a hit in the first effect, the cap's flat part in the second
            static constexpr uint32 kBurningEmber = 85421;      ///< the ember: a periodic fire damage effect of 7,000 ms, one tick a second
            static constexpr uint32 kFirebolt = 3110;           ///< the Imp's Basic Attack
            static constexpr uint32 kSoulFire = 6353;
            static constexpr uint32 kEmpoweredImp = 47221;      ///< rank 2: +4 percent to the chance of the Imp's passive (54278)
            static constexpr uint32 kEmpoweredImpPassive = 54278;   ///< the Imp's passive: any Firebolt hit procs 47283 on its owner
            static constexpr uint32 kEmpoweredImpBuff = 47283;  ///< -100 percent to Soul Fire's cast time, 8,000 ms, one charge by the head's table
            static constexpr int32 kSpellPower = 1000;
            static constexpr int32 kTenMinutesMs = 600000;
            static constexpr float kTargetYards = 6.0f;
            static constexpr float kBiteYards = 2.0f;           ///< the Imp stands this many yards west of the Camel it burns
            static constexpr int64 kEmberPercent = 50;          ///< 85112's first effect
            static constexpr int64 kEmberTicks = 7;             ///< 85421's 7,000 ms over its 1,000 ms period
            static constexpr int64 kEmberRank = 2;              ///< the rank staged
            static constexpr int64 kTenthsOfSpellPowerPerRank = 7;  ///< the tooltip's "$SP*0.7" for each rank
            static constexpr int64 kEmberMs = 7000;             ///< 85421's duration
            static constexpr int64 kTickMs = 1000;              ///< 85421's period: the most a re-cast lengthens the ember by (the time to its due tick)
            static constexpr int64 kRefreshedMs = 4000;         ///< a refreshed ember has more than this left a second or two after its refresh

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return { { kBane, 0 } };
            }
            int32 SpellPower() const override { return kSpellPower; }
            float TargetDistance() const override { return kTargetYards; }
            uint32 PetEntry() const override { return kImpEntry; }
            bool PetLearnsSpells() const override { return true; }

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
                        // with him as its caster, so its effects take the level's scaling (Burning Embers' second effect
                        // is 141 at 85; with no caster it held the raw 0)
                        PutAura(&p, talent, &p);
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

            /// 1 when `unit` holds the aura `spell`, else 0.
            static int64 Holds(Unit const* unit, uint32 spell)
            {
                return unit && unit->HasAura(spell) ? 1 : 0;
            }

            /// The charges of `unit`'s holder of `spell`; 0 when it holds none.
            static int64 ChargesOf(Unit const* unit, uint32 spell)
            {
                SpellAuraHolder const* holder = unit ? unit->GetSpellAuraHolder(spell) : NULL;
                return holder ? int64(holder->GetAuraCharges()) : 0;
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

            /// The Imp set down kBiteYards yards west of `camel`, facing it, as 1320 sets its Felhunter down.
            void PlaceBeside(Pet* pet, Creature* camel)
            {
                float const x = camel->Where().X() - kBiteYards;
                float const y = camel->Where().Y();
                pet->NearTeleportTo(x, y, Ground(x, y, camel->Where().Z()), 0.0f);
            }

            /// The amount of `unit`'s aura of `spell` at effect `eff`; -1 when it has none.
            static int64 EffectAmount(Unit* unit, uint32 spell, SpellEffectIndex eff)
            {
                Aura const* aura = unit->GetAura(spell, eff);
                return aura ? int64(aura->GetModifier()->m_amount) : -1;
            }

            /// The share of a hit of `hit` the ember adds to its tick at `percent`: the percent of the hit over the seven
            /// ticks, cut as the engine cuts (the client's text: "equal to $s1% of the damage done", the tooltip's "/7").
            static int64 Share(int64 hit, int64 percent)
            {
                return hit * percent / 100 / kEmberTicks;
            }

            /// The most a tick of the ember may be for `spellPower` and the rank's flat part: the tooltip's
            /// "(($SP*0.7+$m2)/7)" for each rank, in the engine's order of cutting.
            static int64 Cap(int64 spellPower, int64 rank, int64 flat)
            {
                int64 const power = spellPower > 0 ? spellPower : 0;
                return (power * kTenthsOfSpellPowerPerRank / 10 * rank + (flat > 0 ? flat : 0)) / kEmberTicks;
            }

            /// `tick` held at `cap` (a cap of 0 or less caps nothing).
            static int64 Capped(int64 tick, int64 cap)
            {
                return cap > 0 && tick > cap ? cap : tick;
            }

            /// `value` as a line prints it: `none` for a holder that is not there.
            static std::string Shown(int64 value)
            {
                return value < 0 ? std::string("none") : std::to_string(value);
            }

            /// An ember's whole duration as a line prints it: the ember's 7,000 ms when it is that and at most `carried`
            /// more (the time to the due tick a re-cast of the same caster keeps on top of it, UnitAura.cpp's
            /// CarryPeriodicTimers), `none` for no ember, else the number.
            static std::string WholeText(int64 whole, int64 carried)
            {
                return whole < 0 ? std::string("none") : whole >= kEmberMs && whole <= kEmberMs + carried ? std::to_string(kEmberMs) : std::to_string(whole);
            }

            /// Every fingerprint the two scenarios use but the Imp's, once, each as prints.py writes it from the client data.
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
                    // 85509: 26 fields, fnv bc976202
                    { 85509, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 290 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 8589934592 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 85112: 49 fields, fnv 2800f9c2
                    { 85112, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 68719477762 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 85421: 26 fields, fnv 260cf90c
                    { 85421, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 3110: 49 fields, fnv b0efd6fd
                    { 3110, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 6353: 26 fields, fnv 0a86096e
                    { 6353, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1060756259 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 47221: 26 fields, fnv e02c7ec5
                    { 47221, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 18 }, { "eff0.EffectSpellClassMask.Flags", 72057594037927936 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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

            /// The prints every scenario has (the staging set, Precision and the crit aura), `more`, and the Imp's.
            static std::vector<SpellPrint> PrintsWith(std::initializer_list<uint32> more)
            {
                std::vector<SpellPrint> prints = PrintsOf({ 17788, kFieryApocalypse, kCataclysm, kPrecision, kCritAura });
                std::vector<SpellPrint> const extra = PrintsOf(more);
                prints.insert(prints.end(), extra.begin(), extra.end());
                AppendDemonPrints(prints, DEMON_IMP);
                return prints;
            }

            /// One damage log of a spell some unit dealt, as the log carries it.
            struct DamageLine
            {
                uint64 target;
                uint32 damage;
                uint32 absorb;
                uint32 resist;
                bool crit;
            };

            /// The damage logs of `spell` in step k's windows, in order, whoever dealt them (the Imp's Firebolt is no log
            /// of his: HitAmounts reads his).
            std::vector<DamageLine> DamageLogs(uint32 k, uint32 spell) const
            {
                std::vector<DamageLine> lines;
                std::vector<std::string> const windows = StepWindows(k);
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    Trace::SpellDamageLog log;
                    if (packets[i].opcode == SMSG_SPELLNONMELEEDAMAGELOG && !packets[i].payload.empty() &&
                        std::find(windows.begin(), windows.end(), packets[i].window) != windows.end() &&
                        Trace::ReadSpellDamageLog(&packets[i].payload[0], packets[i].payload.size(), log) && log.spell == spell)
                    {
                        lines.push_back({ log.target, log.damage, log.absorb, log.resist, (log.hitInfo & 0x2) != 0 });
                    }
                }
                return lines;
            }
        };

        /**
         * S1364 `warlock-burning-embers`: Burning Embers' second rank (85112: 50 percent of a hit over seven ticks, a cap of
         * (the spell power x 1.4 + the second effect's flat part) / 7 a tick; taught as a spell, its aura put on him by call
         * when learning left him without it) on a level 85 Destruction warlock with 1000 spell power staged (1171 with his
         * Intellect's share, as 1314 reads it: the cap reads the engine's figure), Precision and no crit,
         * his Imp (416, by PetEntry, that learns its spells as a summoned one does) with Precision and Denounce (85509, aura
         * 290 at -100: it can not crit), and the Camel six yards ahead. His mana and the Imp's are set to their maxima
         * before each cast, and the Imp is set down two yards west of the Camel, facing it, before each Firebolt, which it
         * casts through the pet cast handler's calls (PetCastAsHandler); the warlock's Soul Fire (6353, a cast of 4.0 s) is
         * the handler's too. Steps, each a wait whose act is named:
         *  1. at 0.3 s: nothing cast; the Imp is made ready (its auras put on it, its spells and the owner's numbers read);
         *     the step lasts 0.5 s;
         *  2. at 0.8 s: the Camel's 85421 read (none), the Imp's Firebolt at the Camel (a cast of 2.5 s and a flight of 0.13
         *     s: hit H1); the step lasts 4.0 s;
         *  3. at 4.8 s: the Camel's 85421 read (his own holder and the Imp's: the ember is the warlock's), then the second
         *     Firebolt (hit H2); the step lasts 4.0 s;
         *  4. at 8.8 s: the Camel's 85421 read, then Soul Fire at the Camel (a cast of 4.0 s and a flight of 0.25 s: hit
         *     H3); the step lasts 5.0 s;
         *  5. at 13.8 s: the Camel's 85421 read; the step lasts 3.5 s, so that three ticks of the last ember fall in it.
         *
         * `embers`: `embers=first=<the first ember's tick>/<its whole duration in ms>,second=<the tick after the second
         * Firebolt>/<its whole duration>,soulFire=<the tick after Soul Fire>/<the cap>`, `none` for an ember that is not
         * there. OK when each hit is one plain log (no crit) and the warlock, not the Imp, holds the ember after each of
         * them: the first tick is H1 x 50 / 100 / 7 (cut), the second is the first plus H2 x 50 / 100 / 7, the third is
         * the second plus H3 x 50 / 100 / 7 held at the cap (the warlock's fire spell power x 7 / 10 x 2 + the talent's
         * second effect, over 7), which binds (Soul Fire's hit, about 4,000 to 4,700 with Fiery Apocalypse's 10 and
         * Cataclysm's 25 percent, gives a share of about 285 to 335 against a cap of 220); each ember's whole duration is
         * 7,000 ms, the re-cast of the same caster keeping the tick that is due on top of it (UnitAura.cpp's
         * CarryPeriodicTimers: up to one more period), and has more than 4,000 ms left a second or two after the hit
         * that made it; and the first tick of the second step's windows is the first ember's amount and the first tick of
         * the last step's windows is the last ember's: the tick lands as it was cast (the ember takes no done bonus, the
         * Camel no taken bonus). The client's text: "Your Soul Fire and your Imp's Firebolt cause a Burning Ember
         * damage-over-time effect on the target equal to $s1% of the damage done"; Patch 4.3.0 made it 25 / 50 percent. The
         * master has no ember at all (BUG).
         */
        class WarlockBurningEmbers : public WarlockImpTalentsScenario
        {
        public:
            WarlockBurningEmbers() : WarlockImpTalentsScenario("warlock-burning-embers", 1364, "embers") {}

        protected:
            std::vector<uint32> PassiveTalents() const override { return { kBurningEmbers }; }
            // the talent is not taught: its passive takes its scaling row's cast time and would land a second holder 3 s
            // later (each holder procs); it is put on him by call alone, with him as its caster
            std::vector<uint32> Spells() const override { return { kSoulFire }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kSetupMs), Wait(kFireboltMs), Wait(kFireboltMs), Wait(kSoulFireMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return PrintsWith({ kDenounce, kBurningEmbers, kBurningEmber, kFirebolt, kSoulFire });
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
                Pet* pet = p->GetPet();
                ObjectGuid const own = p->GetObjectGuid();
                if (k == kSetupStep)
                {
                    reads["pet"] = pet && pet->GetEntry() == kImpEntry ? 1 : 0;
                    reads["talent"] = Holds(p, kBurningEmbers);
                    reads["percent"] = EffectAmount(p, kBurningEmbers, EFFECT_INDEX_0);
                    reads["flat"] = EffectAmount(p, kBurningEmbers, EFFECT_INDEX_1);
                    reads["sp"] = p->SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_FIRE);
                    m_rec.Note("his Burning Embers (" + U(kBurningEmbers) + "): " + HolderOf(p, kBurningEmbers) + ", the percent " + std::to_string(reads["percent"]) +
                               ", the cap's flat part " + std::to_string(reads["flat"]) + "; his fire spell power " + std::to_string(reads["sp"]));
                    if (!pet)
                    {
                        m_rec.Note("he has no Imp; nothing is cast");
                        return;
                    }
                    PutAura(pet, kPrecision);
                    PutReadyAura(pet, kDenounce, kTenMinutesMs, pet);
                    reads["known"] = pet->HasSpell(kFirebolt) ? 1 : 0;
                    m_rec.Note(OwnerText(ReadOwner(*p)));
                    m_rec.Note(DemonText(ReadDemon(pet)));
                    m_rec.Note(std::string("the Imp knows Firebolt: ") + (reads["known"] ? "yes" : "no") + "; its all-crit auras sum to " +
                               std::to_string(pet->GetTotalAuraModifier(SPELL_AURA_MOD_ALL_CRIT_CHANCE)) + "; its Precision " + (pet->HasAura(kPrecision) ? "held" : "not held"));
                    return;
                }
                if (!pet || !camel)
                {
                    m_rec.Note("he has no Imp, or no Camel to burn; nothing is cast");
                    return;
                }
                if (k >= kFirstFireboltStep)
                {
                    ReadHolder(reads, camel, kBurningEmber, own, "e");
                    SpellAuraHolder const* impsEmber = camel->GetSpellAuraHolder(kBurningEmber, pet->GetObjectGuid());
                    reads["imps"] = impsEmber ? 1 : 0;
                    m_rec.Note("the Camel's ember (" + U(kBurningEmber) + ") of his: " + std::string(reads["e.held"] ? "held" : "not held") + ", amount " + std::to_string(reads["e.amount"]) +
                               ", whole " + std::to_string(reads["e.whole"]) + " ms, " + std::to_string(reads["e.left"]) + " ms left; one of the Imp's: " + (reads["imps"] ? "held" : "not held"));
                }
                if (k == kFirstFireboltStep || k == kSecondFireboltStep)
                {
                    pet->SetPower(POWER_MANA, pet->GetMaxPower(POWER_MANA));
                    PlaceBeside(pet, camel);
                    reads["cast"] = int64(PetCastAsHandler(p, pet, kFirebolt, camel, uint8(k + 1)));
                    m_rec.Note("the Imp casts Firebolt at the Camel: the pet cast handler answers " + std::to_string(reads["cast"]) + " (SPELL_CAST_OK, 255, is a cast made)");
                    return;
                }
                if (k == kSoulFireStep)
                {
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    reads["cast"] = int64(CastAsHandler(p, kSoulFire, camel, uint8(k + 1)));
                    m_rec.Note("he casts Soul Fire at the Camel: cast " + U(uint32(reads["cast"])));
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
                ran = ran && Kept(st, kSetupStep, "pet") == 1 && Kept(st, kSetupStep, "known") == 1 && Kept(st, kSetupStep, "talent") == 1 &&
                      Kept(st, kFirstFireboltStep, "cast") == int64(SPELL_CAST_OK) && Kept(st, kSecondFireboltStep, "cast") == int64(SPELL_CAST_OK) &&
                      Kept(st, kSoulFireStep, "cast") == int64(kSoulFire);

                // The three hits, each one plain log.
                std::vector<DamageLine> const first = DamageLogs(kFirstFireboltStep, kFirebolt);
                std::vector<DamageLine> const second = DamageLogs(kSecondFireboltStep, kFirebolt);
                std::vector<DamageLine> const fire = DamageLogs(kSoulFireStep, kSoulFire);
                bool const plain = first.size() == 1 && second.size() == 1 && fire.size() == 1 && !first[0].crit && !second[0].crit &&
                                   !fire[0].crit && first[0].damage > 0 && second[0].damage > 0 && fire[0].damage > 0;
                int64 const h1 = plain ? int64(first[0].damage) : 0;
                int64 const h2 = plain ? int64(second[0].damage) : 0;
                int64 const h3 = plain ? int64(fire[0].damage) : 0;

                // The ticks the ember is wanted to hold.
                int64 const percent = Kept(st, kSetupStep, "percent");
                int64 const flat = Kept(st, kSetupStep, "flat");
                int64 const cap = Cap(Kept(st, kSetupStep, "sp"), kEmberRank, flat);
                int64 const want1 = Capped(Share(h1, kEmberPercent), cap);
                int64 const want2 = Capped(want1 + Share(h2, kEmberPercent), cap);
                int64 const want3 = Capped(want2 + Share(h3, kEmberPercent), cap);
                bool const bound = want2 + Share(h3, kEmberPercent) > cap && cap > 0 && want2 < cap;

                // What the Camel held at each read: the warlock's own ember, never the Imp's.
                int64 const a1 = Kept(st, kSecondFireboltStep, "e.amount");
                int64 const a2 = Kept(st, kSoulFireStep, "e.amount");
                int64 const a3 = Kept(st, kEndStep, "e.amount");
                int64 const whole1 = Kept(st, kSecondFireboltStep, "e.whole");
                int64 const whole2 = Kept(st, kSoulFireStep, "e.whole");
                int64 const whole3 = Kept(st, kEndStep, "e.whole");
                bool const held = Kept(st, kFirstFireboltStep, "e.held") == 0 && Kept(st, kSecondFireboltStep, "e.held") == 1 &&
                                  Kept(st, kSoulFireStep, "e.held") == 1 && Kept(st, kEndStep, "e.held") == 1;
                bool const impless = Kept(st, kFirstFireboltStep, "imps") == 0 && Kept(st, kSecondFireboltStep, "imps") == 0 &&
                                     Kept(st, kSoulFireStep, "imps") == 0 && Kept(st, kEndStep, "imps") == 0;
                bool const wholes = whole1 == kEmberMs && whole2 >= kEmberMs && whole2 <= kEmberMs + kTickMs && whole3 >= kEmberMs && whole3 <= kEmberMs + kTickMs;
                bool const refreshed = Kept(st, kSoulFireStep, "e.left") > kRefreshedMs && Kept(st, kEndStep, "e.left") > kRefreshedMs && Kept(st, kSecondFireboltStep, "e.left") > 0;
                bool const ticks = a1 == want1 && a2 == want2 && a3 == want3 && a3 == cap && a1 > 0;

                // The tick lands as it was cast: the first tick of the second step's windows is the first ember's amount (the
                // second Firebolt has not landed yet), and the first tick of the last step's windows the last ember's.
                std::vector<uint32> const ticksTwo = TickAmounts(kSecondFireboltStep, kBurningEmber);
                std::vector<uint32> const ticksEnd = TickAmounts(kEndStep, kBurningEmber);
                bool const landed = !ticksTwo.empty() && !ticksEnd.empty() && int64(ticksTwo[0]) == a1 && int64(ticksEnd[0]) == a3;

                bool const ok = ran && plain && percent == kEmberPercent && flat > 0 && held && impless && wholes && refreshed && ticks && bound && landed;
                std::string const value = "embers=first=" + Shown(a1) + "/" + WholeText(whole1, 0) + ",second=" + Shown(a2) + "/" + WholeText(whole2, kTickMs) +
                                          ",soulFire=" + Shown(a3) + "/" + std::to_string(cap);
                std::string const detail =
                    "with Burning Embers' second rank (" + U(kBurningEmbers) + ") the warlock, not his Imp, holds one ember (" + U(kBurningEmber) + ") on the Camel: each hit of the Imp's Firebolt (" +
                    U(kFirebolt) + ") and of his Soul Fire (" + U(kSoulFire) + ") adds 50 percent of the hit over seven ticks to the tick it holds and puts it back to its 7000 ms, up to the cap of "
                    "(his fire spell power x 1.4 + the second effect) / 7, which Soul Fire's hit reaches; the tick lands as it was cast (Patch 4.3.0; \"equal to $s1% of the damage done\"); "
                    "the master has no ember";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kSetupMs = 500;
            static constexpr uint32 kFireboltMs = 4000;         ///< a cast of 2.5 s, a flight of 0.13 s, then the margin
            static constexpr uint32 kSoulFireMs = 5000;         ///< a cast of 4.0 s, a flight of 0.25 s, then the margin
            static constexpr uint32 kEndMs = 3500;              ///< three ticks of the last ember
            static constexpr size_t kSteps = 5;
            static constexpr uint32 kSetupStep = 0;
            static constexpr uint32 kFirstFireboltStep = 1;
            static constexpr uint32 kSecondFireboltStep = 2;
            static constexpr uint32 kSoulFireStep = 3;
            static constexpr uint32 kEndStep = 4;
        };

        /**
         * S1365 `warlock-empowered-imp`: Empowered Imp's second rank (47221, taught as a spell, its aura put on him by call
         * when learning left him without it) on the same warlock with his Imp out (it casts nothing: the proc of its passive,
         * 54278, is a 4 percent roll), and the buff the Imp's Firebolt gives him (47283: -100 percent to Soul Fire's cast
         * time, 8,000 ms) put on him by call with the Imp as its caster, as the proc puts it. His mana is set to its maximum
         * before each cast, which is the cast handler's (CastAsHandler). Steps, each a wait whose act is named:
         *  1. at 0.3 s: the buff put on him and read (held, its charges, its whole duration), the Imp's passive read; the
         *     step lasts 0.5 s;
         *  2. at 0.8 s: the buff read, then Soul Fire at the Camel; the step lasts 2.5 s;
         *  3. at 3.3 s: the buff read (used up by the cast end of the first Soul Fire), then Soul Fire again; the step lasts
         *     5.5 s;
         *  4. at 8.8 s: the buff read; the step marks the end.
         *
         * `empoweredImp`: `empoweredImp=first=<the first Soul Fire's cast time in ms>,buff=<gone or kept after it>,second=<the
         * second Soul Fire's cast time>`, the times read from the cast's SMSG_SPELL_START (casttime, 0 for the instant cast
         * that sends none). OK at `first=0,buff=gone,second=4000`: the buff holds the one charge the head's table gives it
         * (the proc row of the world, 22.16.028, is the cast-end event of the Backlash row's shape), the first Soul Fire is
         * instant, the charge goes at its cast end and the second takes its whole 4,000 ms (the client's text: "Your Imp's
         * Firebolt has a chance to cause your next Soul Fire spell to be instant cast within 8 sec"; the hotfix of
         * 2010-12-13 made it a single use). The master, at the same world, gives the buff no charge: `first=0,buff=kept,
         * second=0` (BUG).
         */
        class WarlockEmpoweredImp : public WarlockImpTalentsScenario
        {
        public:
            WarlockEmpoweredImp() : WarlockImpTalentsScenario("warlock-empowered-imp", 1365, "empoweredImp") {}

        protected:
            std::vector<uint32> PassiveTalents() const override { return { kEmpoweredImp }; }
            std::vector<uint32> Spells() const override { return { kSoulFire, kEmpoweredImp }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kSetupMs), Wait(kFirstMs), Wait(kSecondMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return PrintsWith({ kEmpoweredImp, kSoulFire });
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
                Pet* pet = p->GetPet();
                if (k == kSetupStep)
                {
                    reads["pet"] = pet && pet->GetEntry() == kImpEntry ? 1 : 0;
                    reads["talent"] = Holds(p, kEmpoweredImp);
                    if (!pet)
                    {
                        m_rec.Note("he has no Imp; nothing is put on him");
                        return;
                    }
                    reads["passive"] = pet->HasSpell(kEmpoweredImpPassive) ? 1 : 0;
                    PutAura(p, kEmpoweredImpBuff, pet);
                    ReadBuff(reads, p, "b");
                    m_rec.Note(std::string("the Imp knows its Empowered Imp passive (") + U(kEmpoweredImpPassive) + "): " + (reads["passive"] ? "yes" : "no") +
                               "; his Empowered Imp rank 2 " + (reads["talent"] ? "held" : "not held") + "; the buff (" + U(kEmpoweredImpBuff) + ") put on him by call with the Imp as its caster: " +
                               HolderOf(p, kEmpoweredImpBuff) + ", " + std::to_string(reads["b.charges"]) + " charges, whole " + std::to_string(reads["b.whole"]) + " ms");
                    return;
                }
                ReadBuff(reads, p, "b");
                m_rec.Note("the buff before the cast: " + std::string(reads["b.held"] ? "held" : "gone") + ", " + std::to_string(reads["b.charges"]) + " charges, " + std::to_string(reads["b.left"]) + " ms left");
                if (k == kEndStep || !camel)
                {
                    return;
                }
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                reads["cast"] = int64(CastAsHandler(p, kSoulFire, camel, uint8(k + 1)));
                m_rec.Note("he casts Soul Fire at the Camel: cast " + U(uint32(reads["cast"])));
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
                ran = ran && Kept(st, kSetupStep, "pet") == 1 && Kept(st, kSetupStep, "talent") == 1 &&
                      Kept(st, kFirstStep, "cast") == int64(kSoulFire) && Kept(st, kSecondStep, "cast") == int64(kSoulFire);

                CastPath const one = CastPathOf(kFirstStep);
                CastPath const two = CastPathOf(kSecondStep);
                bool const cast = one.go == kSoulFire && two.go == kSoulFire && (one.start == 0 || one.start == kSoulFire) && (two.start == 0 || two.start == kSoulFire);
                int64 const first = int64(one.castTime);
                int64 const second = int64(two.castTime);
                bool const held = Kept(st, kFirstStep, "b.held") == 1 && Kept(st, kFirstStep, "b.whole") == kBuffMs;
                bool const charge = Kept(st, kFirstStep, "b.charges") == 1;
                bool const gone = Kept(st, kSecondStep, "b.held") == 0;
                bool const hits = HitAmounts(kFirstStep, kSoulFire).size() == 1 && HitAmounts(kSecondStep, kSoulFire).size() == 1;

                bool const ok = ran && cast && held && charge && gone && hits && first == 0 && second == kSoulFireCastMs;
                std::string const value = "empoweredImp=first=" + std::to_string(first) + ",buff=" + (gone ? "gone" : "kept") + ",second=" + std::to_string(second);
                std::string const detail =
                    "Empowered Imp's buff (" + U(kEmpoweredImpBuff) + ") makes the warlock's next Soul Fire (" + U(kSoulFire) + ") instant and is used up by its cast end (the one charge of the head's table, "
                    "the proc row of the world being the cast-end event of the Backlash row's shape), so the next takes its whole 4000 ms (the hotfix of 2010-12-13); the master gives the buff no "
                    "charge, so that it stands for its 8 s and the second Soul Fire is instant too";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// What `unit` holds of the buff, kept under `key`.held (1 or 0), `key`.charges, `key`.whole and `key`.left.
            static void ReadBuff(std::map<std::string, int64>& reads, Unit* unit, std::string const& key)
            {
                SpellAuraHolder const* holder = unit->GetSpellAuraHolder(kEmpoweredImpBuff);
                reads[key + ".held"] = holder ? 1 : 0;
                reads[key + ".charges"] = ChargesOf(unit, kEmpoweredImpBuff);
                reads[key + ".whole"] = holder ? int64(holder->GetAuraMaxDuration()) : -1;
                reads[key + ".left"] = holder ? int64(holder->GetAuraDuration()) : -1;
            }

            static constexpr int64 kBuffMs = 8000;             ///< 47283's duration
            static constexpr int64 kSoulFireCastMs = 4000;     ///< Soul Fire's cast time at level 85: the client's own, no level scaling (read from the trace)
            static constexpr uint32 kSetupMs = 500;
            static constexpr uint32 kFirstMs = 2500;
            static constexpr uint32 kSecondMs = 5500;
            static constexpr uint32 kEndMs = 500;
            static constexpr size_t kSteps = 4;
            static constexpr uint32 kSetupStep = 0;
            static constexpr uint32 kFirstStep = 1;
            static constexpr uint32 kSecondStep = 2;
            static constexpr uint32 kEndStep = 3;
        };
    }

    void RegisterWarlockImpTalentsScenarios(Runner& r)
    {
        r.Register(new WarlockBurningEmbers());
        r.Register(new WarlockEmpoweredImp());
    }
}
