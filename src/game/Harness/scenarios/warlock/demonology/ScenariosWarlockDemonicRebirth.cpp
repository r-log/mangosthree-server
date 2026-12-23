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
#include "entities/player/pets/PlayerPetCache.h"
#include "Harness/scenarios/warlock/WarlockScenarioHelpers.h"
#include "entities/creature/Pet.h"
#include "entities/unit/CharmInfo.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarlockDemonicRebirth.cpp
 * @brief Demonic Rebirth's scenario: its second rank (88447) for a warlock whose Imp is lost. Order 1354.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1354 `warlock-demonic-rebirth`: Demonic Rebirth's second rank (88447, put on him by call as the passive aura of
         * its rank spell; its first effect is the 100 percent) for a level 85 human warlock whose Imp, made by his
         * Summon Imp (688, the spell's own effect: a triggered cast at himself), the Camel strikes dead. A summoned demon
         * that dies leaves a row of `character_pet` as it is unsummoned; the scenario takes it away again (Pet::DeleteFromDB,
         * the owner's cached rows with it) so that the run leaves none, and so that his next summon makes a new demon
         * instead of loading that one. Steps, each a wait whose act is named:
         *  1. at 0.3 s: Summon Imp, triggered; the demon's created-by spell is read;
         *  2. at 1.5 s: the Camel deals the Imp all its health as plain damage; the row it left is deleted;
         *  3. at 2.7 s, 1.2 s after the death, Demonic Rebirth's buff (88448) and marker (89140) are read: whether he
         *     holds each, the buff's amount, charges and full duration, the marker's full duration;
         *  4. at 3.3 s: his Summon Imp as the client casts it (the cast handler's calls: CastAsHandler), his mana at its
         *     maximum first; right after the cast call whether he still holds the buff; the step lasts 6.6 s, which a
         *     cast of 6 s fits;
         *  5. at 9.9 s: the Imp that cast made is struck dead as the first was, and its row deleted;
         *  6. at 11.1 s: whether he holds the buff and the marker again.
         * The cast time is the one SMSG_SPELL_START tells in step 4.
         *
         * `rebirth`: `rebirth=made=<the created-by spell of the first Imp>,death=<1 when he held the buff>x<its
         * amount>/<its charges>/<its full duration in ms>ms,marker=<1 when he held 89140>/<its full duration in ms>ms,
         * summon=<the cast time SMSG_SPELL_START told in step 4>/<1 when he held the buff right after the cast
         * call>,again=<1 when he held the buff>/<1 when he held the marker after the second Imp died>`. OK at
         * `made=688,death=1x-100/1/10000ms,marker=1/120000ms,summon=0/0,again=0/1`: the Imp's death gives the buff 88448
         * with the rank's 100 percent cut (the first rank's own value is 50, the talent's own 50 and 100), one charge, 10
         * s, and the marker 89140, 120 s; his next Summon Imp is cut by the whole 6,000 ms (an instant cast: the base
         * cast time of 688 less 100 percent) and the cast took the buff's one charge; the second Imp's death, the
         * marker held, gives no buff. The master gives neither aura and casts the summon in 6,000 ms: `made=688,
         * death=0x0/0/0ms,marker=0/0ms,summon=6000/0,again=0/0` (BUG).
         */
        class WarlockDemonicRebirth : public WarlockSoulstoneRebirthScenario
        {
        public:
            WarlockDemonicRebirth() : WarlockSoulstoneRebirthScenario("warlock-demonic-rebirth", 1354, "rebirth") {}

        protected:
            std::vector<uint32> Spells() const override { return { kSummonImp }; }

            void AfterStage(Player& p) override
            {
                WarlockSoulstoneRebirthScenario::AfterStage(p);
                PutAura(&p, kRebirthRank2);
                m_rec.Note("Demonic Rebirth rank 2 (" + U(kRebirthRank2) + ") put on him by call: " + (p.Auras().HasAura(kRebirthRank2) ? "held" : "not held"));
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kStrikeAtMs - kSummonAtMs), Wait(kReadAtMs - kStrikeAtMs), Wait(kCastAtMs - kReadAtMs),
                         Wait(kSecondAtMs - kCastAtMs), Wait(kAgainAtMs - kSecondAtMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = StagingPrints();
                std::vector<SpellPrint> const more = Pick({ kSummonImp, kRebirthRank2, kRebirthBuff, kRebirthMarker });
                prints.insert(prints.end(), more.begin(), more.end());
                AppendDemonPrints(prints, DEMON_IMP);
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
                    if (k == kEnd)
                    {
                        EndSummonedDemon(p);
                    }
                    return;
                }
                reads["ran"] = 1;
                if (k == kSummon)
                {
                    Pet* imp = SummonDemon(*p, DEMON_IMP);
                    reads["made"] = imp ? int64(imp->GetUInt32Value(UNIT_CREATED_BY_SPELL)) : 0;
                    m_rec.Note(std::string("his Summon Imp, triggered: ") + (imp ? "an Imp made by spell " + U(uint32(reads["made"])) : std::string("no demon")));
                }
                else if (k == kStrike || k == kSecondStrike)
                {
                    StrikeHisDemon(p, camel);
                }
                else if (k == kRead || k == kEnd)
                {
                    ReadAuras(reads, p);
                }
                else if (k == kCast)
                {
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    reads["cast"] = int64(CastAsHandler(p, kSummonImp, p, uint8(k + 1)));
                    reads["buffAfter"] = Holds(p, kRebirthBuff);
                    m_rec.Note("his Summon Imp: cast " + U(uint32(reads["cast"])) + "; he holds the buff right after the cast call: " +
                               std::to_string(reads["buffAfter"]));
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
                ran = ran && Kept(st, kSummon, "made") == int64(kSummonImp) && Kept(st, kCast, "cast") == int64(kSummonImp);
                CastPath const path = CastPathOf(kCast);
                int64 const buff = Kept(st, kRead, "buff");
                int64 const marker = Kept(st, kRead, "marker");
                uint32 const wantedCast = kSummonMs * (100 - kRank2Percent) / 100;
                std::string const value = "rebirth=made=" + std::to_string(Kept(st, kSummon, "made")) + ",death=" + std::to_string(buff) + "x" +
                                          std::to_string(Kept(st, kRead, "amount")) + "/" + std::to_string(Kept(st, kRead, "charges")) + "/" +
                                          std::to_string(Kept(st, kRead, "ms")) + "ms,marker=" + std::to_string(marker) + "/" +
                                          std::to_string(Kept(st, kRead, "markerMs")) + "ms,summon=" + U(path.castTime) + "/" +
                                          std::to_string(Kept(st, kCast, "buffAfter")) + ",again=" + std::to_string(Kept(st, kEnd, "buff")) + "/" +
                                          std::to_string(Kept(st, kEnd, "marker"));
                bool const ok = ran && buff == 1 && Kept(st, kRead, "amount") == -int64(kRank2Percent) && Kept(st, kRead, "charges") == 1 &&
                                Kept(st, kRead, "ms") == int64(kBuffMs) && marker == 1 && Kept(st, kRead, "markerMs") == int64(kMarkerMs) &&
                                path.start == kSummonImp && path.castTime == wantedCast && Kept(st, kCast, "buffAfter") == 0 && Kept(st, kEnd, "buff") == 0 &&
                                Kept(st, kEnd, "marker") == 1;
                std::string const detail =
                    "the death of his Imp gives him Demonic Rebirth's buff (" + U(kRebirthBuff) + ", the rank's " + U(kRank2Percent) + " percent cut of "
                    "a cast time, one charge, " + U(kBuffMs / 1000) + " s) and its marker (" + U(kRebirthMarker) + ", " + U(kMarkerMs / 1000) +
                    " s); his next Summon Imp (" + U(kSummonImp) + ", " + U(kSummonMs) + " ms) is cut to " + U(wantedCast) + " ms and uses the buff's one charge up "
                    "with the cast; the second Imp's death, with the marker held, gives no buff; the master gives neither aura and casts the summon in " +
                    U(kSummonMs) + " ms";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kSummonImp = 688;               ///< Summon Imp: a summon pet effect, 6,000 ms (the client's data)
            static constexpr uint32 kRebirthRank2 = 88447;          ///< Demonic Rebirth, rank 2: a dummy aura, its first effect the 100 percent
            static constexpr uint32 kRebirthBuff = 88448;           ///< the buff: a casting-time modifier of the summons, one charge, 10 s
            static constexpr uint32 kRebirthMarker = 89140;         ///< the marker: 120 s
            static constexpr uint32 kSummonMs = 6000;               ///< 688's cast time, the client's data
            static constexpr uint32 kRank2Percent = 100;            ///< 88447's first effect, the client's data
            static constexpr uint32 kBuffMs = 10000;                ///< 88448's duration, the client's data
            static constexpr uint32 kMarkerMs = 120000;             ///< 89140's duration, the client's data
            static constexpr uint32 kSummonAtMs = 300;
            static constexpr uint32 kStrikeAtMs = 1500;
            static constexpr uint32 kReadAtMs = 2700;
            static constexpr uint32 kCastAtMs = 3300;
            static constexpr uint32 kSecondAtMs = 9900;
            static constexpr uint32 kAgainAtMs = 11100;
            static constexpr uint32 kEndMs = 1000;
            static constexpr size_t kSteps = 6;
            static constexpr uint32 kSummon = 0;
            static constexpr uint32 kStrike = 1;
            static constexpr uint32 kRead = 2;
            static constexpr uint32 kCast = 3;
            static constexpr uint32 kSecondStrike = 4;
            static constexpr uint32 kEnd = 5;

            /// The Camel strikes his demon dead, as a death leaves it: the number of its pet row is read first, and the row
            /// the unsummon at its death saved (Pet::SavePetToDB at PET_SAVE_NOT_IN_SLOT) is deleted, with the owner's
            /// cached rows of it, as Pet::SavePetToDB's delete mode deletes it. Nothing for a warlock with no demon.
            void StrikeHisDemon(Player* p, Creature* camel)
            {
                Pet* demon = p->GetPet();
                if (!demon || !demon->GetCharmInfo())
                {
                    m_rec.Note("he has no demon; nothing is struck");
                    return;
                }
                uint32 const number = demon->GetCharmInfo()->GetPetNumber();
                CamelStrikes(camel, demon);
                if (number)
                {
                    Pet::DeleteFromDB(number);
                    p->GetPetCache().ErasePet(number);
                }
                m_rec.Note(std::string("the Camel deals his demon its health as plain damage: ") + (p->GetPet() ? "he still has a demon" : "he has no demon") +
                           "; the row it left is deleted");
            }

            /// What he holds of the two auras, kept under their names: the buff, its amount, charges and full duration, and
            /// the marker and its full duration.
            void ReadAuras(std::map<std::string, int64>& reads, Player* p)
            {
                reads["buff"] = Holds(p, kRebirthBuff);
                reads["amount"] = AmountOf(p, kRebirthBuff, EFFECT_INDEX_0);
                reads["charges"] = ChargesOf(p, kRebirthBuff);
                reads["ms"] = reads["buff"] ? int64(HolderDuration(p, kRebirthBuff)) : 0;
                reads["marker"] = Holds(p, kRebirthMarker);
                reads["markerMs"] = reads["marker"] ? int64(HolderDuration(p, kRebirthMarker)) : 0;
                m_rec.Note("he holds the buff " + std::to_string(reads["buff"]) + " (amount " + std::to_string(reads["amount"]) + ", " +
                           std::to_string(reads["charges"]) + " charge(s), " + std::to_string(reads["ms"]) + " ms) and the marker " +
                           std::to_string(reads["marker"]) + " (" + std::to_string(reads["markerMs"]) + " ms)");
            }
        };
    }

    void RegisterWarlockDemonicRebirthScenarios(Runner& r)
    {
        r.Register(new WarlockDemonicRebirth());
    }
}
