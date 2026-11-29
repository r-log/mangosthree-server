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
#include <cmath>
#include <cstdio>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarlockDemonAbilities.cpp
 * @brief The warlock's demon-ability scenarios, orders 1319 to 1321: the autocast a summoned demon starts with and the
 * Blood Pact and Fel Intelligence the Imp and the Felhunter cast on themselves, the Felhunter's Shadow Bite and Devour
 * Magic with Glyph of Felhunter, and the Voidwalker's Sacrifice and the Succubus' Seduction with Glyph of Seduction.
 * The file includes no class header and calls no leaf of the class files, so it builds on master too.
 */

namespace Harness
{
    namespace
    {
        /**
         * What the three scenarios share: a level 85 human warlock with no talents, and the reads of what a step's act
         * kept (Kept, Holds), of a demon's pet bar from the SMSG_PET_SPELLS the summon sent, and of the combat logs a
         * step's windows hold. The steps are waits whose acts are in ReadOwn, so that a step may last as long as its
         * casts need. No pet number and no guid is printed.
         */
        class WarlockDemonAbilitiesScenario : public StagedWarlockScenario
        {
        public:
            WarlockDemonAbilitiesScenario(char const* name, int order, char const* ownCategory)
                : StagedWarlockScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kPrecision = 13843;         ///< +6% spell hit, put on a unit by call so that no hit can miss

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return std::vector<std::pair<uint32, uint32> >();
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

            /// How many times `spell` is among the spells of step k's SPELL_GO packets that were not the step's own.
            static uint32 WentIn(St const& st, uint32 k, uint32 spell)
            {
                if (k >= st.seen.size())
                {
                    return 0;
                }
                std::vector<uint32> const& fired = st.seen[k].triggered;
                return uint32(std::count(fired.begin(), fired.end(), spell));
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

            /// A little-endian uint64 at `at` of `bytes`; 0 when they end first.
            static uint64 ReadU64(std::vector<uint8> const& bytes, size_t at)
            {
                uint64 value = 0;
                if (bytes.size() < at + 8)
                {
                    return 0;
                }
                for (size_t i = 0; i < 8; ++i)
                {
                    value |= uint64(bytes[at + i]) << (8 * i);
                }
                return value;
            }

            /// Where the spell count stands in an SMSG_PET_SPELLS payload: the pet's guid (8), its creature family (2), a
            /// word (4), its react state, command state and two more bytes (4) and the ten action-bar words (40) come
            /// first (Player::PetSpellInitialize's packet, Trace::DecodePetSpells); each spell then rides as a word of
            /// its id in the low 24 bits and its state byte above them.
            static constexpr size_t kSpellCountAt = 8 + 2 + 4 + 4 + 4 * 10;
            static constexpr int64 kNotListed = -1;
            static constexpr uint32 kAutocastOn = 0xC1;         ///< ACT_ENABLED: castable, autocast on
            static constexpr uint32 kAutocastOff = 0x81;        ///< ACT_DISABLED: castable, autocast off

            /// The spells of the last SMSG_PET_SPELLS about the unit of raw guid `unit` in step k's windows, each with the
            /// state byte that rides with it; empty when none came.
            std::map<uint32, uint32> PetBar(uint32 k, uint64 unit) const
            {
                std::map<uint32, uint32> bar;
                std::vector<std::string> const windows = StepWindows(k);
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    if (packets[i].opcode != SMSG_PET_SPELLS ||
                        std::find(windows.begin(), windows.end(), packets[i].window) == windows.end())
                    {
                        continue;
                    }
                    std::vector<uint8> const& payload = packets[i].payload;
                    if (!unit || payload.size() <= kSpellCountAt || ReadU64(payload, 0) != unit)
                    {
                        continue;
                    }
                    size_t const count = payload[kSpellCountAt];
                    if (payload.size() < kSpellCountAt + 1 + 4 * count)
                    {
                        continue;
                    }
                    std::map<uint32, uint32> now;
                    for (size_t s = 0; s < count; ++s)
                    {
                        size_t const at = kSpellCountAt + 1 + 4 * s;
                        uint32 const word = uint32(payload[at]) | (uint32(payload[at + 1]) << 8) | (uint32(payload[at + 2]) << 16) |
                                            (uint32(payload[at + 3]) << 24);
                        now[word & 0xFFFFFFu] = word >> 24;
                    }
                    bar = now;
                }
                return bar;
            }

            /// The state byte of `spell` in `bar`, kNotListed when the bar does not list it.
            static int64 StateOf(std::map<uint32, uint32> const& bar, uint32 spell)
            {
                std::map<uint32, uint32>::const_iterator i = bar.find(spell);
                return i == bar.end() ? kNotListed : int64(i->second);
            }

            /// A state byte as the record shows it: `on` for autocast on, `off` for off, `-` for a spell the bar does
            /// not list, `0x..` for any other byte.
            static std::string StateText(int64 state)
            {
                if (state == kNotListed)
                {
                    return "-";
                }
                if (state == int64(kAutocastOn))
                {
                    return "on";
                }
                if (state == int64(kAutocastOff))
                {
                    return "off";
                }
                char buf[16];
                snprintf(buf, sizeof(buf), "0x%02x", unsigned(state));
                return buf;
            }

            /// The damage logs of `spell` in step k's windows, in order, each as the damage log carries it.
            struct DamageLine
            {
                uint64 target;
                uint32 damage;
                uint32 absorb;
                uint32 resist;
                bool crit;

                /// What the hit came to before the target's absorb and resist took their parts.
                uint32 Whole() const { return damage + absorb + resist; }
            };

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

            /// The amounts of the heals of `spell` about the unit of raw guid `unit` in step k's windows, in order.
            std::vector<uint32> HealsOf(uint32 k, uint32 spell, uint64 unit) const
            {
                std::vector<uint32> amounts;
                std::vector<std::string> const windows = StepWindows(k);
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    Trace::SpellHealLog log;
                    if (packets[i].opcode == SMSG_SPELLHEALLOG && !packets[i].payload.empty() &&
                        std::find(windows.begin(), windows.end(), packets[i].window) != windows.end() &&
                        Trace::ReadSpellHealLog(&packets[i].payload[0], packets[i].payload.size(), log) && log.spell == spell &&
                        log.target == unit)
                    {
                        amounts.push_back(log.heal);
                    }
                }
                return amounts;
            }

