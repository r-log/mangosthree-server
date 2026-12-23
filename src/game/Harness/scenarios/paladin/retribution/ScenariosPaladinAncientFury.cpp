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

#include "Harness/scenarios/paladin/PaladinScenarioHelpers.h"
#include "Opcodes.h"
#include "data/dbc/DBCStores.h"
#include "entities/unit/CharmInfo.h"
#include "entities/creature/Pet.h"
#include "spells/hooks/AuraHandle.h"

#include <algorithm>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPaladinAncientFury.cpp
 * @brief The scenario of Ancient Fury (2082): when the Retribution form of Guardian of Ancient Kings ends, after its
 * 30 s or with its guardian's death, the paladin's Ancient Power is dealt as Holy damage, divided evenly among the
 * enemies within 10 yards of him, critters left out, and his Ancient Power and Ancient Crusader end; and the guardian's
 * swing deals the damage of a level 85 guardian.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2082 casts, teaches or puts on him beyond the base prints (the seals, the
        /// auras and what they trigger): Guardian of Ancient Kings (86150) and the Retribution form it casts (86698)
        /// with the spell the form triggers (86760: the client data has no spell of that id, so its entry is `absent`),
        /// the two auras of Ancient Crusader (86701 on him, 86703 on the guardian), Ancient Power (86700) and Ancient
        /// Fury (86704, the form's end); Holy Wrath (2812), cast once as the control that the critter stands in an
        /// area of enemies; and what the Retribution tree teaches with its first talent: Templar's Verdict (85256),
        /// Sheath of Light (53503), Two-Handed Weapon Specialization (20113), Judgements of the Bold (89901), the
        /// mastery Hand of Light (76672) and Improved Judgement rank 1 (87174, the talent he learns), as prints.py
        /// writes them from the client data. Every proc-capable one is printed though the scenario learns it by call.
        std::vector<SpellPrint> const& AncientFuryPrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
            {
// 86150: 26 fields, fnv 0eb4e195
{ 86150, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 86698: 72 fields, fnv 83203fab
{ 86698, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 46506 }, { "eff0.EffectMiscValue_1", 3158 }, { "eff0.EffectRadiusIndex_0", 7 }, { "eff0.ImplicitTarget_0", 64 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 86760 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 4 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 86760: the client data holds no spell of this id: the Retribution form (86698) names it as the spell its second
// effect triggers.
{ 86760, { { "absent", 1 } } },
// 86701: 26 fields, fnv 9b50fda6
{ 86701, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 86703: 26 fields, fnv 9b50fda6
{ 86703, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 86700: 26 fields, fnv 6870d2d0
{ 86700, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 137 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_1", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 86704: 26 fields, fnv 5c6fb915
{ 86704, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectBonusCoefficient", 1031396131 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.ImplicitTarget_0", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 2812: 49 fields, fnv 68978e38
{ 2812, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 398 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 73 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.EffectRealPointsPerLevel", 1070386381 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 12 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 12 }, { "eff1.EffectRadiusIndex_0", 13 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 85256: 26 fields, fnv a7931d17
{ 85256, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53503: 72 fields, fnv eb4c5ec7
{ 53503, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 237 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 238 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 55 }, { "eff2.EffectBasePoints", 8 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 20113: 26 fields, fnv 4beee85b
{ 20113, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 89901: 26 fields, fnv 54f2d9cc
{ 89901, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 76672: 49 fields, fnv 553e62a0
{ 76672, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBonusCoefficient", 1074161254 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectSpellClassMask.Flags", 33554432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 210 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 87174: 26 fields, fnv 371e2cae
{ 87174, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.EffectSpellClassMask.Flags", 8388608 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S2082 `paladin-ancient-fury`: a level 85 human paladin who has learned the first talent of the Retribution
         * tree (Improved Judgement rank 1: the tree is his primary one, so Guardian of Ancient Kings casts the
         * Retribution form), taught Guardian of Ancient Kings and Holy Wrath, a two-hander in his hands held to one
         * damage, three Camels (the first three yards ahead, the others at its side) and a critter (Cockroach 45439, a
         * creature of type Critter at level 85, hostile as the Camels are), all within 10 yards of him. Thirteen steps,
         * each acting at its start; a stack is a hit of his, or a swing of his guardian, that dealt damage. Any damage
         * kills a critter (UnitCombat::DealDamage, JustKilledCreature), so nothing but the Fury may touch it before the
         * Fury is read, and the control that it stands in an area of enemies comes last:
         *  - step 0: the Camels made his foes and the critter made as hostile and attackable as they are, their
         *    distances read, his selection and victim cleared;
         *  - steps 1, 5 and 9, a form: his own Ancient Power, Ancient Crusader and form and the guardians of the step
         *    before gone, the first Camel selected and attacked (SelectCamel, UnitCombat::Attack: the form's summon
         *    wants a victim or a selection at the W3 master, and the head's guardian attacks a victim, a selection only
         *    when it is hostile), Guardian of Ancient Kings cast as the cast handler makes it (his cooldown, its
         *    category's and the global cooldown off first, his mana full); the guardian read (found, Ancient Crusader
         *    on him and on it), then ended as a fighter (Passive, its attack stopped, and his own: nothing but the
         *    steps swings);
         *  - steps 2 and 6: nine white swings forced to plain hits (nine stacks), and a swing of the guardian forced to
         *    a plain hit at the first Camel at no armor (the tenth), its damage read; step 10: nine swings;
         *  - step 3, the form ends by its time: the Camels made his foes again, the stacks, his Holy spell power and
         *    the band the damage must land in read, the critter read alive, and the form's holder set to no time left
         *    (Expire): the unit removes it at its next update and Ancient Fury follows at the removal. The act arms no
         *    roll (the step's drop would take it before the update): the Fury asks no hit and no crit roll (damage
         *    class none), and a partial resist the engine draws is part of the total the log gives;
         *  - step 7, the form ends with its guardian, five seconds after its cast: the same reads, every roll of the
         *    cast a plain hit, and the Camel deals the guardian its health as plain damage (the cast, with the dead
         *    guardian, is in that call);
         *  - step 11, he dies: the Camel deals him his health as plain damage, nothing is armed;
         *  - steps 4, 8 and 12 read what the end left on him: the form, Ancient Crusader and Ancient Power, and the
         *    guardian's Ancient Crusader; step 8 then casts Holy Wrath once, the control after both Fury reads: its
         *    area strikes every enemy within 10 yards, the critter included (no row of the form touches it), so the
         *    four units are each struck and the critter stands in the area the Fury was read in. Neither build holds
         *    a stack then (the head's form is gone, the base never had Ancient Crusader).
         * The Fury is read from its damage logs (86704) in the windows of the step that ended the form and the one
         * after. Its Holy damage is the client's: the base of its effect (the scaling coefficient 0.2366 times the
         * gtSpellScaling value, its integer, half the variance of that either side) and 0.061 of his Holy spell power,
         * times his stacks over the units the split kept, whole; the Camels' taken step is none (the Holy Wrath
         * scenario's rule: its slack is the two the truncations make, three here). It never crits: its damage class is
         * none, which UnitCombat::IsSpellCrit answers false before any roll.
         *
         * `ancientFury`: `stacks=<ten>/<ten>,swing=<in or out>,expire=<Camels struck>/<band>/<critter hits>/<gone>,
         * kill=<the same>,death=<Fury logs>/<gone>` (one line). OK at `stacks=10/10,swing=in,expire=3/exact/0/gone,
         * kill=3/exact/0/gone,death=0/gone`: his stacks at each end of the form are ten; the guardian's swing at the
         * Camel with no armor is the template's 5,500 to 7,000 as it stands (DB-PL4: the guardian's attack power is
         * negative, and Unit::GetTotalAttackPowerValue answers 0 for a negative one, so it takes nothing off); each
         * Camel of the three takes one Ancient Fury within the band, and the critter none; his Ancient Power, Ancient
         * Crusader and form are gone after, and the guardian's Ancient Crusader; when he dies the form ends with no
         * Fury (the logs of 86704 are none) and his stacks end with it. At the W3 master on world 22.16.048 (the
         * wave's BUG base: no Ancient Crusader, so no stack; the guardian swings the same 5,500 to 7,000, the shared
         * template fallback, so the swing does not tell the base from the head; no end row and no death row for a
         * guardian, so the form of the guardian killed stands to its own end) the line is `stacks=0/0,swing=in,
         * expire=0/none/0/gone,kill=0/none/0/kept,death=0/gone` (BUG). INVALID when the spellbook refuses a cast, a
         * form did not land or has no guardian, a white swing of his dealt no damage, the three Camels or the critter
         * were not all within 10 yards, the critter was dead when a Fury was to be cast, the control did not strike
         * all four, or a unit that was to die did not.
         */
        class PaladinAncientFury : public PaladinSealScenario
        {
        public:
            PaladinAncientFury() : PaladinSealScenario("paladin-ancient-fury", 2082, "ancientFury") {}

        protected:
            /// The spells his stage teaches: the form's and Holy Wrath.
            std::vector<uint32> KitSpells() const override { return { kGuardian, kHolyWrath }; }

            /// Improved Judgement rank 1: the first talent of the tree names Retribution his primary tree.
            std::vector<std::pair<uint32, uint32> > Talents() const override { return PaladinTalents({ 87174 }); }

            /// A Camel hits him: he takes damage and dies in the run.
            bool TakesDamage() const override { return true; }
            bool Dies() const override { return true; }

            /// The second and third Camels at the first one's sides, and the critter a yard behind and to the side.
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { 0.0f, kCamelSide }, { 0.0f, -kCamelSide }, { 1.0f, kCritterSide } };
            }

            /// The critter is the last of the extra targets; the others are Camels.
            std::pair<uint32, uint32> ExtraTarget(size_t extra) const override
            {
                return std::make_pair(extra == kCamels - 1 ? kCritterEntry : TargetEntry(), TargetLevel());
            }

            void AfterStage(Player& p) override
            {
                m_hands = GiveTwoHander(p) != NULL;
                m_rec.Note(std::string("his two-hander: ") + (m_hands ? "equipped" : "not equipped"));
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kStepMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return AncientFuryPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p || !camel || st.targets.size() < kUnits)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                std::vector<Creature*> camels;
                for (uint32 unit = 0; unit < kCamels; ++unit)
                {
                    camels.push_back(Get(st.targets[unit]));
                }
                Creature* critter = Get(st.targets[kCamels]);
                if (!critter)
                {
                    return;
                }
                DropForced();
                HoldWeaponDamage(*p);

                switch (k)
                {
                    case kSetupStep:
                        Setup(reads, *p, camels, *critter);
                        break;
                    case kFormAStep:
                    case kFormBStep:
                    case kFormCStep:
                        CastForm(reads, *p, *camel, k);
                        break;
                    case kSwingsAStep:
                    case kSwingsBStep:
                        Swings(reads, *p, *camel, true);
                        break;
                    case kSwingsCStep:
                        Swings(reads, *p, *camel, false);
                        break;
                    case kExpireStep:
                    {
                        PrepareFury(reads, *p, camels, *critter, false);
                        SpellAuraHolder* form = p->Auras().GetSpellAuraHolder(kForm, p->GetObjectGuid());
                        reads["held"] = form ? 1 : 0;
                        if (form)
                        {
                            AuraHandle(*form).Expire();
                        }
                        break;
                    }
                    case kKillStep:
                    {
                        PrepareFury(reads, *p, camels, *critter, true);
                        Pet* guardian = GuardianOf(*p, kCreature).guardian;
                        reads["held"] = guardian ? 1 : 0;
                        if (guardian)
                        {
                            camel->Combat().DealDamage(guardian, guardian->GetHealth(), NULL, DIRECT_DAMAGE,
                                              SPELL_SCHOOL_MASK_NORMAL, NULL, false);
                            reads["killed"] = guardian->IsAlive() ? 0 : 1;
                        }
                        m_rec.Note(std::string("the Camel deals the guardian its health as plain damage: it is ") +
                                   (reads["killed"] == 1 ? "dead" : "alive"));
                        break;
                    }
                    case kDeathStep:
                        reads["before"] = int64(Stacks(*p));
                        reads["held"] = Holds(p, kForm);
                        camel->Combat().DealDamage(p, p->GetHealth(), NULL, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, NULL,
                                          false);
                        reads["killed"] = p->IsAlive() ? 0 : 1;
                        m_rec.Note(std::string("the Camel deals him his health as plain damage: he is ") +
                                   (reads["killed"] == 1 ? "dead" : "alive"));
                        break;
                    case kAfterExpireStep:
                    case kAfterDeathStep:
                        ReadEnd(reads, *p);
                        break;
                    case kAfterKillStep:
                        // what the end left on him, then the control; its rolls stay armed for the missiles in flight
                        // (the next step's act drops them)
                        ReadEnd(reads, *p);
                        CastWrath(reads, *p, camels, *critter, k);
                        return;
                    default:
                        break;
                }
                DropForced();
                p->Combat().AttackStop();
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (!st.staged || !m_hands || st.targets.size() < kUnits)
                {
                    return "INVALID(he was not staged, his two-hander did not hold or a Camel or the critter was not "
                           "spawned; the notes name which)";
                }
                std::string const invalid = WhyInvalid(st);
                if (!invalid.empty())
                {
                    return "INVALID(" + invalid + ")";
                }

                Round const expire = RoundOf(st, kExpireStep, kAfterExpireStep);
                Round const kill = RoundOf(st, kKillStep, kAfterKillStep);
                std::vector<LogAt> const deathLogs = FuryLogs(kDeathStep);
                std::vector<LogAt> const deathLater = FuryLogs(kAfterDeathStep);
                uint32 const furies = uint32(deathLogs.size() + deathLater.size());
                bool const deathGone = Kept(st, kAfterDeathStep, "gone") == 1;
                int64 const swing = Kept(st, kSwingsAStep, "dealt");
                bool const swingIn = swing >= kSwingLow && swing <= kSwingHigh;

                std::string const value = "stacks=" + std::to_string(Kept(st, kExpireStep, "before")) + "/" +
                                          std::to_string(Kept(st, kKillStep, "before")) + ",swing=" +
                                          (swingIn ? "in" : "out") + ",expire=" + expire.text + ",kill=" + kill.text +
                                          ",death=" + U(furies) + "/" + (deathGone ? "gone" : "kept");
                bool const ok = value == kWanted;
                std::string const detail =
                    "when the form ends, by its time or with its guardian, his stacks of Ancient Power are dealt as "
                    "Holy damage divided evenly among the Camels within 10 yards and the critter takes none, and his "
                    "stacks end with the form; his death casts none; the guardian's swing at a Camel with no armor "
                    "dealt " + std::to_string(swing) + " (wanted " + std::to_string(kSwingLow) + " to " +
                    std::to_string(kSwingHigh) + "); the form's end: " + expire.detail + "; the guardian's death: " +
                    kill.detail;
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// One damage log of Ancient Fury: the raw guid of its victim and the total (damage, absorbed, resisted).
            typedef std::pair<uint64, int64> LogAt;

            /// What a form's end did, as the line prints it and as the detail names it.
            struct Round
            {
                std::string text;
                std::string detail;
            };

            /// The stacks of his Ancient Power; 0 when he holds none.
            static uint32 Stacks(Player& p) { return StacksOf(p, p, kAncientPower); }

            /// Whether the guardian read was found, a form landed: the three the steps of a form read.
            static bool FormRead(St const& st, uint32 k)
            {
                return Kept(st, k, "form") == 1 && Kept(st, k, "guardian") == 1;
            }

            /// A plain hit armed for each roll the next casts of his make: the magic hit, resist and partial-resist
            /// rolls of Holy Wrath's hits and the partial-resist roll of the Fury's (a non-physical hit asks it), the
            /// crit roll as well, for each of up to four units; whatever was armed before is dropped.
            static void ArmHolyRolls(Player& p)
            {
                DropForced();
                for (uint32 set = 0; set < kRollSets; ++set)
                {
                    Force(p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::MagicResist, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::PartialResist, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                }
            }

            /// The three Camels his foes (CamelPack), the critter made as hostile and attackable as they are: its
            /// non-attackable and non-selectable flags taken off, its faction the first Camel's, its health full, its
            /// armor off and held in combat with him. How many of the three Camels and (0 or 1) the critter stand
            /// within 10 yards of him.
            static void MakeFoes(std::map<std::string, int64>& reads, Player& p, std::vector<Creature*> const& camels,
                                 Creature& critter)
            {
                reads["pack"] = int64(CamelPack(p, camels, uint32(kCamels), kFuryYards));
                if (!camels.empty() && camels[0])
                {
                    critter.setFaction(camels[0]->getFaction());
                }
                critter.RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);
                critter.SetHealth(critter.GetMaxHealth());
                StagedMeleeServices::NoArmor(critter);
                StagedMeleeServices::HoldInCombat(p, critter);
                reads["critter"] = critter.Where().DistanceTo(p.Where()) <= kFuryYards ? 1 : 0;
            }

            /// Step 0: the foes made (the Camels and the critter within 10 yards of him, read), his selection and
            /// victim cleared. Nothing is cast: any damage kills a critter, so it stands alive until the Fury is read.
            void Setup(std::map<std::string, int64>& reads, Player& p, std::vector<Creature*> const& camels,
                       Creature& critter)
            {
                MakeFoes(reads, p, camels, critter);
                p.Combat().AttackStop();
                p.SetSelectionGuid(ObjectGuid());
                m_rec.Note("the critter is entry " + U(kCritterEntry) + ", creature type " +
                           U(critter.GetCreatureType()) + ", " + U(uint32(reads["pack"])) + " Camels and " +
                           (reads["critter"] ? "the critter" : "no critter") + " within 10 yards of him");
            }

            /// Step 8, after both Fury reads: the foes made again and Holy Wrath cast once (every roll a plain hit),
            /// the control that every one of the four units, the critter among them, stands in an area of enemies.
            /// The critter dies of it, which no later step reads.
            void CastWrath(std::map<std::string, int64>& reads, Player& p, std::vector<Creature*> const& camels,
                           Creature& critter, uint32 k)
            {
                MakeFoes(reads, p, camels, critter);
                p.Combat().AttackStop();
                p.SetSelectionGuid(ObjectGuid());
                ReadyCast(p, kHolyWrath);
                ArmHolyRolls(p);
                CastAsHandler(&p, kHolyWrath, &p, uint8(k + 1));
                m_rec.Note(std::string("the control: Holy Wrath cast with the critter ") +
                           (reads["critter"] ? "within 10 yards of him" : "out of reach"));
            }

            /// Steps 1, 5 and 9: a form. Everything of the step before gone (the guardians, the form's aura, Ancient
            /// Crusader and Ancient Power, his attack, his selection), the first Camel selected, the cast made and the
            /// guardian read and ended as a fighter.
            void CastForm(std::map<std::string, int64>& reads, Player& p, Creature& camel, uint32 k)
            {
                EndGuardiansOf(p, kCreature);
                for (uint32 aura : { kForm, kPaladinAura, kAncientPower })
                {
                    p.Auras().RemoveAurasDueToSpell(aura);
                }
                p.Combat().AttackStop();
                p.SetSelectionGuid(ObjectGuid());
                reads["selected"] = SelectCamel(p, camel) ? 1 : 0;
                reads["attacking"] = p.Combat().Attack(&camel, true) ? 1 : 0;
                reads["victim"] = p.getVictim() == &camel ? 1 : 0;
                ReadyAgain(p, kGuardian);
                SetMana(p, p.GetMaxPower(POWER_MANA));
                CastAsHandler(&p, kGuardian, &p, uint8(k + 1));
                reads["form"] = Holds(&p, kForm);
                reads["aura"] = Holds(&p, kPaladinAura);
                GuardianRead const guardian = GuardianOf(p, kCreature);
                reads["guardian"] = guardian.guardian ? 1 : 0;
                reads["gaura"] = Holds(guardian.guardian, kGuardianAura);
                if (guardian.guardian)
                {
                    if (CharmInfo* charm = guardian.guardian->GetCharmInfo())
                    {
                        charm->SetReactState(REACT_PASSIVE);
                    }
                    guardian.guardian->Combat().AttackStop();
                }
                p.Combat().AttackStop();
                m_rec.Note(std::string("the form: ") + Word(reads["form"] == 1) + ", Ancient Crusader on him: " +
                           Word(reads["aura"] == 1) + ", the guardian: " + (guardian.guardian ? "found" : "not found") +
                           " with its own aura: " + Word(reads["gaura"] == 1) + ", his victim: " +
                           Word(reads["victim"] == 1));
            }

            /// Steps 2, 6 and 10: nine white swings forced to plain hits at the first Camel (each read from the health
            /// it lost: nine stacks), and, for a step that wants it, a swing of the guardian forced to a plain hit at
            /// the Camel with no armor, the tenth stack: the health the Camel lost to it is `dealt`.
            void Swings(std::map<std::string, int64>& reads, Player& p, Creature& camel, bool guardianSwings)
            {
                reads["before"] = int64(Stacks(p));
                int64 landed = 0;
                for (uint32 swing = 0; swing < kWhiteSwings; ++swing)
                {
                    camel.SetHealth(camel.GetMaxHealth());
                    uint32 const health = camel.GetHealth();
                    WhiteHit(p, camel);
                    landed += camel.GetHealth() < health ? 1 : 0;
                }
                reads["white"] = landed;
                reads["swung"] = 0;
                reads["dealt"] = 0;
                if (!guardianSwings)
                {
                    return;
                }
                Pet* guardian = GuardianOf(p, kCreature).guardian;
                if (!guardian)
                {
                    m_rec.Note("the guardian was not found: no swing");
                    return;
                }
                camel.SetHealth(camel.GetMaxHealth());
                StagedMeleeServices::NoArmor(camel);
                Force(*guardian, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Hit);
                uint32 const health = camel.GetHealth();
                guardian->Combat().AttackerStateUpdate(&camel, BASE_ATTACK);
                guardian->Combat().AttackStop();
                reads["swung"] = 1;
                reads["dealt"] = int64(health) - int64(camel.GetHealth());
                m_rec.Note(std::string("the guardian's swing at the Camel with no armor: ") +
                           (reads["dealt"] > 0 ? "dealt damage" : "dealt none"));
            }

            /// Steps 3 and 7, before the form ends: whether the critter is alive (read first: a dead one proves
            /// nothing), the foes made again, the stacks he holds, his Holy spell power and the band each Camel's Fury
            /// must land in read. With `armRolls` every roll of the cast is a plain hit: the kill round's cast is in
            /// the call that follows. The expire round's comes at the next update, after the act's drop, and takes
            /// the engine's draws: the Fury asks no hit and no crit roll, and a partial resist is part of the logged
            /// total.
            void PrepareFury(std::map<std::string, int64>& reads, Player& p, std::vector<Creature*> const& camels,
                             Creature& critter, bool armRolls)
            {
                reads["critterAlive"] = critter.IsAlive() ? 1 : 0;
                MakeFoes(reads, p, camels, critter);
                reads["before"] = int64(Stacks(p));
                reads["sp"] = int64(std::max(p.Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_HOLY), 0));
                int32 low = 0;
                int32 high = 0;
                SpellEntry const* info = sSpellStore.LookupEntry(kFury);
                reads["band"] = info && ScaledBand(*info, low, high) ? 1 : 0;
                int64 const share = int64(kSpellPowerShare * float(reads["sp"]));
                float const multiplier = float(reads["before"]) / float(kCamels);
                reads["low"] = int64(float(int64(low) + share) * multiplier);
                reads["high"] = int64(float(int64(high) + share) * multiplier);
                if (armRolls)
                {
                    ArmHolyRolls(p);
                }
                m_rec.Note("his stacks: " + U(uint32(reads["before"])) + ", his Holy spell power: " +
                           U(uint32(reads["sp"])) + ", each Camel's wanted band: " + U(uint32(reads["low"])) + " to " +
                           U(uint32(reads["high"])) + " (" + U(kCamels) + " units)");
            }

            /// Steps 4, 8 and 12: what the end left on him; `gone` is 1 when he holds none of the form, Ancient
            /// Crusader and Ancient Power and his guardian, if it stands, none of its Ancient Crusader.
            void ReadEnd(std::map<std::string, int64>& reads, Player& p)
            {
                reads["form"] = Holds(&p, kForm);
                reads["aura"] = Holds(&p, kPaladinAura);
                reads["power"] = Holds(&p, kAncientPower);
                reads["gaura"] = Holds(GuardianOf(p, kCreature).guardian, kGuardianAura);
                reads["gone"] = reads["form"] + reads["aura"] + reads["power"] + reads["gaura"] == 0 ? 1 : 0;
                m_rec.Note(std::string("after the end: the form ") + (reads["form"] ? "stands" : "is gone") +
                           ", Ancient Crusader " + (reads["aura"] ? "stands" : "is gone") + ", Ancient Power " +
                           (reads["power"] ? "stands" : "is gone") + ", the guardian's Ancient Crusader " +
                           (reads["gaura"] ? "stands" : "is gone"));
            }

            /// The damage logs of Ancient Fury in step k's windows, in their order.
            std::vector<LogAt> FuryLogs(uint32 k) const
            {
                std::vector<LogAt> logs;
                std::vector<std::string> const windows = StepWindows(k);
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    Recorder::Seen const& packet = packets[i];
                    Trace::SpellDamageLog log;
                    if (packet.opcode != SMSG_SPELLNONMELEEDAMAGELOG || packet.payload.empty() ||
                        std::find(windows.begin(), windows.end(), packet.window) == windows.end() ||
                        !Trace::ReadSpellDamageLog(&packet.payload[0], packet.payload.size(), log) ||
                        log.spell != kFury)
                    {
                        continue;
                    }
                    int64 const total = int64(log.damage) + int64(log.absorb) + int64(log.resist);
                    logs.push_back(LogAt(uint64(log.target), total));
                }
                return logs;
            }

            /// The damage logs of spell `spell` in step k's windows: the raw guid of each victim struck.
            std::vector<uint64> VictimsOf(uint32 k, uint32 spell) const
            {
                std::vector<uint64> victims;
                std::vector<std::string> const windows = StepWindows(k);
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    Recorder::Seen const& packet = packets[i];
                    Trace::SpellDamageLog log;
                    if (packet.opcode != SMSG_SPELLNONMELEEDAMAGELOG || packet.payload.empty() ||
                        std::find(windows.begin(), windows.end(), packet.window) == windows.end() ||
                        !Trace::ReadSpellDamageLog(&packet.payload[0], packet.payload.size(), log) ||
                        log.spell != spell)
                    {
                        continue;
                    }
                    victims.push_back(uint64(log.target));
                }
                return victims;
            }

            /// The raw guid of the unit `unit` of the scenario's targets (the Camels, then the critter), as a damage
            /// log names it.
            static uint64 RawOf(St const& st, uint32 unit)
            {
                return unit < st.targets.size() ? st.targets[unit].GetRawValue() : 0;
            }

            /// What the form's end of step `k` (the step that ended it) did, read from the Fury's logs of that step
            /// and the next and from what step `after` read: every log is one victim's, each Camel took one within the
            /// band step `k` read, the critter took none.
            Round RoundOf(St const& st, uint32 k, uint32 after) const
            {
                std::vector<LogAt> logs = FuryLogs(k);
                std::vector<LogAt> const later = FuryLogs(k + 1);
                logs.insert(logs.end(), later.begin(), later.end());

                int64 const low = Kept(st, k, "low") - kSlack;
                int64 const high = Kept(st, k, "high") + kSlack;
                uint32 camelsHit = 0;
                uint32 critterHits = 0;
                bool inBand = true;
                bool onePerCamel = true;
                std::string amounts;
                for (uint32 unit = 0; unit < kCamels; ++unit)
                {
                    uint32 own = 0;
                    for (LogAt const& log : logs)
                    {
                        if (log.first == RawOf(st, unit))
                        {
                            ++own;
                            inBand = inBand && log.second >= low && log.second <= high;
                            amounts += (amounts.empty() ? "" : "/") + std::to_string(log.second);
                        }
                    }
                    camelsHit += own > 0 ? 1u : 0u;
                    onePerCamel = onePerCamel && own <= 1;
                }
                for (LogAt const& log : logs)
                {
                    critterHits += log.first == RawOf(st, kCamels) ? 1u : 0u;
                }
                bool const stray = logs.size() != size_t(camelsHit + critterHits);
                std::string const band = logs.empty() ? "none" : (inBand && onePerCamel && !stray ? "exact" : "off");
                bool const gone = Kept(st, after, "gone") == 1;

                Round round;
                round.text = U(camelsHit) + "/" + band + "/" + U(critterHits) + "/" + (gone ? "gone" : "kept");
                round.detail = "his " + std::to_string(Kept(st, k, "before")) + " stacks, Holy spell power " +
                               std::to_string(Kept(st, k, "sp")) + ", band " + std::to_string(low + kSlack) + " to " +
                               std::to_string(high - kSlack) + ", the Camels took " +
                               (amounts.empty() ? std::string("none") : amounts);
                return round;
            }

            /// What makes the line meaningless, as the text of an INVALID verdict; empty when the stage held, every
            /// cast was taken and every swing, kill and control that the line counts happened. A stack that never came,
            /// a Fury that was not cast and a swing that is out of the band are the line's (BUG), not invalid.
            std::string WhyInvalid(St const& st) const
            {
                for (std::pair<uint32, uint32> const& cast : { std::make_pair(kControlStep, kHolyWrath),
                                                                std::make_pair(kFormAStep, kGuardian),
                                                                std::make_pair(kFormBStep, kGuardian),
                                                                std::make_pair(kFormCStep, kGuardian) })
                {
                    if (CastFailedResult(cast.first, cast.second) != -1)
                    {
                        return "the spellbook refused " + U(cast.second) + " at step " + U(cast.first + 1);
                    }
                }
                if (Kept(st, kSetupStep, "pack") != int64(kCamels) || Kept(st, kSetupStep, "critter") != 1)
                {
                    return "the three Camels and the critter did not all stand within 10 yards of him: " +
                           std::to_string(Kept(st, kSetupStep, "pack")) + " Camels, critter " +
                           std::to_string(Kept(st, kSetupStep, "critter"));
                }
                std::vector<uint64> const control = VictimsOf(kControlStep, kHolyWrath);
                for (uint32 unit = 0; unit <= kCamels; ++unit)
                {
                    if (std::find(control.begin(), control.end(), RawOf(st, unit)) == control.end())
                    {
                        return "Holy Wrath did not strike every unit of the pack (" + U(uint32(control.size())) +
                               " logs for " + U(kUnits) + " units): the critter does not stand in an area of enemies";
                    }
                }
                for (uint32 k : { kFormAStep, kFormBStep, kFormCStep })
                {
                    if (Kept(st, k, "selected") != 1 || Kept(st, k, "attacking") != 1 || Kept(st, k, "victim") != 1)
                    {
                        return "the Camel was not his selection and his victim at the cast of step " + U(k + 1);
                    }
                    if (!FormRead(st, k))
                    {
                        return "the form did not land or summoned no guardian at step " + U(k + 1);
                    }
                }
                for (uint32 k : { kSwingsAStep, kSwingsBStep, kSwingsCStep })
                {
                    if (Kept(st, k, "white") != int64(kWhiteSwings))
                    {
                        return "a white swing of step " + U(k + 1) + " dealt no damage (" +
                               std::to_string(Kept(st, k, "white")) + " of " + U(kWhiteSwings) + ")";
                    }
                }
                for (uint32 k : { kSwingsAStep, kSwingsBStep })
                {
                    if (Kept(st, k, "swung") != 1)
                    {
                        return "the guardian's swing of step " + U(k + 1) + " was not made (no guardian)";
                    }
                }
                for (uint32 k : { kExpireStep, kKillStep })
                {
                    if (Kept(st, k, "pack") != int64(kCamels) || Kept(st, k, "band") != 1 || Kept(st, k, "held") != 1)
                    {
                        return "the end of step " + U(k + 1) + " lacked the Camels in reach, the scaling row or its " +
                               (k == kExpireStep ? "form" : "guardian");
                    }
                    if (Kept(st, k, "critterAlive") != 1)
                    {
                        return "the critter was dead before the Fury of step " + U(k + 1) +
                               ": the line could not tell a critter left out from a corpse";
                    }
                }
                if (Kept(st, kKillStep, "killed") != 1 || Kept(st, kDeathStep, "killed") != 1)
                {
                    return "the guardian or the paladin that was to die did not";
                }
                if (Kept(st, kDeathStep, "held") != 1)
                {
                    return "the form was not on him when he died";
                }
                return std::string();
            }

            /// 86704's base points at level 85 by the client's rule (Spell_C.cpp: the scaling coefficient times the
            /// gtSpellScaling value, its integer, then half the variance of that either side): false when the data
            /// holds no such row.
            static bool ScaledBand(SpellEntry const& info, int32& low, int32& high)
            {
                SpellScalingEntry const* scaling = info.GetSpellScaling();
                if (!scaling || !scaling->Coefficient[0])
                {
                    return false;
                }
                uint32 const level = 85;
                uint32 const row = scaling->Class == uint32(-1) ? uint32(MAX_CLASSES - 1) : scaling->Class - 1;
                GtSpellScalingEntry const* gt = sGtSpellScalingStore.LookupEntry(row * GT_MAX_LEVEL + level - 1);
                if (!gt)
                {
                    return false;
                }
                int32 const points = int32(scaling->Coefficient[0] * gt->value);
                int32 const half = int32(float(points) * scaling->Variance[0]) / 2;
                low = points - half;
                high = points + half;
                return true;
            }

            /// The spells his stage teaches and casts.
            static constexpr uint32 kGuardian = 86150;
            static constexpr uint32 kHolyWrath = 2812;
            /// The form, Ancient Crusader of the paladin and of the guardian, Ancient Power, Ancient Fury, the creature
            /// the form summons and the critter the scenario spawns (Cockroach: Critter, Expansion 3, level 85 class
            /// stats, no AI, no script).
            static constexpr uint32 kForm = 86698;
            static constexpr uint32 kPaladinAura = 86701;
            static constexpr uint32 kGuardianAura = 86703;
            static constexpr uint32 kAncientPower = 86700;
            static constexpr uint32 kFury = 86704;
            static constexpr uint32 kCreature = 46506;
            static constexpr uint32 kCritterEntry = 45439;
            /// 86704's text: 0.061 of the Holy spell power added to the base (the client's coefficient).
            static constexpr float kSpellPowerShare = 0.061f;
            /// The yards within which every unit stands (Ancient Fury's and Holy Wrath's radius is 10), the second and
            /// third Camel's yards to the side of the first, and the critter's.
            static constexpr float kFuryYards = 10.0f;
            static constexpr float kCamelSide = 2.5f;
            static constexpr float kCritterSide = 5.0f;
            static constexpr size_t kCamels = 3;
            static constexpr uint32 kUnits = 4;
            /// The most the truncations in the damage path (the effect's value, the spell power share, the multiplier
            /// and the whole amount) move a total.
            static constexpr int64 kSlack = 3;
            /// The guardian's swing at a Camel with no armor: the template's 5,500 to 7,000 (DB-PL4) as it stands. Its
            /// attack power is negative (2 x Strength - 20, no Strength), which Unit::GetTotalAttackPowerValue
            /// answers 0 for, so nothing is taken off the roll.
            static constexpr int64 kSwingLow = 5500;
            static constexpr int64 kSwingHigh = 7000;
            static constexpr uint32 kWhiteSwings = 9;

            /// The steps: the setup; a form, its swings and its end for the time, then the same for the guardian's
            /// death; a form, its swings and his death; and the reads after each end (the control with the second).
            static constexpr uint32 kSetupStep = 0;
            static constexpr uint32 kFormAStep = 1;
            static constexpr uint32 kSwingsAStep = 2;
            static constexpr uint32 kExpireStep = 3;
            static constexpr uint32 kAfterExpireStep = 4;
            static constexpr uint32 kFormBStep = 5;
            static constexpr uint32 kSwingsBStep = 6;
            static constexpr uint32 kKillStep = 7;
            static constexpr uint32 kAfterKillStep = 8;
            /// The control is cast in the step that reads the kill round's end, after both Fury reads.
            static constexpr uint32 kControlStep = kAfterKillStep;
            static constexpr uint32 kFormCStep = 9;
            static constexpr uint32 kSwingsCStep = 10;
            static constexpr uint32 kDeathStep = 11;
            static constexpr uint32 kAfterDeathStep = 12;
            static constexpr size_t kSteps = 13;
            static constexpr uint32 kStepMs = 2500;

            /// The line the head reads.
            static constexpr char const* kWanted =
                "stacks=10/10,swing=in,expire=3/exact/0/gone,kill=3/exact/0/gone,death=0/gone";

            bool m_hands = false;
        };
    }

    void RegisterPaladinAncientFuryScenarios(Runner& r)
    {
        r.Register(new PaladinAncientFury());
    }
}
