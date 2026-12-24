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

#include <cmath>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosPaladinAncientGuardian.cpp
 * @brief The scenarios of the Retribution Guardian of Ancient Kings' place, stance and target: the guardian stands in
 * front of the paladin, whatever he attacks or has selected (or nothing at all), and takes the Assist stance (2080),
 * and it follows him to a new target after 3 s (2093).
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenarios 2080 and 2093 cast, teach or put on him beyond the base prints (the
        /// seals, the auras and what they trigger): Guardian of Ancient Kings (86150) and the Retribution form it casts
        /// (86698) with the spell the form triggers (86760: the client data has no spell of that id, so its entry is
        /// `absent`),
        /// the two auras of Ancient Crusader (86701 on him, 86703 on the guardian) and Ancient Power (86700), which
        /// the form's guardian and Ancient Crusader's procs put on him; and what the Retribution tree teaches with
        /// its first talent: Templar's Verdict (85256), Sheath of Light (53503), Two-Handed Weapon Specialization
        /// (20113), Judgements of the Bold (89901), the mastery Hand of Light (76672) and Improved Judgement rank 1
        /// (87174, the talent he learns), as prints.py writes them from the client data. Every proc-capable one is
        /// printed though the scenario learns it by call.
        std::vector<SpellPrint> const& AncientGuardianPrints()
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
         * S2080 `paladin-ancient-guardian`: a level 85 human paladin who has learned the first talent of the
         * Retribution tree (Improved Judgement rank 1: the tree is his primary one and teaches Templar's Verdict, so
         * Guardian of Ancient Kings casts the Retribution form), taught Guardian of Ancient Kings, and a Camel three
         * yards ahead. Four steps; each of the first three acts at its start with Guardian of Ancient Kings cast as the
         * cast handler makes it (its cooldown, its category's and the global cooldown off first, his mana full), at
         * himself, after the guardians and auras of the step before are gone (every guardian of the form's creature
         * ended by call, the form's aura and Ancient Crusader and Ancient Power taken off him), and reads the guardian
         * the form summoned in the same act:
         *  - step 0: no victim and nothing selected (his attack stopped, his selection cleared);
         *  - step 1: the Camel selected (SelectCamel: his selection set by call), no victim;
         *  - step 2: attacking the Camel (UnitCombat::Attack by call), his selection the Camel's;
         *  - step 3: a wait, to end the last guardian and read nothing more.
         * Each read is the guardian's place and its stance: `front` when it stands between 2 and 4.5 yards from him,
         * under 45 degrees off the way he faces (the summon's point is the radius of its first effect, two yards, and
         * both units' placement extents in front of him: about 2.8 yards, and the Camel three yards ahead turns it
         * aside by about 22 degrees; the retail 4.3.4 sniff, build 15595, 2012-05-28, shows 2.0 and 4.0 yards),
         * `other` anywhere else (the master's point in front of the Camel, which faces him, is about 1.2 yards from him
         * at about 50 degrees), `none` when no guardian of the form's creature (46506) was summoned; its stance is
         * `assist` (REACT_ASSIST), `aggressive` or what the stance is. The guardian's distance (in tenths of a yard)
         * and bearing (in degrees off the way he faces) are noted, not judged: about 28 tenths and 22 degrees either
         * way at the head.
         *
         * `ancientGuardian`: `none=<place>/<stance>,selected=<place>/<stance>,attacking=<place>/<stance>` (one line).
         * OK at `none=front/assist,selected=front/assist,attacking=front/assist`: the form's summon never needed a
         * victim or a selection, stands in front of the paladin whichever he has, and the guardian assists him. The
         * form is always cast at the paladin, so Spells::SummonsBeforeCaster takes all three casts (the table is what
         * the three steps prove, with Spells::SummonedPetAssists; the fallback of the summon point for a player with
         * no victim and no selection in spells/pipeline/SpellTargeting.cpp serves the other spells of those targets
         * and is not reached here). At the W3 master the summon needs a victim or a selection and stands in front of
         * it, and the guardian is Aggressive: `none=none/none,selected=other/aggressive,attacking=other/aggressive`
         * (BUG: the Camel faces him, so its point is about 1.2 yards from him at about 50 degrees, outside the band; a
         * head that lost the table's branch would read the same in steps 1 and 2). INVALID when the spellbook refuses
         * a cast, a step did not run or the form's aura did not land (a cast that was taken).
         * The server's log holds no `triggering unknown spell id 86760` line at the head (the form's second effect is
         * taken off its hit) and one for each cast at the master: the controller greps the box's run log for it, the
         * harness reads no log.
         */
        class PaladinAncientGuardian : public PaladinProofScenario
        {
        public:
            PaladinAncientGuardian()
                : PaladinProofScenario("paladin-ancient-guardian", 2080, "ancientGuardian") {}

        protected:
            /// Guardian of Ancient Kings: his stage teaches it.
            std::vector<uint32> KitSpells() const override { return { kGuardian }; }

            /// Improved Judgement rank 1: the first talent of the tree names Retribution his primary tree (and teaches
            /// Templar's Verdict, which Guardian of Ancient Kings' text is keyed on).
            std::vector<std::pair<uint32, uint32> > Talents() const override { return PaladinTalents({ 87174 }); }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kStepMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return AncientGuardianPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                // the guardian, the form and the auras of the step before gone, the paladin's victim and selection as
                // the step wants them
                uint32 const ended = EndGuardiansOf(*p, kCreature);
                for (uint32 aura : { kForm, kPaladinAura, kAncientPower })
                {
                    p->Auras().RemoveAurasDueToSpell(aura);
                }
                p->Combat().AttackStop();
                p->SetSelectionGuid(ObjectGuid());
                if (k == kLastStep)
                {
                    m_rec.Note("the last step: the guardians of the steps before ended (" + U(ended) + " found)");
                    return;
                }
                if (k == kSelectedStep)
                {
                    reads["selected"] = SelectCamel(*p, *camel) ? 1 : 0;
                }
                else if (k == kAttackingStep)
                {
                    reads["selected"] = SelectCamel(*p, *camel) ? 1 : 0;
                    reads["attacking"] = p->Combat().Attack(camel, true) ? 1 : 0;
                }
                reads["victim"] = p->getVictim() ? 1 : 0;

                ReadyAgain(*p, kGuardian);
                SetMana(*p, p->GetMaxPower(POWER_MANA));
                CastAsHandler(p, kGuardian, p, uint8(k + 1));
                reads["form"] = Holds(p, kForm);
                GuardianRead const guardian = GuardianOf(*p, kCreature);
                reads["place"] = PlaceCode(guardian);
                reads["stance"] = int64(guardian.reactState);
                m_rec.Note(std::string(kStepNames[k]) + ": his victim " + (reads["victim"] ? "set" : "none") +
                           ", his selection " + (p->GetSelectionGuid().IsEmpty() ? "none" : "set") + ", the form " +
                           (reads["form"] ? "landed" : "did not land") + ", the guardian " +
                           (guardian.guardian ? "found" : "not found") + " at " +
                           U(uint32(std::lround(guardian.distance * 10.0f))) + " tenths of a yard, bearing " +
                           std::to_string(int(std::lround(guardian.bearing * 180.0f / 3.14159265f))) +
                           " degrees, stance " + GuardianStance(guardian));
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
                if (!st.staged)
                {
                    return "INVALID(he was not staged)";
                }
                for (uint32 k = 0; k < kLastStep; ++k)
                {
                    if (CastFailedResult(k, kGuardian) != -1 || Kept(st, k, "form") != 1)
                    {
                        return "INVALID(the cast of step " + U(k + 1) + " was refused (" +
                               RefusalName(CastFailedResult(k, kGuardian)) + ") or the form's aura did not land)";
                    }
                }
                if (Kept(st, kSelectedStep, "selected") != 1 || Kept(st, kAttackingStep, "selected") != 1 ||
                    Kept(st, kAttackingStep, "attacking") != 1 || Kept(st, kNoTargetStep, "victim") != 0 ||
                    Kept(st, kSelectedStep, "victim") != 0 || Kept(st, kAttackingStep, "victim") != 1)
                {
                    return "INVALID(his victim or selection was not as a step needs it; the notes name which)";
                }

                std::string value;
                bool ok = true;
                for (uint32 k = 0; k < kLastStep; ++k)
                {
                    std::string const place = PlaceName(Kept(st, k, "place"));
                    std::string const stance = StanceName(Kept(st, k, "stance"));
                    value += std::string(k ? "," : "") + kLabels[k] + "=" + place + "/" + stance;
                    ok = ok && place == "front" && stance == "assist";
                }
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "the Retribution form of Guardian of Ancient Kings summons its guardian in front of the "
                       "paladin, with no victim and nothing selected, with the Camel selected and attacking it, and "
                       "the guardian takes the Assist stance; its distance and bearing are in the notes)";
            }

        private:
            /// The place of a guardian read as a number (ReadOwn keeps numbers): 0 none, 1 front, 2 other.
            static int64 PlaceCode(GuardianRead const& read)
            {
                std::string const place = GuardianPlace(read);
                return place == "none" ? 0 : place == "front" ? 1 : 2;
            }

            static std::string PlaceName(int64 code)
            {
                return code == 0 ? "none" : code == 1 ? "front" : code == 2 ? "other" : "unread";
            }

            /// A stance as ReadOwn kept it (a ReactStates value, -1 for none) as the line prints it.
            static std::string StanceName(int64 code)
            {
                GuardianRead read;
                read.reactState = int(code);
                return code == -2 ? std::string("unread") : std::string(GuardianStance(read));
            }

            static constexpr uint32 kGuardian = 86150;
            static constexpr uint32 kForm = 86698;
            static constexpr uint32 kPaladinAura = 86701;
            static constexpr uint32 kAncientPower = 86700;
            /// The creature the form summons (86698's first effect).
            static constexpr uint32 kCreature = 46506;
            static constexpr uint32 kStepMs = 2500;
            static constexpr uint32 kNoTargetStep = 0;
            static constexpr uint32 kSelectedStep = 1;
            static constexpr uint32 kAttackingStep = 2;
            static constexpr uint32 kLastStep = 3;
            static constexpr size_t kSteps = 4;
            static constexpr char const* kLabels[3] = { "none", "selected", "attacking" };
            static constexpr char const* kStepNames[3] = { "no target", "the Camel selected", "attacking the Camel" };
        };

        /**
         * S2093 `paladin-ancient-guardian-switch`: the paladin of scenario 2080 with a second Camel at the first one's
         * side. The guardian of the Retribution form takes the Assist stance, whose rule patch 4.2.0 gives: it attacks
         * what its master attacks and switches to a new target after he has attacked it for a few seconds (3 s here,
         * Pets::PET_ASSIST_SWITCH_MS). Four steps, the guardian's victim read at each:
         *  - step 0: he attacks the first Camel and casts Guardian of Ancient Kings as the cast handler makes it; the
         *    guardian the form summoned is read in the same act (its victim the first Camel: the attack it starts
         *    with);
         *  - step 1, 1.5 s later: one white swing of his at the second Camel, forced to a plain hit, and nothing more
         *    of his strikes; read after the swing: the first Camel still;
         *  - step 2, 2 s after the swing: the first Camel still, since the switch is not due;
         *  - step 3, 4.5 s after the swing: the second Camel; the guardian is ended after the read.
         *
         * `ancientGuardianSwitch`: `start=<victim>,swing=<victim>,early=<victim>,late=<victim>`, each `first`,
         * `second`, `other`, `idle` (no victim) or `none` (no guardian). OK at
         * `start=first,swing=first,early=first,late=second`. When the owner's attack reaches his main pet alone the
         * guardian never leaves its first target: `start=first,swing=first,early=first,late=first` (BUG). INVALID when
         * the cast was refused, the form did not land, a Camel was not spawned or a step did not run.
         */
        class PaladinAncientGuardianSwitch : public PaladinSealScenario
        {
        public:
            PaladinAncientGuardianSwitch()
                : PaladinSealScenario("paladin-ancient-guardian-switch", 2093, "ancientGuardianSwitch") {}

        protected:
            /// Guardian of Ancient Kings: his stage teaches it.
            std::vector<uint32> KitSpells() const override { return { kGuardian }; }

            /// Improved Judgement rank 1: the first talent of the tree names Retribution his primary tree.
            std::vector<std::pair<uint32, uint32> > Talents() const override { return PaladinTalents({ 87174 }); }

            /// The second Camel, at the first one's side.
            std::vector<std::pair<float, float> > ExtraTargets() const override { return { { 0.0f, kCamelSide } }; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 stepMs : kStepMs)
                {
                    steps.push_back(Wait(stepMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return AncientGuardianPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    DropForced();
                    return;
                }
                if (!p || !camel || st.targets.size() < kCamels)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                std::vector<Creature*> camels;
                for (ObjectGuid const& guid : st.targets)
                {
                    camels.push_back(Get(guid));
                }
                for (Creature* each : camels)
                {
                    if (!each)
                    {
                        return;
                    }
                }
                Creature& second = *camels[1];
                if (k == kStartStep)
                {
                    for (Creature* each : camels)
                    {
                        each->SetMaxHealth(kCamelHealth);
                    }
                    reads["pack"] = int64(CamelPack(*p, camels, kCamels, kReachYards));
                    EndGuardiansOf(*p, kCreature);
                    SelectCamel(*p, *camel);
                    reads["attacking"] = p->Combat().Attack(camel, true) ? 1 : 0;
                    ReadyAgain(*p, kGuardian);
                    SetMana(*p, p->GetMaxPower(POWER_MANA));
                    CastAsHandler(p, kGuardian, p, uint8(k + 1));
                    reads["form"] = Holds(p, kForm);
                }
                else if (k == kSwingStep)
                {
                    p->Combat().AttackStop();
                    SelectCamel(*p, second);
                    WhiteHit(*p, second);
                }
                GuardianRead const guardian = GuardianOf(*p, kCreature);
                reads["victim"] = VictimCode(guardian, *camel, second);
                m_rec.Note("step " + U(k) + ": the guardian's victim: " + kVictims[reads["victim"]] + ", its stance " +
                           GuardianStance(guardian));
                if (k == kLateStep)
                {
                    EndGuardiansOf(*p, kCreature);
                    p->Auras().RemoveAurasDueToSpell(kForm);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (CastFailedResult(kStartStep, kGuardian) != -1 || Kept(st, kStartStep, "form") != 1 ||
                    Kept(st, kStartStep, "attacking") != 1 || Kept(st, kStartStep, "pack") != int64(kCamels))
                {
                    return "INVALID(Guardian of Ancient Kings was refused (" +
                           std::string(RefusalName(CastFailedResult(kStartStep, kGuardian))) +
                           "), its form did not land, he did not attack or a Camel stood out of reach)";
                }
                std::string value;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    int64 const victim = Kept(st, k, "victim");
                    if (victim < 0 || victim >= int64(sizeof(kVictims) / sizeof(kVictims[0])))
                    {
                        return "INVALID(step " + U(k) + " did not read the guardian's victim)";
                    }
                    value += std::string(k ? "," : "") + kLabels[k] + "=" + kVictims[victim];
                }
                bool const ok = value == "start=first,swing=first,early=first,late=second";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "the Retribution form's guardian attacks what the paladin attacks when it is summoned, keeps it "
                       "for 3 s after he strikes another target and then follows him to that one)";
            }

        private:
            /// The guardian's victim as a number (ReadOwn keeps numbers): the index of its word in kVictims.
            static int64 VictimCode(GuardianRead const& read, Creature const& first, Creature const& second)
            {
                if (!read.guardian)
                {
                    return 0;
                }
                Unit const* victim = read.guardian->getVictim();
                return !victim ? 1 : victim == &first ? 2 : victim == &second ? 3 : 4;
            }

            static constexpr uint32 kGuardian = 86150;
            static constexpr uint32 kForm = 86698;
            /// The creature the form summons (86698's first effect).
            static constexpr uint32 kCreature = 46506;
            static constexpr size_t kCamels = 2;
            static constexpr float kCamelSide = 2.5f;
            static constexpr float kReachYards = 8.0f;
            static constexpr uint32 kCamelHealth = 3000000;
            static constexpr uint32 kStartStep = 0;
            static constexpr uint32 kSwingStep = 1;
            static constexpr uint32 kLateStep = 3;
            static constexpr size_t kSteps = 4;
            static constexpr uint32 kStepMs[kSteps] = { 1500, 2000, 2500, 1000 };
            static constexpr char const* kLabels[kSteps] = { "start", "swing", "early", "late" };
            static constexpr char const* kVictims[5] = { "none", "idle", "first", "second", "other" };
        };
    }

    void RegisterPaladinAncientGuardianScenarios(Runner& r)
    {
        r.Register(new PaladinAncientGuardian());
        r.Register(new PaladinAncientGuardianSwitch());
    }
}
