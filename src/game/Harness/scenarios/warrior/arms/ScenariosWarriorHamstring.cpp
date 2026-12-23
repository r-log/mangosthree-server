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
#include "entities/player/PlayerRegistry.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarriorHamstring.cpp
 * @brief The scenario of Hamstring's duration on a player and on a creature (1839).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprint of Hamstring (1715), as prints.py writes it from the client data; the base prints (the stances,
        /// Defensive State, Victorious State and Victorious) come from WarriorPrints.
        std::vector<SpellPrint> const& HamstringPrints()
        {
            static std::vector<SpellPrint> const prints = WarriorPrints(
            {
// 1715: 26 fields, fnv 5ca4e43e
{ 1715, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1839 `warrior-hamstring`: a level 85 human warrior in Battle Stance, a Camel three yards ahead of him and a second
         * level 85 player a little to its side (the free-for-all PvP state on both, so each is the other's enemy). He casts
         * Hamstring (1715) at the Camel, then at the player, each cast with a plain hit forced and rage set to its maximum,
         * the cooldown taken off him by call first; the duration of the holder each leaves is read.
         *
         * Spell.dbc gives Hamstring 15 s. A diminishing group that only limits a duration (DIMINISHING_LIMITONLY) cuts a
         * hit on a player to the limit of 8 s, the 8 s that 48 of the 57 Hamstring rows on players of the retail 4.3.4 sniff
         * (build 15595, 2012-05-28; packet 33951 among them) carry. A creature keeps the 15 s.
         *
         * `hamstring`: `camel=<its holder's full duration in ms>,player=<the player's>`. OK at `camel=15000,player=8000` on
         * both trees: the master takes the limit from the family's mask in Spells::GetDiminishingReturnsGroupForSpell, the
         * head from the spell's own row in the diminishing table.
         */
        class WarriorHamstring : public WarriorStrikeScenario
        {
        public:
            WarriorHamstring() : WarriorStrikeScenario("warrior-hamstring", 1839, "hamstring") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kHamstring }; }

            void AfterStage(Player& p) override
            {
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
                m_player = ObjectGuid();
                m_playerStaged = false;
                float const x = P0.x + kPlayerAhead;
                float const y = P0.y + kPlayerAcross;
                Player* other = SpawnPlayer(x, y, Ground(x, y, P0.z), 3.14159f);
                if (!other)
                {
                    m_rec.Note("the second player did not spawn");
                    return;
                }
                m_player = other->GetObjectGuid();
                StagePlan plan;
                plan.level = 85;
                m_playerStaged = StagePlayer(*other, plan);
                p.SetFFAPvP(true);
                other->SetFFAPvP(true);
                m_rec.Note(std::string("the second player: level ") + U(other->getLevel()) + (m_playerStaged ? ", staged" : ", not staged") +
                           "; both in free-for-all PvP: " + (p.IsFFAPvP() && other->IsFFAPvP() ? "yes" : "no") + "; his enemy: " +
                           (p.IsHostileTo(other) ? "yes" : "no"));
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(600));
                Step camel = Cast(kHamstring, false);
                camel.aura = true;
                camel.clearCooldown = true;
                steps.push_back(camel);
                // the cast at the player is made at this step's act, from his own spell list (no cast step names a player)
                steps.push_back(Wait(kStepMs));
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return HamstringPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                Player* other = sPlayerRegistry.Find(m_player);
                if (!atRead)
                {
                    if (k == kPlayerCast && other)
                    {
                        // the cast at the player: the spell's own cast path, a plain hit forced
                        p->Casting().RemoveSpellCooldown(kHamstring, true);
                        SetRage(*p, 1000);
                        ForceCleanHit(*p);
                        p->CastSpell(other, kHamstring, false);
                    }
                    return;
                }
                if (k == kCamelCast)
                {
                    reads["camel"] = HolderDuration(camel, kHamstring);
                    reads["camelHolds"] = Holds(camel, kHamstring);
                }
                else if (k == kPlayerCast)
                {
                    reads["player"] = other ? HolderDuration(other, kHamstring) : -2;
                    reads["playerHolds"] = Holds(other, kHamstring);
                }
                if (k + 1 < kSteps && IsCast(st.steps[k + 1]))
                {
                    SetRage(*p, 1000);
                    ForceCleanHit(*p);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!m_playerStaged)
                {
                    return "INVALID(the second player did not stage; the stage notes name why)";
                }
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(kSteps) + ")";
                }
                int64 const camel = Kept(st, kCamelCast, "camel");
                int64 const player = Kept(st, kPlayerCast, "player");
                std::string const value = "camel=" + std::to_string(camel) + ",player=" + std::to_string(player);
                bool const ok = Kept(st, kCamelCast, "camelHolds") == 1 && Kept(st, kPlayerCast, "playerHolds") == 1 &&
                                camel == 15000 && player == 8000;
                std::string const detail =
                    "Hamstring (1715) holds 15 s on a creature and, as a hit on a player under a limit-only diminishing group, "
                    "8 s on a player (48 of the 57 retail rows)";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kHamstring = 1715;
            static constexpr uint32 kCamelCast = 1;
            static constexpr uint32 kPlayerCast = 2;
            static constexpr uint32 kSteps = 3;
            static constexpr uint32 kStepMs = 2500;
            /// The second player stands 2.5 yards ahead of him and 2 across, 3.2 yards off: inside melee reach, in front.
            static constexpr float kPlayerAhead = 2.5f;
            static constexpr float kPlayerAcross = 2.0f;

            ObjectGuid m_player;
            bool m_playerStaged = false;
        };
    }

    void RegisterWarriorHamstringScenarios(Runner& r)
    {
        r.Register(new WarriorHamstring());
    }
}
