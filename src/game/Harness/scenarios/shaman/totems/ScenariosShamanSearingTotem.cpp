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

#include "Harness/scenarios/shaman/ShamanScenarioHelpers.h"
#include "Opcodes.h"
#include "data/world/ObjectMgr.h"
#include "spells/SpellModMgr.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanSearingTotem.cpp
 * @brief Searing Totem's scenarios: whom it bolts first (1625) and when it bolts and what its reach is (1626).
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /**
         * What the two scenarios share: his crit taken to none, a Camel with Hit Me on it (+20 percent spell hit for whoever
         * casts at it, so that no bolt misses), the bolts the totem's Searing Bolt (3606) logged in a step's windows, and
         * the way he enters combat: a point of damage dealt to a Camel (UnitCombat::DealDamage as a melee hit: he attacks it, it
         * holds him on its threat list, both are in combat).
         */
        class SearingScenario : public ShamanProofScenario
        {
        public:
            SearingScenario(char const* name, int order, char const* ownCategory) : ShamanProofScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kSearingTotemSpell = 3599;      ///< the summon, which makes Searing Totem (entry 2523)
            static constexpr uint32 kSearingBolt = 3606;            ///< what the totem casts: 20 yards, 1.5 s, fire
            static constexpr uint32 kFlameShock = 8050;
            static constexpr uint32 kStormstrike = 17364;
            static constexpr uint32 kElementalReachRankTwo = 29000; ///< +15 yards to Searing Totem's bolt (effect 2)
            static constexpr uint32 kTotemicReachRankTwo = 86936;   ///< +6 yards to Searing Totem's bolt (effect 1)
            static constexpr uint32 kHitMe = 100446;

            /// Hit Me on every Camel, so that no bolt misses.
            uint32 TargetAura() const override { return kHitMe; }

            /// One bolt the totem's Searing Bolt logged: the unit it hit, as the index of the Camel in `st.targets` (-1 for
            /// another unit), and whether it was a critical hit.
            struct Bolt
            {
                int camel;
                bool crit;
            };

            /// The Searing Bolts logged in step k's windows, in the order they landed; each names the Camel of `st.targets`
            /// it hit. A bolt's log names the totem as the attacker; the logs of any other caster are left out.
            std::vector<Bolt> BoltsIn(St const& st, uint32 k) const
            {
                std::vector<Bolt> bolts;
                std::vector<std::string> const windows = StepWindows(k);
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    Trace::SpellDamageLog log;
                    if (packets[i].opcode != SMSG_SPELLNONMELEEDAMAGELOG || packets[i].payload.empty() ||
                        std::find(windows.begin(), windows.end(), packets[i].window) == windows.end() ||
                        !Trace::ReadSpellDamageLog(&packets[i].payload[0], packets[i].payload.size(), log) || log.spell != kSearingBolt)
                    {
                        continue;
                    }
                    Bolt bolt = { -1, (log.hitInfo & 0x2) != 0 };
                    for (size_t camel = 0; camel < st.targets.size(); ++camel)
                    {
                        if (log.target == st.targets[camel].GetRawValue())
                        {
                            bolt.camel = int(camel);
                        }
                    }
                    bolts.push_back(bolt);
                }
                return bolts;
            }

            /// How many of `bolts` hit the Camel of index `camel`.
            static int64 HitsOn(std::vector<Bolt> const& bolts, int camel)
            {
                int64 hits = 0;
                for (Bolt const& bolt : bolts)
                {
                    hits += bolt.camel == camel ? 1 : 0;
                }
                return hits;
            }

            /// The Camel the last of `bolts` hit (its index), -1 when there is none (-2 is Kept's answer for a step that did
            /// not read it).
            static int LastCamel(std::vector<Bolt> const& bolts)
            {
                return bolts.empty() ? -1 : bolts.back().camel;
            }

            /// Whether a bolt at the Camel `second` comes after a bolt at the Camel `first` in `bolts`: the totem went back.
            static bool FollowedBy(std::vector<Bolt> const& bolts, int first, int second)
            {
                bool seenFirst = false;
                for (Bolt const& bolt : bolts)
                {
                    if (bolt.camel == second && seenFirst)
                    {
                        return true;
                    }
                    seenFirst = seenFirst || bolt.camel == first;
                }
                return false;
            }

            /// He attacks the Camel: a point of melee damage dealt to it (UnitCombat::DealDamage starts his attack, puts him on its
            /// threat list and both in combat).
            static void AttackCamel(Player& p, Creature& camel)
            {
                p.Combat().DealDamage(&camel, 1, NULL, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, NULL, false);
            }

            /// `value` in hundredths, as a whole number a note and a read hold.
            static int64 Hundredths(float value)
            {
                return int64(std::llround(double(value) * 100.0));
            }

            /// The yards Searing Bolt reaches for him: its 20 and his range modifiers for the spell (Elemental Reach, Totemic
            /// Reach), in whole yards.
            static int64 BoltRange(Player& p)
            {
                float range = 20.0f;
                if (SpellModMgr* mods = p.GetSpellMods())
                {
                    mods->ApplySpellMod(kSearingBolt, SPELLMOD_RANGE, range);
                }
                return int64(std::llround(double(range)));
            }

            /// What a trace prints for the Camel of the last bolt, by its index: A, B, `none` for no bolt, `other` for a unit
            /// that is neither, `unread` for a step that did not read it.
            static std::string Named(int64 camel)
            {
                return camel == 0 ? "A" : camel == 1 ? "B" : camel == -1 ? "none" : camel == -2 ? "unread" : "other";
            }
        };

        /// The fingerprints of Searing Totem's summon (3599), its bolt (3606), Flame Shock (8050), Stormstrike (17364)
        /// and the two weapon hits it triggers (32175, 32176), and Hit Me (100446), as prints.py writes them from the
        /// client data.
        std::vector<SpellPrint> const& TargetPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
