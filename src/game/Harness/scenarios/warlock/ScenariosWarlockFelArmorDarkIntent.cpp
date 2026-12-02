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
#include "Group.h"

#include <algorithm>
#include <cstdio>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarlockFelArmorDarkIntent.cpp
 * @brief The warlock's Fel Armor and Dark Intent scenarios, orders 1309 and 1310: the heal Fel Armor gives for the
 * damage of his single-target spells, and the link Dark Intent makes between him and his target, with the stacks a
 * critical periodic tick of either side gives the other.
 */

namespace Harness
{
    namespace
    {
        /**
         * What the two scenarios share: a level 85 human warlock with no talents, his Felhunter (built by PetEntry, as
         * the base builds a pet), the Camel ten yards ahead, Precision (13843, put on him by call, so that no hit can
         * miss), and the reads of the combat logs a step's windows hold. Each scenario's steps are waits whose acts are
         * in ReadOwn, as the Soulburn scenarios' are, so that a step may last as long as its ticks need.
         */
        class WarlockFelArmorDarkIntentScenario : public StagedWarlockScenario
        {
        public:
            WarlockFelArmorDarkIntentScenario(char const* name, int order, char const* ownCategory)
                : StagedWarlockScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kPrecision = 13843;         ///< +6% spell hit, put on him by call so that a hit cannot miss
            static constexpr uint32 kShadowBolt = 686;
            static constexpr uint32 kCorruption = 172;

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return std::vector<std::pair<uint32, uint32> >();
            }

            uint32 PetEntry() const override { return kFelhunterEntry; }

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

            /// One line of a damage log: its amount (after the absorb and the resist, as the hit's procs see it) and
            /// whether it was a critical hit.
            struct DamageLine
            {
                uint32 damage;
                bool crit;
            };

