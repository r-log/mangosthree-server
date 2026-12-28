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
#include "data/dbc/DBCStores.h"
#include "spells/SpellScriptQueries.h"
#include "data/world/ObjectMgr.h"
#include "entities/player/pets/PlayerPetCache.h"
#include "WorldPacket.h"
#include "session/WorldSession.h"
#include "session/handlers/entities/PetHandlers.h"
#include "entities/unit/CharmInfo.h"

#include <cmath>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanSpiritWolf.cpp
 * @brief The Spirit Wolves' scenarios (1635, 1636, 1711, 1712): Feral Spirit calls two Spirit Wolves as the shaman's guardians
 * (not one wolf saved as his pet), which attack his victim; Spirit Walk's immunity lands on the wolf that casts it, as it
 * did when the engine added it as a precast spell (the move to a pre-hit row keeps it); the wolves are commanded from one
 * bar (1711); their hits heal them and him, and they take a share of his attack power (1712).
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Feral Spirit (51533), the Spirit Wolf's spells (Bash 58861, Spirit Walk 58875 and its immunity
        /// 58876, Spirit Wolf Leap 58867, Twin Howl 58857, Spirit Hunt 58877 and its heal 58879) and Glyph of Feral Spirit
        /// (63271), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& WolfPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
// 51533: 26 fields, fnv 1d213283
{ 51533, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 29264 }, { "eff0.EffectMiscValue_1", 1161 }, { "eff0.EffectRadiusIndex_0", 7 }, { "eff0.ImplicitTarget_0", 47 }, { "eff0.ImplicitTarget_1", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 58861: 26 fields, fnv 67da24d9
{ 58861, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 58875: 49 fields, fnv e4cf2623
{ 58875, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 31 }, { "eff0.EffectBasePoints", 60 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 31 }, { "eff1.EffectBasePoints", 60 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 27 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 58876: 72 fields, fnv 216af75a
{ 58876, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 11 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 77 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 13 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 58867: 49 fields, fnv 4723c832
{ 58867, { { "eff0.present", 1 }, { "eff0.Effect", 63 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 1 }, { "eff1.Effect", 42 }, { "eff1.EffectAmplitude", 1077936128 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 16 }, { "eff1.EffectRadiusIndex_1", 16 }, { "eff1.EffectSpellClassMask.Flags", 1142562095622 }, { "eff1.ImplicitTarget_0", 65 }, { "eff1.ImplicitTarget_1", 86 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 58857: 26 fields, fnv c2a88fda
{ 58857, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 11 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 58877: 26 fields, fnv 5544f9c7
{ 58877, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 150 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 58879: 26 fields, fnv 8eea3265
{ 58879, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 63271: 26 fields, fnv b6734ab3
{ 63271, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags2", 128 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * What the two wolf scenarios share: the shaman teaches himself Feral Spirit (51533, a talent's active spell, taught
         * with no talent: Warlock round lesson 22), calls the wolves with the cast the client's handler makes, reads the wolves
         * he has (alive within the fixture's yards, his, guardians or his pet, attacking the Camel) and ends them so that a run
         * leaves no wolf, no pet and no `character_pet` row.
         */
        class ShamanWolfScenario : public ShamanProofScenario
        {
        public:
            ShamanWolfScenario(char const* name, int order, char const* ownCategory)
                : ShamanProofScenario(name, order, ownCategory), m_petNumber(0) {}

        protected:
            std::vector<uint32> Spells() const override { return { kFeralSpirit }; }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = PrintsFor({});
                prints.insert(prints.end(), WolfPrints().begin(), WolfPrints().end());
                return prints;
            }

            static constexpr uint32 kFeralSpirit = 51533;
            static constexpr uint32 kSpiritWalk = 58875;
            static constexpr uint32 kSpiritWalkImmunity = 58876;

            /// The rows the owner's cache holds of the `character_pet` table (the cache mirrors what a save writes).
            static int64 PetRows(Player* p)
            {
                return int64(p->GetPetCache().RowCount());
            }

            /// His mana full, then his cast of Feral Spirit as the client's handler makes it (the spellbook check, the cost, the
            /// cast), at himself, for step `k`. The pet he has afterwards, if the cast made one, is noted by its number for
            /// EndWolves, which never prints it. Answers the spell cast, 0 when the handler refused it.
            uint32 CallWolves(Player* p, uint32 k)
            {
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                uint32 const cast = CastAsHandler(p, kFeralSpirit, p, uint8(k + 1));
                Pet* pet = p->GetPet();
                m_petNumber = pet && pet->GetCharmInfo() ? pet->GetCharmInfo()->GetPetNumber() : 0;
                return cast;
            }

            /// What the wolves of his hold at a read, kept in `reads`: how many of the entry are alive (`count`), how many are
            /// his (`his`), are guardians (`guardians`) and have the Camel as their victim (`attacking`), whether he has a pet
            /// (`pet`) and how many rows the owner's cache holds beyond `rowsBefore` (`rows`).
            void ReadWolves(std::map<std::string, int64>& reads, Player* p, Creature* camel, int64 rowsBefore)
            {
                std::vector<Creature*> const wolves = Alive(p, kSpiritWolf);
                int64 his = 0;
                int64 guardians = 0;
                int64 attacking = 0;
                for (Creature* wolf : wolves)
                {
                    his += wolf->GetOwnerGuid() == p->GetObjectGuid() ? 1 : 0;
                    Pet* pet = p->GetMap()->GetPet(wolf->GetObjectGuid());
                    guardians += pet && pet->getPetType() == GUARDIAN_PET ? 1 : 0;
                    attacking += camel && wolf->getVictim() == camel ? 1 : 0;
                }
                reads["count"] = int64(wolves.size());
                reads["his"] = his;
                reads["guardians"] = guardians;
                reads["attacking"] = attacking;
                reads["pet"] = p->GetPet() ? 1 : 0;
                reads["rows"] = PetRows(p) - rowsBefore;
                m_rec.Note(U(uint32(wolves.size())) + " Spirit Wolves stand: " + U(uint32(his)) + " his, " + U(uint32(guardians)) +
                           " guardians, " + U(uint32(attacking)) + " attacking the Camel; he " + (reads["pet"] ? "has a pet" : "has no pet") +
                           "; the owner's cache holds " + U(uint32(reads["rows"] > 0 ? reads["rows"] : 0)) +
                           " more `character_pet` rows than before the cast");
            }

            /// Every wolf of his ended: the guardians through Pet::Unsummon in its delete mode, and the pet the cast saved
            /// (the master's), whose row and cached copy the delete mode takes too; a row it leaves is deleted with its cached
            /// copy, as the Warlock scenarios end a saved demon, so that the next scenario starts with none.
            void EndWolves(Player* p)
            {
                EndGuardians(p, kSpiritWolf);
                if (Pet* pet = p->GetPet())
                {
                    uint32 const number = pet->GetCharmInfo() ? pet->GetCharmInfo()->GetPetNumber() : m_petNumber;
                    pet->Unsummon(PET_SAVE_AS_DELETED);
                    if (number && p->GetPetCache().FindById(number))
                    {
                        Pet::DeleteFromDB(number);
                        p->GetPetCache().ErasePet(number);
                        m_rec.Note("the pet's saved row was left and is deleted");
                    }
                }
            }

            /// Spirit Hunt's wolves heal him: the player's healing-received criteria may fire, which the plan must declare.
            bool Heals() const override { return true; }

            static constexpr uint32 kBash = 58861;
            static constexpr uint32 kTwinHowl = 58857;
            static constexpr uint32 kSpiritHuntHeal = 58879;
            static constexpr uint32 kGlyphOfFeralSpirit = 63271;

            /// Where the spell count stands in an SMSG_PET_SPELLS payload (Player::PetSpellInitialize's packet, written by
            /// SessionPlayerSpellNotices::PetSpellsShown): the unit's guid (8), its creature family (2), a word (4), its react
            /// state, command state and two more bytes (4) and the ten action-bar words (40) come first; each spell then rides
            /// as a word of its id in the low 24 bits and its state byte above them.
            static constexpr size_t kPetSpellsCountAt = 8 + 2 + 4 + 4 + 4 * 10;

            /// One SMSG_PET_SPELLS as the client reads it: whether a packet was found, the raw guid it names (0 in the form that
            /// removes the bar: the payload is the empty guid alone) and the spells it lists.
            struct BarRead
            {
                bool sent = false;
                uint64 guid = 0;
                std::vector<uint32> spells;
            };

            /// The last SMSG_PET_SPELLS in the windows of steps `from` to `to` (both 0-based, inclusive).
            BarRead LastBar(uint32 from, uint32 to) const
            {
                BarRead bar;
                std::vector<std::string> windows;
                for (uint32 k = from; k <= to; ++k)
                {
                    std::vector<std::string> const stepWindows = StepWindows(k);
                    windows.insert(windows.end(), stepWindows.begin(), stepWindows.end());
                }
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    std::vector<uint8> const& payload = packets[i].payload;
                    if (packets[i].opcode != SMSG_PET_SPELLS || payload.size() < 8 ||
                        std::find(windows.begin(), windows.end(), packets[i].window) == windows.end())
                    {
                        continue;
                    }
                    BarRead now;
                    now.sent = true;
                    for (size_t b = 0; b < 8; ++b)
                    {
                        now.guid |= uint64(payload[b]) << (8 * b);
                    }
                    if (now.guid && payload.size() > kPetSpellsCountAt)
                    {
                        size_t const count = payload[kPetSpellsCountAt];
                        for (size_t s = 0; s < count && payload.size() >= kPetSpellsCountAt + 1 + 4 * (s + 1); ++s)
                        {
                            size_t const at = kPetSpellsCountAt + 1 + 4 * s;
                            now.spells.push_back(uint32(payload[at]) | (uint32(payload[at + 1]) << 8) | (uint32(payload[at + 2]) << 16));
                        }
                    }
                    bar = now;
                }
                return bar;
            }

            /// The pet action as the 4.3.4 client sends it (CGPetInfo::SendPetAction): the pet's guid, the action word, the
            /// target's guid (empty for none) and three zero floats, handed to the pet action handler
            /// (PetHandlers::HandlePetAction), which answers the unit the guid names and the other guardians he commands of
            /// the same summon.
            void SendPetAction(Player* p, uint64 petGuid, uint32 action, Unit* target)
            {
                WorldPacket packet(CMSG_PET_ACTION, 8 + 4 + 8 + 4 * 3);
                packet << ObjectGuid(petGuid);
                packet << uint32(action);
                packet << (target ? target->GetObjectGuid() : ObjectGuid());
                packet << float(0.0f) << float(0.0f) << float(0.0f);
                PetHandlers::HandlePetAction(*SessionOf(*p), packet);
            }

            /// The wolves' attack power, each read from the wolf by call and summed; `count` is how many wolves were read. A
            /// wolf ended in the same act is skipped: Pet::Unsummon takes it out of the world, but it stays in the grid, alive,
            /// until the next map update (as the Mage images scenario reads its images).
            static int64 WolfAttackPower(Player* p, int64& count)
            {
                int64 sum = 0;
                count = 0;
                for (Creature* wolf : Alive(p, kSpiritWolf))
                {
                    if (wolf->IsInWorld())
                    {
                        sum += int64(wolf->GetTotalAttackPowerValue(BASE_ATTACK));
                        ++count;
                    }
                }
                return sum;
            }

            /// The wolves of his that stand in the world, by their raw guids (read, never printed).
            static std::vector<uint64> WolfGuids(Player* p)
            {
                std::vector<uint64> guids;
                for (Creature* wolf : Alive(p, kSpiritWolf))
                {
                    if (wolf->IsInWorld())
                    {
                        guids.push_back(wolf->GetObjectGuid().GetRawValue());
                    }
                }
                return guids;
            }

            uint32 m_petNumber;                             ///< the pet number of the pet his cast made, 0 for none; never printed
        };

        /**
         * S1635 `shaman-feral-spirit`: a level 85 dwarf shaman who has learnt Feral Spirit (51533) and a Camel 10 yards ahead of
         * him, which he attacks by call (UnitCombat::Attack: his victim; no swing). He casts Feral Spirit as the client's handler
         * does; the effect's summon properties (1161) are of the pets group, which Spell::EffectSummonType sends to
         * DoSummonGuardian beside Force of Nature's (3097), so that its value of 2 gives two Spirit Wolves (creature
         * 29264) that are guardians of his, made with no pet slot and no `character_pet` row. The wolves' AI
         * (SpiritWolfAI, the AIName DB-SW1 gives 29264) takes the unit he fights at its first update. Steps, each a
         * wait whose act is named:
         *  1. at 0.3 s: the rows of the owner's pet cache read, the Camel made his victim, Feral Spirit cast; the step lasts
         *     3.0 s;
         *  2. at 3.3 s: the wolves read (how many, his, guardians, attacking the Camel, whether he has a pet, the rows the
         *     cast added) and ended (a pet the master's cast saved with its row).
         *
         * `wolves`: `wolves=count=<the Spirit Wolves alive>,his=<how many are his>,guardians=<how many are guardians>,
         * attacking=<how many have the Camel as victim>,pet=<1 when he has a pet>,rows=<the `character_pet` rows the cast added>`.
         * OK at `count=2,his=2,guardians=2,attacking=2,pet=0,rows=0`: the two wolves are his guardians and fight his victim, and
         * the summon leaves no pet and no row. The master summons one wolf as his pet (a SUMMON_PET saved as his current pet,
         * with a row in his cache): BUG at `count=1,his=1,guardians=0,pet=1,rows=1`. The wolves' numbers are the Enhancement
         * wave's (their bar, abilities and numbers: section 7 ruling 3) and are not judged.
         */
        class ShamanFeralSpirit : public ShamanWolfScenario
        {
        public:
            ShamanFeralSpirit() : ShamanWolfScenario("shaman-feral-spirit", 1635, "wolves") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kRunMs), Wait(kEndMs) };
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
                if (k == kCallStep)
                {
                    reads["rowsBefore"] = PetRows(p);
                    reads["victim"] = p->Combat().Attack(camel, false) && p->getVictim() == camel ? 1 : 0;
                    reads["cast"] = int64(CallWolves(p, k));
                    reads["guardianAtOnce"] = GuardianOf(*p, kSpiritWolf) ? 1 : 0;
                    reads["petAtOnce"] = p->GetPet() ? 1 : 0;
                    m_rec.Note(std::string("his attack on the Camel ") + (reads["victim"] ? "started" : "refused") + "; Feral Spirit cast: " +
                               U(uint32(reads["cast"])));
                    m_rec.Note(std::string("right after the cast he lists a Spirit Wolf as his guardian: ") + (reads["guardianAtOnce"] ? "yes" : "no") +
                               "; he has a pet: " + (reads["petAtOnce"] ? "yes" : "no"));
                    return;
                }
                ReadWolves(reads, p, camel, Kept(st, kCallStep, "rowsBefore"));
                EndWolves(p);
                reads["listed"] = GuardianOf(*p, kSpiritWolf) ? 1 : 0;
                reads["petAfter"] = p->GetPet() ? 1 : 0;
                reads["rowsAfter"] = PetRows(p) - Kept(st, kCallStep, "rowsBefore");
                m_rec.Note(std::string("after they are ended he lists a Spirit Wolf as his guardian: ") + (reads["listed"] ? "yes" : "no") + "; he " +
                           (reads["petAfter"] ? "still has a pet" : "has no pet") + "; rows beyond the start: " +
                           U(uint32(reads["rowsAfter"] > 0 ? reads["rowsAfter"] : 0)));
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                int64 const count = Kept(st, kReadStep, "count");
                int64 const his = Kept(st, kReadStep, "his");
                int64 const guardians = Kept(st, kReadStep, "guardians");
                int64 const attacking = Kept(st, kReadStep, "attacking");
                int64 const pet = Kept(st, kReadStep, "pet");
                int64 const rows = Kept(st, kReadStep, "rows");
                bool const staged = Kept(st, kCallStep, "camel") == 1 && Kept(st, kCallStep, "victim") == 1 &&
                                    Kept(st, kCallStep, "cast") == int64(kFeralSpirit);
                bool const made = count == kWolves && his == kWolves && guardians == kWolves;
                bool const fights = attacking == kWolves;
                bool const leaves = pet == 0 && rows == 0;
                bool const ended = Kept(st, kReadStep, "listed") == 0 && Kept(st, kReadStep, "petAfter") == 0 &&
                                   Kept(st, kReadStep, "rowsAfter") <= 0;
                bool const ok = staged && made && fights && leaves && ended;
                std::string const value = "wolves=count=" + std::to_string(count) + ",his=" + std::to_string(his) +
                                          ",guardians=" + std::to_string(guardians) + ",attacking=" + std::to_string(attacking) +
                                          ",pet=" + std::to_string(pet) + ",rows=" + std::to_string(rows);
                std::string const detail =
                    "Feral Spirit (" + U(kFeralSpirit) + ") calls two Spirit Wolves (" + U(kSpiritWolf) + ") as his guardians, which "
                    "attack the unit he fights, with no pet and no `character_pet` row; the master calls one wolf and saves it as his pet";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr int64 kWolves = 2;
            static constexpr uint32 kRunMs = 3000;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kCallStep = 0;
            static constexpr uint32 kReadStep = 1;
            static constexpr size_t kSteps = 2;
        };

        /**
         * S1636 `shaman-spirit-walk-moved`: a level 85 dwarf shaman who has learnt Feral Spirit (51533) and calls his wolves;
         * one wolf then casts Spirit Walk (58875) at itself by call (a triggered cast: the spell's own targets are the wolf
         * and its master). Spirit Walk's immunity (58876: immunity to the root, snare and freeze mechanics for 4 s) lands on
         * the wolf: the engine cast it as a precast spell of 58875 (the shaman arm of SpellCast.cpp, gone), and casts it now
         * from a pre-hit row of 58875 (SpiritWolf.cpp), at each unit the spell hits. Steps, each a wait whose act is named:
         *  1. at 0.3 s: Feral Spirit cast;
         *  2. at 1.3 s: his holder of 58875 and his run speed read, one wolf (the first) casts 58875 at itself;
         *  3. at 2.8 s: what the wolf and he hold read, the wolves ended.
         *
         * `walk`: `walk=wolf=<1 when the wolf holds 58876>/<1 when it holds 58875>,immune=<58876's full time in ms>,him=<1 when
         * he holds 58875>/<its amount at effect 1>,speed=<his run speed in hundredths of the base before>/<after>`. OK at
         * `wolf=1/1,immune=4000,him=1/<a positive amount>,speed=<n>/<more than n>` on both trees: the move keeps what the
         * precast spell did (a proof line, not a BUG on the master).
         */
        class ShamanSpiritWalkMoved : public ShamanWolfScenario
        {
        public:
            ShamanSpiritWalkMoved() : ShamanWolfScenario("shaman-spirit-walk-moved", 1636, "walk") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kCallMs), Wait(kWalkMs), Wait(kEndMs) };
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
                if (k == kCallStep)
                {
                    reads["cast"] = int64(CallWolves(p, k));
                    m_rec.Note("Feral Spirit cast: " + U(uint32(reads["cast"])));
                    return;
                }
                if (k == kWalkStep)
                {
                    std::vector<Creature*> const wolves = Alive(p, kSpiritWolf);
                    Creature* wolf = wolves.empty() ? NULL : wolves[0];
                    m_walker = wolf ? wolf->GetObjectGuid() : ObjectGuid();   // the wolf read again at step 3; never printed
                    reads["wolves"] = int64(wolves.size());
                    reads["before"] = Holds(p, kSpiritWalk);
                    reads["speedBefore"] = int64(std::lround(p->GetSpeedRate(MOVE_RUN) * 100.0f));
                    if (wolf)
                    {
                        wolf->CastSpell(wolf, kSpiritWalk, true);
                    }
                    m_rec.Note(U(uint32(wolves.size())) + " Spirit Wolves stand; one casts Spirit Walk at itself: " + (wolf ? "yes" : "no wolf") +
                               "; he held it before: " + (reads["before"] ? "yes" : "no") + "; his run speed " + U(uint32(reads["speedBefore"])) +
                               " hundredths of the base");
                    return;
                }
                // the wolf that cast Spirit Walk, found again by its guid (with two wolves, Alive's order is the grid's)
                Pet* wolf = m_walker.IsEmpty() ? NULL : p->GetMap()->GetPet(m_walker);
                reads["wolfImmune"] = Holds(wolf, kSpiritWalkImmunity);
                reads["wolfWalk"] = Holds(wolf, kSpiritWalk);
                SpellAuraHolder* immunity = wolf ? wolf->Auras().GetSpellAuraHolder(kSpiritWalkImmunity) : NULL;
                reads["immuneMs"] = immunity ? int64(immunity->GetAuraMaxDuration()) : -1;
                reads["himWalk"] = Holds(p, kSpiritWalk);
                reads["himAmount"] = AmountOf(p, kSpiritWalk, EFFECT_INDEX_1);
                reads["himImmune"] = Holds(p, kSpiritWalkImmunity);
                reads["speedAfter"] = int64(std::lround(p->GetSpeedRate(MOVE_RUN) * 100.0f));
                m_rec.Note(std::string("the wolf holds Spirit Walk's immunity ") + (reads["wolfImmune"] ? "yes" : "no") + " and Spirit Walk " +
                           (reads["wolfWalk"] ? "yes" : "no") + "; he holds Spirit Walk " + (reads["himWalk"] ? "yes" : "no") + " and its immunity " +
                           (reads["himImmune"] ? "yes" : "no") + "; his run speed " + U(uint32(reads["speedAfter"])) + " hundredths of the base");
                EndWolves(p);
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                int64 const wolfImmune = Kept(st, kReadStep, "wolfImmune");
                int64 const wolfWalk = Kept(st, kReadStep, "wolfWalk");
                int64 const immuneMs = Kept(st, kReadStep, "immuneMs");
                int64 const himWalk = Kept(st, kReadStep, "himWalk");
                int64 const himAmount = Kept(st, kReadStep, "himAmount");
                int64 const before = Kept(st, kWalkStep, "speedBefore");
                int64 const after = Kept(st, kReadStep, "speedAfter");
                bool const staged = Kept(st, kCallStep, "camel") == 1 && Kept(st, kCallStep, "cast") == int64(kFeralSpirit) &&
                                    Kept(st, kWalkStep, "wolves") >= 1 && Kept(st, kWalkStep, "before") == 0;
                bool const wolfHolds = wolfImmune == 1 && wolfWalk == 1 && immuneMs == kImmunityMs;
                bool const himHolds = himWalk == 1 && himAmount > 0 && after > before;
                bool const ok = staged && wolfHolds && himHolds;
                std::string const value = "walk=wolf=" + std::to_string(wolfImmune) + "/" + std::to_string(wolfWalk) + ",immune=" +
                                          std::to_string(immuneMs) + ",him=" + std::to_string(himWalk) + "/" + std::to_string(himAmount) +
                                          ",speed=" + std::to_string(before) + "/" + std::to_string(after);
                std::string const detail =
                    "a wolf's Spirit Walk (" + U(kSpiritWalk) + ") puts its immunity (" + U(kSpiritWalkImmunity) + ", 4 s) on the wolf and the "
                    "speed on its master, whichever way the immunity is cast";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr int64 kImmunityMs = 4000;
            static constexpr uint32 kCallMs = 1000;
            static constexpr uint32 kWalkMs = 1500;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kCallStep = 0;
            static constexpr uint32 kWalkStep = 1;
            static constexpr uint32 kReadStep = 2;
            static constexpr size_t kSteps = 3;

            ObjectGuid m_walker;                            ///< the wolf that cast Spirit Walk at step 2; never printed
        };

        /**
         * S1711 `shaman-spirit-wolves-bar`: a level 85 dwarf shaman who has learnt Feral Spirit (51533) and a Camel 10 yards
         * ahead of him, which he attacks by call. The wolves are commanded from one bar: at their first update each learns Bash
         * (58861), Twin Howl (58857) and Spirit Walk (58875), and the client of the shaman is sent the bar (SMSG_PET_SPELLS,
         * read from the recorded packets by opcode, as scenario 1689 reads its cut cooldowns: the guid it names and the spells
         * it lists). Each command is the client's CMSG_PET_ACTION, built with the bar's guid and handed to the session's
         * pet-action handler, which answers the wolf the guid names and the other wolf of the same summon. Steps, each a wait
         * whose act is named:
         *  1. at 0.3 s: the Camel his victim, Feral Spirit cast; the wolves reach the Camel and learn their spells (3 s);
         *  2. the last bar of step 1's windows read (its guid is a wolf's, its spells counted), Bash sent at the Camel and
         *     the Camel's holder of Bash read in the same act: the second wolf's Bash, under the stun's diminishing
         *     returns, holds 1 s (1 s);
         *  3. the Camel's holder of Bash read again, Twin Howl sent (1 s);
         *  4. the Camel's holders of Bash and Twin Howl read, Spirit Walk sent (1 s);
         *  5. the holders of Spirit Walk on him and on the wolves read, a Stay command and the Passive reaction sent (1 s);
         *  6. the wolves' command states and victims read (a wolf held by its bar does not take his victim again), one wolf
         *     ended (0.6 s);
         *  7. the bar of the wolf left read, the other wolf ended (0.6 s);
         *  8. the last bar after that read: the form that removes the bar.
         *
         * Bash rolls miss, dodge and parry and Twin Howl a resist: each is judged per landed cast, a cast landing when its
         * SPELL_GO lists the Camel among the hits.
         *
         * `wolfbar`: `bar=<the spells the bar lists, none for no bar>,bash=<the casts of Bash in the cast log>/<those that
         * landed>/<1 when the Camel held it>,howl=<the same for Twin Howl>,walk=<the units that hold Spirit Walk: him and the
         * wolves>,stay=<the wolves in the Stay state>,idle=<the wolves with no victim after Stay and Passive>,end=<1 when the
         * last packet removed the bar>`. OK at `bar=3,bash=2/<l>/1,howl=2/<l>/1,walk=3,stay=2,idle=2,end=1` with `l` 1 or 2
         * (a holder exactly when a cast landed: `2/0/0` is OK too): the bar lists the three spells and every command reaches
         * both wolves, each casting a spell for itself, and the bar holds them off his victim. The master sends no bar and
         * gives the wolves no spell: BUG at `bar=none,bash=0/0/0,howl=0/0/0,walk=0,stay=0,idle=0,end=0`.
         */
        class ShamanSpiritWolvesBar : public ShamanWolfScenario
        {
        public:
            ShamanSpiritWolvesBar() : ShamanWolfScenario("shaman-spirit-wolves-bar", 1711, "wolfbar"), m_bar(0) {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(3000), Wait(1000), Wait(1000), Wait(1000), Wait(1000), Wait(600), Wait(600), Wait(400) };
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
                switch (k)
                {
                    case kCallStep:
                    {
                        reads["victim"] = p->Combat().Attack(camel, false) && p->getVictim() == camel ? 1 : 0;
                        reads["cast"] = int64(CallWolves(p, k));
                        m_rec.Note(std::string("his attack on the Camel ") + (reads["victim"] ? "started" : "refused") + "; Feral Spirit cast: " +
                                   U(uint32(reads["cast"])));
                        break;
                    }
                    case kBarStep:
                    {
                        BarRead const bar = LastBar(kCallStep, kCallStep);
                        m_bar = bar.guid;
                        Pet* wolf = m_bar ? p->GetMap()->GetPet(ObjectGuid(m_bar)) : NULL;
                        reads["sent"] = bar.sent ? 1 : 0;
                        reads["spells"] = int64(bar.spells.size());
                        reads["listsAll"] = CountOf(bar.spells, kBash) == 1 && CountOf(bar.spells, kTwinHowl) == 1 &&
                                            CountOf(bar.spells, kSpiritWalk) == 1 ? 1 : 0;
                        reads["wolf"] = wolf && wolf->GetEntry() == kSpiritWolf ? 1 : 0;
                        m_rec.Note(std::string("the last bar of the first step ") + (bar.sent ? "was sent" : "was not sent") + ", listing " +
                                   U(uint32(bar.spells.size())) + " spells; its unit is a Spirit Wolf: " + (reads["wolf"] ? "yes" : "no"));
                        if (m_bar)
                        {
                            SendPetAction(p, m_bar, MAKE_UNIT_ACTION_BUTTON(kBash, ACT_DISABLED), camel);
                            // read in the act that sends it: the second wolf's Bash, under the stun's diminishing
                            // returns, holds 1 s and is gone before the next act
                            reads["bash"] = Holds(camel, kBash);
                            m_rec.Note(std::string("Bash sent at the Camel with the bar's guid; the Camel holds Bash: ") +
                                       (reads["bash"] ? "yes" : "no"));
                        }
                        break;
                    }
                    case kBashStep:
                    {
                        reads["bash"] = Holds(camel, kBash);
                        m_rec.Note(std::string("the Camel holds Bash: ") + (reads["bash"] ? "yes" : "no"));
                        if (m_bar)
                        {
                            SendPetAction(p, m_bar, MAKE_UNIT_ACTION_BUTTON(kTwinHowl, ACT_DISABLED), NULL);
                            m_rec.Note("Twin Howl sent with the bar's guid");
                        }
                        break;
                    }
                    case kHowlStep:
                    {
                        reads["bash"] = Holds(camel, kBash);
                        reads["howl"] = Holds(camel, kTwinHowl);
                        m_rec.Note(std::string("the Camel holds Bash: ") + (reads["bash"] ? "yes" : "no") + ", Twin Howl: " +
                                   (reads["howl"] ? "yes" : "no"));
                        if (m_bar)
                        {
                            SendPetAction(p, m_bar, MAKE_UNIT_ACTION_BUTTON(kSpiritWalk, ACT_DISABLED), NULL);
                            m_rec.Note("Spirit Walk sent with the bar's guid");
                        }
                        break;
                    }
                    case kWalkStep:
                    {
                        int64 walk = Holds(p, kSpiritWalk);
                        for (Creature* wolf : Alive(p, kSpiritWolf))
                        {
                            walk += Holds(wolf, kSpiritWalk);
                        }
                        reads["walk"] = walk;
                        m_rec.Note(U(uint32(walk)) + " units hold Spirit Walk (he and the wolves)");
                        if (m_bar)
                        {
                            SendPetAction(p, m_bar, MAKE_UNIT_ACTION_BUTTON(COMMAND_STAY, ACT_COMMAND), NULL);
                            SendPetAction(p, m_bar, MAKE_UNIT_ACTION_BUTTON(REACT_PASSIVE, ACT_REACTION), NULL);
                            m_rec.Note("a Stay command and the Passive reaction sent with the bar's guid");
                        }
                        break;
                    }
                    case kStayStep:
                    {
                        int64 staying = 0;
                        int64 idle = 0;
                        for (Creature* wolf : Alive(p, kSpiritWolf))
                        {
                            CharmInfo* info = wolf->GetCharmInfo();
                            staying += info && info->GetCommandState() == COMMAND_STAY ? 1 : 0;
                            idle += wolf->getVictim() == NULL ? 1 : 0;
                        }
                        reads["stay"] = staying;
                        reads["idle"] = idle;
                        m_rec.Note(U(uint32(staying)) + " wolves are in the Stay state, " + U(uint32(idle)) + " have no victim");
                        if (Pet* wolf = GuardianOf(*p, kSpiritWolf))
                        {
                            wolf->Unsummon(PET_SAVE_AS_DELETED);
                            m_rec.Note("one wolf ended");
                        }
                        break;
                    }
                    case kOneStep:
                    {
                        // what the engine sends when one wolf of two goes: the bar of the wolf left, named by its guid
                        BarRead const bar = LastBar(kStayStep, kStayStep);
                        Pet* wolf = bar.guid ? p->GetMap()->GetPet(ObjectGuid(bar.guid)) : NULL;
                        reads["oneSent"] = bar.sent ? 1 : 0;
                        reads["oneLeft"] = bar.guid && wolf && wolf->GetEntry() == kSpiritWolf && wolf->IsAlive() ? 1 : 0;
                        m_rec.Note(std::string("after one wolf went the last bar ") + (bar.sent ? "was sent" : "was not sent") +
                                   "; it names the wolf left: " + (reads["oneLeft"] ? "yes" : "no"));
                        EndWolves(p);
                        break;
                    }
                    default:
                    {
                        BarRead const bar = LastBar(kOneStep, kOneStep);
                        reads["endSent"] = bar.sent ? 1 : 0;
                        reads["ended"] = bar.sent && bar.guid == 0 ? 1 : 0;
                        m_rec.Note(std::string("after both wolves went the last bar ") + (bar.sent ? "was sent" : "was not sent") + "; it removes the bar: " +
                                   (reads["ended"] ? "yes" : "no"));
                        break;
                    }
                }
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                bool const staged = Kept(st, kCallStep, "camel") == 1 && Kept(st, kCallStep, "victim") == 1 &&
                                    Kept(st, kCallStep, "cast") == int64(kFeralSpirit);
                bool const sent = Kept(st, kBarStep, "sent") == 1;
                int64 const spells = Kept(st, kBarStep, "spells");
                int64 const casts = Went(st, kBashStep, kBash) + Went(st, kHowlStep, kBash) + Went(st, kBarStep, kBash);
                int64 const landed = Landed(st, kBarStep, kHowlStep, kBash);
                int64 const held = std::max<int64>(std::max(Kept(st, kBarStep, "bash"), std::max(Kept(st, kBashStep, "bash"),
                                                                                                 Kept(st, kHowlStep, "bash"))), 0);
                int64 const howls = Went(st, kBashStep, kTwinHowl) + Went(st, kHowlStep, kTwinHowl) + Went(st, kWalkStep, kTwinHowl);
                int64 const howled = Landed(st, kBashStep, kWalkStep, kTwinHowl);
                int64 const howl = std::max<int64>(Kept(st, kHowlStep, "howl"), 0);
                int64 const walk = Kept(st, kWalkStep, "walk");
                int64 const stay = Kept(st, kStayStep, "stay");
                int64 const idle = Kept(st, kStayStep, "idle");
                int64 const ended = Kept(st, kEndStep, "ended");
                bool const bar = sent && spells == 3 && Kept(st, kBarStep, "listsAll") == 1 && Kept(st, kBarStep, "wolf") == 1;
                bool const commands = casts == kWolves && held == (landed > 0 ? 1 : 0) && howls == kWolves &&
                                      howl == (howled > 0 ? 1 : 0) && walk == 1 + kWolves && stay == kWolves && idle == kWolves;
                bool const goes = Kept(st, kOneStep, "oneLeft") == 1 && ended == 1;
                bool const ok = staged && bar && commands && goes;
                std::string const value = "bar=" + (sent ? std::to_string(spells) : std::string("none")) + ",bash=" + std::to_string(casts) +
                                          "/" + std::to_string(landed) + "/" + std::to_string(held) + ",howl=" + std::to_string(howls) + "/" +
                                          std::to_string(howled) + "/" + std::to_string(howl) + ",walk=" + std::to_string(walk < 0 ? 0 : walk) +
                                          ",stay=" + std::to_string(stay < 0 ? 0 : stay) + ",idle=" + std::to_string(idle < 0 ? 0 : idle) +
                                          ",end=" + std::to_string(ended < 0 ? 0 : ended);
                std::string const detail =
                    "the wolves are commanded from one bar of Bash (" + U(kBash) + "), Twin Howl (" + U(kTwinHowl) + ") and Spirit Walk (" +
                    U(kSpiritWalk) + "), each command reaching both wolves (Bash and Twin Howl judged per landed cast), Stay and Passive "
                    "holding them off his victim, and the bar goes with the last wolf; the master sends no bar";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// How many casts of `spell` in the SPELL_GO packets of steps `from` to `to` (0-based, inclusive) landed: the Camel
            /// is among the cast's hits (a miss, dodge, parry or resist lists it among the misses).
            int64 Landed(St const& st, uint32 from, uint32 to, uint32 spell) const
            {
                Trace::Roles const roles = RolesAt(st, 0);
                int64 landed = 0;
                for (uint32 k = from; k <= to; ++k)
                {
                    std::vector<std::string> const windows = StepWindows(k);
                    for (Recorder::Seen const& packet : m_rec.Packets())
                    {
                        std::string go;
                        uint32 id = 0;
                        if (packet.opcode != SMSG_SPELL_GO || packet.payload.empty() ||
                            std::find(windows.begin(), windows.end(), packet.window) == windows.end() ||
                            !Trace::DecodeSpellCast(true, &packet.payload[0], packet.payload.size(), roles, go) ||
                            sscanf(go.c_str(), "spell=%u", &id) != 1 || id != spell)
                        {
                            continue;
                        }
                        size_t const hits = go.find(" hit=[");
                        size_t const end = hits == std::string::npos ? std::string::npos : go.find(']', hits);
                        landed += end != std::string::npos && go.substr(hits, end - hits).find("target") != std::string::npos ? 1 : 0;
                    }
                }
                return landed;
            }

            /// How many times `spell` is among the spells of step k's SPELL_GO packets that were not the step's own.
            static int64 Went(St const& st, uint32 k, uint32 spell)
            {
                if (k >= st.seen.size())
                {
                    return 0;
                }
                std::vector<uint32> const& fired = st.seen[k].triggered;
                return int64(std::count(fired.begin(), fired.end(), spell));
            }

            static constexpr int64 kWolves = 2;
            static constexpr uint32 kCallStep = 0;
            static constexpr uint32 kBarStep = 1;
            static constexpr uint32 kBashStep = 2;
            static constexpr uint32 kHowlStep = 3;
            static constexpr uint32 kWalkStep = 4;
            static constexpr uint32 kStayStep = 5;
            static constexpr uint32 kOneStep = 6;
            static constexpr uint32 kEndStep = 7;
            static constexpr size_t kSteps = 8;

            uint64 m_bar;                                   ///< the raw guid the bar named at step 2; read, never printed
        };

        /**
         * S1712 `shaman-spirit-hunt`: the wolves of Feral Spirit hit the Camel for 15 s. Spirit Hunt (58877, the wolf's
         * passive aura) heals the wolf and its master for 150 percent of each landed hit (58879, cast by the wolf, one heal at
         * each of the two); a miss heals nothing. The wolves' own swing is read from the damage logs (SMSG_ATTACKERSTATEUPDATE
         * of a wolf, the hits that landed) and the heals from the heal logs (SMSG_SPELLHEALLOG of 58879 with a wolf as its
         * caster), over every window of the fight. A heal on a unit at full health still logs, with the whole heal as its
         * amount and the overheal beside it: the amounts are judged, never the health. The wolves' attack power is read from
         * each wolf by call, once as it is summoned (the template's) and once after its first update, against his, read from
         * him by call: the wolf takes 30 percent of it (the user's ruling); then the wolves end, Feral Spirit's cooldown is
         * taken off by call (it runs on the wall clock, which the harness does not advance), Glyph of Feral Spirit (63271) is
         * put on him and Feral Spirit is cast again: the wolves take 30 percent more. Steps, each a wait whose act is named:
         *  1. at 0.3 s: the Camel his victim, Feral Spirit cast, the wolves' attack power read (1.2 s);
         *  2. nothing (15 s of the wolves hitting the Camel);
         *  3. the hits, the heals and the wolves' attack power read, the wolves ended, the cooldown taken off, the glyph put on
         *     him and Feral Spirit cast again (1.5 s);
         *  4. the new wolves' attack power read, the wolves ended.
         *
         * `hunt`: `hunt=<the heals of 58879 by a wolf>/<the hits a wolf landed>,ap=<the share of his attack power a wolf took,
         * in percent>,glyph=<the same with the glyph>`. OK at `hunt=<2 x hits>/<hits>,ap=30,glyph=60` with every heal 150 percent
         * of a hit (a point of room); the master heals nothing and gives the wolves the template's numbers: BUG at
         * `hunt=0/<hits>,ap=0,glyph=0`. The hits are a count, never fewer than three over 15 s of two wolves (a swing may miss,
         * be dodged or parried: the judge counts the hits that landed).
         */
        class ShamanSpiritHunt : public ShamanWolfScenario
        {
        public:
            ShamanSpiritHunt() : ShamanWolfScenario("shaman-spirit-hunt", 1712, "hunt") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(1200), Wait(15000), Wait(1500), Wait(500) };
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
                int64 wolves = 0;
                if (k == kCallStep)
                {
                    reads["victim"] = p->Combat().Attack(camel, false) && p->getVictim() == camel ? 1 : 0;
                    reads["cast"] = int64(CallWolves(p, k));
                    reads["base"] = WolfAttackPower(p, wolves);
                    reads["wolves"] = wolves;
                    m_rec.Note("Feral Spirit cast: " + U(uint32(reads["cast"])) + "; " + U(uint32(wolves)) +
                               " wolves stand, as they were made, before their first update");
                    return;
                }
                if (k == kFightStep)
                {
                    return;
                }
                if (k == kShareStep)
                {
                    std::vector<uint64> const guids = WolfGuids(p);
                    reads["now"] = WolfAttackPower(p, wolves);
                    reads["wolves"] = wolves;
                    reads["owner"] = int64(p->GetTotalAttackPowerValue(BASE_ATTACK));
                    m_rec.Note(U(uint32(wolves)) + " wolves stand; his attack power " + U(uint32(reads["owner"])) + ", the wolves' together " +
                               U(uint32(reads["now"])) + " (" + U(uint32(Kept(st, kCallStep, "base"))) + " as they were made)");
                    ReadFight(reads, guids, camel);
                    EndWolves(p);
                    p->Casting().RemoveSpellCooldown(kFeralSpirit, true);
                    m_rec.Note("his cooldown of Feral Spirit taken off by call");
                    PutAura(p, kGlyphOfFeralSpirit, p);
                    reads["glyphHeld"] = Holds(p, kGlyphOfFeralSpirit);
                    reads["glyphAmount"] = AmountOf(p, kGlyphOfFeralSpirit, EFFECT_INDEX_0);
                    m_rec.Note(std::string("Glyph of Feral Spirit put on him: ") + (reads["glyphHeld"] ? "held" : "not held") + ", its amount " +
                               std::to_string(reads["glyphAmount"]));
                    reads["cast"] = int64(CallWolves(p, k));
                    reads["base"] = WolfAttackPower(p, wolves);
                    reads["againWolves"] = wolves;
                    return;
                }
                reads["now"] = WolfAttackPower(p, wolves);
                reads["wolves"] = wolves;
                reads["owner"] = int64(p->GetTotalAttackPowerValue(BASE_ATTACK));
                m_rec.Note(U(uint32(wolves)) + " wolves stand with the glyph; his attack power " + U(uint32(reads["owner"])) +
                           ", the wolves' together " + U(uint32(reads["now"])) + " (" + U(uint32(Kept(st, kShareStep, "base"))) +
                           " as they were made)");
                EndWolves(p);
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                int64 const hits = Kept(st, kShareStep, "hits");
                int64 const heals = Kept(st, kShareStep, "heals");
                int64 const share = ShareOf(Kept(st, kShareStep, "now") - Kept(st, kCallStep, "base"), Kept(st, kShareStep, "wolves"),
                                            Kept(st, kShareStep, "owner"));
                int64 const glyph = ShareOf(Kept(st, kGlyphStep, "now") - Kept(st, kShareStep, "base"), Kept(st, kGlyphStep, "wolves"),
                                            Kept(st, kGlyphStep, "owner"));
                bool const staged = Kept(st, kCallStep, "camel") == 1 && Kept(st, kCallStep, "victim") == 1 &&
                                    Kept(st, kCallStep, "cast") == int64(kFeralSpirit) && Kept(st, kCallStep, "wolves") == kWolves &&
                                    Kept(st, kShareStep, "wolves") == kWolves && Kept(st, kShareStep, "cast") == int64(kFeralSpirit) &&
                                    Kept(st, kShareStep, "againWolves") == kWolves && Kept(st, kGlyphStep, "wolves") == kWolves &&
                                    Kept(st, kShareStep, "glyphHeld") == 1;
                bool const hunted = hits >= kLeastHits && heals == 2 * hits && Kept(st, kShareStep, "healsOk") == 1 &&
                                    Kept(st, kShareStep, "split") == 1;
                bool const takes = share == kShare && glyph == kShare + kGlyphShare && Kept(st, kShareStep, "glyphAmount") == kGlyphShare;
                bool const ok = staged && hunted && takes;
                std::string const value = "hunt=" + std::to_string(heals) + "/" + std::to_string(hits) + ",ap=" + std::to_string(share) +
                                          ",glyph=" + std::to_string(glyph);
                std::string const detail =
                    "each landed hit of a wolf heals it and him for 150% of the hit (" + U(kSpiritHuntHeal) + "), a miss heals nothing, and a wolf "
                    "takes 30% of his attack power, 60% with Glyph of Feral Spirit (" + U(kGlyphOfFeralSpirit) + "); the master heals nothing and "
                    "leaves the template's numbers";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The hits the wolves landed and the heals of 58879 they cast over the windows of the fight (steps 1 and 2): the
            /// hits (a swing of a wolf that dealt damage), the heals (58879 with a wolf as its caster), how many fell on the
            /// wolves and how many on him, and whether every heal is 150 percent of a hit (a point of room), the heals and the
            /// hits each in order of size. A heal that crit is counted and left out of the amounts.
            void ReadFight(std::map<std::string, int64>& reads, std::vector<uint64> const& wolves, Unit* camel)
            {
                std::vector<uint32> hits;
                std::vector<uint32> heals;
                int64 onWolves = 0;
                int64 onOwner = 0;
                int64 crits = 0;
                int64 overhealed = 0;
                for (uint32 k = kCallStep; k <= kFightStep; ++k)
                {
                    std::vector<std::string> const windows = StepWindows(k);
                    for (Recorder::Seen const& packet : m_rec.Packets())
                    {
                        if (packet.payload.empty() || std::find(windows.begin(), windows.end(), packet.window) == windows.end())
                        {
                            continue;
                        }
                        if (packet.opcode == SMSG_ATTACKERSTATEUPDATE)
                        {
                            // the hit word, then the attacker's and the target's packed guids and the damage
                            size_t at = 4;
                            uint64 attacker = 0;
                            uint64 target = 0;
                            if (PackedGuidAt(packet.payload, at, attacker) && PackedGuidAt(packet.payload, at, target) &&
                                packet.payload.size() >= at + 4 && std::find(wolves.begin(), wolves.end(), attacker) != wolves.end() &&
                                target == camel->GetObjectGuid().GetRawValue())
                            {
                                uint32 const damage = uint32(packet.payload[at]) | (uint32(packet.payload[at + 1]) << 8) |
                                                      (uint32(packet.payload[at + 2]) << 16) | (uint32(packet.payload[at + 3]) << 24);
                                if (damage > 0)
                                {
                                    hits.push_back(damage);
                                }
                            }
                        }
                        else if (packet.opcode == SMSG_SPELLHEALLOG)
                        {
                            Trace::SpellHealLog log;
                            if (Trace::ReadSpellHealLog(&packet.payload[0], packet.payload.size(), log) && log.spell == kSpiritHuntHeal &&
                                std::find(wolves.begin(), wolves.end(), log.caster) != wolves.end())
                            {
                                onWolves += std::find(wolves.begin(), wolves.end(), log.target) != wolves.end() ? 1 : 0;
                                onOwner += std::find(wolves.begin(), wolves.end(), log.target) == wolves.end() ? 1 : 0;
                                crits += log.critical ? 1 : 0;
                                overhealed += log.overheal ? 1 : 0;
                                if (!log.critical)
                                {
                                    heals.push_back(log.heal);
                                }
                            }
                        }
                    }
                }
                // each landed hit is healed twice, at 150 percent of it as the engine truncates (a point of room each way)
                std::vector<uint32> want;
                for (uint32 damage : hits)
                {
                    want.push_back(uint32(uint64(damage) * 150 / 100));
                    want.push_back(uint32(uint64(damage) * 150 / 100));
                }
                std::sort(want.begin(), want.end());
                std::sort(heals.begin(), heals.end());
                bool ok = crits > 0 || heals.size() == want.size();
                for (size_t i = 0; ok && crits == 0 && i < heals.size(); ++i)
                {
                    ok = heals[i] + 1 >= want[i] && heals[i] <= want[i] + 1;
                }
                reads["hits"] = int64(hits.size());
                reads["heals"] = int64(heals.size()) + crits;
                reads["healsOk"] = ok ? 1 : 0;
                reads["split"] = onWolves == onOwner ? 1 : 0;
                m_rec.Note(U(uint32(hits.size())) + " hits of the wolves landed on the Camel; " + U(uint32(reads["heals"])) + " heals of 58879 by a wolf: " +
                           U(uint32(onWolves)) + " on the wolves, " + U(uint32(onOwner)) + " on him, " + U(uint32(crits)) + " crit, " +
                           U(uint32(overhealed)) + " with an overheal (the log's amount is the whole heal, the overheal beside it)");
            }

            /// The packed guid of a payload at `pos` (a mask byte, then a byte for each bit it sets), the raw guid in `guid`.
            static bool PackedGuidAt(std::vector<uint8> const& payload, size_t& pos, uint64& guid)
            {
                if (pos >= payload.size())
                {
                    return false;
                }
                uint8 const mask = payload[pos++];
                guid = 0;
                for (uint32 bit = 0; bit < 8; ++bit)
                {
                    if ((mask >> bit) & 1u)
                    {
                        if (pos >= payload.size())
                        {
                            return false;
                        }
                        guid |= uint64(payload[pos++]) << (bit * 8);
                    }
                }
                return true;
            }

            /// The share of his attack power each wolf took, in percent: the attack power the wolves gained together, over the
            /// wolves and his, rounded; -1 when there is no wolf or he has no attack power.
            static int64 ShareOf(int64 gained, int64 wolves, int64 owner)
            {
                if (wolves <= 0 || owner <= 0)
                {
                    return -1;
                }
                return int64(std::lround(100.0 * double(gained) / double(wolves) / double(owner)));
            }

            static constexpr int64 kWolves = 2;
            static constexpr int64 kLeastHits = 3;
            static constexpr int64 kShare = 30;             ///< the ruling's share, in percent
            static constexpr int64 kGlyphShare = 30;        ///< the glyph's effect 0
            static constexpr uint32 kCallStep = 0;
            static constexpr uint32 kFightStep = 1;
            static constexpr uint32 kShareStep = 2;
            static constexpr uint32 kGlyphStep = 3;
            static constexpr size_t kSteps = 4;
        };
    }

    namespace
    {
        /**
         * S3731 `shaman-spirit-wolves-haste-crit`: Berserking (26297, +20% haste on him alone) put on him by call and the
         * Camel attacked, Feral Spirit; then Bloodlust (2825) on him and his melee crit set to 40 by call; then his wolves
         * ended and called again, after the Bloodlust.
         *
         * `swing=<a>/<b>/<c>,crit=<own>/<a>/<b>/<c>`: a wolf's swing field and its chance to crit the Camel in percent at
         * each step. OK at swing 1250/961/1250 (1500 by 1.2; by 1.3 once more from the wolf's own Bloodlust; the owner's
         * alone again) and crit 5 plus his at each step. BUG where no wolf takes his haste or crit: swing 1500 and crit 5
         * throughout.
         */
        class ShamanWolvesHasteCrit : public ShamanWolfScenario
        {
        public:
            ShamanWolvesHasteCrit() : ShamanWolfScenario("shaman-spirit-wolves-haste-crit", 3731, "wolfstats") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(2500), Wait(2500), Wait(2500) };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= 3 || !p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (!atRead)
                {
                    reads["ran"] = 1;
                    if (k == 0)
                    {
                        PutAura(p, kBerserking);
                        p->Combat().Attack(camel, false);
                        reads["cast"] = CallWolves(p, k);
                    }
                    else if (k == 1)
                    {
                        p->CastSpell(p, kBloodlust, true);
                        p->SetFloatValue(PLAYER_CRIT_PERCENTAGE, 40.0f);
                    }
                    else
                    {
                        EndWolves(p);
                        p->Casting().RemoveSpellCooldown(kFeralSpirit, true);
                        reads["cast"] = CallWolves(p, k);
                    }
                    return;
                }
                reads["read"] = 1;
                if (k == 0)
                {
                    m_own = int32(p->GetFloatValue(PLAYER_CRIT_PERCENTAGE));
                }
                for (Creature* wolf : Alive(p, kSpiritWolf))
                {
                    if (!wolf->IsInWorld())
                    {
                        continue;
                    }
                    m_swing[k] = uint32(wolf->GetFloatValue(UNIT_FIELD_BASEATTACKTIME));
                    m_crit[k] = int32(wolf->Combat().GetUnitCriticalChance(BASE_ATTACK, camel) + 0.5f);
                    m_rec.Note("wolf: swing " + std::to_string(m_swing[k]) + ", crit " + std::to_string(m_crit[k]) +
                               ", Bloodlust " + (wolf->Auras().HasAura(kBloodlust) ? "yes" : "no") + ", his crit " +
                               std::to_string(int32(p->GetFloatValue(PLAYER_CRIT_PERCENTAGE))));
                }
                if (k == 2)
                {
                    EndWolves(p);
                    p->Auras().RemoveAurasDueToSpell(kBloodlust);
                    p->Auras().RemoveAurasDueToSpell(kSated);
                }
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, 3))
                {
                    return "BUG(the steps did not all run)";
                }
                std::string const value = "swing=" + std::to_string(m_swing[0]) + "/" + std::to_string(m_swing[1]) + "/" +
                                          std::to_string(m_swing[2]) + ",crit=" + std::to_string(m_own) + "/" +
                                          std::to_string(m_crit[0]) + "/" + std::to_string(m_crit[1]) + "/" +
                                          std::to_string(m_crit[2]);
                bool const ok = m_swing[0] == 1250 && m_swing[1] == 961 && m_swing[2] == 1250 &&
                                m_crit[0] == 5 + m_own && m_crit[1] == 45 && m_crit[2] == 45;
                return "wolfstats=" + value + (ok ? "(OK: " : "(BUG: ") +
                       "the wolves take his melee haste and crit live, a raid haste buff once)";
            }

        private:
            static constexpr uint32 kBerserking = 26297;
            static constexpr uint32 kBloodlust = 2825;
            static constexpr uint32 kSated = 57724;

            uint32 m_swing[3] = { 0, 0, 0 };
            int32 m_crit[3] = { 0, 0, 0 };
            int32 m_own = 0;
        };
    }

    namespace
    {
        /**
         * S3734 `shaman-spirit-wolves-avoidance`: Feral Spirit, then the share of an area attack a wolf takes, of the
         * Camel's and of the shaman's own, read by call.
         *
         * `avoidance=<camel>/<his>`, percents. OK at `avoidance=10/100`; BUG where the wolves hold no avoidance:
         * `avoidance=100/100`.
         */
        class ShamanWolvesAvoidance : public ShamanWolfScenario
        {
        public:
            ShamanWolvesAvoidance() : ShamanWolfScenario("shaman-spirit-wolves-avoidance", 3734, "avoidance") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(3000) }; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= 1 || !p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (!atRead)
                {
                    reads["ran"] = 1;
                    reads["cast"] = CallWolves(p, k);
                    return;
                }
                reads["read"] = 1;
                for (Creature* wolf : Alive(p, kSpiritWolf))
                {
                    m_taken = std::to_string(AreaTaken(*wolf, *camel)) + "/" + std::to_string(AreaTaken(*wolf, *p));
                }
                EndWolves(p);
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, 1))
                {
                    return "BUG(the steps did not all run)";
                }
                bool const ok = m_taken == "10/100";
                return "avoidance=" + m_taken + (ok ? "(OK: " : "(BUG: ") +
                       "a tenth of a creature's area damage, a player's whole)";
            }

        private:
            /// The percent of an area attack's damage (Arcane Explosion 1449) of `caster` that `victim` takes.
            static int32 AreaTaken(Unit& victim, Unit const& caster)
            {
                SpellEntry const* blast = sSpellStore.LookupEntry(1449);
                return blast ? int32(Spells::DamageTakenMultiplier(victim, caster, *blast) * 100.0f + 0.5f) : -1;
            }

            std::string m_taken = "none";
        };
    }

    void RegisterShamanSpiritWolfScenarios(Runner& r)
    {
        r.Register(new ShamanFeralSpirit());
        r.Register(new ShamanSpiritWalkMoved());
        r.Register(new ShamanSpiritWolvesBar());
        r.Register(new ShamanSpiritHunt());
        r.Register(new ShamanWolvesHasteCrit());
        r.Register(new ShamanWolvesAvoidance());
    }
}
