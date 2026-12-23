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

#include "Harness/scenarios/warrior/WarriorScenarioHelpers.h"
#include "spells/pipeline/Spell.h"

#include <cmath>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarriorRudeInterruption.cpp
 * @brief The scenario of the talent Rude Interruption (1919): the buff a Pummel that interrupts a cast gives, and what
 * the buff raises.
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of Rude Interruption rank 2 (61221) and its buff (86663), Pummel (6552) and the Camel's
        /// Spark (32110), as prints.py writes them from the client data, besides the Fury path's (FuryPathPrints): rank
        /// 1 (61216) and its buff (86662) are on the path.
        std::vector<SpellPrint> const& RudeInterruptionPrints()
        {
            static std::vector<SpellPrint> const prints = FuryPathPrints(
            {
// 61221: 26 fields, fnv 2cfd8099
{ 61221, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 549756010496 }, { "eff0.EffectTriggerSpell", 86663 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 86663: 26 fields, fnv 3f11f5e8
{ 86663, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectSpellClassMask.Flags", 144115188646281220 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 6552: 26 fields, fnv 4daf6710
{ 6552, { { "eff0.present", 1 }, { "eff0.Effect", 68 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 26 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 32110: 26 fields, fnv 56b50723
{ 32110, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1919 `warrior-rude-interruption`: a level 85 human warrior in Battle Stance, staged as a Fury warrior with
         * Rude Interruption rank 2 (FuryPath() with 61221 in place of 61216: 2 points instead of 1) and taught Pummel
         * (6552), a Camel three yards ahead. In six steps, each a wait whose act is made by call:
         *  1. the staging: the talent's holder, Pummel known, and what the buff will raise, read before it stands: his
         *     main-hand damage fields and the done step of a fixed 10000 for Bloodthirst
         *     (UnitCombat::MeleeDamageBonusDone);
         *  2. the Camel starts Spark (32110: 2000 ms, Nature, interruptible) at him and leaves it running
         *     (EnemyStartsCast);
         *  3. 0.8 s later a forced-hit Pummel (a plain hit armed for its roll, its cooldown, its category 88 and the
         *     global cooldown off, his rage at the most, him held in combat): the Camel's cast stops, and the buff the
         *     talent answered, 86663, is on him with its duration; with it, his damage fields and the done step again;
         *     then the buff taken off and the fields and the done step once more;
         *  4. 3 s later, with the Camel idle, a forced-hit Pummel again (everything off as before): no buff;
         *  5. 3 s later (Pummel's 4 s lock of the Camel's Nature school is over, which runs on the map's clock) rank 1
         *     (61216, put on him by call with rank 2's holder taken off, the stage teaching one rank), the Camel starts
         *     Spark again;
         *  6. 0.8 s later a forced-hit Pummel: the buff 86662 and its duration.
         *
         * The 4.3.4 client data: 61216 -> 86662 (aura 79, all schools +5, 15000 ms), 61221 -> 86663 (the same, 30000
         * ms), the text "Successfully interrupting a spell with Pummel increases your damage by 5% for 15 / 30 sec";
         * Pummel (6552) holds one effect, INTERRUPT_CAST, costs 10 rage and has the category 88 (10000 ms). The
         * effect's class mask names the shouts, so the talent needed a row: the database rows of 22.16.041 (DB-WR4)
         * name Pummel (family 4, mask 0x8) and the interrupt result of the hit (procEx 0x1000). The engine carries the
         * interrupt (Spell::EffectInterruptCast marks the hit, the hit's proc event takes PROC_EX_INTERRUPT) and the
         * buff's 5 percent reaches the damage fields (aura 79's misc value holds every school; no damage path reads its
         * class mask).
         *
         * `rudeInterruption`: `rank2=<86663 on him after the interrupt, 1 or 0>/<its duration in ms>/<the Camel still
         * casting after the interrupt>,idle=<86663 on him after the idle Pummel>,rank1=<86662 on him>/<its duration in
         * ms>,buff=<his damage fields with the buff over without, minimum and maximum, in thousandths>/<Bloodthirst's
         * done step with the buff over without>,back=<the fields and the done step as they were once the buff was off,
         * 1 or 0>`. OK at `rank2=1/30000/0,idle=0,rank1=1/15000,buff=1050/1050/1050,back=1` on both trees on the world
         * 22.16.041: the proc is the row's and the damage the engine's. On 22.16.040 the talent never procs
         * (`rank2=0/-1/0`: BUG).
         */
        class WarriorRudeInterruption : public WarriorFuryScenario
        {
        public:
            WarriorRudeInterruption() : WarriorFuryScenario("warrior-rude-interruption", 1919, "rudeInterruption") {}

        protected:
            bool TakesDamage() const override { return true; }

            /// The Fury path with Rude Interruption's second rank in place of its first.
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                std::vector<uint32> path = FuryPath();
                for (uint32& spell : path)
                {
                    spell = spell == kTalentOne ? kTalentTwo : spell;
                }
                return FuryTalents(path);
            }

            std::vector<uint32> KitSpells() const override { return { kPummel }; }

            void AfterStage(Player& p) override
            {
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kShortMs), Wait(kLeadMs), Wait(kLongMs), Wait(kLongMs), Wait(kLeadMs), Wait(kShortMs) };
            }

            std::vector<SpellPrint> Prints() const override { return RudeInterruptionPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                switch (k)
                {
                    case kStage:
                        reads["held"] = Holds(p, kTalentTwo);
                        reads["known"] = p->HasSpell(kPummel) ? 1 : 0;
                        reads["buffBefore"] = Holds(p, kBuffTwo) + Holds(p, kBuffOne);
                        reads["minBase"] = FieldHundredths(*p, UNIT_FIELD_MINDAMAGE);
                        reads["maxBase"] = FieldHundredths(*p, UNIT_FIELD_MAXDAMAGE);
                        reads["doneBase"] = DoneStepOf(*p, camel, kBloodthirst);
                        m_rec.Note("his Rude Interruption " + U(kTalentTwo) + ": " + HolderOf(p, kTalentTwo) + "; his main-hand damage fields " +
                                   std::to_string(reads["minBase"]) + " to " + std::to_string(reads["maxBase"]) + " (hundredths), Bloodthirst's done step on " +
                                   U(kDoneDamage) + ": " + std::to_string(reads["doneBase"]));
                        break;
                    case kStartTwo:
                    case kStartOne:
                        if (k == kStartOne)
                        {
                            p->Auras().RemoveAurasDueToSpell(kTalentTwo);
                            p->Auras().RemoveAurasDueToSpell(kBuffTwo);
                            PutAura(p, kTalentOne, p);
                            reads["held"] = Holds(p, kTalentOne);
                            m_rec.Note("his Rude Interruption " + U(kTalentOne) + " put on him by call, rank 2's holder off: " + HolderOf(p, kTalentOne));
                        }
                        HoldInCombat(*p, *camel);
                        reads["casting"] = EnemyStartsCast(*camel, *p, kSpark) ? 1 : 0;
                        m_rec.Note(std::string("the Camel starts ") + U(kSpark) + " at him: " + (reads["casting"] ? "it casts" : "it casts nothing"));
                        break;
                    case kPummelTwo:
                        Pummel(*p, *camel, k, kBuffTwo, true, reads);
                        ReadBuff(*p, camel, reads);
                        break;
                    case kPummelIdle:
                        Pummel(*p, *camel, k, kBuffTwo, false, reads);
                        break;
                    default:
                        Pummel(*p, *camel, k, kBuffOne, true, reads);
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(kSteps) + ")";
                }
                auto read = [&st](uint32 k, char const* name) { return Kept(st, k, name); };
                int64 const minRatio = Ratio(read(kPummelTwo, "minWith"), read(kStage, "minBase"));
                int64 const maxRatio = Ratio(read(kPummelTwo, "maxWith"), read(kStage, "maxBase"));
                int64 const doneRatio = Ratio(read(kPummelTwo, "doneWith"), read(kStage, "doneBase"));
                bool const back = read(kPummelTwo, "minAfter") == read(kStage, "minBase") && read(kPummelTwo, "maxAfter") == read(kStage, "maxBase") &&
                                  read(kPummelTwo, "doneAfter") == read(kStage, "doneBase");
                std::string const value =
                    "rank2=" + std::to_string(read(kPummelTwo, "buff")) + "/" + std::to_string(read(kPummelTwo, "ms")) + "/" +
                    std::to_string(read(kPummelTwo, "castingAfter")) + ",idle=" + std::to_string(read(kPummelIdle, "buff")) +
                    ",rank1=" + std::to_string(read(kPummelOne, "buff")) + "/" + std::to_string(read(kPummelOne, "ms")) +
                    ",buff=" + std::to_string(minRatio) + "/" + std::to_string(maxRatio) + "/" + std::to_string(doneRatio) +
                    ",back=" + (back ? "1" : "0");
                bool const staged = read(kStage, "held") == 1 && read(kStage, "known") == 1 && read(kStage, "buffBefore") == 0 && read(kStartTwo, "casting") == 1 &&
                                    read(kStartOne, "held") == 1 && read(kStartOne, "casting") == 1 && read(kPummelTwo, "castingBefore") == 1 &&
                                    read(kPummelOne, "castingBefore") == 1 && read(kPummelIdle, "castingBefore") == 0 &&
                                    CastFailedResult(kPummelTwo, kPummel) < 0 && CastFailedResult(kPummelIdle, kPummel) < 0 &&
                                    CastFailedResult(kPummelOne, kPummel) < 0;
                if (!staged)
                {
                    return "INVALID(the talent, Pummel or the Camel's cast was not as the scenario needs, or Pummel was refused: " + value + ")";
                }
                bool const ok = read(kPummelTwo, "buff") == 1 && read(kPummelTwo, "ms") == kRankTwoMs && read(kPummelTwo, "castingAfter") == 0 &&
                                read(kPummelIdle, "buff") == 0 && read(kPummelOne, "buff") == 1 && read(kPummelOne, "ms") == kRankOneMs &&
                                minRatio >= 1049 && minRatio <= 1051 && maxRatio >= 1049 && maxRatio <= 1051 && doneRatio == 1050 && back;
                std::string const detail =
                    "a Pummel that stops the Camel's Spark puts Rude Interruption's buff on him, 30 s at rank 2 and 15 s at rank 1 (86663, 86662), "
                    "a Pummel at an idle Camel none, and the buff's 5 percent reaches his weapon damage and Bloodthirst's done step; the talent "
                    "needs the row of the world 22.16.041";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The steps, in order.
            enum : uint32
            {
                kStage, kStartTwo, kPummelTwo, kPummelIdle, kStartOne, kPummelOne,
                kSteps
            };

            static constexpr uint32 kTalentOne = 61216;     ///< Rude Interruption rank 1: aura 42, 86662, on the path
            static constexpr uint32 kTalentTwo = 61221;     ///< rank 2: 86663
            static constexpr uint32 kBuffOne = 86662;       ///< aura 79, all schools +5, 15000 ms
            static constexpr uint32 kBuffTwo = 86663;       ///< the same, 30000 ms
            static constexpr uint32 kPummel = 6552;         ///< INTERRUPT_CAST, 10 rage, category 88 (10000 ms)
            static constexpr uint32 kSpark = 32110;         ///< the Camel's cast: 2000 ms, Nature, interruptible
            static constexpr int64 kRankOneMs = 15000;
            static constexpr int64 kRankTwoMs = 30000;
            static constexpr uint32 kShortMs = 500;
            static constexpr uint32 kLeadMs = 800;          ///< from the Camel's cast to Pummel, inside Spark's 2000 ms
            /// From a Pummel to the next act: the Camel's Nature lock (4 s) is over by the step after.
            static constexpr uint32 kLongMs = 3000;

            /// A damage field of his in hundredths.
            static int64 FieldHundredths(Player& p, uint16 field)
            {
                return int64(std::lround(double(p.GetFloatValue(field)) * 100.0));
            }

            /// `value` over `base` in thousandths; -1 for a base of 0.
            static int64 Ratio(int64 value, int64 base)
            {
                return base > 0 ? int64(std::lround(double(value) / double(base) * 1000.0)) : -1;
            }

            /// Whether the Camel is casting Spark.
            static int64 CastsSpark(Creature const& camel)
            {
                Spell const* cast = camel.Casting().GetCurrentSpell(CURRENT_GENERIC_SPELL);
                return cast && cast->m_spellInfo->ID == kSpark ? 1 : 0;
            }

            /// A forced-hit Pummel at the Camel, then the Camel's faction put back; read: whether it was casting before
            /// and after, and the buff `buff` on him with its duration.
            void Pummel(Player& p, Creature& camel, uint32 k, uint32 buff, bool interrupts, std::map<std::string, int64>& reads)
            {
                HoldInCombat(p, camel);
                ReadyAgain(p, kPummel);
                SetRage(p, 1000);
                DropForced();
                Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                reads["castingBefore"] = CastsSpark(camel);
                CastAsHandler(&p, kPummel, &camel, uint8(k + 1));
                p.Combat().AttackStop();
                DropForced();
                reads["castingAfter"] = CastsSpark(camel);
                EnemyCastDone(camel);
                reads["buff"] = Holds(&p, buff);
                reads["ms"] = HolderMsOf(&p, buff);
                m_rec.Note(std::string("his Pummel at the Camel, ") + (interrupts ? "casting Spark" : "idle") + ": the Camel casting before " +
                           std::to_string(reads["castingBefore"]) + " and after " + std::to_string(reads["castingAfter"]) + ", his " + U(buff) + ": " +
                           HolderOf(&p, buff) + ", its Nature school " + (camel.IsSpellSchoolLocked(SPELL_SCHOOL_MASK_NATURE) ? "locked" : "free"));
            }

            /// What the buff raises, read with it on him, then with it taken off by call: his main-hand damage fields
            /// and Bloodthirst's done step on kDoneDamage.
            void ReadBuff(Player& p, Creature* camel, std::map<std::string, int64>& reads)
            {
                SetRage(p, 0);
                reads["minWith"] = FieldHundredths(p, UNIT_FIELD_MINDAMAGE);
                reads["maxWith"] = FieldHundredths(p, UNIT_FIELD_MAXDAMAGE);
                reads["doneWith"] = DoneStepOf(p, camel, kBloodthirst);
                p.Auras().RemoveAurasDueToSpell(kBuffTwo);
                reads["minAfter"] = FieldHundredths(p, UNIT_FIELD_MINDAMAGE);
                reads["maxAfter"] = FieldHundredths(p, UNIT_FIELD_MAXDAMAGE);
                reads["doneAfter"] = DoneStepOf(p, camel, kBloodthirst);
                m_rec.Note("with the buff: his damage fields " + std::to_string(reads["minWith"]) + " to " + std::to_string(reads["maxWith"]) +
                           ", Bloodthirst's done step " + std::to_string(reads["doneWith"]) + "; with it taken off " + std::to_string(reads["minAfter"]) +
                           " to " + std::to_string(reads["maxAfter"]) + " and " + std::to_string(reads["doneAfter"]));
            }
        };
    }

    void RegisterWarriorRudeInterruptionScenarios(Runner& r)
    {
        r.Register(new WarriorRudeInterruption());
    }
}
