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
 * @file ScenariosWarriorControlKit.cpp
 * @brief The scenario of the warrior's control spells (1861): Pummel, Disarm, Taunt and Revenge with its glyph.
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of Pummel (6552), Disarm (676), Taunt (355), Revenge (6572), Glyph of Revenge (58364) and Lizard Bolt
        /// (5401, the Camel's cast), as prints.py writes them from the client data; the base prints (the stances, Defensive
        /// State, Victorious State and Victorious) come from WarriorPrints.
        std::vector<SpellPrint> const& ControlKitPrints()
        {
            static std::vector<SpellPrint> const prints = WarriorPrints(
            {
// 6552: 26 fields, fnv 4daf6710
{ 6552, { { "eff0.present", 1 }, { "eff0.Effect", 68 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 26 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 676: 72 fields, fnv 73594f3d
{ 676, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 67 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 87 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 278 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 355: 49 fields, fnv f85d673f
{ 355, { { "eff0.present", 1 }, { "eff0.Effect", 114 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 11 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 6572: 26 fields, fnv 34f81a20
{ 6572, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 88 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 19 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 58364: 49 fields, fnv 2531047a
{ 58364, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 1024 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 16384 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 5401: 26 fields, fnv c00b735e
{ 5401, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 7 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 5 }, { "eff0.EffectRealPointsPerLevel", 1068708659 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1861 `warrior-control-kit`: a level 85 human warrior in Defensive Stance with a one-hander and a shield, taught Pummel
         * (6552), Disarm (676), Taunt (355) and Revenge (6572), and a Camel three yards ahead. Every cast of his lands as a plain
         * hit (a forced hit, no block and no crit), his rage set by call before each, each cooldown taken off him by call. Steps:
         *  1. the Camel starts Lizard Bolt (5401, 2 s, Nature) at him by call, 0.6 s before Pummel;
         *  2. Pummel at the Camel while it casts: whether the cast stopped and whether its Nature school is locked, right after
         *     the cast and at its read 2.2 s later;
         *  3. Disarm, 2.4 s after Pummel: whether the Camel holds it (its main hand and ranged weapon effects) and for how long;
         *     whether its Nature school is still locked (read from the Camel);
         *  4. Taunt, 4.8 s after Pummel: whether the Camel holds it and for how long; whether its Nature school is free again
         *     (Pummel's 4 s over: the lock's end is read, not the spell's duration);
         *  5. the Camel's swing at him forced to be dodged, then Revenge; Glyph of Revenge (58364) put on him by call, a second
         *     dodge and a second Revenge. The spell modifier the glyph gives Revenge's damage is read in thousandths of 1000.
         * The client's texts: Pummel "interrupting spellcasting and preventing any spell in that school from being cast for 4
         * sec", Disarm "disarm the enemy's main hand and ranged weapons for 10 sec", Taunt 3 s, Revenge "instantly counterattack
         * an enemy ... only usable after a successful block, dodge, or parry", its glyph +10 percent.
         *
         * `controlKit`: `pummel=<stopped|through|unlocked|short|missed|unstarted>,lock=<the Nature school locked at the Disarm
         * step>/<locked at the Taunt step>,disarm=<holds the disarm>/<holds the ranged disarm>/<its ms>,taunt=<holds it>/<its
         * ms>,revenge=<the first cast>/<the second>,mod=<before the glyph>/<with it>`. `stopped` is a cast stopped with the school
         * locked right after and at the 2.2 s read, `short` one whose lock was gone by that read, `unlocked` one with no lock.
         * OK at `pummel=stopped,lock=1/0,disarm=1/1/10000,taunt=1/3000,revenge=hit/hit,mod=1000/1100` on both trees.
         */
        class WarriorControlKit : public WarriorStrikeScenario
        {
        public:
            WarriorControlKit() : WarriorStrikeScenario("warrior-control-kit", 1861, "controlKit") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kPummel, kDisarm, kTaunt, kRevenge }; }
            bool TakesDamage() const override { return true; }
            uint32 CastEveryMs() const override { return kEveryMs; }
            uint32 CastReadMs() const override { return kReadMs; }

            void AfterStage(Player& p) override
            {
                m_shield = GiveOneHandAndShield(p);
                m_rec.Note(std::string("his one-hander and shield: ") + (m_shield ? "equipped" : "not equipped"));
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps(kSteps);
                steps[kPrep] = Wait(kShortMs);
                steps[kLead] = Wait(kLeadMs);
                steps[kPummelCast] = CastOf(kPummel);
                steps[kDisarmCast] = CastOf(kDisarm);
                steps[kTauntCast] = CastOf(kTaunt);
                steps[kDodgeOne] = Wait(kActMs);
                steps[kRevengeOne] = CastOf(kRevenge);
                steps[kGlyph] = Wait(kActMs);
                steps[kRevengeTwo] = CastOf(kRevenge);
                steps[kEnd] = Wait(kShortMs);
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return ControlKitPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    if (k == kPummelCast)
                    {
                        reads["lockedAtRead"] = camel->IsSpellSchoolLocked(SPELL_SCHOOL_MASK_NATURE) ? 1 : 0;
                    }
                    // what the next cast needs: a plain hit armed and his rage, set after this step
                    if (k + 1 < kSteps && IsCast(st.steps[k + 1]))
                    {
                        ForceCleanHit(*p);
                        SetRage(*p, kRage);
                    }
                    return;
                }
                switch (k)
                {
                    case kPrep:
                        reads["stance"] = EnterStance(*p, kDefensiveStance) ? 1 : 0;
                        SetRage(*p, kRage);
                        break;
                    case kLead:
                    {
                        camel->CastSpell(p, kLizardBolt, false);
                        Spell const* cast = camel->Casting().GetCurrentSpell(CURRENT_GENERIC_SPELL);
                        reads["casting"] = cast && cast->m_spellInfo->ID == kLizardBolt ? 1 : 0;
                        m_rec.Note(std::string("the Camel casts ") + U(kLizardBolt) + " at him: " + (reads["casting"] ? "it casts" : "it casts nothing"));
                        break;
                    }
                    case kPummelCast:
                    {
                        Spell const* cast = camel->Casting().GetCurrentSpell(CURRENT_GENERIC_SPELL);
                        reads["casting"] = cast && cast->m_spellInfo->ID == kLizardBolt ? 1 : 0;
                        reads["locked"] = camel->IsSpellSchoolLocked(SPELL_SCHOOL_MASK_NATURE) ? 1 : 0;
                        m_rec.Note(std::string("right after Pummel: the Camel ") + (reads["casting"] ? "casts" : "casts nothing") + ", its Nature school " +
                                   (reads["locked"] ? "locked" : "free"));
                        break;
                    }
                    case kDisarmCast:
                        reads["lock"] = camel->IsSpellSchoolLocked(SPELL_SCHOOL_MASK_NATURE) ? 1 : 0;
                        reads["main"] = camel->Auras().HasAuraType(SPELL_AURA_MOD_DISARM) ? 1 : 0;
                        reads["ranged"] = camel->Auras().HasAuraType(SPELL_AURA_MOD_DISARM_RANGED) ? 1 : 0;
                        reads["ms"] = MaxMs(camel, kDisarm);
                        m_rec.Note("the Camel disarmed: main hand " + std::to_string(reads["main"]) + ", ranged " + std::to_string(reads["ranged"]) +
                                   ", " + std::to_string(reads["ms"]) + " ms");
                        break;
                    case kTauntCast:
                        reads["lock"] = camel->IsSpellSchoolLocked(SPELL_SCHOOL_MASK_NATURE) ? 1 : 0;
                        reads["held"] = Holds(camel, kTaunt);
                        reads["ms"] = MaxMs(camel, kTaunt);
                        m_rec.Note("the Camel taunted: " + std::to_string(reads["held"]) + ", " + std::to_string(reads["ms"]) + " ms");
                        break;
                    case kDodgeOne:
                        Avoid(st, k, *p, camel);
                        reads["mod"] = ModOf(*p);
                        break;
                    case kGlyph:
                        PutAura(p, kGlyphOfRevenge, p);
                        reads["glyph"] = Holds(p, kGlyphOfRevenge);
                        reads["mod"] = ModOf(*p);
                        Avoid(st, k, *p, camel);
                        m_rec.Note("Glyph of Revenge put on him by call: " + std::to_string(reads["glyph"]) + ", the damage modifier of Revenge " +
                                   std::to_string(reads["mod"]) + " of 1000");
                        break;
                    default:
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!m_shield)
                {
                    return "INVALID(his one-hander and shield did not hold in his hands; the gear notes name what he holds)";
                }
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(kSteps) + ")";
                }
                std::string const stopped = Result(st);
                std::string const line =
                    "pummel=" + stopped + ",lock=" + std::to_string(Kept(st, kDisarmCast, "lock")) + "/" +
                    std::to_string(Kept(st, kTauntCast, "lock")) + ",disarm=" + std::to_string(Kept(st, kDisarmCast, "main")) + "/" +
                    std::to_string(Kept(st, kDisarmCast, "ranged")) + "/" + std::to_string(Kept(st, kDisarmCast, "ms")) + ",taunt=" +
                    std::to_string(Kept(st, kTauntCast, "held")) + "/" + std::to_string(Kept(st, kTauntCast, "ms")) + ",revenge=" +
                    CastWord(st, kRevengeOne, kRevenge) + "/" + CastWord(st, kRevengeTwo, kRevenge) + ",mod=" +
                    std::to_string(Kept(st, kDodgeOne, "mod")) + "/" + std::to_string(Kept(st, kGlyph, "mod"));
                bool const staged = Kept(st, kPrep, "stance") == 1 && Kept(st, kGlyph, "glyph") == 1 &&
                                    Kept(st, kDodgeOne, "state") == 1 && Kept(st, kGlyph, "state") == 1;
                if (!staged)
                {
                    return "INVALID(his stance, the dodges or the glyph were not staged as the scenario needs them: " + line + ")";
                }
                bool const ok = line == "pummel=stopped,lock=1/0,disarm=1/1/10000,taunt=1/3000,revenge=hit/hit,mod=1000/1100";
                std::string const detail =
                    "Pummel (6552) stops a Camel's Lizard Bolt (5401) and locks its Nature school until 4 s after the kick; Disarm (676) takes its main "
                    "hand and ranged weapons for 10 s; Taunt (355) holds 3 s; Revenge (6572) hits after a dodge and does 10 percent more "
                    "with Glyph of Revenge (58364)";
                return line + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The steps, in order.
            enum : uint32
            {
                kPrep, kLead, kPummelCast, kDisarmCast, kTauntCast, kDodgeOne, kRevengeOne, kGlyph, kRevengeTwo, kEnd,
                kSteps
            };

            static constexpr uint32 kPummel = 6552;
            static constexpr uint32 kDisarm = 676;
            static constexpr uint32 kTaunt = 355;
            static constexpr uint32 kRevenge = 6572;
            static constexpr uint32 kGlyphOfRevenge = 58364;
            static constexpr uint32 kLizardBolt = 5401;
            static constexpr uint32 kRage = 1000;
            static constexpr uint32 kEveryMs = 2400;
            static constexpr uint32 kReadMs = 2200;
            static constexpr uint32 kShortMs = 500;
            static constexpr uint32 kLeadMs = 600;
            static constexpr uint32 kActMs = 1200;

            bool m_shield = false;

            /// A cast of `spell` with its own cooldown taken off him first. Pummel, Disarm and Taunt send no damage log: they are aura casts.
            static Step CastOf(uint32 spell)
            {
                Step step = spell == kRevenge ? Cast(spell, false) : AuraCast(spell, 0);
                step.clearCooldown = true;
                return step;
            }

            /// What his Pummel did to the Camel's Lizard Bolt: `unstarted` when the Camel never began the cast, `missed` when the
            /// interrupt missed, `through` when the Camel still casts it or its SMSG_SPELL_GO came, `unlocked` when it stopped with no
            /// lock, `short` when the lock was gone by the step's read, else `stopped`.
            static std::string Result(St const& st)
            {
                if (Kept(st, kLead, "casting") != 1)
                {
                    return "unstarted";
                }
                if (st.seen[kPummelCast].missed)
                {
                    return "missed";
                }
                if (Kept(st, kPummelCast, "casting") != 0 || Triggered(st.seen[kLead], kLizardBolt) || Triggered(st.seen[kPummelCast], kLizardBolt))
                {
                    return "through";
                }
                return Kept(st, kPummelCast, "locked") != 1 ? "unlocked" : Kept(st, kPummelCast, "lockedAtRead") != 1 ? "short" : "stopped";
            }

            /// The longest duration, in ms, of `unit`'s holder of `spell`; -1 for none.
            static int64 MaxMs(Unit* unit, uint32 spell)
            {
                SpellAuraHolder* holder = unit ? unit->Auras().GetSpellAuraHolder(spell) : NULL;
                return holder ? int64(holder->GetAuraMaxDuration()) : -1;
            }

            /// What his modifiers make of 1000 for the damage of Revenge, in thousandths.
            static int64 ModOf(Player& p)
            {
                float damage = 1000.0f;
                if (SpellModMgr* mods = p.GetSpellMods())
                {
                    mods->ApplySpellMod(kRevenge, SPELLMOD_DAMAGE, damage);
                }
                return int64(std::lround(damage));
            }

            /// The Camel's white swing at him forced to a dodge, the defence state he had taken off first (UnitCombat::ClearAllReactives);
            /// reads of the state it leaves and of the outcome used up.
            void Avoid(St& st, uint32 k, Player& p, Creature* camel)
            {
                std::map<std::string, int64>& reads = st.seen[k].reads;
                p.Combat().ClearAllReactives();
                DropForced();   // what the step before it left armed is dropped: only the white swing is measured
                Force(*camel, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Dodge);
                camel->Combat().AttackerStateUpdate(&p);
                reads["state"] = p.Auras().HasAuraState(AURA_STATE_DEFENSE) ? 1 : 0;
                reads["spent"] = ForcedOutcomes::Pending() == 0 ? 1 : 0;
            }
        };
    }

    void RegisterWarriorControlKitScenarios(Runner& r)
    {
        r.Register(new WarriorControlKit());
    }
}