            /// The damage logs of `spell`, by whoever dealt it, in step k's windows, in order.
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
                        lines.push_back({ log.damage, (log.hitInfo & 0x2) != 0 });
                    }
                }
                return lines;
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

            /// 1 when `unit` holds `spell`, else 0.
            static int64 Holds(Unit const* unit, uint32 spell)
            {
                return unit && unit->HasAura(spell) ? 1 : 0;
            }
        };

        /**
         * S1309 `warlock-fel-armor`: Fel Armor (28176) heals him for 3 percent of the damage his single-target spells and
         * their ticks deal (the aura's second effect, 3: "healed for $s2% of any single-target spell damage you deal"),
         * through the heal 96379, and for nothing an area spell, a tick that deals nothing or his demon deals. A level 85
         * human warlock with no talents and Fel Armor cast at himself, triggered, his health set to half by call before
         * each step, Precision (13843, by call) and his spell crit taken to none by Increased Critical Spell (23434, at
         * -100, by call), so that each hit is a plain one; his Felhunter at his side and the Camel ten yards ahead.
         * His Shadow Bolt, Corruption and Rain of Fire are learned; the Felhunter learns Shadow Bite (54049) when it has
         * not. His mana is set to its maximum before each cast, which is the cast handler's (CastAsHandler). Steps,
         * each a wait whose act is named:
         *  1. at 0.3 s: Shadow Bolt (686) at the Camel, a cast of 1.7 s; the step lasts 4.0 s;
         *  2. at 4.3 s: Corruption (172), whose ticks come every 3 s; the step lasts 8.5 s, so that two ticks fall in it;
         *  3. at 12.8 s: Corruption taken off the Camel by call (a third tick would fall in the next step), then Rain of
         *     Fire (5740) at the Camel's place, a channel of 8 s with a tick of 42223 every 2 s (a channel is cast at the
         *     next update, so its ticks are read at the end of the step, which lasts 10.0 s);
         *  4. at 22.8 s: the Felhunter set down 2 yards from the Camel (Shadow Bite reaches 5), Precision put on it by
         *     call, and Shadow Bite (54049) cast at the Camel through the pet cast handler's calls (PetCastAsHandler);
         *     the step lasts 3.0 s;
         *  5. at 25.8 s: nothing done; the step marks the end.
         * Each heal is the SMSG_SPELLHEALLOG of 96379 about him in its step's windows; each damage amount is that of the
         * damage log (the hit) or of the periodic log (the tick) of its spell, which are the amounts the procs see.
         *
         * `felarmor`: `felarmor=bolt=<the hit>/<the heal>,corruption=<its ticks joined by +>/<their heals joined by
         * +>,rain=<the logs of 42223>/<the heals>,bite=<the logs of 54049>/<the heals>`, `none` for no heal, `1` or more
         * for the number of logs of Rain of Fire and Shadow Bite, which the scenario shows happened. OK when each heal is
         * the hit's or the tick's amount x 3 / 100, the fraction cut off, the Corruption heals come one for each tick
         * (two ticks or more), and Rain of Fire and Shadow Bite hit (one log or more) and heal nothing. The master has no
         * heal: `bolt=<hit>/none,...` (BUG).
         */
        class WarlockFelArmor : public WarlockFelArmorDarkIntentScenario
        {
        public:
            WarlockFelArmor() : WarlockFelArmorDarkIntentScenario("warlock-fel-armor", 1309, "felarmor") {}

        protected:
            std::vector<uint32> Spells() const override { return { kShadowBolt, kCorruption, kRainOfFire }; }
            bool Heals() const override { return true; }

            void AfterStage(Player& p) override
            {
                PutAura(&p, kPrecision);
                int32 points = -kCritAuraPoints;
                p.CastCustomSpell(&p, kCritAura, &points, NULL, NULL, true);
                p.CastSpell(&p, kFelArmor, true);
                p.SetHealth(p.GetMaxHealth() / 2);
                m_rec.Note("Precision (" + U(kPrecision) + ") put on him by call; his spell crit taken to none by " + U(kCritAura) +
                           " at -100: " + (p.HasAura(kCritAura) ? "held" : "not held") + "; Fel Armor (" + U(kFelArmor) + "): " +
                           (p.HasAura(kFelArmor) ? "held" : "not held") + "; his health " + U(p.GetHealth()) + " of " +
                           U(p.GetMaxHealth()) + " set by call");
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kBoltMs), Wait(kCorruptionMs), Wait(kRainMs), Wait(kBiteMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = {
                    // 28176: 72 fields, fnv 19479195
                    { 28176, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 13 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 4295491592 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 332 }, { "eff2.EffectBasePoints", 6112 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags2", 2147483648 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                    // 96379: 26 fields, fnv 9f4b84ba
                    { 96379, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 686: 26 fields, fnv 6ec63164
                    { 686, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1061226021 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 172: 49 fields, fnv d737c349
                    { 172, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1043609944 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 5740: 49 fields, fnv 612fa75b
                    { 5740, { { "eff0.present", 1 }, { "eff0.Effect", 27 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1050119504 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.ImplicitTarget_0", 28 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 23 }, { "eff1.EffectAuraPeriod", 2000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 42223 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 42223: 26 fields, fnv dca791c5
                    { 42223, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1047770694 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.ImplicitTarget_0", 76 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 54049: 49 fields, fnv 74c2b6c5
                    { 54049, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 30 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
                    // 13843: 49 fields, fnv c66a1548
                    { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 23434: 26 fields, fnv 6bb46cc2
                    { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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
                p->SetHealth(p->GetMaxHealth() / 2);
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                reads["ran"] = 1;
                if (k == kBoltStep)
                {
                    reads["cast"] = int64(CastAsHandler(p, kShadowBolt, camel, uint8(k + 1)));
                    m_rec.Note("he casts Shadow Bolt: cast " + U(uint32(reads["cast"])) + ", his health " + U(p->GetHealth()));
                }
                else if (k == kCorruptionStep)
                {
                    reads["cast"] = int64(CastAsHandler(p, kCorruption, camel, uint8(k + 1)));
                    m_rec.Note("he casts Corruption: cast " + U(uint32(reads["cast"])) + ", his health " + U(p->GetHealth()));
                }
                else if (k == kRainStep)
                {
                    camel->RemoveAurasDueToSpell(kCorruption);
                    reads["held"] = Holds(camel, kCorruption);
                    CastAtPoint(p, kRainOfFire, camel->Where().X(), camel->Where().Y(), camel->Where().Z(), uint8(k + 1));
                    m_rec.Note("Corruption on the Camel after its removal by call: " + std::string(reads["held"] ? "held" : "gone"));
                }
                else if (k == kBiteStep)
                {
                    Pet* pet = p->GetPet();
                    reads["pet"] = pet ? 1 : 0;
                    if (!pet)
                    {
                        m_rec.Note("he has no Felhunter; nothing is cast");
                        return;
                    }
                    if (!pet->HasSpell(kShadowBite))
                    {
                        pet->learnSpell(kShadowBite);
                    }
                    reads["known"] = pet->HasSpell(kShadowBite) ? 1 : 0;
                    float const x = camel->Where().X() - kBiteYards;
                    pet->NearTeleportTo(x, camel->Where().Y(), Ground(x, camel->Where().Y(), camel->Where().Z()),
                                        pet->Where().Facing());
                    pet->SetPower(POWER_MANA, pet->GetMaxPower(POWER_MANA));
                    PutAura(pet, kPrecision);
                    reads["cast"] = int64(PetCastAsHandler(p, pet, kShadowBite, camel, uint8(k + 1)));
                    m_rec.Note("the Felhunter " + std::string(reads["known"] ? "knows" : "does not know") + " Shadow Bite; the pet cast handler answers " +
                               std::to_string(reads["cast"]) + " (0 is a cast made)");
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                bool const ran = Kept(st, kBoltStep, "ran") == 1 && Kept(st, kCorruptionStep, "ran") == 1 &&
                                 Kept(st, kRainStep, "ran") == 1 && Kept(st, kBiteStep, "ran") == 1;

                // Shadow Bolt: one hit, the heal 3 percent of it.
                std::vector<DamageLine> const bolt = DamageLogs(kBoltStep, kShadowBolt);
                std::vector<uint32> const boltHeals = HealAmounts(kBoltStep);
                bool ok = ran && bolt.size() == 1 && !bolt[0].crit && boltHeals.size() == 1 && boltHeals[0] == bolt[0].damage * 3 / 100;

                // Corruption: a heal for each tick, 3 percent of it.
                std::vector<uint32> const ticks = TickAmounts(kCorruptionStep, kCorruption);
                std::vector<uint32> const tickHeals = HealAmounts(kCorruptionStep);
                bool ticksHeal = ticks.size() >= 2 && tickHeals.size() == ticks.size();
                for (size_t i = 0; ticksHeal && i < ticks.size(); ++i)
                {
                    ticksHeal = tickHeals[i] == ticks[i] * 3 / 100;
                }
                ok = ok && ticksHeal;

                // Rain of Fire and Shadow Bite: they hit, and nothing heals him.
                std::vector<DamageLine> const rain = DamageLogs(kRainStep, kRainOfFireHit);
                std::vector<uint32> const rainHeals = HealAmounts(kRainStep);
                std::vector<DamageLine> const bite = DamageLogs(kBiteStep, kShadowBite);
                std::vector<uint32> const biteHeals = HealAmounts(kBiteStep);
                ok = ok && !rain.empty() && rainHeals.empty() && !bite.empty() && biteHeals.empty();

                std::string const hit = bolt.empty() ? std::string("none") : U(bolt[0].damage) + (bolt[0].crit ? "c" : "");
                std::string const value = "felarmor=bolt=" + hit + "/" + Joined(boltHeals) + ",corruption=" + Joined(ticks) + "/" +
                                          Joined(tickHeals) + ",rain=" + U(uint32(rain.size())) + "/" + Joined(rainHeals) + ",bite=" +
                                          U(uint32(bite.size())) + "/" + Joined(biteHeals);
                std::string const detail =
                    "Fel Armor (" + U(kFelArmor) + ") heals him through " + U(kFelArmorHeal) + " for 3 percent, the fraction cut off, of the "
                    "Shadow Bolt hit and of each Corruption tick, and for nothing of Rain of Fire's ticks (an area spell, " + U(kRainOfFireHit) +
                    ") or of his Felhunter's Shadow Bite (its own hit); wanted bolt=<hit>/<hit x 3 / 100>, corruption=<ticks>/<each x 3 / 100>, "
                    "rain=<1 or more>/none, bite=<1 or more>/none";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kFelArmor = 28176;
            static constexpr uint32 kFelArmorHeal = 96379;
            static constexpr uint32 kRainOfFire = 5740;
            static constexpr uint32 kRainOfFireHit = 42223;
            static constexpr uint32 kShadowBite = 54049;
            static constexpr float kBiteYards = 2.0f;

            static constexpr uint32 kBoltMs = 4000;
            static constexpr uint32 kCorruptionMs = 8500;
            static constexpr uint32 kRainMs = 10000;
            static constexpr uint32 kBiteMs = 3000;
            static constexpr uint32 kEndMs = 1000;

            static constexpr size_t kSteps = 5;
            static constexpr uint32 kBoltStep = 0;
            static constexpr uint32 kCorruptionStep = 1;
            static constexpr uint32 kRainStep = 2;
            static constexpr uint32 kBiteStep = 3;

            /// The amounts of the heals of 96379 about him in step k's windows, in order.
            std::vector<uint32> HealAmounts(uint32 k) const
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
                        log.spell == kFelArmorHeal && log.target == m_rec.Roles().self)
                    {
                        amounts.push_back(log.heal);
                    }
                }
                return amounts;
            }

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
         * S1310 `warlock-dark-intent`: Dark Intent (80398) links him and the target he casts it at: it puts 85767 (3
         * percent haste, cast by him) on the target and, for the retail 4.3.4 sniff (build 15595, 2012-05-28, packets
         * 19886 to 19889), 85768 on him with the target as its caster; a critical periodic tick of the target's gives him
         * the variant of Dark Intent of his class (94310, 3 percent) and a critical periodic tick of his gives the target
         * that of the target's class (85759 for a mage, 1 percent: "the target gains 1%"), each for 7 s, up to 3 stacks;
         * a direct critical hit gives nothing, nor does anything to a demon. A level 85 human warlock with no talents,
         * Precision (13843, by call), his Felhunter at his side, a level 85 human mage, the friend, 4 yards to his side
         * and in his group (linked to an in-memory Group by Player::SetGroup), and the Camel ten yards ahead. Dark Intent
         * and Shadow Bolt (686) are learned; his mana is set to its maximum before each cast. A critical tick is made
         * the way the engine makes the proc call of one (Unit::ProcDamageAndSpell with the flags of a periodic tick that
         * crit) at the Camel, of the friend's by the mage's Ignite (12654) and of his by his Corruption (172). Steps, each
         * a wait whose act is named:
         *  1. at 0.3 s: Dark Intent at the friend;
         *  2. at 1.5 s: a critical tick of the friend's;
         *  3. at 2.7 s: a critical tick of his;
         *  4. at 3.9 s: Increased Critical Spell (23434) put on him at +100 by call, then Shadow Bolt at the Camel, which
         *     crits (read at the next step);
         *  5. at 7.5 s: what his 94310 and the friend's 85759 hold, read; then three more critical ticks of the friend's;
         *  6. at 9.0 s: Dark Intent at his Felhunter, then a critical tick of his;
         *  7. at 10.2 s: the end; he and the friend leave the group.
         *
         * `darkintent`: `darkintent=link=<1 when the friend holds 85767 from him>/<1 when he holds 85768 from the
         * friend>,friendTick=<his 94310's stacks>x<its first effect>%/<its full duration in ms>ms,warlockTick=<the
         * friend's 85759's stacks>x<its first effect>%+<its second>%/<its full duration in ms>ms,bolt=<1 when the Shadow
         * Bolt crit>/<his 94310's stacks>/<the friend's 85759's stacks>,three=<his 94310's stacks after the three
         * ticks>,pet=<1 when the Felhunter holds 85767 from him>/<1 when he holds 85768 from the Felhunter>/<1 when the
         * friend still holds 85767>/<1 when he still holds 85768 from the friend>/<the variants the Felhunter holds>`.
         * OK at `link=1/1,friendTick=1x3%/7000ms,warlockTick=1x1%+1%/7000ms,bolt=1/1/1,three=3,pet=1/1/0/0/0`. The master
         * puts 85767 on the friend, no 85768 on him and no variant: `link=1/0,friendTick=0x0%/0ms,warlockTick=0x0%+0%/0ms,
         * bolt=1/0/0,three=0,pet=1/0/0/0/0` (BUG).
         */
        class WarlockDarkIntent : public WarlockFelArmorDarkIntentScenario
        {
        public:
            WarlockDarkIntent() : WarlockFelArmorDarkIntentScenario("warlock-dark-intent", 1310, "darkintent") {}

        protected:
            std::vector<uint32> Spells() const override { return { kDarkIntent, kShadowBolt }; }

            void AfterStage(Player& p) override
            {
                PutAura(&p, kPrecision);
                m_friend = ObjectGuid();
                m_group.reset(new Group());
                p.SetGroup(m_group.get(), 0);
                float const y = P0.y + kFriendSide;
                if (Player* friendPlayer = SpawnPlayer(P0.x, y, Ground(P0.x, y, P0.z), PlayerFacing(), CLASS_MAGE))
                {
                    m_friend = friendPlayer->GetObjectGuid();
                    friendPlayer->SetLevel(kFriendLevel);
                    friendPlayer->InitStatsForLevel(true);
                    friendPlayer->SetGroup(m_group.get(), 0);
                }
                m_rec.Note("Precision (" + U(kPrecision) + ") put on him by call; the friend, a level " + U(kFriendLevel) + " mage, " +
                           (m_friend ? "spawned" : "was not spawned") + " in his group");
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kLinkMs), Wait(kTickMs), Wait(kTickMs), Wait(kBoltMs), Wait(kThreeMs), Wait(kPetMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = {
                    // 80398: 26 fields, fnv 24b4cca3
                    { 80398, { { "eff0.present", 1 }, { "eff0.Effect", 64 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 85767 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 85767: 26 fields, fnv 2405d0eb
                    { 85767, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 193 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 22 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 85768: 26 fields, fnv 4bb3d815
                    { 85768, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 193 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 22 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 94310: 49 fields, fnv 42b58cc6
                    { 94310, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 22 }, { "eff0.EffectSpellClassMask.Flags", 1176837833758 }, { "eff0.EffectSpellClassMask.Flags2", 2 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 64 }, { "eff1.ImplicitTarget_0", 25 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 85759: 49 fields, fnv 38558024
                    { 85759, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 22 }, { "eff0.EffectSpellClassMask.Flags", 580542277877764 }, { "eff0.EffectSpellClassMask.Flags2", 4096 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 128 }, { "eff1.ImplicitTarget_0", 25 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 12654: 49 fields, fnv ac3e5e56
                    { 12654, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 172: 49 fields, fnv d737c349
                    { 172, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1043609944 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 686: 26 fields, fnv 6ec63164
                    { 686, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1061226021 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 13843: 49 fields, fnv c66a1548
                    { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 23434: 26 fields, fnv 6bb46cc2
                    { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
                AppendDemonPrints(prints, DEMON_FELHUNTER);
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                Player* friendPlayer = m_friend ? sPlayerRegistry.Find(m_friend) : NULL;
                Pet* pet = p->GetPet();
                if (atRead)
                {
                    if (k != kBoltStep)
                    {
                        ReadState(reads, p, friendPlayer, pet);
                    }
                    if (k == kEndStep)
                    {
                        LeaveTheGroup(p, friendPlayer);
                    }
                    return;
                }
                reads["ran"] = 1;
                if (!friendPlayer || !pet)
                {
                    m_rec.Note(std::string(friendPlayer ? "he has no Felhunter" : "the friend was not spawned") + "; nothing is done");
                    return;
                }
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                if (k == kLinkStep)
                {
                    reads["cast"] = int64(CastAsHandler(p, kDarkIntent, friendPlayer, uint8(k + 1)));
                    m_rec.Note("he casts Dark Intent at the friend: cast " + U(uint32(reads["cast"])));
                }
                else if (k == kFriendStep)
                {
                    CriticalTick(friendPlayer, camel, kIgnite);
                }
                else if (k == kWarlockStep)
                {
                    CriticalTick(p, camel, kCorruption);
                }
                else if (k == kBoltStep)
                {
                    p->RemoveAurasDueToSpell(kCritAura);
                    int32 points = kCritAuraPoints;
                    p->CastCustomSpell(p, kCritAura, &points, NULL, NULL, true);
                    reads["cast"] = int64(CastAsHandler(p, kShadowBolt, camel, uint8(k + 1)));
                    m_rec.Note("his spell crit raised by " + U(kCritAura) + " at +100 by call; he casts Shadow Bolt: cast " +
                               U(uint32(reads["cast"])));
                }
                else if (k == kThreeStep)
                {
                    ReadState(st.seen[kBoltStep].reads, p, friendPlayer, pet);
                    for (uint32 i = 0; i < kThreeTicks; ++i)
                    {
                        CriticalTick(friendPlayer, camel, kIgnite);
                    }
                }
                else if (k == kPetStep)
                {
                    reads["cast"] = int64(CastAsHandler(p, kDarkIntent, pet, uint8(k + 1)));
                    m_rec.Note("he casts Dark Intent at his Felhunter: cast " + U(uint32(reads["cast"])));
                    CriticalTick(p, camel, kCorruption);
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                int64 const link0 = Kept(st, kLinkStep, "fLink");
                int64 const link1 = Kept(st, kLinkStep, "wLinkF");
                int64 const friendStacks = Kept(st, kFriendStep, "w94310");
                int64 const friendAmount = Kept(st, kFriendStep, "w94310a");
                int64 const friendMs = Kept(st, kFriendStep, "w94310ms");
                int64 const warlockStacks = Kept(st, kWarlockStep, "f85759");
                int64 const warlockA0 = Kept(st, kWarlockStep, "f85759a");
                int64 const warlockA1 = Kept(st, kWarlockStep, "f85759b");
                int64 const warlockMs = Kept(st, kWarlockStep, "f85759ms");
                std::vector<DamageLine> const bolt = DamageLogs(kBoltStep, kShadowBolt);
                int64 const boltCrit = !bolt.empty() && bolt[0].crit ? 1 : 0;
                int64 const afterBoltW = Kept(st, kBoltStep, "w94310");
                int64 const afterBoltF = Kept(st, kBoltStep, "f85759");
                int64 const three = Kept(st, kThreeStep, "w94310");
                int64 const petLink = Kept(st, kPetStep, "petLink");
                int64 const petWarlock = Kept(st, kPetStep, "wLinkPet");
                int64 const friendStill = Kept(st, kPetStep, "fLink");
                int64 const warlockStill = Kept(st, kPetStep, "wLinkF");
                int64 const variants = Kept(st, kEndStep, "petVariants");
                int64 const variantsAtTick = Kept(st, kPetStep, "petVariants");

                std::string const value =
                    "darkintent=link=" + std::to_string(link0) + "/" + std::to_string(link1) + ",friendTick=" +
                    std::to_string(friendStacks) + "x" + std::to_string(friendAmount) + "%/" + std::to_string(friendMs) + "ms,warlockTick=" +
                    std::to_string(warlockStacks) + "x" + std::to_string(warlockA0) + "%+" + std::to_string(warlockA1) + "%/" +
                    std::to_string(warlockMs) + "ms,bolt=" + std::to_string(boltCrit) + "/" + std::to_string(afterBoltW) + "/" +
                    std::to_string(afterBoltF) + ",three=" + std::to_string(three) + ",pet=" + std::to_string(petLink) + "/" +
                    std::to_string(petWarlock) + "/" + std::to_string(friendStill) + "/" + std::to_string(warlockStill) + "/" +
                    std::to_string(variants);
                bool const ok = link0 == 1 && link1 == 1 && friendStacks == 1 && friendAmount == 3 && friendMs == 7000 &&
                                warlockStacks == 1 && warlockA0 == 1 && warlockA1 == 1 && warlockMs == 7000 && boltCrit == 1 &&
                                afterBoltW == 1 && afterBoltF == 1 && three == 3 && petLink == 1 && petWarlock == 1 &&
                                friendStill == 0 && warlockStill == 0 && variants == 0 && variantsAtTick == 0;
                std::string const detail =
                    "Dark Intent (" + U(kDarkIntent) + ") puts " + U(kTargetLink) + " on the friend and " + U(kWarlockLink) +
                    " on him with the friend as its caster; the friend's critical tick gives him " + U(kWarlockVariant) + " at 3 percent for 7 s, "
                    "his own gives the friend " + U(kMageVariant) + " at 1 percent for 7 s; the Shadow Bolt's critical hit gives nothing, "
                    "three more ticks of the friend's take " + U(kWarlockVariant) + " to 3 stacks, and Dark Intent at the Felhunter moves the "
                    "link to it: " + U(kTargetLink) + " on the Felhunter, " + U(kWarlockLink) + " on him from it, none left of the friend's, "
                    "and no variant on the Felhunter";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kDarkIntent = 80398;
            static constexpr uint32 kTargetLink = 85767;
            static constexpr uint32 kWarlockLink = 85768;
            static constexpr uint32 kWarlockVariant = 94310;
            static constexpr uint32 kMageVariant = 85759;
            static constexpr uint32 kIgnite = 12654;
            static constexpr uint32 kFriendLevel = 85;
            static constexpr float kFriendSide = 4.0f;
            static constexpr uint32 kTickDamage = 500;
            static constexpr uint32 kThreeTicks = 3;

            /// The ten variants of Dark Intent, by the class families of the client's data.
            static constexpr uint32 kVariants[10] = { 85759, 94310, 94311, 94312, 94313, 94318, 94319, 94320, 94323, 94324 };

            static constexpr uint32 kLinkMs = 1200;
            static constexpr uint32 kTickMs = 1200;
            static constexpr uint32 kBoltMs = 3600;
            static constexpr uint32 kThreeMs = 1500;
            static constexpr uint32 kPetMs = 1200;
            static constexpr uint32 kEndMs = 1000;

            static constexpr size_t kSteps = 7;
            static constexpr uint32 kLinkStep = 0;
            static constexpr uint32 kFriendStep = 1;
            static constexpr uint32 kWarlockStep = 2;
            static constexpr uint32 kBoltStep = 3;
            static constexpr uint32 kThreeStep = 4;
            static constexpr uint32 kPetStep = 5;
            static constexpr uint32 kEndStep = 6;

            /// A critical periodic tick of `unit` at the Camel, as the engine makes the proc call of a damage tick that crit
            /// (the flags PeriodicTick sends: the attacker's periodic, the victim's taken periodic and any damage, the
            /// critical hit), of `spell`'s.
            void CriticalTick(Unit* unit, Creature* camel, uint32 spell)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                unit->ProcDamageAndSpell(camel, PROC_FLAG_ON_DO_PERIODIC, PROC_FLAG_ON_TAKE_PERIODIC | PROC_FLAG_TAKEN_ANY_DAMAGE,
                                         PROC_EX_CRITICAL_HIT, kTickDamage, BASE_ATTACK, info);
                m_rec.Note("a critical tick of " + U(spell) + " of " + std::string(unit->GetTypeId() == TYPEID_PLAYER && unit->getClass() == CLASS_MAGE ? "the friend's" : "his") +
                           " at the Camel, as the proc call makes it");
            }

            /// 1 when `unit` holds `spell` cast by `caster`, else 0.
            static int64 HoldsFrom(Unit const* unit, uint32 spell, Unit const* caster)
            {
                if (!unit || !caster)
                {
                    return 0;
                }
                return unit->GetSpellAuraHolder(spell, caster->GetObjectGuid()) ? 1 : 0;
            }

            /// What `unit` holds of `spell`, kept under `name`: its stacks (0 when none), the amounts of its first and
            /// second effects and its full duration in milliseconds.
            static void ReadHolder(std::map<std::string, int64>& reads, std::string const& name, Unit const* unit, uint32 spell)
            {
                SpellAuraHolder const* holder = unit ? unit->GetSpellAuraHolder(spell) : NULL;
                Aura const* first = holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
                Aura const* second = holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_1) : NULL;
                reads[name] = holder ? int64(holder->GetStackAmount()) : 0;
                reads[name + "a"] = first ? int64(first->GetModifier()->m_amount) : 0;
                reads[name + "b"] = second ? int64(second->GetModifier()->m_amount) : 0;
                reads[name + "ms"] = holder ? int64(holder->GetAuraMaxDuration()) : 0;
            }

            /// The link and the variants as they stand, kept for the step.
            void ReadState(std::map<std::string, int64>& reads, Player* p, Player* friendPlayer, Pet* pet)
            {
                reads["fLink"] = HoldsFrom(friendPlayer, kTargetLink, p);
                reads["wLinkF"] = HoldsFrom(p, kWarlockLink, friendPlayer);
                reads["wLinkPet"] = HoldsFrom(p, kWarlockLink, pet);
                reads["petLink"] = HoldsFrom(pet, kTargetLink, p);
                ReadHolder(reads, "w94310", p, kWarlockVariant);
                ReadHolder(reads, "f85759", friendPlayer, kMageVariant);
                int64 held = 0;
                for (uint32 variant : kVariants)
                {
                    held += Holds(pet, variant);
                }
                reads["petVariants"] = held;
                m_rec.Note("the friend holds 85767 from him: " + std::to_string(reads["fLink"]) + "; he holds 85768 from the friend: " +
                           std::to_string(reads["wLinkF"]) + ", from the Felhunter: " + std::to_string(reads["wLinkPet"]) +
                           "; the Felhunter holds 85767 from him: " + std::to_string(reads["petLink"]) + " and " + std::to_string(held) +
                           " variants; his 94310: " + std::to_string(reads["w94310"]) + " stack(s), " + std::to_string(reads["w94310ms"]) +
                           " ms; the friend's 85759: " + std::to_string(reads["f85759"]) + " stack(s), " + std::to_string(reads["f85759ms"]) + " ms");
            }

            /// He and the friend leave the group, which is deleted.
            void LeaveTheGroup(Player* p, Player* friendPlayer)
            {
                if (!m_group)
                {
                    return;
                }
                if (p->GetGroup() == m_group.get())
                {
                    p->SetGroup(NULL);
                }
                if (friendPlayer && friendPlayer->GetGroup() == m_group.get())
                {
                    friendPlayer->SetGroup(NULL);
                }
                m_group.reset();
                m_rec.Note("he and the friend left the group");
            }

            ObjectGuid m_friend;
            std::unique_ptr<Group> m_group;     ///< the group he and the friend are linked to; never stored
        };
    }

    void RegisterWarlockFelArmorDarkIntentScenarios(Runner& r)
    {
        r.Register(new WarlockFelArmor());
        r.Register(new WarlockDarkIntent());
    }
}
