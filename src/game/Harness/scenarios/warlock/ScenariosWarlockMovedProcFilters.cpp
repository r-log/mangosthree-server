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
#include "entities/creature/Pet.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarlockMovedProcFilters.cpp
 * @brief The proofs of the proc filters that moved out of the engine's warlock arm to the rows of the Voidwalker's Consume
 * Shadows and of Decimation. Order 1368.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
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

    void RegisterWarlockMovedProcFiltersScenarios(Runner& r)
    {
        r.Register(new WarlockMovedProcFilters());
    }
}
