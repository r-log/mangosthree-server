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

#include "StagedWarlockScenario.h"
#include "scenarios/warlock/WarlockScenarioHelpers.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarlockSummonDemon.cpp
 * @brief Summon Demon's scenario: the pet bar a demon starts with and what it casts out of combat, for the Felhunter,
 * the Imp and the Voidwalker made by their summon spells. Order 1319.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1319 `warlock-pet-autocast`: the pet bar a demon starts with and what it casts out of combat. A level 85
         * human warlock with no talents and nothing learned, a Camel ten yards ahead that is never cast at, and three
         * demons made by their summon spells in turn (SummonDemon, the spell's own effect): the Felhunter, the Imp and
         * the Voidwalker, each with the warlock out of combat and nothing for it to attack for three seconds, then ended
         * (EndSummonedDemon, which takes the row the summon saved away again). Steps, each a wait whose act is named:
         *  1. at 0.3 s: nothing done; the step marks the setup;
         *  2. at 0.8 s: the Felhunter summoned; the step lasts 3.4 s;
         *  3. at 4.2 s: what the Felhunter holds and the warlock holds of Blood Pact and Fel Intelligence is read, the
         *     Felhunter ended, the Imp summoned; the step lasts 3.4 s;
         *  4. at 7.6 s: the same read for the Imp, the Imp ended, the Voidwalker summoned; the step lasts 3.4 s;
         *  5. at 11.0 s: the same read for the Voidwalker, the Voidwalker ended; the step lasts 0.5 s.
         * Each demon's bar is the last SMSG_PET_SPELLS about it in its step's windows, read as Player::PetSpellInitialize
         * writes it: the state byte that rides with each spell, 0xC1 for autocast on and 0x81 for off. The casts are the
         * SPELL_GO packets of the step's windows.
         *
         * `autocast`: `autocast=felhunter=<Shadow Bite 54049>/<Spell Lock 19647>/<Fel Intelligence 54424>/<Devour Magic
         * 19505>,casts=<54424>/<6307>,holds=<the Felhunter holds 54424>+<he holds 54424>,imp=<Blood Pact 6307>/<Firebolt
         * 3110>,casts=<6307>/<54424>,holds=<the Imp holds 6307>+<he holds 6307>,voidwalker=<Torment 3716>,casts=<54424>/
         * <6307>`, each state `on`, `off` or `-` for a spell the bar does not list, each cast a count of SPELL_GO packets
         * of that spell in the demon's step. OK when the Felhunter's Shadow Bite, Spell Lock and Fel Intelligence, the
         * Imp's Blood Pact and the Voidwalker's Torment are on, Devour Magic is off, Fel Intelligence is cast once in the
         * Felhunter's step and Blood Pact once in the Imp's and neither in the others, and both demons and the warlock
         * hold what was cast (the auras stand). The master has all five off and casts neither (BUG).
         */
        class WarlockPetAutocast : public WarlockDemonAbilitiesScenario
        {
        public:
            WarlockPetAutocast() : WarlockDemonAbilitiesScenario("warlock-pet-autocast", 1319, "autocast")
            {
                ForgetDemons();
            }

            void Prepare() override
            {
                ForgetDemons();
                WarlockDemonAbilitiesScenario::Prepare();
            }

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kSetupMs), Wait(kOutMs), Wait(kOutMs), Wait(kOutMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = {
                    // 6307: 26 fields, fnv f6757d9d
                    { 6307, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 29 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.EffectRadiusIndex_1", 12 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 54424: 49 fields, fnv 2e32a092
                    { 54424, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 35 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.EffectRadiusIndex_1", 12 }, { "eff0.EffectRealPointsPerLevel", 1008981770 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 65 }, { "eff1.EffectAura", 85 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 54049: 49 fields, fnv 74c2b6c5
                    { 54049, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 30 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
                    // 19647: 49 fields, fnv 25af76b6
                    { 19647, { { "eff0.present", 1 }, { "eff0.Effect", 68 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 26 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 9 }, { "eff1.EffectTriggerSpell", 24259 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 24259: 26 fields, fnv 96f1e367
                    { 24259, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 27 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 3716: 26 fields, fnv 3284c579
                    { 3716, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 19505: 49 fields, fnv 7a26a3d7
                    { 19505, { { "eff0.present", 1 }, { "eff0.Effect", 38 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 234 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 19658: 26 fields, fnv e1029b10
                    { 19658, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1050253722 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1082130432 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
                for (Demon demon : { DEMON_FELHUNTER, DEMON_IMP, DEMON_VOIDWALKER })
                {
                    AppendDemonPrints(prints, demon);
                }
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    if (k >= kFelhunterStep && k <= kVoidwalkerStep)
                    {
                        std::map<uint32, uint32> const bar = PetBar(k, m_demons[k - kFelhunterStep]);
                        for (uint32 spell : kBarSpells)
                        {
                            reads["bar" + U(spell)] = StateOf(bar, spell);
                        }
                        m_rec.Note("the bar of the last SMSG_PET_SPELLS about the demon: " + std::to_string(bar.size()) + " spells; Shadow Bite " +
                                   StateText(StateOf(bar, 54049)) + ", Spell Lock " + StateText(StateOf(bar, 19647)) + ", Fel Intelligence " +
                                   StateText(StateOf(bar, 54424)) + ", Devour Magic " + StateText(StateOf(bar, 19505)) + ", Blood Pact " +
                                   StateText(StateOf(bar, 6307)) + ", Firebolt " + StateText(StateOf(bar, 3110)) + ", Torment " +
                                   StateText(StateOf(bar, 3716)));
                    }
                    return;
                }
                reads["ran"] = 1;
                if (k == kSetupStep)
                {
                    m_rec.Note(std::string("he has ") + (p->GetPet() ? "a demon" : "no demon") + " and is out of combat: " +
                               (p->IsInCombat() ? "no" : "yes"));
                    return;
                }

                // Every step after the first demon's reads what the demon before it holds, and ends it.
                if (k > kFelhunterStep)
                {
                    Pet* before = p->GetPet();
                    reads["beforeEntry"] = before ? int64(before->GetEntry()) : 0;
                    reads["petBlood"] = Holds(before, kBloodPact);
                    reads["petFel"] = Holds(before, kFelIntelligence);
                    reads["ownerBlood"] = Holds(p, kBloodPact);
                    reads["ownerFel"] = Holds(p, kFelIntelligence);
                    m_rec.Note(std::string("the demon before: its Blood Pact ") + (reads["petBlood"] ? "held" : "not held") + ", its Fel Intelligence " +
                               (reads["petFel"] ? "held" : "not held") + "; the warlock's Blood Pact " + (reads["ownerBlood"] ? "held" : "not held") +
                               ", Fel Intelligence " + (reads["ownerFel"] ? "held" : "not held"));
                    EndSummonedDemon(p);
                }
                if (k <= kVoidwalkerStep)
                {
                    Demon const demon = kDemons[k - kFelhunterStep];
                    Pet* pet = SummonDemon(*p, demon);
                    m_demons[k - kFelhunterStep] = RawOf(pet);
                    reads["made"] = pet && pet->GetEntry() == DemonEntry(demon) ? 1 : 0;
                    m_rec.Note(std::string("the summon made ") + (reads["made"] ? "the demon" : "no such demon"));
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                bool made = true;
                for (uint32 k = kFelhunterStep; k <= kVoidwalkerStep; ++k)
                {
                    made = made && Kept(st, k, "made") == 1;
                }

                // The Felhunter's step is read at the Imp's act, the Imp's at the Voidwalker's, the Voidwalker's at the end.
                int64 const feltShadowBite = Kept(st, kFelhunterStep, "bar54049");
                int64 const feltSpellLock = Kept(st, kFelhunterStep, "bar19647");
                int64 const feltFel = Kept(st, kFelhunterStep, "bar54424");
                int64 const feltDevour = Kept(st, kFelhunterStep, "bar19505");
                int64 const impBlood = Kept(st, kImpStep, "bar6307");
                int64 const impFirebolt = Kept(st, kImpStep, "bar3110");
                int64 const voidTorment = Kept(st, kVoidwalkerStep, "bar3716");
                uint32 const feltFelCasts = WentIn(st, kFelhunterStep, kFelIntelligence);
                uint32 const feltBloodCasts = WentIn(st, kFelhunterStep, kBloodPact);
                uint32 const impBloodCasts = WentIn(st, kImpStep, kBloodPact);
                uint32 const impFelCasts = WentIn(st, kImpStep, kFelIntelligence);
                uint32 const voidFelCasts = WentIn(st, kVoidwalkerStep, kFelIntelligence);
                uint32 const voidBloodCasts = WentIn(st, kVoidwalkerStep, kBloodPact);
                bool const feltStands = Kept(st, kImpStep, "petFel") == 1 && Kept(st, kImpStep, "ownerFel") == 1;
                bool const impStands = Kept(st, kVoidwalkerStep, "petBlood") == 1 && Kept(st, kVoidwalkerStep, "ownerBlood") == 1;

                std::string const value =
                    std::string("autocast=felhunter=") + StateText(feltShadowBite) + "/" + StateText(feltSpellLock) + "/" + StateText(feltFel) + "/" +
                    StateText(feltDevour) + ",casts=" + U(feltFelCasts) + "/" + U(feltBloodCasts) + ",holds=" + std::to_string(Kept(st, kImpStep, "petFel")) +
                    "+" + std::to_string(Kept(st, kImpStep, "ownerFel")) + ",imp=" + StateText(impBlood) + "/" + StateText(impFirebolt) +
                    ",casts=" + U(impBloodCasts) + "/" + U(impFelCasts) + ",holds=" + std::to_string(Kept(st, kVoidwalkerStep, "petBlood")) + "+" +
                    std::to_string(Kept(st, kVoidwalkerStep, "ownerBlood")) + ",voidwalker=" + StateText(voidTorment) + ",casts=" + U(voidFelCasts) + "/" +
                    U(voidBloodCasts);
                bool const ok = made && feltShadowBite == int64(kAutocastOn) && feltSpellLock == int64(kAutocastOn) && feltFel == int64(kAutocastOn) &&
                                feltDevour == int64(kAutocastOff) && impBlood == int64(kAutocastOn) && voidTorment == int64(kAutocastOn) &&
                                feltFelCasts == 1 && feltBloodCasts == 0 && impBloodCasts == 1 && impFelCasts == 0 && voidFelCasts == 0 &&
                                voidBloodCasts == 0 && feltStands && impStands;
                std::string const detail =
                    "a new demon starts with Shadow Bite (54049), Spell Lock (19647), Torment (3716), Blood Pact (6307) and Fel Intelligence (54424) on "
                    "autocast and Devour Magic (19505) off (the pet bar's state bytes, 0xC1 and 0x81), and out of combat the Felhunter casts Fel "
                    "Intelligence once and the Imp Blood Pact once, on themselves, each aura standing on the demon and on the warlock; the Voidwalker "
                    "casts neither";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kBloodPact = 6307;
            static constexpr uint32 kFelIntelligence = 54424;

            static constexpr uint32 kSetupMs = 500;
            static constexpr uint32 kOutMs = 3400;
            static constexpr uint32 kEndMs = 500;

            static constexpr uint32 kSetupStep = 0;
            static constexpr uint32 kFelhunterStep = 1;
            static constexpr uint32 kImpStep = 2;
            static constexpr uint32 kVoidwalkerStep = 3;
            static constexpr size_t kSteps = 5;

            /// The demons in the order the steps summon them.
            static constexpr Demon kDemons[3] = { DEMON_FELHUNTER, DEMON_IMP, DEMON_VOIDWALKER };

            /// The spells whose state each bar read keeps: the five the autocast table names, Devour Magic and Firebolt.
            static constexpr uint32 kBarSpells[7] = { 54049, 19647, 54424, 19505, 6307, 3110, 3716 };

            void ForgetDemons()
            {
                m_demons[0] = m_demons[1] = m_demons[2] = 0;
            }

            uint64 m_demons[3];                 ///< the raw guids of the three demons, for comparing a packet's; never printed
        };
    }

    void RegisterWarlockSummonDemonScenarios(Runner& r)
    {
        r.Register(new WarlockPetAutocast());
    }
}
