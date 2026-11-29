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

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarlockSoulSwap.cpp
 * @brief The warlock's Soul Swap scenarios, orders 1333 and 1334: Soul Swap takes the warlock's Corruption, Bane of Agony
 * and Unstable Affliction off the target and gives him the buff that turns his button into Exhale for 20 s, and Exhale
 * puts the three on another target, fresh, at their whole duration (the same target is refused); with Glyph of Soul
 * Swap the three stay on the first target and Soul Swap has a 30 s cooldown. Neither file nor scenario names a warlock
 * header, a leaf or a hook-context method: the scenarios read what the engine holds (his auras and cooldown, the Camels'
 * holders), the cast packets and the damage logs, and judge them against the client's own numbers.
 */

namespace Harness
{
    namespace
    {
        /**
         * What the two scenarios share: a level 85 human warlock with Improved Life Tap (talent 11110, so that Affliction
         * is his primary tree, which teaches Unstable Affliction and brings Shadow Mastery, 87339), Soul Swap (86121),
         * Corruption, Bane of Agony and Unstable Affliction taught to him, no spell power, a crit aura (23434) at -100 put
         * on him by call so that no hit or tick crits, no Fel Armor (which would heal him for part of what he deals), no
         * Dark Intent and no haste (Corruption lasts its 18 s, Bane of Agony its 24 s, Unstable Affliction its 15 s). Two
         * Camels (level 85), each holding Hit Me (100446) from its spawn so that no cast at it can miss (the soul, which a
         * Camel casts at him, cannot miss by its own attribute, SPELL_ATTR_EX3_CANT_MISS): A ten yards ahead of him and B eight yards to its side. Every step
         * is a wait whose act is in ReadOwn, so that a step may last as long as its cast and its flight need. The Soul Swap
         * and the Exhale are his button as his client sends it (CastAsClient): the packet names Soul Swap (86121), the
         * button's own spell, in both, and the cast handler swaps it for Exhale (86213) while he holds the buff (the buff's
         * action-bar override, SpellHandlers.cpp), as it does for a client, which never sends 86213 itself. His mana is set
         * to its maximum before each cast. The three damage-over-time spells are cast by the cast handler (CastAsHandler).
         */
        class WarlockSoulSwapScenario : public StagedWarlockScenario
        {
        public:
            WarlockSoulSwapScenario(char const* name, int order, char const* ownCategory)
                : StagedWarlockScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kImprovedLifeTap = 11110;   ///< an Affliction talent of the first tier
            static constexpr uint32 kShadowMastery = 87339;     ///< +30% Shadow damage done, which Affliction as his primary tree brings
            static constexpr uint32 kSoulSwap = 86121;          ///< Soul Swap: 18% mana, 1 s global cooldown, instant, category 1271
            static constexpr uint32 kBuff = 86211;              ///< its buff: 20 s, the action-bar override of the button to 86213
            static constexpr uint32 kExhale = 86213;            ///< Soul Swap: Exhale: 6% mana, speed 20, asks for the buff
            static constexpr uint32 kFreeWindow = 92794;        ///< the two seconds in which the five swappable spells cost no mana
            static constexpr uint32 kSoul = 92795;              ///< the soul flying from the target to him: a dummy at any target, speed 20
            static constexpr uint32 kGlyph = 56226;             ///< Glyph of Soul Swap: its first effect holds the 30 s cooldown
            static constexpr uint32 kCorruption = 172;
            static constexpr uint32 kAgony = 980;
            static constexpr uint32 kUnstable = 30108;
            static constexpr uint32 kHitMe = 100446;            ///< +20% spell hit against its holder, which each Camel casts on itself
            static constexpr float kBesideYards = 8.0f;         ///< B stands this many yards to the side of A
            static constexpr uint32 kCamelA = 0;
            static constexpr uint32 kCamelB = 1;
            static constexpr uint32 kDotSteps = 3;              ///< the first three steps cast his three damage-over-time spells at A
            static constexpr uint32 kGlyphCooldownMs = 30000;   ///< the glyph's 30 s, which his client is told

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return { { kImprovedLifeTap, 0 } };
            }

            std::vector<uint32> Spells() const override
            {
                return { kSoulSwap, kCorruption, kAgony, kUnstable };
            }

            uint32 TargetAura() const override { return kHitMe; }

