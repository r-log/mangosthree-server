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

#include "Harness/Scenario.h"
#include "Harness/Harness.h"
#include "entities/player/Player.h"
#include "entities/player/PlayerRegistry.h"
#include "entities/player/achievements/AchievementMgr.h"
#include "persistence/characters/social/ReputationRepository.h"
#include "entities/player/social/ReputationMgr.h"
#include "entities/player/spells/SkillLevelSpells.h"
#include "entities/unit/UnitCombat.h"
#include "data/dbc/DBCStores.h"
#include "spells/data/SpellMgr.h"
#include "session/WorldSession.h"
#include "WorldPacket.h"

#include <memory>
#include <string>
#include <vector>

// The character family, orders 3260 to 3264: one scenario for each character rule that needs a player.
namespace Harness
{
    namespace
    {
        const Pt P0 = { -3122.6f, -261.3f, 46.0f };   // Mulgore, the plain every family starts on

        std::string Result(bool pass, std::string const& measured)
        {
            return std::string(pass ? "PASS(" : "FAIL(") + measured + ")";
        }

        /// A scenario of one player and one step.
        class CharacterScenario : public Scenario
        {
        public:
            CharacterScenario(char const* name, int order, char const* check) : Scenario(name, order), m_check(check) {}
            bool UsesPlayer() const override { return true; }

            void Prepare() override
            {
                Player* p = SpawnPlayer(P0.x, P0.y, Ground(P0.x, P0.y, P0.z), 0.0f);
                if (!p)
                {
                    Verdict(std::string(m_check) + "=INVALID(spawn failed)");
                    return;
                }
                const ObjectGuid guid = p->GetObjectGuid();
                At(500, [this, guid]()
                {
                    if (Player* player = sPlayerRegistry.Find(guid))
                    {
                        Verdict(std::string(m_check) + "=" + Check(*player));
                    }
                });
            }

        protected:
            virtual std::string Check(Player& player) = 0;

        private:
            char const* m_check;
        };

        /// S3260: a logout refused for combat starts no logout timer.
        class RefusedLogout : public CharacterScenario
        {
        public:
            RefusedLogout() : CharacterScenario("characters-refused-logout", 3260, "refusedLogoutStaysIn") {}

        protected:
            std::string Check(Player& player) override
            {
                player.Combat().SetInCombatState(false);
                WorldPacket data;
                SessionOf(player)->HandleLogoutRequestOpcode(data);
                const bool leaving = SessionOf(player)->isLogingOut();
                SessionOf(player)->LogoutRequest(0);
                player.Combat().ClearInCombat();
                return Result(!leaving, std::string("logging out=") + (leaving ? "1" : "0"));
            }
        };

        /// S3261: 53475 raises the Oracles to its standing and leaves a higher one alone.
        class OracleSwitch : public CharacterScenario
        {
        public:
            OracleSwitch() : CharacterScenario("characters-oracle-switch", 3261, "theSwitchOnlyRaises") {}

        protected:
            std::string Check(Player& player) override
            {
                const uint32 oracles = 1105;
                const uint32 friendly = 53475;              // its second effect: 3001
                FactionEntry const* faction = sFactionStore.LookupEntry(oracles);
                if (!faction)
                {
                    return "INVALID(no faction)";
                }
                player._LoadReputations(std::vector<ReputationRow>());   // a spawned player has no reputation list
                player.SetReputation(faction, 9000);
                SelfCast(&player, friendly);
                const int32 high = player.GetReputationMgr().GetReputation(faction);
                player.SetReputation(faction, -6000);
                SelfCast(&player, friendly);
                const int32 low = player.GetReputationMgr().GetReputation(faction);
                return Result(high == 9000 && low == 3001,
                              "from 9000=" + std::to_string(high) + ", from -6000=" + std::to_string(low));
            }
        };

        /// S3262: a guild achievement's criteria completed by one character earn him nothing.
        class GuildAchievement : public CharacterScenario
        {
        public:
            GuildAchievement() : CharacterScenario("characters-guild-achievement", 3262, "noGuildAchievementAlone") {}

