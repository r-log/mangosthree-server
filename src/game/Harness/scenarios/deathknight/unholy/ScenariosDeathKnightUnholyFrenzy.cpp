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

#include "Harness/scenarios/deathknight/DeathKnightScenarioHelpers.h"
#include "entities/unit/UnitCombat.h"

#include <string>
#include <vector>

/**
 * @file ScenariosDeathKnightUnholyFrenzy.cpp
 * @brief Unholy Frenzy on a friend (2348).
 */

namespace Harness
{
    namespace
    {
        /// The spells the scenario stages (Spell.dbc).
        constexpr uint32 kUnholyFrenzy = 49016;
        /// The warrior's Enrage buff: physical damage +10, dispel type 9, Unholy Frenzy's icon (95).
        constexpr uint32 kEnrageBuff = 14202;

        // --- 2348 --------------------------------------------------------------------------------------------------

        /**
         * S2348 `deathknight-unholy-frenzy`: no presence, three warriors of level 85 in his group, each with 100000
         * maximum health. `friend`: the knight casts Unholy Frenzy (49016) on the first as the client's handler casts
         * it, and the aura is read as the client is sent it (`buff` or `debuff` by its positive flag, `missed` when
         * he holds none, the refusal when the cast is refused). The rest are triggered casts, each with the cooldown
         * taken off first, read after one tick, the friends held in combat so that no health comes back. `loss`: the
         * first at full health with 30000 armor lost exactly 2% of his maximum. `low`: the health left to the second,
         * who stood at 1%. `beside`: the third holds Unholy Frenzy and then the Enrage buff 14202 (the same icon).
         */
        class DeathKnightUnholyFrenzy : public DeathKnightProofScenario
        {
        public:
            DeathKnightUnholyFrenzy()
                : DeathKnightProofScenario("deathknight-unholy-frenzy", 2348, "unholyFrenzy") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kUnholyFrenzy }; }

            bool TakesDamage() const override { return true; }
            bool Dies() const override { return true; }             // a friend whom the tick may kill

            std::vector<Step> Steps() const override { return { WaitRead(kEveryMs, kReadAtMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 49016: 49 fields, fnv 7bb3eb11
{ 49016, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 192 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 57 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 89 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectBasePoints", 2 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.ImplicitTarget_0", 57 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 14202: 26 fields, fnv 3ba14c2b
{ 14202, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || !p)
                {
                    return;
                }

                if (atRead)
                {
                    if (m_loss && m_low)
                    {
                        m_lost = kHealth - m_loss->GetHealth();
                        m_left = m_low->IsAlive() ? std::to_string(m_low->GetHealth()) : "dead";
                        m_rec.Note("the first friend lost " + U(m_lost) + ", the second is at " + m_left);
                    }
                    GroupBreak(*p);
                    return;
                }

                m_loss = Friend();
                m_low = Friend();
                Player* beside = Friend();
                if (!m_loss || !m_low || !beside)
                {
                    return;
                }

                ReadyAgain(*p, kUnholyFrenzy);
                CastAsHandler(p, kUnholyFrenzy, m_loss, uint8(k + 1));
                SpellAuraHolder const* held = m_loss->Auras().GetSpellAuraHolder(kUnholyFrenzy);
                m_friend = !held ? "missed" : (held->GetAuraFlags() & AFLAG_POSITIVE) ? "buff" : "debuff";
                m_loss->Auras().RemoveAurasDueToSpell(kUnholyFrenzy);

                m_loss->SetArmor(kArmor);
                m_held = Put(*p, *m_loss);
                m_low->SetHealth(kHealth / 100);
                m_held = Put(*p, *m_low) && m_held;

                m_held = Put(*p, *beside) && m_held;
                beside->CastSpell(beside, kEnrageBuff, true);
                m_beside = beside->Auras().HasAura(kUnholyFrenzy) && beside->Auras().HasAura(kEnrageBuff);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the step did not run)";
                }
                if (!m_loss || !m_low || !m_held)
                {
                    return "INVALID(a friend did not join or a triggered Unholy Frenzy did not land)";
                }
                int32 const refusal = CastFailedResult(0, kUnholyFrenzy);
                std::string const onFriend = refusal != -1 ? RefusalName(refusal) : m_friend;
                std::string const value = "friend=" + onFriend + ",loss=" + Word(m_lost == kHealth / 50) +
                                          ",low=" + m_left + ",beside=" + Word(m_beside);
                bool const ok = value == "friend=buff,loss=yes,low=1,beside=yes";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Unholy Frenzy is a buff on a friend, a tick takes exactly 2% of his maximum health past his armor "
                       "and leaves him 1, and it stands beside an Enrage of its icon)";
            }

        private:
            static constexpr size_t kSteps = 1;
            static constexpr uint32 kEveryMs = 4000;
            static constexpr uint32 kReadAtMs = 3500;               ///< after the first tick (3000 ms), before the next
            static constexpr uint32 kHealth = 100000;
            static constexpr int32 kArmor = 30000;

            /// A warrior friend with kHealth maximum and full health, held in combat; NULL when none joined.
            Player* Friend()
            {
                Player* mate = FriendCaster(CLASS_WARRIOR);
                if (mate)
                {
                    mate->SetMaxHealth(kHealth);
                    mate->SetHealth(kHealth);
                    mate->Combat().SetInCombatState(true);
                }
                return mate;
            }

            /// The knight's triggered Unholy Frenzy on `mate`, its cooldown taken off first; whether he holds it.
            static bool Put(Player& p, Player& mate)
            {
                ReadyAgain(p, kUnholyFrenzy);
                p.CastSpell(&mate, kUnholyFrenzy, true);
                return mate.Auras().HasAura(kUnholyFrenzy);
            }

            Player* m_loss = NULL;
            Player* m_low = NULL;
            uint32 m_lost = 0;
            std::string m_left = "unread";
            std::string m_friend = "unread";
            bool m_held = false;
            bool m_beside = false;
        };
    }

    void RegisterDeathKnightUnholyFrenzyScenarios(Runner& r)
    {
        r.Register(new DeathKnightUnholyFrenzy());
    }
}