            /// B: eight yards to the side of A, the same distance ahead of him.
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { 0.0f, kBesideYards } };
            }

            void AfterStage(Player& p) override
            {
                int32 points = -kCritAuraPoints;
                p.CastCustomSpell(&p, kCritAura, &points, NULL, NULL, true);
                m_rec.Note("his crit aura (" + U(kCritAura) + ") at " + std::to_string(points) + " by call: " + (p.HasAura(kCritAura) ? "held" : "not held") +
                           "; Shadow Mastery (" + U(kShadowMastery) + "): " + (p.HasAura(kShadowMastery) ? "held" : "not held") +
                           "; he knows Soul Swap (" + U(kSoulSwap) + "): " + (p.HasSpell(kSoulSwap) ? "yes" : "no") + "; Soul Swap: Exhale (" + U(kExhale) +
                           ") in his book: " + (p.HasSpell(kExhale) ? "yes" : "no"));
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

            /// A holder of his on a Camel, as a read keeps it: whether it is held, its whole duration and its time left;
            /// -1 for both when it is not held.
            struct Dot
            {
                bool held = false;
                int64 whole = -1;
                int64 left = -1;
            };

            /// The holder of `spell` cast by `caster` on `unit`.
            static Dot ReadDot(Unit* unit, uint32 spell, ObjectGuid caster)
            {
                Dot dot;
                SpellAuraHolder* holder = unit ? unit->GetSpellAuraHolder(spell, caster) : NULL;
                if (holder)
                {
                    dot.held = true;
                    dot.whole = holder->GetAuraMaxDuration();
                    dot.left = holder->GetAuraDuration();
                }
                return dot;
            }

            /// The damage-over-time spell step k casts at A: Corruption, Bane of Agony, then Unstable Affliction.
            static uint32 DotSpellOf(uint32 k)
            {
                return k == 0 ? kCorruption : k == 1 ? kAgony : kUnstable;
            }

            /// His cast of `spell` at `unit` as the cast handler takes it (CastAsHandler), his mana set to its maximum first;
            /// the spell it answered.
            int64 CastAt(Player* p, uint32 spell, Unit* unit, uint32 k)
            {
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                return int64(CastAsHandler(p, spell, unit, uint8(k + 1)));
            }

            /// His click on his Soul Swap button at `unit`, as his client sends it (CastAsClient): the packet names the
            /// button's own spell and the cast handler swaps it while he holds the buff, his mana set to its maximum first;
            /// the spell the packet named.
            int64 ClickAt(Player* p, Unit* unit, uint32 k)
            {
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                return int64(CastAsClient(p, kSoulSwap, unit, uint8(k + 1)));
            }

            /// What he holds and what the Camels hold of his, kept in step k's reads under `prefix`: his buff and the free
            /// window, whether Soul Swap is on cooldown for him, and for each of his Corruption, Bane of Agony and Unstable
            /// Affliction whether A holds it (`aC`, `aB`, `aU`) and whether B does (`bC`, `bB`, `bU`) with B's whole
            /// duration and time left (`wC`, `lC` and so on). Noted as yes or no and durations.
            void KeepState(St& st, uint32 k, std::string const& prefix, Player* p)
            {
                std::map<std::string, int64>& reads = st.seen[k].reads;
                ObjectGuid const own = p->GetObjectGuid();
                Creature* const a = Get(st.targets[kCamelA]);
                Creature* const b = Get(st.targets[kCamelB]);
                reads[prefix + "buff"] = Holds(p, kBuff);
                reads[prefix + "free"] = Holds(p, kFreeWindow);
                reads[prefix + "cooldown"] = p->HasSpellCooldown(kSoulSwap) ? 1 : 0;
                char const* const names[3] = { "C", "B", "U" };
                uint32 const spells[3] = { kCorruption, kAgony, kUnstable };
                std::string onA;
                std::string onB;
                std::string wholes;
                for (uint32 i = 0; i < 3; ++i)
                {
                    Dot const dotA = ReadDot(a, spells[i], own);
                    Dot const dotB = ReadDot(b, spells[i], own);
                    reads[prefix + "a" + names[i]] = dotA.held ? 1 : 0;
                    reads[prefix + "b" + names[i]] = dotB.held ? 1 : 0;
                    reads[prefix + "w" + names[i]] = dotB.whole;
                    reads[prefix + "l" + names[i]] = dotB.left;
                    onA += dotA.held ? "1" : "0";
                    onB += dotB.held ? "1" : "0";
                    wholes += (i ? ":" : "") + std::to_string(dotB.whole);
                }
                m_rec.Note(prefix + " his buff (" + U(kBuff) + "): " + (reads[prefix + "buff"] ? "held" : "gone") + ", the free window (" + U(kFreeWindow) + "): " +
                           (reads[prefix + "free"] ? "held" : "gone") + ", Soul Swap on cooldown for him: " + (reads[prefix + "cooldown"] ? "yes" : "no") +
                           "; his Corruption, Bane of Agony, Unstable Affliction on A " + onA + ", on B " + onB + ", B's whole durations " + wholes);
            }

            /// The three digits of step k's reads under `prefix` for Camel `camel` ('a' or 'b'): 1 for each of his Corruption,
            /// Bane of Agony and Unstable Affliction it holds.
            static std::string Digits(St const& st, uint32 k, std::string const& prefix, char camel)
            {
                std::string out;
                for (char name : { 'C', 'B', 'U' })
                {
                    out += std::to_string(Kept(st, k, (prefix + camel + name).c_str()));
                }
                return out;
            }

            /// B's three whole durations under `prefix` of step k, joined by `:`, in the order Corruption, Bane of Agony,
            /// Unstable Affliction; -1 for one B does not hold.
            static std::string Wholes(St const& st, uint32 k, std::string const& prefix)
            {
                std::string out;
                for (char name : { 'C', 'B', 'U' })
                {
                    out += (out.empty() ? "" : ":") + std::to_string(Kept(st, k, (prefix + "w" + name).c_str()));
                }
                return out;
            }

            /// Whether B's three holders under `prefix` of step k are fresh: each held for its whole duration less the
            /// moments since the Exhale (read within a second of it), which a copy of A's time left would not be.
            static bool Fresh(St const& st, uint32 k, std::string const& prefix)
            {
                for (char name : { 'C', 'B', 'U' })
                {
                    int64 const whole = Kept(st, k, (prefix + "w" + name).c_str());
                    int64 const left = Kept(st, k, (prefix + "l" + name).c_str());
                    if (whole <= 0 || left < 0 || left > whole || whole - left > 1000)
                    {
                        return false;
                    }
                }
                return true;
            }

            /// The cast step k's packets show, as a word: `refused-<result>` for a cast the server refused (BAD_TARGETS by
            /// name), `cast-<spell>` for the spell of its SPELL_GO, `start-<spell>` for one that began and has no SPELL_GO, `none`.
            static std::string CastText(CastPath const& path)
            {
                if (path.failed)
                {
                    return std::string("refused-") + (path.result == int32(SPELL_FAILED_BAD_TARGETS) ? std::string("BAD_TARGETS") : CastResultName(path.result));
                }
                if (path.go)
                {
                    return "cast-" + U(path.go);
                }
                return path.start ? "start-" + U(path.start) : std::string("none");
            }

            /// The cooldown packets in step k's windows that name `spell` with `ms` milliseconds.
            uint32 CooldownsTold(uint32 k, uint32 spell, uint32 ms) const
            {
                Trace::Roles const& roles = m_rec.Roles();
                std::string const pair = U(spell) + ":" + U(ms);
                uint32 told = 0;
                std::vector<std::string> const windows = StepWindows(k);
                for (size_t w = 0; w < windows.size(); ++w)
                {
                    std::vector<Recorder::Seen const*> seen = m_rec.SeenIn(windows[w], SMSG_SPELL_COOLDOWN);
                    for (size_t i = 0; i < seen.size(); ++i)
                    {
                        std::string text;
                        if (seen[i]->payload.empty() ||
                            !Trace::DecodeSpellCooldown(&seen[i]->payload[0], seen[i]->payload.size(), roles, text))
                        {
                            continue;
                        }
                        size_t const at = text.find(pair);
                        if (at != std::string::npos && at > 0 && (text[at - 1] == '[' || text[at - 1] == ',') &&
                            at + pair.size() < text.size() && (text[at + pair.size()] == ',' || text[at + pair.size()] == ']'))
                        {
                            ++told;
                        }
                    }
                }
                return told;
            }

            /// The prints of every spell the two scenarios reach: Soul Swap, its buff and Exhale, the free window and the
            /// soul, the glyph, the five swappable spells, Shadow Mastery, Improved Life Tap, the crit aura and Hit Me.
            static std::vector<SpellPrint> SoulSwapPrints()
            {
                return {
                    // 86121: 26 fields, fnv 56fa9b36
                    { 86121, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1045220557 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 86211: 26 fields, fnv 4162da1a
                    { 86211, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 332 }, { "eff0.EffectBasePoints", 86213 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags2", 16777216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 86213: 26 fields, fnv 56fa9b36
                    { 86213, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1045220557 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 92794: 26 fields, fnv 2458ce43
                    { 92794, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 1176821040130 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 92795: 26 fields, fnv a5f07d8d
                    { 92795, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 1176821040130 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 56226: 26 fields, fnv 66046ce9
                    { 56226, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 15 }, { "eff0.EffectSpellClassMask.Flags", 256 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 172: 49 fields, fnv d737c349
                    { 172, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1043609944 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 980: 49 fields, fnv 1bdfccfd
                    { 980, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 7 }, { "eff0.EffectBonusCoefficient", 1035221336 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 603: 49 fields, fnv 410f86f8
                    { 603, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 15000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1063339950 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 27243: 49 fields, fnv 9711ed91
                    { 27243, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1050253722 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1043314665 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 30108: 49 fields, fnv b5d76f6a
                    { 30108, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 3 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectBasePoints", 110 }, { "eff1.EffectBonusCoefficient", 1045220557 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 87339: 26 fields, fnv d2f9b333
                    { 87339, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 32 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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
         * S1333 `warlock-soul-swap`: his Corruption, Bane of Agony and Unstable Affliction at Camel A, Soul Swap at A and an
         * Exhale at A and at B. Steps, each a wait whose act is named:
         *  1. at 0.3 s: Corruption at A;                                                                 the step lasts 2 s;
         *  2. at 2.3 s: Bane of Agony at A;                                                              the step lasts 2 s;
         *  3. at 4.3 s: Unstable Affliction at A (1.5 s);                                                the step lasts 2.5 s;
         *  4. at 6.8 s: what the three hold of A is read (the setup), then his click on Soul Swap at A, instant; read
         *     0.3 s after: his buff, the three on A, the soul in the step's packets, the hit's log;       the step lasts 2 s;
         *  5. at 8.8 s: his click at A again, at once: with the buff it is Exhale at the unit he swapped from; read 0.3 s
         *     after the cast's packets and his buff;                                                      the step lasts 2 s;
         *  6. at 10.8 s: his click at B: with the buff it is Exhale at B; read 0.3 s after: the buff, the free window,
         *     the three on B with their whole durations and times left, and the Exhale's hit in the step's packets,
         *     which land within the 3 s of the step;                                                      the step lasts 3 s;
         *  7. at 13.8 s: nothing done; read 0.3 s after: the three on A and on B, 1 s before the end.
         *
         * `soulswap=swap=<1 when he holds 86211>/<the three on A>/<1 when 92795 is among the step's casts>/<damage logs of
         * 86121>,same=<the cast of step 5>/<1 when he holds 86211>,exhale=<the cast of step 6>/<1 when he holds 92794>/<1
         * when he holds 86211>/<the three on B>/<their whole durations>/<1 when each is held for its whole duration less
         * the moments since the cast>/<damage logs of 86213>,end=<the three on A>/<the three on B>`, the three as digits
         * of Corruption, Bane of Agony, Unstable Affliction (1 held). OK at `swap=1/000/1/1,same=refused-BAD_TARGETS/1,
         * exhale=cast-86213/1/0/111/18000:24000:15000/1/1,end=000/111` (the text: the Soul Swap gives him the buff, its
         * hit has the Camel cast the soul at him and takes his three off the Camel; the Exhale at the unit he swapped from
         * is refused as a bad target and leaves the buff; the Exhale at B is cast, opens the two seconds of free casts, uses
         * the buff up and puts the three on B at their whole durations, 18 s, 24 s and 15 s, fresh and not what time A's
         * had left, whose hit follows; A keeps none). The master has no buff and no soul: the Soul Swap only deals its
         * damage, the three stay on A, and the clicks at A and at B are two more Soul Swaps (none refused, nothing
         * on B): `swap=0/111/0/1,same=cast-86121/0,exhale=cast-86121/0/0/000/-1:-1:-1/0/0,end=111/000` (BUG).
         */
        class WarlockSoulSwap : public WarlockSoulSwapScenario
        {
        public:
            WarlockSoulSwap() : WarlockSoulSwapScenario("warlock-soul-swap", 1333, "soulswap") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kCorruptionMs), Wait(kAgonyMs), Wait(kUnstableMs), Wait(kInhaleMs), Wait(kSameMs), Wait(kExhaleMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override { return SoulSwapPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    if (k == kInhaleStep || k == kSameStep || k == kExhaleStep)
                    {
                        KeepState(st, k, "read.", p);
                    }
                    else if (k == kEndStep)
                    {
                        KeepState(st, k, "end.", p);
                    }
                    return;
                }
                reads["ran"] = 1;
                Creature* const b = Get(st.targets[kCamelB]);
                if (k < kDotSteps)
                {
                    reads["cast"] = CastAt(p, DotSpellOf(k), camel, k);
                    m_rec.Note("he casts " + U(DotSpellOf(k)) + " at A: cast " + U(uint32(reads["cast"])));
                }
                else if (k == kInhaleStep)
                {
                    KeepState(st, k, "pre.", p);
                    reads["cast"] = ClickAt(p, camel, k);
                    m_rec.Note("he clicks Soul Swap at A: the packet names " + U(uint32(reads["cast"])));
                }
                else if (k == kSameStep)
                {
                    reads["cast"] = ClickAt(p, camel, k);
                    m_rec.Note("he clicks again at A, the unit he swapped from: the packet names " + U(uint32(reads["cast"])));
                }
                else if (k == kExhaleStep)
                {
                    reads["cast"] = ClickAt(p, b, k);
                    m_rec.Note("he clicks at B: the packet names " + U(uint32(reads["cast"])));
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps || st.seen.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                bool ran = true;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    ran = ran && Kept(st, k, "ran") == 1;
                }
                ran = ran && Kept(st, kCorruptionStep, "cast") == int64(kCorruption) && Kept(st, kAgonyStep, "cast") == int64(kAgony) &&
                      Kept(st, kUnstableStep, "cast") == int64(kUnstable) && Kept(st, kInhaleStep, "cast") == int64(kSoulSwap) &&
                      Kept(st, kSameStep, "cast") == int64(kSoulSwap) && Kept(st, kExhaleStep, "cast") == int64(kSoulSwap);

                // The setup: the three on A before the Soul Swap and none on B, no buff yet.
                bool const setup = Digits(st, kInhaleStep, "pre.", 'a') == "111" && Digits(st, kInhaleStep, "pre.", 'b') == "000" &&
                                   Kept(st, kInhaleStep, "pre.buff") == 0;

                CastPath const same = CastPathOf(kSameStep);
                CastPath const exhale = CastPathOf(kExhaleStep);
                int64 const soul = Triggered(st.seen[kInhaleStep], kSoul) ? 1 : 0;
                size_t const inhaleHits = HitAmounts(kInhaleStep, kSoulSwap).size();
                size_t const exhaleHits = HitAmounts(kExhaleStep, kExhale).size();
                std::string const inhaleA = Digits(st, kInhaleStep, "read.", 'a');
                std::string const exhaleB = Digits(st, kExhaleStep, "read.", 'b');
                bool const fresh = Fresh(st, kExhaleStep, "read.");

                bool const refused = same.failed == kExhale && same.result == int32(SPELL_FAILED_BAD_TARGETS) && !same.start && !same.go;
                bool const ok = ran && setup && Kept(st, kInhaleStep, "read.buff") == 1 && inhaleA == "000" && soul == 1 && inhaleHits == 1 &&
                                Kept(st, kInhaleStep, "read.cooldown") == 0 && refused && Kept(st, kSameStep, "read.buff") == 1 &&
                                exhale.start == kExhale && exhale.go == kExhale && Kept(st, kExhaleStep, "read.free") == 1 &&
                                Kept(st, kExhaleStep, "read.buff") == 0 && exhaleB == "111" && Wholes(st, kExhaleStep, "read.") == "18000:24000:15000" &&
                                fresh && exhaleHits >= 1 && Digits(st, kEndStep, "end.", 'a') == "000" && Digits(st, kEndStep, "end.", 'b') == "111";

                std::string const value = "soulswap=swap=" + std::to_string(Kept(st, kInhaleStep, "read.buff")) + "/" + inhaleA + "/" + std::to_string(soul) + "/" +
                                          std::to_string(inhaleHits) + ",same=" + CastText(same) + "/" + std::to_string(Kept(st, kSameStep, "read.buff")) +
                                          ",exhale=" + CastText(exhale) + "/" + std::to_string(Kept(st, kExhaleStep, "read.free")) + "/" +
                                          std::to_string(Kept(st, kExhaleStep, "read.buff")) + "/" + exhaleB + "/" + Wholes(st, kExhaleStep, "read.") + "/" +
                                          (fresh ? "1" : "0") + "/" + std::to_string(exhaleHits) + ",end=" + Digits(st, kEndStep, "end.", 'a') + "/" +
                                          Digits(st, kEndStep, "end.", 'b');
                std::string const detail =
                    "Soul Swap (" + U(kSoulSwap) + ") gives him its buff (" + U(kBuff) + "), has the target cast the soul (" + U(kSoul) + ") at him and takes his " +
                    "Corruption (" + U(kCorruption) + "), Bane of Agony (" + U(kAgony) + ") and Unstable Affliction (" + U(kUnstable) + ") off the target; the Exhale (" +
                    U(kExhale) + ") his click then casts is refused as a bad target at the unit he swapped from, and at another unit opens the two seconds of free casts (" +
                    U(kFreeWindow) + "), uses the buff up and puts the three on it at their whole durations, fresh, with its own hit; the 3.3.5 code has no such spell, " +
                    "so the click is another Soul Swap that leaves the three where they are";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kCorruptionMs = 2000;       ///< Corruption at 0.3 s, instant, the global cooldown of 1.5 s past
            static constexpr uint32 kAgonyMs = 2000;            ///< Bane of Agony at 2.3 s
            static constexpr uint32 kUnstableMs = 2500;         ///< Unstable Affliction at 4.3 s: 1.5 s and the landing, before 6.8 s
            static constexpr uint32 kInhaleMs = 2000;           ///< the Soul Swap at 6.8 s: instant; its global cooldown of 1 s past by 8.8 s
            static constexpr uint32 kSameMs = 2000;             ///< the refused click at 8.8 s starts none
            static constexpr uint32 kExhaleMs = 3000;           ///< the Exhale at 10.8 s: its flight of 0.5 s and a little over, landed by 13.8 s
            static constexpr uint32 kEndMs = 1000;
            static constexpr size_t kSteps = 7;
            static constexpr uint32 kCorruptionStep = 0;
            static constexpr uint32 kAgonyStep = 1;
            static constexpr uint32 kUnstableStep = 2;
            static constexpr uint32 kInhaleStep = 3;
            static constexpr uint32 kSameStep = 4;
            static constexpr uint32 kExhaleStep = 5;
            static constexpr uint32 kEndStep = 6;
        };

        /**
         * S1334 `warlock-soul-swap-glyph`: the same warlock and Camels with Glyph of Soul Swap (56226, put on him by call: a
         * setup line), his three at A, Soul Swap at A and an Exhale at B. Steps, each a wait whose act is named:
         *  1. at 0.3 s: Corruption at A;                                                                 the step lasts 2 s;
         *  2. at 2.3 s: Bane of Agony at A;                                                              the step lasts 2 s;
         *  3. at 4.3 s: Unstable Affliction at A (1.5 s);                                                the step lasts 2.5 s;
         *  4. at 6.8 s: what the three hold of A is read (the setup), then his click on Soul Swap at A; read 0.3 s after:
         *     his buff, the three on A, Soul Swap on cooldown for him (yes or no: the stored end is never printed), and the
         *     cooldown packets of the step that name 86121 and 30,000 ms;                                the step lasts 2 s;
         *  5. at 8.8 s: his click at B, while Soul Swap is on cooldown: the cast handler swaps it for Exhale, whose own
         *     spell has no cooldown; read 0.3 s after: the buff, the free window, the three on A and on B with B's whole
         *     durations and times left, and the Exhale's hit in the step's packets;                     the step lasts 3 s;
         *  6. at 11.8 s: nothing done; read 0.3 s after, 1 s before the end.
         *
         * `soulswapglyph=inhale=<1 when he holds 86211>/<the three on A>/<1 when Soul Swap is on cooldown for him>/<the
         * cooldown packets naming 86121 and 30000>,exhale=<the cast of step 5>/<1 when he holds 86211>/<1 when he holds
         * 92794>/<the three on A>/<the three on B>/<their whole durations>/<1 when each is held for its whole duration less
         * the moments since the cast>/<damage logs of 86213>`. OK at `inhale=1/111/1/1,exhale=cast-86213/0/1/111/111/
         * 18000:24000:15000/1/1` (the text: "leaves your damage-over-time spells behind on the target you Soul Swapped from,
         * but gives Soul Swap a 30 sec cooldown", its first effect 30; the Soul Swap still gives the buff, and the Exhale
         * puts a copy of the three on B). The master has neither the buff nor the cooldown, and the click at B is another
         * Soul Swap: `inhale=0/111/0/0,exhale=cast-86121/0/0/111/000/-1:-1:-1/0/0` (BUG).
         */
        class WarlockSoulSwapGlyph : public WarlockSoulSwapScenario
        {
        public:
            WarlockSoulSwapGlyph() : WarlockSoulSwapScenario("warlock-soul-swap-glyph", 1334, "soulswapglyph") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kCorruptionMs), Wait(kAgonyMs), Wait(kUnstableMs), Wait(kInhaleMs), Wait(kExhaleMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override { return SoulSwapPrints(); }

            void AfterStage(Player& p) override
            {
                WarlockSoulSwapScenario::AfterStage(p);
                PutAura(&p, kGlyph);
                m_rec.Note("Glyph of Soul Swap (" + U(kGlyph) + ") put on him by call: " + (p.HasAura(kGlyph) ? "held" : "not held"));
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
                    if (k == kInhaleStep || k == kExhaleStep)
                    {
                        KeepState(st, k, "read.", p);
                    }
                    else if (k == kEndStep)
                    {
                        KeepState(st, k, "end.", p);
                    }
                    if (k == kInhaleStep)
                    {
                        reads["told"] = int64(CooldownsTold(k, kSoulSwap, kGlyphCooldownMs));
                        m_rec.Note("cooldown packets of the step naming Soul Swap and " + U(kGlyphCooldownMs) + " ms: " + U(uint32(reads["told"])));
                    }
                    return;
                }
                reads["ran"] = 1;
                Creature* const b = Get(st.targets[kCamelB]);
                if (k < kDotSteps)
                {
                    reads["cast"] = CastAt(p, DotSpellOf(k), camel, k);
                    m_rec.Note("he casts " + U(DotSpellOf(k)) + " at A: cast " + U(uint32(reads["cast"])));
                }
                else if (k == kInhaleStep)
                {
                    KeepState(st, k, "pre.", p);
                    reads["glyph"] = Holds(p, kGlyph);
                    reads["cast"] = ClickAt(p, camel, k);
                    m_rec.Note("he clicks Soul Swap at A, with the glyph: the packet names " + U(uint32(reads["cast"])));
                }
                else if (k == kExhaleStep)
                {
                    reads["cast"] = ClickAt(p, b, k);
                    m_rec.Note("he clicks at B, Soul Swap on cooldown: the packet names " + U(uint32(reads["cast"])));
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps || st.seen.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                bool ran = true;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    ran = ran && Kept(st, k, "ran") == 1;
                }
                ran = ran && Kept(st, kCorruptionStep, "cast") == int64(kCorruption) && Kept(st, kAgonyStep, "cast") == int64(kAgony) &&
                      Kept(st, kUnstableStep, "cast") == int64(kUnstable) && Kept(st, kInhaleStep, "cast") == int64(kSoulSwap) &&
                      Kept(st, kExhaleStep, "cast") == int64(kSoulSwap);

                // The setup: the glyph held, the three on A before the Soul Swap and none on B, no buff and no cooldown yet.
                bool const setup = Kept(st, kInhaleStep, "glyph") == 1 && Digits(st, kInhaleStep, "pre.", 'a') == "111" &&
                                   Digits(st, kInhaleStep, "pre.", 'b') == "000" && Kept(st, kInhaleStep, "pre.buff") == 0 &&
                                   Kept(st, kInhaleStep, "pre.cooldown") == 0;

                CastPath const exhale = CastPathOf(kExhaleStep);
                size_t const exhaleHits = HitAmounts(kExhaleStep, kExhale).size();
                std::string const inhaleA = Digits(st, kInhaleStep, "read.", 'a');
                std::string const exhaleA = Digits(st, kExhaleStep, "read.", 'a');
                std::string const exhaleB = Digits(st, kExhaleStep, "read.", 'b');
                bool const fresh = Fresh(st, kExhaleStep, "read.");

                bool const ok = ran && setup && Kept(st, kInhaleStep, "read.buff") == 1 && inhaleA == "111" && Kept(st, kInhaleStep, "read.cooldown") == 1 &&
                                Kept(st, kInhaleStep, "told") == 1 && exhale.start == kExhale && exhale.go == kExhale &&
                                Kept(st, kExhaleStep, "read.buff") == 0 && Kept(st, kExhaleStep, "read.free") == 1 && exhaleA == "111" && exhaleB == "111" &&
                                Wholes(st, kExhaleStep, "read.") == "18000:24000:15000" && fresh && exhaleHits >= 1 &&
                                Digits(st, kEndStep, "end.", 'a') == "111" && Digits(st, kEndStep, "end.", 'b') == "111";

                std::string const value = "soulswapglyph=inhale=" + std::to_string(Kept(st, kInhaleStep, "read.buff")) + "/" + inhaleA + "/" +
                                          std::to_string(Kept(st, kInhaleStep, "read.cooldown")) + "/" + std::to_string(Kept(st, kInhaleStep, "told")) +
                                          ",exhale=" + CastText(exhale) + "/" + std::to_string(Kept(st, kExhaleStep, "read.buff")) + "/" +
                                          std::to_string(Kept(st, kExhaleStep, "read.free")) + "/" + exhaleA + "/" + exhaleB + "/" +
                                          Wholes(st, kExhaleStep, "read.") + "/" + (fresh ? "1" : "0") + "/" + std::to_string(exhaleHits);
                std::string const detail =
                    "with Glyph of Soul Swap (" + U(kGlyph) + ") the Soul Swap (" + U(kSoulSwap) + ") still gives him its buff (" + U(kBuff) + ") but leaves his Corruption (" +
                    U(kCorruption) + "), Bane of Agony (" + U(kAgony) + ") and Unstable Affliction (" + U(kUnstable) + ") on the target and gets the glyph's cooldown of " +
                    "30 s, which his client is told (the glyph's first effect, 30); the Exhale (" + U(kExhale) + ") his click then casts at another unit puts a copy of the " +
                    "three on it at their whole durations, the Soul Swap button being on cooldown and the Exhale spell not; the 3.3.5 code has no such spell, so the " +
                    "click is another Soul Swap, with no buff and no cooldown";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kCorruptionMs = 2000;       ///< Corruption at 0.3 s, instant, the global cooldown of 1.5 s past
            static constexpr uint32 kAgonyMs = 2000;            ///< Bane of Agony at 2.3 s
            static constexpr uint32 kUnstableMs = 2500;         ///< Unstable Affliction at 4.3 s: 1.5 s and the landing, before 6.8 s
            static constexpr uint32 kInhaleMs = 2000;           ///< the Soul Swap at 6.8 s: instant; its global cooldown of 1 s past by 8.8 s
            static constexpr uint32 kExhaleMs = 3000;           ///< the Exhale at 8.8 s: its flight of 0.5 s and a little over, landed by 11.8 s
            static constexpr uint32 kEndMs = 1000;
            static constexpr size_t kSteps = 6;
            static constexpr uint32 kCorruptionStep = 0;
            static constexpr uint32 kAgonyStep = 1;
            static constexpr uint32 kUnstableStep = 2;
            static constexpr uint32 kInhaleStep = 3;
            static constexpr uint32 kExhaleStep = 4;
            static constexpr uint32 kEndStep = 5;
        };
    }

    void RegisterWarlockSoulSwapScenarios(Runner& r)
    {
        r.Register(new WarlockSoulSwap());
        r.Register(new WarlockSoulSwapGlyph());
    }
}
