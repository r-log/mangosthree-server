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
#include "scenarios/warlock/WarlockScenarioHelpers.h"

#include <algorithm>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarlockFelArmor.cpp
 * @brief Fel Armor's scenario: Fel Armor (28176) healing the warlock for a share of the damage his single-target
 * spells and their ticks deal. Order 1309.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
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
    }

    void RegisterWarlockFelArmorScenarios(Runner& r)
    {
        r.Register(new WarlockFelArmor());
    }
}
