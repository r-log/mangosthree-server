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
#include "session/handlers/entities/PetHandlers.h"
#include "Harness/scenarios/warlock/WarlockScenarioHelpers.h"
#include "Harness/HarnessAI.h"
#include "ai/PetAssist.h"
#include "WorldPacket.h"
#include "session/WorldSession.h"
#include "entities/unit/CharmInfo.h"

#include <map>
#include <string>
#include <typeinfo>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarlockEnslaveDemon.cpp
 * @brief Enslave Demon's scenario: Enslave Demon (1098) cast at a Felhound of the world database. Order 1324.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1324 `warlock-enslave-demon`: Enslave Demon (1098) cast by a level 85 human warlock with no talents, Enslave
         * Demon learned and Precision (13843, by call), at a Felhound (55662, a demon of the world database whose template
         * is level 85, with no mechanic immunity, no AI name and no aura of its own), ten yards ahead of him, with a Camel
         * ten yards across from it. The demon's pet bar is worked as the 4.3.4 client works it (CMSG_PET_ACTION to
         * PetHandlers::HandlePetAction). Steps, each a wait whose act is named:
         *  1. at 0.3 s: Enslave Demon at the demon, a cast of 3 s; the step lasts 3.5 s;
         *  2. at 3.8 s: whether the demon is his charm and which AI it runs are read; the attack button at the Camel; the
         *     step lasts 2.0 s;
         *  3. at 5.8 s: the demon's victim is read; the Passive button; then the Camel's swing at him (his health set to
         *     its maximum first); the step lasts 2.5 s;
         *  4. at 8.3 s: the demon's victim, its stance and whether he has a pet are read; the charm is taken off
         *     (Unit::Uncharm), and the fresh AI that returns to the demon, which turns on him at once, is put under the
         *     recording decorator again, silenced, and its combat stopped (as scenario 938 does); the step lasts 0.5 s.
         *
         * `enslave`: `enslave=charmed=<1 when the demon is his charm>,ai=<pet-bar when it runs the AI that obeys the pet
         * bar, own otherwise>,attack=<its victim after the attack button>,passive=<its victim after the Passive button
         * and the Camel's swing>/<1 when its stance is Passive>,pets=<1 when he has a pet>,assist=<the victim on Assist, told that he attacks the Camel>`, a victim `camel2` (the Camel),
         * `camel1` (the demon itself), `none` or `other`. OK when the demon is his charm, runs the pet bar's AI, attacks
         * the Camel when the attack button is pressed and, after the Passive button and the Camel's swing at him, has no
         * victim and holds the Passive stance, and he has no pet of his own (an enslaved demon is saved as no pet). The
         * master leaves the demon its own AI, which goes on attacking after Passive (BUG).
         */
        class WarlockEnslaveDemon : public WarlockGuardiansScenario
        {
        public:
            explicit WarlockEnslaveDemon(char const* name = "warlock-enslave-demon", int order = 1324,
                                         char const* category = "enslave")
                : WarlockGuardiansScenario(name, order, category) {}

        protected:
            std::vector<uint32> Spells() const override { return { kEnslaveDemon }; }
            bool TakesDamage() const override { return true; }
            uint32 TargetEntry() const override { return kFelhound; }
            std::vector<std::pair<float, float> > ExtraTargets() const override { return { std::make_pair(0.0f, kCamelGap) }; }
            std::pair<uint32, uint32> ExtraTarget(size_t /*camel*/) const override { return std::make_pair(uint32(kCamel), uint32(85)); }

            std::vector<Step> Steps() const override
            {
                return { Wait(kEnslaveMs), Wait(kAttackMs), Wait(kPassiveMs), Wait(kReadMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return {
                    // 1098: 72 fields, fnv a61ef5a3
                    { 1098, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 6 }, { "eff0.EffectBasePoints", 32 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 138 }, { "eff1.EffectBasePoints", -30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 8 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 65 }, { "eff2.EffectBasePoints", -20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                    // 13843: 49 fields, fnv c66a1548
                    { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                };
            }

            void AfterStage(Player& p) override
            {
                PutAura(&p, kPrecision);
                m_rec.Note("Precision (" + U(kPrecision) + ") put on him by call: " + (p.Auras().HasAura(kPrecision) ? "held" : "not held"));
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* demon) override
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
                Creature* camel = st.targets.size() > 1 ? Get(st.targets[1]) : NULL;
                if (!demon || !camel)
                {
                    m_rec.Note("the demon and the Camel are not both staged");
                    return;
                }
                if (k == kEnslaveStep)
                {
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    reads["cast"] = int64(CastAsHandler(p, kEnslaveDemon, demon, uint8(k + 1)));
                    m_rec.Note("his Enslave Demon at the demon: cast " + U(uint32(reads["cast"])));
                    return;
                }
                if (k == kAttackStep)
                {
                    reads["charmed"] = demon->IsCharmed() && demon->GetCharmer() == p ? 1 : 0;
                    reads["ai"] = RunsPetBarAI(demon) ? 1 : 0;
                    m_rec.Note(std::string("the demon is ") + (reads["charmed"] ? "" : "not ") + "his charm; its AI is the " +
                               (reads["ai"] ? "pet bar's" : "creature's own") + "; its stance " + StanceOf(demon));
                    // on Assist the demon takes what its master attacks; no Camel has struck him yet
                    PetAction(p, demon, MAKE_UNIT_ACTION_BUTTON(REACT_ASSIST, ACT_REACTION), ObjectGuid());
                    Pets::NotifyOwnerAttacked(*p, *camel);
                    reads["assist"] = VictimOf(st, demon);
                    m_rec.Note("told that he attacks the Camel, the demon on Assist has the victim " + VictimText(reads["assist"]));
                    PetAction(p, demon, MAKE_UNIT_ACTION_BUTTON(COMMAND_FOLLOW, ACT_COMMAND), ObjectGuid());
                    PetAction(p, demon, MAKE_UNIT_ACTION_BUTTON(REACT_DEFENSIVE, ACT_REACTION), ObjectGuid());
                    PetAction(p, demon, MAKE_UNIT_ACTION_BUTTON(COMMAND_ATTACK, ACT_COMMAND), camel->GetObjectGuid());
                    return;
                }
                if (k == kPassiveStep)
                {
                    reads["attack"] = VictimOf(st, demon);
                    m_rec.Note("the demon's victim after the attack button: " + VictimText(reads["attack"]));
                    PetAction(p, demon, MAKE_UNIT_ACTION_BUTTON(REACT_PASSIVE, ACT_REACTION), ObjectGuid());
                    p->SetHealth(p->GetMaxHealth());
                    camel->Combat().AttackerStateUpdate(p);
                    m_rec.Note("the Camel swings at him; the demon's victim " + VictimText(VictimOf(st, demon)) + ", its stance " + StanceOf(demon));
                    return;
                }
                if (k == kReadStep)
                {
                    reads["passiveVictim"] = VictimOf(st, demon);
                    CharmInfo* info = demon->GetCharmInfo();
                    reads["passive"] = info && info->HasReactState(REACT_PASSIVE) ? 1 : 0;
                    reads["pet"] = p->GetPet() ? 1 : 0;
                    m_rec.Note("the demon's victim " + VictimText(reads["passiveVictim"]) + ", its stance " + StanceOf(demon) + "; he has " +
                               (reads["pet"] ? "a pet" : "no pet"));
                    ReturnDemon(*p, *demon);
                    return;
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
                ran = ran && Kept(st, kEnslaveStep, "cast") == int64(kEnslaveDemon);
                int64 const charmed = Kept(st, kAttackStep, "charmed");
                int64 const ai = Kept(st, kAttackStep, "ai");
                int64 const attack = Kept(st, kPassiveStep, "attack");
                int64 const assist = Kept(st, kAttackStep, "assist");
                int64 const after = Kept(st, kReadStep, "passiveVictim");
                int64 const passive = Kept(st, kReadStep, "passive");
                int64 const pet = Kept(st, kReadStep, "pet");
                std::string const value = "enslave=charmed=" + std::to_string(charmed) + ",ai=" + (ai == 1 ? "pet-bar" : "own") + ",attack=" + VictimText(attack) +
                                          ",passive=" + VictimText(after) + "/" + std::to_string(passive) + ",pets=" + std::to_string(pet) +
                                          ",assist=" + VictimText(assist);
                bool const ok = ran && charmed == 1 && ai == 1 && attack == 2 && after == 0 && passive == 1 && pet == 0 && assist == 2;
                std::string const detail =
                    "the demon Enslave Demon (" + U(kEnslaveDemon) + ") enslaves obeys the pet bar: it attacks what the attack button names and, once the Passive "
                    "button is pressed, attacks nothing though a Camel strikes its master, and on Assist takes what its master attacks; the master leaves it its own AI, which goes on attacking";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

            static constexpr uint32 kEnslaveDemon = 1098;
            static constexpr uint32 kFelhound = 55662;          ///< a demon of the world database: level 85..85, creature type demon, MechanicImmuneMask 0, no AIName, no addon aura
            static constexpr float kCamelGap = 10.0f;           ///< the Camel's distance from the demon, across his front
            static constexpr uint32 kEnslaveMs = 3500;          ///< the cast's 3 s and the charm's apply

            /// Takes the charm off. Its removal gives the demon a fresh AI of the factory's (Aura::HandleModCharm), which
            /// attacks him at once: the decorator goes back over it, it is silenced and its combat stopped before the verdict.
            void ReturnDemon(Player& p, Creature& demon)
            {
                p.Uncharm();
                demon.SetAI(new HarnessAI(&demon, demon.AI(), this));
                Silence(&demon);
                demon.Combat().CombatStop(true);
            }

            /// The pet action `action` as the 4.3.4 client sends it (CGPetInfo::SendPetAction): the demon's guid, the action
            /// word, the target's guid and three zero floats, handed to the pet action handler.
            void PetAction(Player* p, Creature* demon, uint32 action, ObjectGuid const& target)
            {
                WorldPacket packet(CMSG_PET_ACTION, 8 + 4 + 8 + 4 * 3);
                packet << demon->GetObjectGuid();
                packet << uint32(action);
                packet << target;
                packet << float(0.0f) << float(0.0f) << float(0.0f);
                PetHandlers::HandlePetAction(*SessionOf(*p), packet);
            }

        private:
            static constexpr uint32 kAttackMs = 2000;
            static constexpr uint32 kPassiveMs = 2500;
            static constexpr uint32 kReadMs = 500;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kEnslaveStep = 0;
            static constexpr uint32 kAttackStep = 1;
            static constexpr uint32 kPassiveStep = 2;
            static constexpr uint32 kReadStep = 3;
            static constexpr size_t kSteps = 5;

            /// Whether `demon` runs the AI that obeys the pet bar: the class of its AI is named CharmedPetAI (the
            /// decorating harness AI is gone once the charm has chosen the demon's AI again).
            static bool RunsPetBarAI(Creature* demon)
            {
                CreatureAI* ai = demon->AI();
                return ai && std::string(typeid(*ai).name()).find("CharmedPetAI") != std::string::npos;
            }

            /// The demon's stance by its charm info: `passive`, `defensive`, `aggressive`, `assist`, `none` without a
            /// charm info.
            static std::string StanceOf(Creature* demon)
            {
                CharmInfo* info = demon->GetCharmInfo();
                if (!info)
                {
                    return "none";
                }
                return info->HasReactState(REACT_PASSIVE) ? "passive" : info->HasReactState(REACT_DEFENSIVE) ? "defensive" :
                       info->HasReactState(REACT_AGGRESSIVE) ? "aggressive" : info->HasReactState(REACT_ASSIST) ? "assist" : "other";
            }
        };

        /**
         * S1507 `warlock-enslave-demon-next-target`: the Felhound of 1324, enslaved and set on Assist, fights Camel A when
         * told that its master attacks it. He attacks Camel B, and A is killed half a second later, before the three
         * seconds an Assist creature waits to leave a living target are over. Then the demon is
         * put on Camel C, he attacks B again, and half a second later presses Follow: it leaves C and must not take B.
         *
         * `next=<its victim before the kill>,<one second after it>,<one second after Follow>`: `a`, `b`, `c` or `none`.
         */
        class WarlockEnslavedDemonNextTarget : public WarlockEnslaveDemon
        {
        public:
            WarlockEnslavedDemonNextTarget() : WarlockEnslaveDemon("warlock-enslave-demon-next-target", 1507, "next") {}

        protected:
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { 0.0f, kCamelGap }, { 0.0f, -kCamelGap }, { 0.0f, 2.0f * kCamelGap } };
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kEnslaveMs), Wait(500), Wait(1000), Wait(500), Wait(1000), Wait(500) };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* demon) override
            {
                if (atRead)
                {
                    return;
                }
                Creature* a = st.targets.size() > 3 ? Get(st.targets[1]) : NULL;
                Creature* b = a ? Get(st.targets[2]) : NULL;
                Creature* c = a ? Get(st.targets[3]) : NULL;
                if (!demon || (k < 3 && !a) || !b || !c)
                {
                    m_rec.Note("the demon and the Camels are not all staged");
                    return;
                }
                Unit const* victim = demon->getVictim();
                std::string const on = !victim ? "none" : victim == a ? "a" : victim == b ? "b" : victim == c ? "c" : "other";
                m_rec.Note("step " + U(k) + ": the demon's victim " + on);
                if (k == 0)
                {
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    CastAsHandler(p, kEnslaveDemon, demon, uint8(1));
                }
                else if (k == 1)
                {
                    PetAction(p, demon, MAKE_UNIT_ACTION_BUTTON(REACT_ASSIST, ACT_REACTION), ObjectGuid());
                    Pets::NotifyOwnerAttacked(*p, *a);
                    Pets::NotifyOwnerAttacked(*p, *b);
                }
                else if (k == 2)
                {
                    m_seen = on;
                    p->Combat().DealDamage(a, a->GetHealth(), NULL, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, NULL, false);
                }
                else if (k == 3)
                {
                    m_seen += "," + on;
                    demon->AI()->AttackStart(c);
                    Pets::NotifyOwnerAttacked(*p, *b);
                }
                else if (k == 4)
                {
                    PetAction(p, demon, MAKE_UNIT_ACTION_BUTTON(COMMAND_FOLLOW, ACT_COMMAND), ObjectGuid());
                }
                else
                {
                    m_seen += "," + on;
                    ReturnDemon(*p, *demon);
                }
            }

            std::string Own(St const& /*st*/) const override
            {
                return "next=" + m_seen + (m_seen == "a,b,none" ? "(OK: " : "(BUG: ") +
                       "an enslaved demon goes on to its master's target when its own dies, and leaves it when called back)";
            }

        private:
            std::string m_seen;
        };
    }

    void RegisterWarlockEnslaveDemonScenarios(Runner& r)
    {
        r.Register(new WarlockEnslaveDemon());
        r.Register(new WarlockEnslavedDemonNextTarget());
    }
}