// 3599: 26 fields, fnv 16f6ada6
{ 3599, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2523 }, { "eff0.EffectMiscValue_1", 63 }, { "eff0.ImplicitTarget_0", 44 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 3606: 26 fields, fnv 12de2463
{ 3606, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectBonusCoefficient", 1043005964 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 8050: 49 fields, fnv 82ea7a2a
{ 8050, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 21 }, { "eff0.EffectBonusCoefficient", 1046160081 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1061997773 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 3 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectBasePoints", 7 }, { "eff1.EffectBonusCoefficient", 1036831949 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 17364: 72 fields, fnv 1dd9e448
{ 17364, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 308 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectSpellClassMask.Flags", 1049603 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 32175 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 32176 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 32175: 26 fields, fnv b4df0a15
{ 32175, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 225 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 32176: 26 fields, fnv b4df0a15
{ 32176, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 225 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 100446: 72 fields, fnv d831e1e8
{ 100446, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 49 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 184 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 186 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
            };
            return prints;
        }

        /// The fingerprints of Searing Totem's summon (3599), its bolt (3606), Elemental Reach (29000), Totemic Reach
        /// (86936) and Hit Me (100446), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& RangePrints()
        {
            static std::vector<SpellPrint> const prints =
            {
// 3599: 26 fields, fnv 16f6ada6
{ 3599, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2523 }, { "eff0.EffectMiscValue_1", 63 }, { "eff0.ImplicitTarget_0", 44 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 3606: 26 fields, fnv 12de2463
{ 3606, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectBonusCoefficient", 1043005964 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 29000: 72 fields, fnv 6bbb5ad2
{ 29000, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.EffectSpellClassMask.Flags", 17592320262147 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 6 }, { "eff1.EffectSpellClassMask.Flags", 35184372088832 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 107 }, { "eff2.EffectBasePoints", 15 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 5 }, { "eff2.EffectSpellClassMask.Flags", 3490709504 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 86936: 49 fields, fnv 57374f74
{ 86936, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 6 }, { "eff0.EffectSpellClassMask.Flags", 9008304236118020 }, { "eff0.EffectSpellClassMask.Flags2", 16384 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 5 }, { "eff1.EffectSpellClassMask.Flags", 1073741824 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 100446: 72 fields, fnv d831e1e8
{ 100446, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 49 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 184 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 186 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
            };
            return prints;
        }

        /**
         * S1625 `shaman-searing-target`: a level 85 dwarf shaman at 3000 spell power and two Camels in a line ahead of him,
         * A 10 yards from him and B 15 (the totem stands 3 yards from him, so about 8.2 and 13.1 yards from them), each with Hit Me. B holds his Flame Shock (put on it by call, as its caster), he attacks A, and Searing
         * Totem is dropped (his triggered cast of 3599). Steps, each a wait whose act is named:
         *  1. at 0.3 s: Flame Shock on B, his attack on A, the totem dropped; the step lasts 7.0 s (the totem casts a bolt
         *     every 1.6 s or so: the first lands at about 2.7 s);
         *  2. at 7.3 s: the bolts of step 1 read; then Stormstrike put on A by call (as its caster) and his Flame Shock taken
         *     off B; the step lasts 7.0 s;
         *  3. at 14.3 s: the bolts of step 2 read; the totem ended and Stormstrike taken off A.
         *
         * `target`: `target=<bolts at A>:<bolts at B>/<bolts at A>:<bolts at B>,last=<A or B>`: the bolts of step 1, those of
         * step 2, and the Camel of the last bolt. OK at `target=0:<n>/<m>:<k>,last=A` with n at least 3, m at least 2 and no
         * bolt at B after one at A in step 2 (the one the totem was already casting at B when the aura changed, and the
         * one that was in the air, land first): the totem bolts the Camel that holds his Flame Shock first, though it is
         * the farther, and a Camel that holds his Stormstrike over the one it was bolting. The master bolts the nearest
         * attackable unit: BUG at `target=<n>:0/...` (A the whole time).
         */
        class ShamanSearingTarget : public SearingScenario
        {
        public:
            ShamanSearingTarget() : SearingScenario("shaman-searing-target", 1625, "target") {}

        protected:
            std::vector<std::pair<float, float> > ExtraTargets() const override { return { { kBehindYards, 0.0f } }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kFirstMs), Wait(kSecondMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = PrintsFor({});
                prints.insert(prints.end(), TargetPrints().begin(), TargetPrints().end());
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camelA) override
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
                Creature* camelB = st.targets.size() > 1 ? Get(st.targets[1]) : NULL;
                reads["camels"] = camelA && camelB ? 1 : 0;
                if (!camelA || !camelB)
                {
                    return;
                }
                if (k == 0)
                {
                    PutAura(camelB, kFlameShock, p);
                    reads["shock"] = Holds(camelB, kFlameShock);
                    AttackCamel(*p, *camelA);
                    reads["combat"] = p->IsInCombat() ? 1 : 0;
                    DropTotem(*p, kSearingTotemSpell);
                    Totem* totem = FirstTotem(*p);
                    reads["totem"] = totem && totem->GetEntry() == kSearingTotem ? 1 : 0;
                    m_rec.Note(TotemText(ReadTotem(totem)));
                    if (totem)
                    {
                        m_rec.Note("hundredths of a yard from the totem to A " + std::to_string(Hundredths(totem->Where().DistanceTo(camelA->Where()))) +
                                   ", to B " + std::to_string(Hundredths(totem->Where().DistanceTo(camelB->Where()))));
                    }
                    m_rec.Note(std::string("his Flame Shock on B ") + (reads["shock"] ? "held" : "not held") + ", he is " + (reads["combat"] ? "in" : "not in") +
                               " combat after his attack on A");
                    return;
                }
                std::vector<Bolt> const bolts = BoltsIn(st, k - 1);
                reads["a"] = HitsOn(bolts, 0);
                reads["b"] = HitsOn(bolts, 1);
                reads["other"] = HitsOn(bolts, -1);
                reads["last"] = LastCamel(bolts);
                reads["back"] = FollowedBy(bolts, 0, 1) ? 1 : 0;
                m_rec.Note("the bolts of step " + U(k) + ": " + std::to_string(bolts.size()) + ", at A " + std::to_string(reads["a"]) + ", at B " +
                           std::to_string(reads["b"]) + "; the last at " + Named(reads["last"]));
                if (k == 1)
                {
                    PutAura(camelA, kStormstrike, p);
                    camelB->Auras().RemoveAurasDueToSpell(kFlameShock);
                    reads["strike"] = Holds(camelA, kStormstrike);
                    reads["shockGone"] = Holds(camelB, kFlameShock) ? 0 : 1;
                    reads["combat"] = p->IsInCombat() ? 1 : 0;
                    m_rec.Note(std::string("his Stormstrike on A ") + (reads["strike"] ? "held" : "not held") + ", his Flame Shock " +
                               (reads["shockGone"] ? "off B" : "still on B") + "; he is " + (reads["combat"] ? "in" : "not in") + " combat");
                    return;
                }
                EndTotems(p);
                camelA->Auras().RemoveAurasDueToSpell(kStormstrike);
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                bool const staged = Kept(st, 0, "camels") == 1 && Kept(st, 0, "shock") == 1 && Kept(st, 0, "combat") == 1 && Kept(st, 0, "totem") == 1 &&
                                    Kept(st, 1, "strike") == 1 && Kept(st, 1, "shockGone") == 1 && Kept(st, 1, "combat") == 1;
                int64 const firstA = Kept(st, 1, "a");
                int64 const firstB = Kept(st, 1, "b");
                int64 const secondA = Kept(st, 2, "a");
                int64 const secondB = Kept(st, 2, "b");
                bool const first = firstA == 0 && firstB >= kFirstBolts && Kept(st, 1, "other") == 0;
                bool const second = secondA >= kSecondBolts && Kept(st, 2, "last") == 0 && Kept(st, 2, "back") == 0 && Kept(st, 2, "other") == 0;
                bool const ok = staged && first && second;
                std::string const value = "target=" + std::to_string(firstA) + ":" + std::to_string(firstB) + "/" + std::to_string(secondA) + ":" +
                                          std::to_string(secondB) + ",last=" + Named(Kept(st, 2, "last"));
                std::string const detail =
                    "Searing Totem (" + U(kSearingTotemSpell) + "), with its owner in combat, bolts (" + U(kSearingBolt) + ") the enemy that holds his Flame "
                    "Shock (" + U(kFlameShock) + ") or his Stormstrike (" + U(kStormstrike) + ") before a nearer one (the text of 3599, patch 4.0.1) and "
                    "leaves the unit it was bolting for such a unit; the master bolts the nearest attackable unit";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr float kBehindYards = 5.0f;        ///< B stands this many yards behind A: 15 yards from him
            static constexpr uint32 kFirstMs = 7000;
            static constexpr uint32 kSecondMs = 7000;
            static constexpr uint32 kEndMs = 1000;
            static constexpr int64 kFirstBolts = 3;
            static constexpr int64 kSecondBolts = 2;
            static constexpr size_t kSteps = 3;
        };

        /**
         * S1626 `shaman-searing-combat-range`: a level 85 dwarf shaman at 3000 spell power and a Camel 10 yards ahead of him
         * with Hit Me. Searing Totem is dropped while he is out of combat; later he attacks the Camel; then the Camel is moved
         * 30 yards from him with Elemental Reach 2/2 (29000, put on him by call, +15 yards) and, last, 37 yards with Totemic
         * Reach 2/2 (86936, +6 yards) as well. Steps, each a wait whose act is named:
         *  1. at 0.3 s: the totem dropped, he not in combat; the step lasts 4.0 s;
         *  2. at 4.3 s: the bolts of step 1 read (none); his attack on the Camel; the step lasts 4.0 s;
         *  3. at 8.3 s: the bolts of step 2 read; the totem ended; Elemental Reach put on him and the Camel moved to 30 yards;
         *     the step lasts 2.0 s (a bolt the ended totem left in the air lands in it);
         *  4. at 10.3 s: a new totem dropped (his cooldown of the summon taken off); the step lasts 5.0 s;
         *  5. at 15.3 s: the bolts of step 4 read; the totem ended; Totemic Reach put on him and the Camel moved to 37 yards;
         *     the step lasts 2.0 s;
         *  6. at 17.3 s: a new totem dropped; the step lasts 5.0 s;
         *  7. at 22.3 s: the bolts of step 6 read; the totem ended and the two auras taken off him.
         *
         * `rule`: `combat=<his combat before the totem>/<after his attack>,bolts=<bolts out of combat>/<in combat>,reach=<bolts
         * at 30 yards>/<at 37 yards>,range=<Searing Bolt's yards with Elemental Reach>/<with Totemic Reach as well>`. OK at
         * `combat=0/1,bolts=0/<n>,reach=<m>/<k>,range=35/41` with n, m and k at least 1: the totem bolts nothing while he is
         * out of combat (a ruling, its evidence medium: it does nothing until he is in combat), bolts once he
         * attacks, and reaches the Camel at 30 yards with Elemental Reach (the 4.0.3a note: +7 / +15 yards) and at 37 with
         * Totemic Reach as well. The master bolts at once and reaches 20 yards: BUG at `bolts=<n>/...` and `reach=0/0`.
         */
        class ShamanSearingCombatRange : public SearingScenario
        {
        public:
            ShamanSearingCombatRange() : SearingScenario("shaman-searing-combat-range", 1626, "rule") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kIdleMs), Wait(kAttackMs), Wait(kGapMs), Wait(kReachMs), Wait(kGapMs), Wait(kReachMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = PrintsFor({});
                prints.insert(prints.end(), RangePrints().begin(), RangePrints().end());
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
                    return;
                }
                reads["ran"] = 1;
                reads["camel"] = camel ? 1 : 0;
                if (!camel)
                {
                    return;
                }
                if (k >= 1)
                {
                    KeepBolts(st, reads, k - 1);
                }
                switch (k)
                {
                    case kIdleStep:
                        reads["combat"] = p->IsInCombat() ? 1 : 0;
                        Drop(reads, *p, *camel);
                        m_rec.Note(std::string("he is ") + (reads["combat"] ? "in" : "not in") + " combat when the totem is dropped");
                        break;
                    case kAttackStep:
                        AttackCamel(*p, *camel);
                        reads["combat"] = p->IsInCombat() ? 1 : 0;
                        m_rec.Note(std::string("he attacks the Camel: he is ") + (reads["combat"] ? "in" : "not in") + " combat");
                        break;
                    case kFirstGapStep:
                        EndTotems(p);
                        PutAura(p, kElementalReachRankTwo, p);
                        reads["range"] = BoltRange(*p);
                        MoveCamel(*p, *camel, kFirstYards);
                        m_rec.Note("his Elemental Reach " + HolderOf(p, kElementalReachRankTwo) + ": Searing Bolt reaches " + std::to_string(reads["range"]) + " yards");
                        break;
                    case kFirstReachStep:
                    case kSecondReachStep:
                        p->Casting().RemoveSpellCooldown(kSearingTotemSpell, true);
                        Drop(reads, *p, *camel);
                        break;
                    case kSecondGapStep:
                        EndTotems(p);
                        PutAura(p, kTotemicReachRankTwo, p);
                        reads["range"] = BoltRange(*p);
                        MoveCamel(*p, *camel, kSecondYards);
                        m_rec.Note("his Totemic Reach " + HolderOf(p, kTotemicReachRankTwo) + ": Searing Bolt reaches " + std::to_string(reads["range"]) + " yards");
                        break;
                    default:
                        EndTotems(p);
                        p->Auras().RemoveAurasDueToSpell(kElementalReachRankTwo);
                        p->Auras().RemoveAurasDueToSpell(kTotemicReachRankTwo);
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                bool const staged = Kept(st, kIdleStep, "totem") == 1 && Kept(st, kFirstReachStep, "totem") == 1 && Kept(st, kSecondReachStep, "totem") == 1 &&
                                    Kept(st, kIdleStep, "combat") == 0 && Kept(st, kAttackStep, "combat") == 1;
                int64 const idle = Kept(st, kAttackStep, "bolts");
                int64 const attack = Kept(st, kFirstGapStep, "bolts");
                int64 const reachFirst = Kept(st, kSecondGapStep, "bolts");
                int64 const reachSecond = Kept(st, kLastStep, "bolts");
                int64 const rangeFirst = Kept(st, kFirstGapStep, "range");
                int64 const rangeSecond = Kept(st, kSecondGapStep, "range");
                bool const ok = staged && idle == 0 && attack >= 1 && reachFirst >= 1 && reachSecond >= 1 && rangeFirst == kFirstRange && rangeSecond == kSecondRange;
                std::string const value = "combat=" + std::to_string(Kept(st, kIdleStep, "combat")) + "/" + std::to_string(Kept(st, kAttackStep, "combat")) +
                                          ",bolts=" + std::to_string(idle) + "/" + std::to_string(attack) + ",reach=" + std::to_string(reachFirst) + "/" +
                                          std::to_string(reachSecond) + ",range=" + std::to_string(rangeFirst) + "/" + std::to_string(rangeSecond);
                std::string const detail =
                    "Searing Totem (" + U(kSearingTotemSpell) + ") bolts (" + U(kSearingBolt) + ") nothing until its owner is in combat, and reaches the "
                    "20 yards of its bolt plus his Elemental Reach (" + U(kElementalReachRankTwo) + ": +15) and Totemic Reach (" + U(kTotemicReachRankTwo) +
                    ": +6); the master bolts the nearest attackable unit within 20 yards at once";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The totem dropped, and read: it stands in his fire slot and is Searing Totem; its yards from the Camel in hundredths.
            void Drop(std::map<std::string, int64>& reads, Player& p, Creature& camel)
            {
                DropTotem(p, kSearingTotemSpell);
                Totem* totem = FirstTotem(p);
                reads["totem"] = totem && totem->GetEntry() == kSearingTotem ? 1 : 0;
                if (totem)
                {
                    m_rec.Note("hundredths of a yard from the totem to the Camel " + std::to_string(Hundredths(totem->Where().DistanceTo(camel.Where()))));
                }
            }

            /// The Camel moved `yards` yards ahead of him on his line (Unit::NearTeleportTo: a creature lands at once).
            void MoveCamel(Player& p, Creature& camel, float yards)
            {
                float const x = p.Where().X() + yards;
                float const y = p.Where().Y();
                camel.NearTeleportTo(x, y, Ground(x, y, camel.Where().Z()), camel.Where().Facing());
                m_rec.Note("the Camel moved to " + std::to_string(int64(yards)) + " yards ahead of him");
            }

            /// The bolts of step `window`, kept under `bolts` and its hits on the Camel (index 0).
            void KeepBolts(St const& st, std::map<std::string, int64>& reads, uint32 window)
            {
                std::vector<Bolt> const bolts = BoltsIn(st, window);
                reads["bolts"] = int64(bolts.size());
                reads["onCamel"] = HitsOn(bolts, 0);
                m_rec.Note("the bolts of step " + U(window + 1) + ": " + std::to_string(bolts.size()) + ", at the Camel " + std::to_string(reads["onCamel"]));
            }

            static constexpr float kFirstYards = 30.0f;
            static constexpr float kSecondYards = 37.0f;
            static constexpr int64 kFirstRange = 35;           ///< 20 + Elemental Reach's 15
            static constexpr int64 kSecondRange = 41;          ///< 35 + Totemic Reach's 6
            static constexpr uint32 kIdleMs = 4000;
            static constexpr uint32 kAttackMs = 4000;
            static constexpr uint32 kGapMs = 2000;
            static constexpr uint32 kReachMs = 5000;
            static constexpr uint32 kEndMs = 1000;
            static constexpr uint32 kIdleStep = 0;
            static constexpr uint32 kAttackStep = 1;
            static constexpr uint32 kFirstGapStep = 2;
            static constexpr uint32 kFirstReachStep = 3;
            static constexpr uint32 kSecondGapStep = 4;
            static constexpr uint32 kSecondReachStep = 5;
            static constexpr uint32 kLastStep = 6;
            static constexpr size_t kSteps = 7;
        };
    }

    namespace
    {
        /**
         * S3736 `shaman-searing-owner-target`: the stage of 1625. He attacks Camel A (10 yards), then has Camel B (15
         * yards) targeted, and Searing Totem is dropped; after its bolts his Flame Shock goes on A.
         *
         * `aim=<bolts at A>:<at B>/<at A>:<at B>`. OK when the first step's bolts all hit B (his target, with no Flame
         * Shock or Stormstrike anywhere) and the last bolt of the second hits A (the holder before the target). BUG where
         * the totem keeps to the nearer A in the first step.
         */
        class ShamanSearingOwnerTarget : public SearingScenario
        {
        public:
            ShamanSearingOwnerTarget() : SearingScenario("shaman-searing-owner-target", 3736, "aim") {}

        protected:
            std::vector<std::pair<float, float> > ExtraTargets() const override { return { { 5.0f, 0.0f } }; }

            std::vector<Step> Steps() const override { return { Wait(7000), Wait(7000), Wait(1000) }; }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = PrintsFor({});
                prints.insert(prints.end(), TargetPrints().begin(), TargetPrints().end());
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camelA) override
            {
                if (k >= 3)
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
                Creature* camelB = st.targets.size() > 1 ? Get(st.targets[1]) : NULL;
                if (!camelA || !camelB)
                {
                    return;
                }
                if (k == 0)
                {
                    AttackCamel(*p, *camelA);
                    p->SetSelectionGuid(camelB->GetObjectGuid());
                    DropTotem(*p, kSearingTotemSpell);
                    return;
                }
                std::vector<Bolt> const bolts = BoltsIn(st, k - 1);
                reads["a"] = HitsOn(bolts, 0);
                reads["b"] = HitsOn(bolts, 1);
                reads["last"] = LastCamel(bolts);
                m_rec.Note("the bolts of step " + U(k) + ": " + std::to_string(bolts.size()) + ", at A " +
                           std::to_string(reads["a"]) + ", at B " + std::to_string(reads["b"]) + "; the last at " +
                           Named(reads["last"]));
                if (k == 1)
                {
                    PutAura(camelA, kFlameShock, p);
                    return;
                }
                EndTotems(p);
                camelA->Auras().RemoveAurasDueToSpell(kFlameShock);
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, 3))
                {
                    return "BUG(the steps did not all run)";
                }
                bool const ok = Kept(st, 1, "a") == 0 && Kept(st, 1, "b") >= 2 && Kept(st, 2, "last") == 0;
                return "aim=" + std::to_string(Kept(st, 1, "a")) + ":" + std::to_string(Kept(st, 1, "b")) + "/" +
                       std::to_string(Kept(st, 2, "a")) + ":" + std::to_string(Kept(st, 2, "b")) +
                       (ok ? "(OK: " : "(BUG: ") + "his Flame Shock or Stormstrike first, then his target, then the nearest)";
            }
        };
    }

    void RegisterShamanSearingTotemScenarios(Runner& r)
    {
        r.Register(new ShamanSearingTarget());
        r.Register(new ShamanSearingCombatRange());
        r.Register(new ShamanSearingOwnerTarget());
    }
}