        protected:
            std::string Check(Player& player) override
            {
                const uint32 classyHumans = 5151;
                AchievementEntry const* achievement = sAchievementStore.LookupEntry(classyHumans);
                AchievementCriteriaEntryList const* criteria =
                    sAchievementMgr.GetAchievementCriteriaByAchievement(classyHumans);
                if (!achievement || !criteria)
                {
                    return "INVALID(no achievement or criteria)";
                }
                for (AchievementCriteriaEntry const* one : *criteria)
                {
                    player.GetAchievementMgr().SetCriteriaProgress(one, achievement, 85, AchievementMgr::PROGRESS_SET);
                }
                const bool earned = player.GetAchievementMgr().HasAchievement(classyHumans);
                return Result(!earned, "criteria set=" + std::to_string(criteria->size()) +
                              ", earned=" + (earned ? "1" : "0"));
            }
        };

        /// S3263: Plate Mail (750) asks a warrior for level 40, the minimum level of its skill.
        class PlateMailLevel : public CharacterScenario
        {
        public:
            PlateMailLevel() : CharacterScenario("characters-plate-mail-level", 3263, "plateMailAsksForForty") {}

        protected:
            std::string Check(Player& player) override
            {
                const uint32 plateMail = 750;
                uint32 asked = 0;
                player.IsSpellFitByClassAndRace(plateMail, &asked);
                const bool fitsBelow = player.IsSpellFitByClassAndRace(plateMail);
                const uint32 level = player.getLevel();
                StagePlan plan;
                plan.level = 40;
                if (!StagePlayer(player, plan))
                {
                    return "INVALID(stage)";
                }
                const bool fitsAt = player.IsSpellFitByClassAndRace(plateMail);
                return Result(level < 40 && asked == 40 && !fitsBelow && fitsAt,
                              "level asked=" + std::to_string(asked) + ", fits at " + std::to_string(level) + "=" +
                              (fitsBelow ? "1" : "0") + ", fits at 40=" + (fitsAt ? "1" : "0"));
            }
        };

        /// S3264: `.reset spells` (Player::resetSpells) keeps what the skill lines give.
        class ResetKeepsSkillSpells : public CharacterScenario
        {
        public:
            ResetKeepsSkillSpells() : CharacterScenario("characters-reset-spells", 3264, "resetKeepsSkillSpells") {}

        protected:
            std::string Check(Player& player) override
            {
                const uint16 mining = 186;
                StagePlan plan;
                plan.level = 85;
                if (!StagePlayer(player, plan))
                {
                    return "INVALID(stage)";
                }
                player.SetSkill(mining, 1, 75, 1);

                std::vector<uint32> held;
                for (uint32 spell : sSpellMgr.GetSkillLevelSpells().SpellsToLearn(player.getRaceMask(),
                        player.getClassMask(), player.getLevel(), [](uint32) { return true; }))
                {
                    if (player.HasSpell(spell))
                    {
                        held.push_back(spell);
                    }
                }
                const size_t fromLevel = held.size();
                for (uint32 i = 0; i < sSkillLineAbilityStore.GetNumRows(); ++i)
                {
                    SkillLineAbilityEntry const* ability = sSkillLineAbilityStore.LookupEntry(i);
                    if (ability && ability->SkillLine == mining &&
                            ability->AcquireMethod == ABILITY_LEARNED_ON_GET_PROFESSION_SKILL &&
                            player.HasSpell(ability->Spell))
                    {
                        held.push_back(ability->Spell);
                    }
                }

                player.resetSpells();
                size_t lost = 0;
                for (uint32 spell : held)
                {
                    lost += player.HasSpell(spell) ? 0 : 1;
                }
                if (held.size() == fromLevel)
                {
                    return "INVALID(mining gave no spell)";
                }
                return Result(lost == 0, "level spells=" + std::to_string(fromLevel) + ", mining spells=" +
                              std::to_string(held.size() - fromLevel) + ", lost=" + std::to_string(lost));
            }
        };
    }

    void RegisterCharactersScenarios(Runner& r)
    {
        r.Register(new RefusedLogout());
        r.Register(new OracleSwitch());
        r.Register(new GuildAchievement());
        r.Register(new PlateMailLevel());
        r.Register(new ResetKeepsSkillSpells());
    }
}