            /// The raw guid of `unit`, 0 for none; read for a comparison, never printed.
            static uint64 RawOf(Unit const* unit)
            {
                return unit ? unit->GetObjectGuid().GetRawValue() : 0;
            }
        };

        /**
         * S1319 `warlock-pet-autocast`: the pet bar a demon starts with and what it casts out of combat. A level 85
         * human warlock with no talents and nothing learned, a Camel ten yards ahead that is never cast at, and three
         * demons made by their summon spells in turn (SummonDemon, the spell's own effect): the Felhunter, the Imp and
         * the Voidwalker, each with the warlock out of combat and nothing for it to attack for three seconds, then ended
         * (EndSummonedDemon, which takes the row the summon saved away again). Steps, each a wait whose act is named:
         *  1. at 0.3 s: nothing done; the step marks the setup;
         *  2. at 0.8 s: the Felhunter summoned; the step lasts 3.4 s;
         *  3. at 4.2 s: what the Felhunter holds and the warlock holds of Blood Pact and Fel Intelligence is read, the
         *     Felhunter ended, the Imp summoned; the step lasts 3.4 s;
         *  4. at 7.6 s: the same read for the Imp, the Imp ended, the Voidwalker summoned; the step lasts 3.4 s;
         *  5. at 11.0 s: the same read for the Voidwalker, the Voidwalker ended; the step lasts 0.5 s.
         * Each demon's bar is the last SMSG_PET_SPELLS about it in its step's windows, read as Player::PetSpellInitialize
         * writes it: the state byte that rides with each spell, 0xC1 for autocast on and 0x81 for off. The casts are the
         * SPELL_GO packets of the step's windows.
         *
         * `autocast`: `autocast=felhunter=<Shadow Bite 54049>/<Spell Lock 19647>/<Fel Intelligence 54424>/<Devour Magic
         * 19505>,casts=<54424>/<6307>,holds=<the Felhunter holds 54424>+<he holds 54424>,imp=<Blood Pact 6307>/<Firebolt
         * 3110>,casts=<6307>/<54424>,holds=<the Imp holds 6307>+<he holds 6307>,voidwalker=<Torment 3716>,casts=<54424>/
         * <6307>`, each state `on`, `off` or `-` for a spell the bar does not list, each cast a count of SPELL_GO packets
         * of that spell in the demon's step. OK when the Felhunter's Shadow Bite, Spell Lock and Fel Intelligence, the
         * Imp's Blood Pact and the Voidwalker's Torment are on, Devour Magic is off, Fel Intelligence is cast once in the
         * Felhunter's step and Blood Pact once in the Imp's and neither in the others, and both demons and the warlock
         * hold what was cast (the auras stand). The master has all five off and casts neither (BUG).
         */
        class WarlockPetAutocast : public WarlockDemonAbilitiesScenario
        {
        public:
            WarlockPetAutocast() : WarlockDemonAbilitiesScenario("warlock-pet-autocast", 1319, "autocast")
            {
                ForgetDemons();
            }

