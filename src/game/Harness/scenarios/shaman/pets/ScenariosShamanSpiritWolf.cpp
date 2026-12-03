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

#include "scenarios/shaman/ShamanScenarioHelpers.h"
#include "entities/player/pets/PlayerPetCache.h"

#include <cmath>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanSpiritWolf.cpp
 * @brief The Spirit Wolves' scenarios (1635, 1636): Feral Spirit calls two Spirit Wolves as the shaman's guardians (not one
 * wolf saved as his pet), which attack his victim; Spirit Walk's immunity lands on the wolf that casts it, as it did
 * when the engine added it as a precast spell (the move to a pre-hit row keeps it).
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Feral Spirit (51533), the Spirit Wolf's spells (Bash 58861, Spirit Walk 58875 and its immunity
        /// 58876, Twin Howl 58867 and 58857), as prints.py writes them from the client data.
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

            uint32 m_petNumber;                             ///< the pet number of the pet his cast made, 0 for none; never printed
        };

        /**
         * S1635 `shaman-feral-spirit`: a level 85 dwarf shaman who has learnt Feral Spirit (51533) and a Camel 10 yards ahead of
         * him, which he attacks by call (Unit::Attack: his victim; no swing). He casts Feral Spirit as the client's handler
         * does; the effect's summon properties (1161) are of the pets group, which Spell::EffectSummonType sends to
         * DoSummonGuardian beside Force of Nature's (1562), so that its value of 2 gives two Spirit Wolves (creature 29264)
         * that are guardians of his, made with no pet slot and no `character_pet` row. The wolves' AI (SpiritWolfAI, the
         * AIName DB-SW1 gives 29264) takes the unit he fights at its first update. Steps, each a wait whose act is named:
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
                    reads["victim"] = p->Attack(camel, false) && p->getVictim() == camel ? 1 : 0;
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
                SpellAuraHolder* immunity = wolf ? wolf->GetSpellAuraHolder(kSpiritWalkImmunity) : NULL;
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
    }

    void RegisterShamanSpiritWolfScenarios(Runner& r)
    {
        r.Register(new ShamanFeralSpirit());
        r.Register(new ShamanSpiritWalkMoved());
    }
}
