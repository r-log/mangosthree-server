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
#include "combat/ThreatManager.h"
#include "entities/creature/Pet.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarlockSuffering.cpp
 * @brief The Voidwalker's Suffering: the taunt aura and the threat it leaves on a target. Order 1409.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1409 `warlock-voidwalker-suffering`: Suffering (17735: ATTACK_ME of 40 and a taunt aura of 5,000 ms on the target,
         * range 5 yards) cast by his Voidwalker (made by Summon Voidwalker, set down two yards west of the Camel) at the Camel,
         * which holds 1,000 threat for the warlock (put on by call). Consume Shadows is covered by `HavocWards` and Torment by
         * `DemonAbilities`; they are not repeated. Steps, each a wait whose act is named:
         *  1. at 0.3 s: the step marks the setup;
         *  2. at 0.8 s: the Voidwalker summoned; the step lasts 1.5 s;
         *  3. at 2.3 s: the Camel's AI restored (Creature::AIM_Initialize: the harness silences every spawned target by
         *     deleting the AI the HarnessAI decorator wraps, so SelectHostileTarget never ran, the threat manager had no
         *     current victim, ATTACK_ME and tauntApply copied no threat and TauntApply's AI()->AttackStart went nowhere:
         *     `Scenario.cpp` Silence, `CreatureThreat.cpp:147-`, `SpellEffectSkillEnchantPet.cpp:1014-1037`,
         *     `ThreatManager.cpp:819-834`), his threat on the Camel added, the Camel made to attack him by call
         *     (UnitCombat::Attack: threat alone starts no combat in a Creature) and SelectHostileTarget called so the
         *     current victim is the warlock, the Voidwalker set beside it, Suffering cast at it through the pet cast
         *     handler's calls (PetCastAsHandler); the step lasts 1.0 s, the read 0.3 s after the act (a wait's
         *     kSwingReadMs), at least one Camel update with the taunt aura held, where SelectHostileTarget picks the
         *     taunter (`CreatureThreat.cpp:184-200`);
         *  4. at 3.3 s: the Voidwalker ended.
         *
         * `suffering`: `suffering=known=<1 when it knows 17735>,cast=<the handler's answer>,aura=<1 when the Camel holds the
         * taunt from the Voidwalker>/<its whole duration, ms>,threat=<the Voidwalker's threat on the Camel>/<his>`. OK at
         * `known=1,cast=255,aura=1/5000`, the Camel's victim him before the cast and the Voidwalker after it (the text: "The
         * voidwalker taunts the target to attack it": `CreatureThreat.cpp:45-80`), and the Voidwalker's threat not under his.
         * The box reads `threat=1911/1000` (run lc2a3-030): 1,000 copied from the current victim by ATTACK_ME
         * (`SpellEffectSkillEnchantPet.cpp:1033-1036`) and the 200 of `spell_threat` 17735 (`FullDB/spell_threat.sql:45`),
         * plus Torment (3716: damage with its own threat), which the Voidwalker autocasts in the same step once the Camel
         * attacks it (the step's triggered list `17735+3716`). With the Camel's AI silenced (box run lc2a2-030: no current
         * victim, so nothing copied and no attack) it read 200/1000, so the OK is not reachable by the opposite behaviour. Source: #913's To prove 3. The master reads the same rows: the
         * line is the same on both trees.
         */
        class WarlockVoidwalkerSuffering : public WarlockPetProof
        {
        public:
            WarlockVoidwalkerSuffering() : WarlockPetProof("warlock-voidwalker-suffering", 1409, "suffering") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kSetupMs), Wait(kSummonMs), Wait(kSufferingMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = Merged(PetBasics(), Extra());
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
                if (atRead)
                {
                    reads["read"] = 1;
                    Pet* pet = p->GetPet();
                    if (k == kSufferingStep && pet && camel)
                    {
                        SpellAuraHolder* taunt = camel->Auras().GetSpellAuraHolder(kSuffering, pet->GetObjectGuid());
                        reads["aura"] = taunt ? 1 : 0;
                        reads["whole"] = taunt ? int64(taunt->GetAuraMaxDuration()) : -1;
                        reads["petThreat"] = int64(camel->Combat().GetThreatManager().getThreat(pet) + 0.5f);
                        reads["ownerThreat"] = int64(camel->Combat().GetThreatManager().getThreat(p) + 0.5f);
                        reads["victim"] = camel->getVictim() == pet ? 1 : 0;
                        m_rec.Note(std::string("the Camel's taunt from the Voidwalker: ") + (reads["aura"] ? "held" : "not held") + ", whole " + std::to_string(reads["whole"]) +
                                   " ms; threat of the Voidwalker " + std::to_string(reads["petThreat"]) + ", his " + std::to_string(reads["ownerThreat"]) +
                                   "; the Camel's victim is " + (reads["victim"] ? "the Voidwalker" : "not the Voidwalker"));
                    }
                    return;
                }
                reads["ran"] = 1;
                if (k == kSummonStep)
                {
                    Pet* pet = SummonDemon(*p, DEMON_VOIDWALKER);
                    reads["made"] = pet && pet->GetEntry() == kVoidwalkerEntry ? 1 : 0;
                    m_rec.Note(std::string("the summon made ") + (reads["made"] ? "the Voidwalker" : "no such demon"));
                }
                else if (k == kSufferingStep)
                {
                    Pet* pet = p->GetPet();
                    if (!pet || !camel)
                    {
                        m_rec.Note("he has no Voidwalker or the Camel is not staged; nothing is cast");
                        return;
                    }
                    // the Camel's AI restored first: Scenario::Silence deleted the AI behind the HarnessAI decorator, so
                    // Creature::SelectHostileTarget never ran, the threat manager had no current victim, and Creature::TauntApply
                    // (AI()->AttackStart) went nowhere (box run lc2a2-030: threat 200/1000). AIM_Initialize hands it a fresh factory AI
                    camel->AIM_Initialize();
                    camel->Combat().AddThreat(p, kThreat);
                    // the Camel's victim made by call (UnitCombat::Attack, as the Aftermath and Conflagrate scenarios do): a Creature
                    // starts no combat by itself on threat alone; then SelectHostileTarget by call sets the threat manager's current
                    // victim to the warlock now, so ATTACK_ME and the taunt find one to copy from (no update has to pass first)
                    camel->Combat().Attack(p, false);
                    camel->SelectHostileTarget();
                    reads["victimBefore"] = camel->getVictim() == p ? 1 : 0;
                    SetBeside(pet, camel);
                    reads["known"] = pet->HasSpell(kSuffering) ? 1 : 0;
                    reads["cast"] = int64(PetCastAsHandler(p, pet, kSuffering, camel, uint8(k + 1)));
                    m_rec.Note(std::string("the Voidwalker knows Suffering: ") + (reads["known"] ? "yes" : "no") + "; the pet cast handler answers " + std::to_string(reads["cast"]) +
                               " (SPELL_CAST_OK, 255, is a cast made)");
                }
                else if (k == kEndStep)
                {
                    EndSummonedDemon(p);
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
                ran = ran && Kept(st, kSummonStep, "made") == 1;
                int64 const known = Kept(st, kSufferingStep, "known");
                int64 const cast = Kept(st, kSufferingStep, "cast");
                int64 const aura = Kept(st, kSufferingStep, "aura");
                int64 const whole = Kept(st, kSufferingStep, "whole");
                int64 const petThreat = Kept(st, kSufferingStep, "petThreat");
                int64 const ownerThreat = Kept(st, kSufferingStep, "ownerThreat");
                int64 const victimBefore = Kept(st, kSufferingStep, "victimBefore");
                int64 const victim = Kept(st, kSufferingStep, "victim");
                bool const ok = ran && known == 1 && cast == int64(SPELL_CAST_OK) && aura == 1 && whole == kTauntMs && victimBefore == 1 && victim == 1 && petThreat >= ownerThreat &&
                                ownerThreat > 0;
                std::string const value = "suffering=known=" + std::to_string(known) + ",cast=" + std::to_string(cast) + ",aura=" + std::to_string(aura) + "/" +
                                          std::to_string(whole) + ",threat=" + std::to_string(petThreat) + "/" + std::to_string(ownerThreat);
                std::string const detail =
                    "the Voidwalker casts Suffering (" + U(kSuffering) + "): the Camel holds the 5,000 ms taunt and the Voidwalker's threat on it is not under the warlock's, and the Camel, which attacked the warlock, attacks the Voidwalker";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kSuffering = 17735;
            static constexpr float kThreat = 1000.0f;
            static constexpr int64 kTauntMs = 5000;             ///< 17735's duration (`spell_info.py 17735`)
            static constexpr uint32 kSetupMs = 500;
            static constexpr uint32 kSummonMs = 1500;
            static constexpr uint32 kSufferingMs = 1000;
            static constexpr uint32 kEndMs = 300;
            static constexpr uint32 kSummonStep = 1;
            static constexpr uint32 kSufferingStep = 2;
            static constexpr uint32 kEndStep = 3;
            static constexpr size_t kSteps = 4;

            static std::vector<SpellPrint> Extra()
            {
                return {
                    // 17735: 49 fields, fnv 8c67864f
                    { 17735, { { "eff0.present", 1 }, { "eff0.Effect", 114 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 11 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                };
            }
        };
    }

    void RegisterWarlockSufferingScenarios(Runner& r)
    {
        r.Register(new WarlockVoidwalkerSuffering());
    }
}