            void Prepare() override
            {
                ForgetDemons();
                WarlockDemonAbilitiesScenario::Prepare();
            }

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kSetupMs), Wait(kOutMs), Wait(kOutMs), Wait(kOutMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = {
                    // 6307: 26 fields, fnv f6757d9d
                    { 6307, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 29 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.EffectRadiusIndex_1", 12 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 54424: 49 fields, fnv 2e32a092
                    { 54424, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 35 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.EffectRadiusIndex_1", 12 }, { "eff0.EffectRealPointsPerLevel", 1008981770 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 65 }, { "eff1.EffectAura", 85 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 54049: 49 fields, fnv 74c2b6c5
                    { 54049, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 30 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
                    // 19647: 49 fields, fnv 25af76b6
                    { 19647, { { "eff0.present", 1 }, { "eff0.Effect", 68 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 26 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 9 }, { "eff1.EffectTriggerSpell", 24259 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 24259: 26 fields, fnv 96f1e367
                    { 24259, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 27 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 3716: 26 fields, fnv 3284c579
                    { 3716, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 19505: 49 fields, fnv 7a26a3d7
                    { 19505, { { "eff0.present", 1 }, { "eff0.Effect", 38 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 234 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 19658: 26 fields, fnv e1029b10
                    { 19658, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1050253722 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1082130432 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
                for (Demon demon : { DEMON_FELHUNTER, DEMON_IMP, DEMON_VOIDWALKER })
                {
                    AppendDemonPrints(prints, demon);
                }
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    if (k >= kFelhunterStep && k <= kVoidwalkerStep)
                    {
                        std::map<uint32, uint32> const bar = PetBar(k, m_demons[k - kFelhunterStep]);
                        for (uint32 spell : kBarSpells)
                        {
                            reads["bar" + U(spell)] = StateOf(bar, spell);
                        }
                        m_rec.Note("the bar of the last SMSG_PET_SPELLS about the demon: " + std::to_string(bar.size()) + " spells; Shadow Bite " +
                                   StateText(StateOf(bar, 54049)) + ", Spell Lock " + StateText(StateOf(bar, 19647)) + ", Fel Intelligence " +
                                   StateText(StateOf(bar, 54424)) + ", Devour Magic " + StateText(StateOf(bar, 19505)) + ", Blood Pact " +
                                   StateText(StateOf(bar, 6307)) + ", Firebolt " + StateText(StateOf(bar, 3110)) + ", Torment " +
                                   StateText(StateOf(bar, 3716)));
                    }
                    return;
                }
                reads["ran"] = 1;
                if (k == kSetupStep)
                {
                    m_rec.Note(std::string("he has ") + (p->GetPet() ? "a demon" : "no demon") + " and is out of combat: " +
                               (p->IsInCombat() ? "no" : "yes"));
                    return;
                }

                // Every step after the first demon's reads what the demon before it holds, and ends it.
                if (k > kFelhunterStep)
                {
                    Pet* before = p->GetPet();
                    reads["beforeEntry"] = before ? int64(before->GetEntry()) : 0;
                    reads["petBlood"] = Holds(before, kBloodPact);
                    reads["petFel"] = Holds(before, kFelIntelligence);
                    reads["ownerBlood"] = Holds(p, kBloodPact);
                    reads["ownerFel"] = Holds(p, kFelIntelligence);
                    m_rec.Note(std::string("the demon before: its Blood Pact ") + (reads["petBlood"] ? "held" : "not held") + ", its Fel Intelligence " +
                               (reads["petFel"] ? "held" : "not held") + "; the warlock's Blood Pact " + (reads["ownerBlood"] ? "held" : "not held") +
                               ", Fel Intelligence " + (reads["ownerFel"] ? "held" : "not held"));
                    EndSummonedDemon(p);
                }
                if (k <= kVoidwalkerStep)
                {
                    Demon const demon = kDemons[k - kFelhunterStep];
                    Pet* pet = SummonDemon(*p, demon);
                    m_demons[k - kFelhunterStep] = RawOf(pet);
                    reads["made"] = pet && pet->GetEntry() == DemonEntry(demon) ? 1 : 0;
                    m_rec.Note(std::string("the summon made ") + (reads["made"] ? "the demon" : "no such demon"));
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                bool made = true;
                for (uint32 k = kFelhunterStep; k <= kVoidwalkerStep; ++k)
                {
                    made = made && Kept(st, k, "made") == 1;
                }

                // The Felhunter's step is read at the Imp's act, the Imp's at the Voidwalker's, the Voidwalker's at the end.
                int64 const feltShadowBite = Kept(st, kFelhunterStep, "bar54049");
                int64 const feltSpellLock = Kept(st, kFelhunterStep, "bar19647");
                int64 const feltFel = Kept(st, kFelhunterStep, "bar54424");
                int64 const feltDevour = Kept(st, kFelhunterStep, "bar19505");
                int64 const impBlood = Kept(st, kImpStep, "bar6307");
                int64 const impFirebolt = Kept(st, kImpStep, "bar3110");
                int64 const voidTorment = Kept(st, kVoidwalkerStep, "bar3716");
                uint32 const feltFelCasts = WentIn(st, kFelhunterStep, kFelIntelligence);
                uint32 const feltBloodCasts = WentIn(st, kFelhunterStep, kBloodPact);
                uint32 const impBloodCasts = WentIn(st, kImpStep, kBloodPact);
                uint32 const impFelCasts = WentIn(st, kImpStep, kFelIntelligence);
                uint32 const voidFelCasts = WentIn(st, kVoidwalkerStep, kFelIntelligence);
                uint32 const voidBloodCasts = WentIn(st, kVoidwalkerStep, kBloodPact);
                bool const feltStands = Kept(st, kImpStep, "petFel") == 1 && Kept(st, kImpStep, "ownerFel") == 1;
                bool const impStands = Kept(st, kVoidwalkerStep, "petBlood") == 1 && Kept(st, kVoidwalkerStep, "ownerBlood") == 1;

                std::string const value =
                    std::string("autocast=felhunter=") + StateText(feltShadowBite) + "/" + StateText(feltSpellLock) + "/" + StateText(feltFel) + "/" +
                    StateText(feltDevour) + ",casts=" + U(feltFelCasts) + "/" + U(feltBloodCasts) + ",holds=" + std::to_string(Kept(st, kImpStep, "petFel")) +
                    "+" + std::to_string(Kept(st, kImpStep, "ownerFel")) + ",imp=" + StateText(impBlood) + "/" + StateText(impFirebolt) +
                    ",casts=" + U(impBloodCasts) + "/" + U(impFelCasts) + ",holds=" + std::to_string(Kept(st, kVoidwalkerStep, "petBlood")) + "+" +
                    std::to_string(Kept(st, kVoidwalkerStep, "ownerBlood")) + ",voidwalker=" + StateText(voidTorment) + ",casts=" + U(voidFelCasts) + "/" +
                    U(voidBloodCasts);
                bool const ok = made && feltShadowBite == int64(kAutocastOn) && feltSpellLock == int64(kAutocastOn) && feltFel == int64(kAutocastOn) &&
                                feltDevour == int64(kAutocastOff) && impBlood == int64(kAutocastOn) && voidTorment == int64(kAutocastOn) &&
                                feltFelCasts == 1 && feltBloodCasts == 0 && impBloodCasts == 1 && impFelCasts == 0 && voidFelCasts == 0 &&
                                voidBloodCasts == 0 && feltStands && impStands;
                std::string const detail =
                    "a new demon starts with Shadow Bite (54049), Spell Lock (19647), Torment (3716), Blood Pact (6307) and Fel Intelligence (54424) on "
                    "autocast and Devour Magic (19505) off (the pet bar's state bytes, 0xC1 and 0x81), and out of combat the Felhunter casts Fel "
                    "Intelligence once and the Imp Blood Pact once, on themselves, each aura standing on the demon and on the warlock; the Voidwalker "
                    "casts neither";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kBloodPact = 6307;
            static constexpr uint32 kFelIntelligence = 54424;

            static constexpr uint32 kSetupMs = 500;
            static constexpr uint32 kOutMs = 3400;
            static constexpr uint32 kEndMs = 500;

            static constexpr uint32 kSetupStep = 0;
            static constexpr uint32 kFelhunterStep = 1;
            static constexpr uint32 kImpStep = 2;
            static constexpr uint32 kVoidwalkerStep = 3;
            static constexpr size_t kSteps = 5;

            /// The demons in the order the steps summon them.
            static constexpr Demon kDemons[3] = { DEMON_FELHUNTER, DEMON_IMP, DEMON_VOIDWALKER };

            /// The spells whose state each bar read keeps: the five the autocast table names, Devour Magic and Firebolt.
            static constexpr uint32 kBarSpells[7] = { 54049, 19647, 54424, 19505, 6307, 3110, 3716 };

            void ForgetDemons()
            {
                m_demons[0] = m_demons[1] = m_demons[2] = 0;
            }

            uint64 m_demons[3];                 ///< the raw guids of the three demons, for comparing a packet's; never printed
        };

        /**
         * S1320 `warlock-felhunter`: Shadow Bite's rise with the warlock's damage over time effects on its target, and
         * Devour Magic's heal with and without Glyph of Felhunter. A level 85 human warlock with no talents, 3000 spell
         * power, Precision (13843, by call) and his spell crit taken to none by Increased Critical Spell (23434, at -100,
         * by call), a Felhunter built for him (417, by PetEntry, that learns its spells as a summoned one does) that
         * can not crit either (Denounce, 85509, aura 290 at -100, put on it by call for ten minutes) and has Precision,
         * and two Camels in a line ten yards ahead. Steps, each a wait whose act is named:
         *  1. at 0.3 s: nothing done; the step marks the setup (the Felhunter's numbers are read);
         *  2. at 0.8 s: the Felhunter set down 2 yards from the first Camel and Shadow Bite cast at it through the pet cast
         *     handler's calls (PetCastAsHandler); the step lasts 3.0 s;
         *  3. at 3.8 s: Corruption (172), Bane of Agony (980) and Immolate (348) put on the second Camel by call, with
         *     the warlock as their caster (PutAura), the Felhunter's cooldown of Shadow Bite taken off it by call (the
         *     cooldown store runs on time(NULL), which the harness does not advance), the Felhunter set down 2 yards from
         *     the second Camel and Shadow Bite cast at it; the step lasts 3.0 s;
         *  4. at 6.8 s: Power Word: Fortitude's aura (79104) put on the first Camel by call, the Felhunter and the
         *     warlock set to half of their health, the Felhunter's cooldowns of Devour Magic taken off it, the Felhunter
         *     set down 2 yards from the first Camel and Devour Magic (19505) cast at it; the step lasts 3.0 s;
         *  5. at 9.8 s: Glyph of Felhunter (56249) put on him by call, the same set-up and Devour Magic again; the step
         *     lasts 3.0 s;
         *  6. at 12.8 s: nothing done; the step marks the end.
         * A hit is read as the damage log of 54049 in its step's windows: what it came to before the target's absorb and
         * resist (the damage and what was absorbed and resisted). A heal is the SMSG_SPELLHEALLOG of 19658 about the
         * Felhunter or about him in its step's windows.
         *
         * `felhunter`: `felhunter=bite=<the clean hit>/<the hit at three effects>/<the second over the first in thousandths>,
         * effects=<the owner's holders of the three spells on the second Camel>,devour=<the heals of the Felhunter joined
         * by +>/<the heals of the warlock>/want <the amount wanted>,glyph=<the heals of the Felhunter>/<the heals of the
         * warlock>/want <the amount wanted>`, `none` for no heal. The amount wanted is the heal's own first effect at the
         * Felhunter's level (Unit::CalculateSpellDamage's scaling arm: the scaling row's coefficient times the class
         * scale of the level, cut to a whole number: 1283 at level 85) and the heal's coefficient (0.3, its first effect's
         * bonus coefficient, from the client's data) of the Felhunter's spell power (Unit::SpellBaseDamageBonusDone, half
         * the warlock's), the fraction cut off, read at the act. OK when the three effects were held, neither hit crit, the
         * ratio of the hits is between 1750 and 2050 thousandths (30 percent for each of the three effects on the whole
         * hit, 1900, and the hit's base roll, which ranges over a third of its value, moves it by a few percent: the
         * master's base-only rise gives about 1100), the Felhunter's heal is the amount wanted and none reaches the warlock
         * without the glyph, and with it each reaches one of the amount wanted. The master raises the base roll alone
         * (a ratio of about 1100), heals the Felhunter for the scaled value alone, 1283, and heals the warlock for nothing
         * (BUG).
         */
        class WarlockFelhunter : public WarlockDemonAbilitiesScenario
        {
        public:
            WarlockFelhunter() : WarlockDemonAbilitiesScenario("warlock-felhunter", 1320, "felhunter")
            {
                m_pet = 0;
            }

            void Prepare() override
            {
                m_pet = 0;
                WarlockDemonAbilitiesScenario::Prepare();
            }

        protected:
            uint32 PetEntry() const override { return kFelhunterEntry; }
            bool PetLearnsSpells() const override { return true; }
            int32 SpellPower() const override { return kSpellPower; }
            uint32 TargetCount() const override { return 2; }
            bool Heals() const override { return true; }

            void AfterStage(Player& p) override
            {
                PutAura(&p, kPrecision);
                int32 points = -kCritAuraPoints;
                p.CastCustomSpell(&p, kCritAura, &points, NULL, NULL, true);
                m_rec.Note("Precision (" + U(kPrecision) + ") put on him by call; his spell crit taken to none by " + U(kCritAura) + " at -100: " +
                           (p.HasAura(kCritAura) ? "held" : "not held"));
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kSetupMs), Wait(kStepMs), Wait(kStepMs), Wait(kStepMs), Wait(kStepMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = {
                    // 54049: 49 fields, fnv 74c2b6c5
                    { 54049, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 30 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
                    // 19505: 49 fields, fnv 7a26a3d7
                    { 19505, { { "eff0.present", 1 }, { "eff0.Effect", 38 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 234 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 19658: 26 fields, fnv e1029b10
                    { 19658, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1050253722 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1082130432 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 56249: 26 fields, fnv 8870891a
                    { 56249, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 18014398509481984 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 172: 49 fields, fnv d737c349
                    { 172, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1043609944 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 980: 49 fields, fnv 1bdfccfd
                    { 980, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 7 }, { "eff0.EffectBonusCoefficient", 1035221336 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 348: 72 fields, fnv 2c9c775e
                    { 348, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1046562734 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 3 }, { "eff2.EffectAuraPeriod", 3000 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectBonusCoefficient", 1043609944 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                    // 79104: 26 fields, fnv e5a877fb
                    { 79104, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 29 }, { "eff0.EffectBasePoints", 43 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 13843: 49 fields, fnv c66a1548
                    { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 23434: 26 fields, fnv 6bb46cc2
                    { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 85509: 26 fields, fnv bc976202
                    { 85509, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 290 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 8589934592 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
                AppendDemonPrints(prints, DEMON_FELHUNTER);
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || atRead)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["ran"] = 1;
                Pet* pet = p->GetPet();
                if (k == kSetupStep)
                {
                    reads["pet"] = pet ? 1 : 0;
                    if (!pet)
                    {
                        m_rec.Note("he has no Felhunter; nothing is cast");
                        return;
                    }
                    m_pet = RawOf(pet);
                    PutAura(pet, kPrecision);
                    PutReadyAura(pet, kDenounce, kTenMinutesMs, pet);
                    DemonRead const demon = ReadDemon(pet);
                    reads["known"] = pet->HasSpell(kShadowBite) && pet->HasSpell(kDevourMagic) ? 1 : 0;
                    reads["level"] = int64(pet->getLevel());
                    m_rec.Note(OwnerText(ReadOwner(*p)));
                    m_rec.Note(DemonText(demon));
                    m_rec.Note(std::string("the Felhunter knows Shadow Bite and Devour Magic: ") + (reads["known"] ? "yes" : "no") +
                               "; its Denounce (aura 290 at -100) " + (pet->HasAura(kDenounce) ? "held" : "not held") + "; its all-crit auras sum to " +
                               std::to_string(pet->GetTotalAuraModifier(SPELL_AURA_MOD_ALL_CRIT_CHANCE)));
                    return;
                }
                if (!pet)
                {
                    m_rec.Note("he has no Felhunter; nothing is cast");
                    return;
                }
                pet->SetPower(POWER_MANA, pet->GetMaxPower(POWER_MANA));
                if (k == kCleanStep)
                {
                    PlaceBeside(pet, camel);
                    reads["cast"] = int64(PetCastAsHandler(p, pet, kShadowBite, camel, uint8(k + 1)));
                    m_rec.Note("the Felhunter bites the first Camel: the pet cast handler answers " + std::to_string(reads["cast"]) + " (SPELL_CAST_OK, 255, is a cast made)");
                }
                else if (k == kBittenStep)
                {
                    Creature* second = Get(st.targets.size() > 1 ? st.targets[1] : ObjectGuid());
                    if (!second)
                    {
                        m_rec.Note("the second Camel did not spawn");
                        return;
                    }
                    for (uint32 spell : { kCorruption, kBaneOfAgony, kImmolate })
                    {
                        PutAura(second, spell, p);
                    }
                    reads["effects"] = EffectsOf(p, second);
                    pet->_AddCreatureSpellCooldown(kShadowBite, 0);
                    PlaceBeside(pet, second);
                    reads["cast"] = int64(PetCastAsHandler(p, pet, kShadowBite, second, uint8(k + 1)));
                    m_rec.Note("three effects of the warlock's put on the second Camel by call: " + std::to_string(reads["effects"]) + " held; the Felhunter bites it: " +
                               "the pet cast handler answers " + std::to_string(reads["cast"]));
                }
                else if (k == kDevourStep || k == kGlyphStep)
                {
                    if (k == kGlyphStep)
                    {
                        PutAura(p, kGlyphOfFelhunter);
                        reads["glyph"] = Holds(p, kGlyphOfFelhunter);
                    }
                    PutAura(camel, kBuff, camel);
                    reads["buff"] = Holds(camel, kBuff);
                    p->SetHealth(p->GetMaxHealth() / 2);
                    pet->SetHealth(pet->GetMaxHealth() / 2);
                    pet->_AddCreatureSpellCooldown(kDevourMagic, 0);
                    pet->_AddCreatureCategoryCooldown(kDevourMagicCategory, 0);
                    PlaceBeside(pet, camel);
                    int32 const spellPower = pet->SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_SHADOW);
                    reads["spellPower"] = spellPower;
                    reads["want"] = WantedHeal(pet, spellPower);
                    reads["cast"] = int64(PetCastAsHandler(p, pet, kDevourMagic, camel, uint8(k + 1)));
                    reads["buffAfter"] = Holds(camel, kBuff);
                    m_rec.Note("his health " + U(p->GetHealth()) + " of " + U(p->GetMaxHealth()) + " and the Felhunter's " + U(pet->GetHealth()) + " of " +
                               U(pet->GetMaxHealth()) + " set to half by call; the Camel's buff (" + U(kBuff) + ") put on by call: " + (reads["buff"] ? "held" : "not held") +
                               "; the Felhunter's spell power " + std::to_string(spellPower) + ", the heal wanted " + std::to_string(reads["want"]) +
                               "; Devour Magic: the pet cast handler answers " + std::to_string(reads["cast"]) + "; the Camel's buff after: " +
                               (reads["buffAfter"] ? "held" : "gone") + (k == kGlyphStep ? "; Glyph of Felhunter " + std::string(reads["glyph"] ? "held" : "not held") : std::string()));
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
                ran = ran && Kept(st, kSetupStep, "pet") == 1 && Kept(st, kSetupStep, "known") == 1 && Kept(st, kCleanStep, "cast") == int64(SPELL_CAST_OK) &&
                      Kept(st, kBittenStep, "cast") == int64(SPELL_CAST_OK) && Kept(st, kDevourStep, "cast") == int64(SPELL_CAST_OK) && Kept(st, kGlyphStep, "cast") == int64(SPELL_CAST_OK) &&
                      Kept(st, kDevourStep, "buff") == 1 && Kept(st, kGlyphStep, "buff") == 1 && Kept(st, kGlyphStep, "glyph") == 1;

                // Shadow Bite: one hit at each Camel, neither a crit, and the second over the first.
                std::vector<DamageLine> const clean = DamageLogs(kCleanStep, kShadowBite);
                std::vector<DamageLine> const bitten = DamageLogs(kBittenStep, kShadowBite);
                bool const hits = clean.size() == 1 && bitten.size() == 1 && !clean[0].crit && !bitten[0].crit && clean[0].Whole() > 0;
                int64 const ratio = hits ? int64(bitten[0].Whole()) * 1000 / int64(clean[0].Whole()) : 0;
                int64 const effects = Kept(st, kBittenStep, "effects");
                bool const bites = hits && effects == 3 && ratio >= kRatioLow && ratio <= kRatioHigh;

                // Devour Magic: the heal of the Felhunter alone, then the same heal at the warlock too.
                std::vector<uint32> const devourPet = HealsOf(kDevourStep, kHeal, m_pet);
                std::vector<uint32> const devourOwner = HealsOf(kDevourStep, kHeal, st.player.GetRawValue());
                std::vector<uint32> const glyphPet = HealsOf(kGlyphStep, kHeal, m_pet);
                std::vector<uint32> const glyphOwner = HealsOf(kGlyphStep, kHeal, st.player.GetRawValue());
                int64 const wantDevour = Kept(st, kDevourStep, "want");
                int64 const wantGlyph = Kept(st, kGlyphStep, "want");
                bool const devours = wantDevour > 0 && devourPet.size() == 1 && int64(devourPet[0]) == wantDevour && devourOwner.empty() &&
                                     Kept(st, kDevourStep, "buffAfter") == 0;
                bool const glyphs = wantGlyph > 0 && glyphPet.size() == 1 && int64(glyphPet[0]) == wantGlyph && glyphOwner.size() == 1 &&
                                    int64(glyphOwner[0]) == wantGlyph && Kept(st, kGlyphStep, "buffAfter") == 0;

                std::string const hit = clean.empty() ? std::string("none") : U(clean[0].Whole()) + (clean[0].crit ? "c" : "");
                std::string const hit3 = bitten.empty() ? std::string("none") : U(bitten[0].Whole()) + (bitten[0].crit ? "c" : "");
                std::string const value = "felhunter=bite=" + hit + "/" + hit3 + "/" + std::to_string(ratio) + ",effects=" + std::to_string(effects) +
                                          ",devour=" + Joined(devourPet) + "/" + Joined(devourOwner) + "/want " + std::to_string(wantDevour) + ",glyph=" +
                                          Joined(glyphPet) + "/" + Joined(glyphOwner) + "/want " + std::to_string(wantGlyph);
                bool const ok = ran && bites && devours && glyphs;
                std::string const detail =
                    "Shadow Bite (54049) takes 30 percent more of its whole hit for each of the warlock's damage over time effects on its target, so a "
                    "target with three takes about 1.9 of what a clean one takes (wanted " + std::to_string(kRatioLow) + " to " + std::to_string(kRatioHigh) +
                    " thousandths); Devour Magic (19505) heals the Felhunter through 19658 for the heal's own first effect at its level and the heal's "
                    "coefficient of the Felhunter's spell power, and with Glyph of Felhunter (56249) heals the warlock for the same amount";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kShadowBite = 54049;
            static constexpr uint32 kDevourMagic = 19505;
            static constexpr uint32 kDevourMagicCategory = 12;      ///< Devour Magic's category (its 15 s cooldown is the category's)
            static constexpr uint32 kHeal = 19658;
            static constexpr uint32 kGlyphOfFelhunter = 56249;
            static constexpr uint32 kCorruption = 172;
            static constexpr uint32 kBaneOfAgony = 980;
            static constexpr uint32 kImmolate = 348;
            static constexpr uint32 kBuff = 79104;                  ///< Power Word: Fortitude's aura, a magic buff to devour
            static constexpr uint32 kDenounce = 85509;              ///< aura 290 at -100: a creature that holds it causes no critical effect
            static constexpr int32 kTenMinutesMs = 600000;
            static constexpr int32 kSpellPower = 3000;
            static constexpr float kBiteYards = 2.0f;
            static constexpr int64 kRatioLow = 1750;
            static constexpr int64 kRatioHigh = 2050;

            static constexpr uint32 kSetupMs = 500;
            static constexpr uint32 kStepMs = 3000;
            static constexpr uint32 kEndMs = 500;

            static constexpr uint32 kSetupStep = 0;
            static constexpr uint32 kCleanStep = 1;
            static constexpr uint32 kBittenStep = 2;
            static constexpr uint32 kDevourStep = 3;
            static constexpr uint32 kGlyphStep = 4;
            static constexpr size_t kSteps = 6;

            /// The Felhunter set down kBiteYards yards west of `camel`, facing it, as 1309 sets it down for its bite.
            void PlaceBeside(Pet* pet, Creature* camel)
            {
                float const x = camel->Where().X() - kBiteYards;
                float const y = camel->Where().Y();
                pet->NearTeleportTo(x, y, Ground(x, y, camel->Where().Z()), 0.0f);
            }

            /// How many of Corruption, Bane of Agony and Immolate `second` holds of the warlock's.
            static int64 EffectsOf(Player* p, Creature* second)
            {
                int64 held = 0;
                for (uint32 spell : { kCorruption, kBaneOfAgony, kImmolate })
                {
                    held += second->GetSpellAuraHolder(spell, p->GetObjectGuid()) ? 1 : 0;
                }
                return held;
            }

            /// The heal the Felhunter's Devour Magic is wanted to give at its level and spell power `spellPower`: the heal's
            /// own first effect as Unit::CalculateSpellDamage's scaling arm reckons it with no variance (the scaling row's
            /// coefficient times the class scale of the level, cut to a whole number; the row holds no cast time and no
            /// nerf factor) and the heal's bonus coefficient of the spell power, the fraction cut off; typed here so the
            /// file builds on master too. 0 when the client's data lacks a row.
            static int64 WantedHeal(Pet* pet, int32 spellPower)
            {
                SpellEntry const* heal = sSpellStore.LookupEntry(kHeal);
                SpellScalingEntry const* scaling = heal ? heal->GetSpellScaling() : NULL;
                SpellEffectEntry const* effect = heal ? heal->GetSpellEffect(EFFECT_INDEX_0) : NULL;
                if (!scaling || !effect || !scaling->IsScalableEffect(EFFECT_INDEX_0))
                {
                    return 0;
                }
                uint32 const row = (int32(scaling->Class) == -1 ? uint32(MAX_CLASSES - 1) : uint32(scaling->Class - 1)) * GT_MAX_LEVEL + pet->getLevel() - 1;
                GtSpellScalingEntry const* scale = sGtSpellScalingStore.LookupEntry(row);
                if (!scale)
                {
                    return 0;
                }
                int32 const base = int32(scaling->Coefficient[EFFECT_INDEX_0] * scale->value);
                int32 const share = spellPower > 0 ? int32(float(spellPower) * effect->EffectBonusCoefficient) : 0;
                return int64(base) + int64(share);
            }

            uint64 m_pet;                       ///< the Felhunter's raw guid, for comparing a heal's; never printed
        };

        /**
         * S1321 `warlock-voidwalker-succubus`: the Voidwalker's Sacrifice and the Succubus' Seduction with Glyph of
         * Seduction. A level 85 human warlock with no talents, Corruption (172) learned, Precision (13843, by call) and
         * free-for-all PvP, a Camel that is never cast at, and a level 85 human player eight yards ahead and eight to the
         * side, his enemy by free-for-all PvP (a humanoid, which Seduction asks for). The demons are made by their summon
         * spells (SummonDemon) and ended (EndSummonedDemon). Steps, each a wait whose act is named:
         *  1. at 0.3 s: nothing done; the step marks the setup;
         *  2. at 0.8 s: the Voidwalker summoned; the step lasts 1.5 s;
         *  3. at 2.3 s: the Voidwalker's health set to its maximum by call and Sacrifice (7812) cast through the pet cast
         *     handler's calls (PetCastAsHandler); its health, its base health, what the cast's cost is wanted at (the
         *     spell's cost, 25 percent of the Voidwalker's base health) and the shield on him are read at once, the
         *     cast being instant; the step lasts 1.5 s;
         *  4. at 3.8 s: the Voidwalker ended, the Succubus summoned; the step lasts 1.5 s;
         *  5. at 5.3 s: Glyph of Seduction (56250) put on him by call, Corruption cast at the player, the Succubus set
         *     facing the player and Seduction (6358) cast at him through the pet cast handler's calls, a cast of 1.7 s;
         *     the step lasts 2.5 s;
         *  6. at 7.8 s: what the player holds of Corruption, Seduction and periodic damage is read, the Succubus ended;
         *     the step lasts 0.5 s.
         *
         * `voidwalker-succubus`: `voidwalker-succubus=sacrifice=<the health the Voidwalker lost>/<wanted>,shield=<1 when
         * he holds 7812>,seduction=<1 when the player holds 6358>,corruption=<1 when the player held it before Seduction
         * landed>/<1 when he holds it after>,periodic=<the player's periodic damage auras after>`. OK when the Voidwalker
         * lost the 25 percent of its base health, he holds the shield, the player holds Seduction, held Corruption before
         * and holds it no more, and holds no periodic damage aura. The master takes the cost the same (a health power
         * cost of 25 percent of the base health, which the cast takes as any power cost) and keeps the player's
         * Corruption (BUG).
         */
        class WarlockVoidwalkerSuccubus : public WarlockDemonAbilitiesScenario
        {
        public:
            WarlockVoidwalkerSuccubus() : WarlockDemonAbilitiesScenario("warlock-voidwalker-succubus", 1321, "voidwalker-succubus")
            {
                m_hostile = ObjectGuid();
            }

            void Prepare() override
            {
                m_hostile = ObjectGuid();
                WarlockDemonAbilitiesScenario::Prepare();
            }

        protected:
            std::vector<uint32> Spells() const override { return { kCorruption }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kSetupMs), Wait(kSettleMs), Wait(kSettleMs), Wait(kSettleMs), Wait(kSeduceMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = {
                    // 7812: 49 fields, fnv 062a7b27
                    { 7812, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 305 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 27 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 6358: 26 fields, fnv 67da24d9
                    { 6358, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 56250: 26 fields, fnv 7fd15ef1
                    { 56250, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 1152921504606846976 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 172: 49 fields, fnv d737c349
                    { 172, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1043609944 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 13843: 49 fields, fnv c66a1548
                    { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                };
                for (Demon demon : { DEMON_VOIDWALKER, DEMON_SUCCUBUS })
                {
                    AppendDemonPrints(prints, demon);
                }
                return prints;
            }

            void AfterStage(Player& p) override
            {
                PutAura(&p, kPrecision);
                float const x = P0.x + kHostileYards;
                float const y = P0.y + kHostileYards;
                Player* hostile = SpawnPlayer(x, y, Ground(x, y, P0.z), 0.0f);
                if (!hostile)
                {
                    m_rec.Note("the hostile player did not spawn");
                    return;
                }
                StagePlan plan;
                plan.level = 85;
                bool const staged = StagePlayer(*hostile, plan);
                p.SetFFAPvP(true);
                hostile->SetFFAPvP(true);
                m_hostile = hostile->GetObjectGuid();
                m_rec.Note("Precision (" + U(kPrecision) + ") put on him by call; the hostile player: level " + U(hostile->getLevel()) + (staged ? ", staged" : ", not staged") +
                           "; his enemy: " + (p.IsHostileTo(hostile) ? "yes" : "no"));
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps || atRead)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["ran"] = 1;
                Player* hostile = sPlayerRegistry.Find(m_hostile);
                if (k == kSetupStep)
                {
                    reads["hostile"] = hostile ? 1 : 0;
                    return;
                }
                if (k == kVoidwalkerStep)
                {
                    Pet* pet = SummonDemon(*p, DEMON_VOIDWALKER);
                    reads["made"] = pet && pet->GetEntry() == kVoidwalkerEntry ? 1 : 0;
                    m_rec.Note(std::string("the summon made ") + (reads["made"] ? "the Voidwalker" : "no such demon"));
                }
                else if (k == kSacrificeStep)
                {
                    Pet* pet = p->GetPet();
                    if (!pet)
                    {
                        m_rec.Note("he has no Voidwalker; nothing is cast");
                        return;
                    }
                    pet->SetHealth(pet->GetMaxHealth());
                    uint32 const create = pet->GetCreateHealth();
                    uint32 const before = pet->GetHealth();
                    SpellEntry const* info = sSpellStore.LookupEntry(kSacrifice);
                    uint32 const percent = info ? info->GetManaCostPercentage() : 0;
                    reads["cast"] = int64(PetCastAsHandler(p, pet, kSacrifice, NULL, uint8(k + 1)));
                    uint32 const after = pet->GetHealth();
                    reads["lost"] = int64(before) - int64(after);
                    reads["wanted"] = int64(create) * int64(percent) / 100;
                    reads["shield"] = Holds(p, kSacrifice);
                    Aura const* shield = p->GetAura(kSacrifice, EFFECT_INDEX_0);
                    reads["shieldAmount"] = shield ? int64(shield->GetModifier()->m_amount) : 0;
                    m_rec.Note("the Voidwalker's base health " + U(create) + ", its health " + U(before) + " before Sacrifice and " + U(after) +
                               " after; the cost the spell names, " + U(percent) + " percent of the base health, is " + std::to_string(reads["wanted"]) +
                               "; the pet cast handler answers " + std::to_string(reads["cast"]) + " (SPELL_CAST_OK, 255, is a cast made); his shield " +
                               (reads["shield"] ? "held" : "not held") + ", absorbing " + std::to_string(reads["shieldAmount"]));
                }
                else if (k == kSuccubusStep)
                {
                    EndSummonedDemon(p);
                    Pet* pet = SummonDemon(*p, DEMON_SUCCUBUS);
                    reads["made"] = pet && pet->GetEntry() == kSuccubusEntry ? 1 : 0;
                    m_rec.Note(std::string("the Voidwalker ended; the summon made ") + (reads["made"] ? "the Succubus" : "no such demon"));
                }
                else if (k == kSeduceStep)
                {
                    Pet* pet = p->GetPet();
                    if (!pet || !hostile)
                    {
                        m_rec.Note("he has no Succubus or the player is gone; nothing is cast");
                        return;
                    }
                    PutAura(p, kGlyphOfSeduction);
                    reads["glyph"] = Holds(p, kGlyphOfSeduction);
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    reads["corruptionCast"] = int64(CastAsHandler(p, kCorruption, hostile, uint8(k + 1)));
                    reads["corruptionBefore"] = hostile->GetSpellAuraHolder(kCorruption, p->GetObjectGuid()) ? 1 : 0;
                    float const dx = hostile->Where().X() - pet->Where().X();
                    float const dy = hostile->Where().Y() - pet->Where().Y();
                    pet->NearTeleportTo(pet->Where().X(), pet->Where().Y(), pet->Where().Z(), std::atan2(dy, dx));
                    pet->SetPower(POWER_MANA, pet->GetMaxPower(POWER_MANA));
                    PutAura(pet, kPrecision);
                    reads["cast"] = int64(PetCastAsHandler(p, pet, kSeduction, hostile, uint8(k + 2)));
                    m_rec.Note("Glyph of Seduction (" + U(kGlyphOfSeduction) + ") put on him by call: " + (reads["glyph"] ? "held" : "not held") + "; his Corruption at the player: " +
                               std::to_string(reads["corruptionCast"]) + ", held " + std::to_string(reads["corruptionBefore"]) + "; Seduction: the pet cast handler answers " +
                               std::to_string(reads["cast"]) + " (SPELL_CAST_OK, 255, is a cast made)");
                }
                else if (k == kEndStep)
                {
                    if (!hostile)
                    {
                        m_rec.Note("the player is gone");
                        return;
                    }
                    reads["seduced"] = Holds(hostile, kSeduction);
                    reads["corruptionAfter"] = hostile->GetSpellAuraHolder(kCorruption, p->GetObjectGuid()) ? 1 : 0;
                    reads["periodic"] = int64(hostile->GetAurasByType(SPELL_AURA_PERIODIC_DAMAGE).size());
                    m_rec.Note(std::string("the player holds Seduction: ") + (reads["seduced"] ? "yes" : "no") + "; his Corruption: " +
                               (reads["corruptionAfter"] ? "held" : "gone") + "; periodic damage auras " + std::to_string(reads["periodic"]));
                    EndSummonedDemon(p);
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
                ran = ran && Kept(st, kSetupStep, "hostile") == 1 && Kept(st, kVoidwalkerStep, "made") == 1 && Kept(st, kSuccubusStep, "made") == 1 &&
                      Kept(st, kSacrificeStep, "cast") == int64(SPELL_CAST_OK) && Kept(st, kSeduceStep, "cast") == int64(SPELL_CAST_OK) && Kept(st, kSeduceStep, "glyph") == 1 &&
                      Kept(st, kSeduceStep, "corruptionCast") == int64(kCorruption);
                int64 const lost = Kept(st, kSacrificeStep, "lost");
                int64 const wanted = Kept(st, kSacrificeStep, "wanted");
                int64 const shield = Kept(st, kSacrificeStep, "shield");
                int64 const seduced = Kept(st, kEndStep, "seduced");
                int64 const before = Kept(st, kSeduceStep, "corruptionBefore");
                int64 const after = Kept(st, kEndStep, "corruptionAfter");
                int64 const periodic = Kept(st, kEndStep, "periodic");
                std::string const value = "voidwalker-succubus=sacrifice=" + std::to_string(lost) + "/" + std::to_string(wanted) + ",shield=" + std::to_string(shield) +
                                          ",seduction=" + std::to_string(seduced) + ",corruption=" + std::to_string(before) + "/" + std::to_string(after) +
                                          ",periodic=" + std::to_string(periodic);
                bool const ok = ran && wanted > 0 && lost == wanted && shield == 1 && seduced == 1 && before == 1 && after == 0 && periodic == 0;
                std::string const detail =
                    "Sacrifice (7812) costs the Voidwalker 25 percent of its base health, the spell's own cost, and gives the warlock a shield; with "
                    "Glyph of Seduction (56250) the Succubus' Seduction (6358) takes the target's damage over time away when it lands, so the "
                    "target holds Seduction and no Corruption";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kCorruption = 172;
            static constexpr uint32 kSacrifice = 7812;
            static constexpr uint32 kSeduction = 6358;
            static constexpr uint32 kGlyphOfSeduction = 56250;
            static constexpr float kHostileYards = 8.0f;

            static constexpr uint32 kSetupMs = 500;
            static constexpr uint32 kSettleMs = 1500;
            static constexpr uint32 kSeduceMs = 2500;
            static constexpr uint32 kEndMs = 500;

            static constexpr uint32 kSetupStep = 0;
            static constexpr uint32 kVoidwalkerStep = 1;
            static constexpr uint32 kSacrificeStep = 2;
            static constexpr uint32 kSuccubusStep = 3;
            static constexpr uint32 kSeduceStep = 4;
            static constexpr uint32 kEndStep = 5;
            static constexpr size_t kSteps = 6;

            ObjectGuid m_hostile;               ///< the hostile player's guid; never printed
        };
    }

    void RegisterWarlockDemonAbilitiesScenarios(Runner& r)
    {
        r.Register(new WarlockPetAutocast());
        r.Register(new WarlockFelhunter());
        r.Register(new WarlockVoidwalkerSuccubus());
    }
}
