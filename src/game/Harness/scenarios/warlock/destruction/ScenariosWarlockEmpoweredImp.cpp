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

#include <cstdio>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarlockEmpoweredImp.cpp
 * @brief Empowered Imp's scenario: its second rank (47221) on a Destruction warlock with his Imp out. Orders 1365 and 1386 (the buff landing mid-cast).
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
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
                SpellAuraHolder const* holder = unit->Auras().GetSpellAuraHolder(kEmpoweredImpBuff);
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

        /**
         * S1386 `warlock-empowered-imp-mid-cast`: Empowered Imp's buff (47283: -100 percent to Soul Fire's casting time, 8,000
         * ms, one charge by the head's table) landing while a Soul Fire is being cast. The same warlock as 1365, with his Imp
         * out, Empowered Imp's second rank (47221) and Soul Fire (6353, a cast of 4.0 s) at the Camel six yards ahead; the buff
         * is put on him by call, with the Imp as its caster, 1.5 s into the cast, as the Imp's Firebolt would put it. His mana
         * is set to its maximum before each cast, which is the cast handler's (CastAsHandler). Steps, each a wait whose act is
         * named:
         *  1. at 0.3 s: the Imp read; the step lasts 0.5 s;
         *  2. at 0.8 s: the buff read (none), then Soul Fire at the Camel, a cast of 4.0 s; the step lasts 1.5 s;
         *  3. at 2.3 s: the buff put on him and read (held, its charges); the step lasts 3.0 s, so that the first cast ends
         *     (at 4.8 s) and its hit lands (about 5.1 s) before the next step's read;
         *  4. at 5.3 s: the buff read after the cast, then Soul Fire again; the step lasts 5.5 s;
         *  5. at 10.8 s: the buff read once more (after the second, instant Soul Fire); the step marks the end.
         *
         * `empoweredmid`: `empoweredmid=afterCast=<held or gone>/<its charges>,second=<the second Soul Fire's cast time in ms>,afterSecond=<held or
         * gone>`.
         * The claim (the Warlock issue's left item and #954: "Empowered Imp's buff landing during a Soul Fire cast is used up by
         * that cast here (hotfix 2010-12-13 says not)"): a buff that lands after the cast has begun is not used by that cast, so
         * that it stands after it with its charge and the next Soul Fire is instant: OK at `afterCast=held/1,second=0,afterSecond=gone` (the last read shows the charge was used by the second, instant cast, so
         * that a buff that never loses its charge, as at a world without 22.16.028's row for 47283, does not read OK). The
         * head drops the charge of a modifier aura at the cast end of any spell its mask names (`SpellAuras.cpp`
         * Aura::CanProcFrom takes a cast-end event for a modifier aura with charges; `UnitAuraProcs.cpp` drops it), which
         * the cast that began before the buff came is: `afterCast=gone/0,second=4000,afterSecond=gone` (BUG expected; the master reads the same
         * code).
         */
        class WarlockEmpoweredImpMidCast : public WarlockImpTalentsScenario
        {
        public:
            WarlockEmpoweredImpMidCast() : WarlockImpTalentsScenario("warlock-empowered-imp-mid-cast", 1386, "empoweredmid") {}

        protected:
            std::vector<uint32> PassiveTalents() const override { return { kEmpoweredImp }; }
            std::vector<uint32> Spells() const override { return { kSoulFire, kEmpoweredImp }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kSetupMs), Wait(kCastingMs), Wait(kLandedMs), Wait(kSecondMs), Wait(kEndMs) };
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
                reads["pet"] = pet && pet->GetEntry() == kImpEntry ? 1 : 0;
                reads["talent"] = Holds(p, kEmpoweredImp);
                if (k == kLandedStep && pet)
                {
                    PutAura(p, kEmpoweredImpBuff, pet);
                    m_rec.Note("the buff (" + U(kEmpoweredImpBuff) + ") put on him by call with the Imp as its caster, mid-cast: " + HolderOf(p, kEmpoweredImpBuff));
                }
                SpellAuraHolder const* holder = p->Auras().GetSpellAuraHolder(kEmpoweredImpBuff);
                reads["held"] = holder ? 1 : 0;
                reads["charges"] = ChargesOf(p, kEmpoweredImpBuff);
                m_rec.Note(std::string("the buff: ") + (reads["held"] ? "held" : "gone") + ", " + std::to_string(reads["charges"]) + " charges");
                if ((k == kCastingStep || k == kSecondStep) && camel)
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
                ran = ran && Kept(st, kSetupStep, "pet") == 1 && Kept(st, kSetupStep, "talent") == 1 && Kept(st, kCastingStep, "held") == 0 &&
                      Kept(st, kCastingStep, "cast") == int64(kSoulFire) && Kept(st, kSecondStep, "cast") == int64(kSoulFire) &&
                      Kept(st, kLandedStep, "held") == 1 && Kept(st, kLandedStep, "charges") == 1;
                CastPath const one = CastPathOf(kCastingStep);
                CastPath const two = CastPathOf(kSecondStep);
                ran = ran && one.go == kSoulFire && one.castTime == kSoulFireCastMs && two.go == kSoulFire;
                int64 const held = Kept(st, kSecondStep, "held");
                int64 const charges = Kept(st, kSecondStep, "charges");
                int64 const afterSecond = Kept(st, kEndStep, "held");
                bool const ok = ran && held == 1 && charges == 1 && two.castTime == 0 && afterSecond == 0;
                std::string const value = std::string("empoweredmid=afterCast=") + (held == 1 ? "held" : "gone") + "/" + std::to_string(charges) + ",second=" + U(two.castTime) +
                                          ",afterSecond=" + (afterSecond == 1 ? "held" : "gone");
                std::string const detail =
                    "Empowered Imp's buff (" + U(kEmpoweredImpBuff) + ") that lands after a Soul Fire (" + U(kSoulFire) + ") has begun to cast is not used up by that cast "
                    "(the hotfix of 2010-12-13 as the issue words it): it stands after it with its charge and the next Soul Fire is instant; the code takes the charge at the cast "
                    "end of any spell the buff's mask names";
                return ok ? value + "(OK: " + detail + ")" : "BUG(" + value + "; " + detail + ")";
            }

        private:
            static constexpr uint32 kSoulFireCastMs = 4000;     ///< Soul Fire's cast time at level 85: the client's own
            static constexpr uint32 kSetupMs = 500;
            static constexpr uint32 kCastingMs = 1500;          ///< the buff lands 1.5 s into the cast of 4.0 s
            static constexpr uint32 kLandedMs = 3000;
            static constexpr uint32 kSecondMs = 5500;
            static constexpr uint32 kEndMs = 500;
            static constexpr size_t kSteps = 5;
            static constexpr uint32 kSetupStep = 0;
            static constexpr uint32 kCastingStep = 1;
            static constexpr uint32 kLandedStep = 2;
            static constexpr uint32 kSecondStep = 3;
            static constexpr uint32 kEndStep = 4;
        };
    }

    void RegisterWarlockEmpoweredImpScenarios(Runner& r)
    {
        r.Register(new WarlockEmpoweredImp());
        r.Register(new WarlockEmpoweredImpMidCast());
    }
}
