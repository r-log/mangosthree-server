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

/**
 * @file ScenariosProfessionSkills.cpp
 * @brief Profession skill lines: learning and unlearning, skill-ups, quest skill points and rank levels (4420 to 4427).
 */

#include "Harness/Scenario.h"
#include "Harness/Harness.h"
#include "data/world/ObjectMgr.h"
#include "data/world/QuestDef.h"
#include "entities/creature/Creature.h"
#include "entities/player/Player.h"
#include "entities/player/PlayerRegistry.h"
#include "entities/player/inventory/InventoryMgr.h"
#include "session/WorldSession.h"
#include "session/handlers/entities/NpcHandlers.h"
#include "session/handlers/entities/SkillHandlers.h"
#include "spells/data/SpellMgr.h"
#include "Opcodes.h"
#include "WorldPacket.h"

#include <cstdio>
#include <string>

namespace Harness
{
    namespace
    {
        const Pt PS = { -3122.6f, -261.3f, 46.0f };

        uint32 const kCooking = 2550;                       ///< Apprentice Cooking
        uint32 const kAlchemy = 2259;                       ///< Apprentice Alchemy
        uint32 const kMining = 2575;
        uint32 const kTailoring = 3908;
        uint32 const kElixir = 2329;                        ///< Elixir of Lion's Strength, learned with Alchemy
        uint32 const kUnarmed = 162;                       ///< a weapon skill every warrior has

        std::string Num(uint32 v)
        {
            char buf[16];
            snprintf(buf, sizeof(buf), "%u", v);
            return buf;
        }

        std::string Judge(char const* name, bool ok, std::string const& seen)
        {
            return std::string(name) + (ok ? "=OK(" : "=BUG(") + seen + ")";
        }

        /// One player, and what the scenarios do to him as a client would.
        class ProfessionScenario : public Scenario
        {
        public:
            ProfessionScenario(char const* name, int order) : Scenario(name, order) {}
            bool UsesPlayer() const override { return true; }

        protected:
            Player* Stand(uint8 classId = CLASS_WARRIOR)
            {
                return SpawnPlayer(PS.x, PS.y, Ground(PS.x, PS.y, PS.z), 0.0f, classId);
            }

            Creature* Trainer(uint32 entry)
            {
                return Spawn(entry, PS.x + 2.0f, PS.y, Ground(PS.x + 2.0f, PS.y, PS.z), 3.14f);
            }

            /// CMSG_TRAINER_BUY_SPELL.
            void Buy(Player& p, Creature& trainer, uint32 spell)
            {
                WorldPacket data(CMSG_TRAINER_BUY_SPELL, 16);
                data << trainer.GetObjectGuid() << uint32(0) << uint32(spell);
                NpcHandlers::HandleTrainerBuySpell(*SessionOf(p), data);
            }

            /// CMSG_UNLEARN_SKILL.
            void Unlearn(Player& p, uint32 skill)
            {
                WorldPacket data(CMSG_UNLEARN_SKILL, 4);
                data << uint32(skill);
                SkillHandlers::HandleUnlearnSkill(*SessionOf(p), data);
            }
        };

        /// 4420: a rewarded quest gives its skill points (26153 one Cooking point, 26183 two), up to the maximum, and
        /// none to a character without the skill.
        class QuestRewardSkill : public ProfessionScenario
        {
        public:
            QuestRewardSkill() : ProfessionScenario("quest-reward-skill-points", 4420) {}

            void Prepare() override
            {
                Quest const* one = sObjectMgr.GetQuestTemplate(26153);
                Quest const* two = sObjectMgr.GetQuestTemplate(26183);
                Player* p = Stand();
                if (!p || !one || !two || one->GetRewSkill() != SKILL_COOKING || one->GetRewSkillValue() != 1 ||
                    two->GetRewSkillValue() != 2)
                {
                    Verdict("points=INVALID(spawn failed, or quests 26153 and 26183 are not as expected)");
                    return;
                }
                p->RewardQuest(one, 0, p, false);
                uint32 const without = p->GetPureSkillValue(SKILL_COOKING);
                p->SetSkill(SKILL_COOKING, 100, 150);
                p->RewardQuest(one, 0, p, false);
                uint32 const given = p->GetPureSkillValue(SKILL_COOKING);
                p->SetSkill(SKILL_COOKING, 149, 150);
                p->RewardQuest(two, 0, p, false);
                uint32 const capped = p->GetPureSkillValue(SKILL_COOKING);
                p->RewardQuest(two, 0, p, false);
                uint32 const full = p->GetPureSkillValue(SKILL_COOKING);
                Verdict(Judge("points", given == 101, "100 became " + Num(given)) + " | " +
                        Judge("limits", !without && capped == 150 && full == 150, "without the skill " + Num(without) +
                              ", 149 of 150 became " + Num(capped) + ", then " + Num(full)));
            }
        };

        /// 4421: a spell learned by itself at a skill is learned when the value is reached, whatever it is: a death
        /// knight's Heavy Linen Bandage at First Aid 40 (a skill-up by chance), Wool Bandage at 80 (a plain skill-up)
        /// and Heavy Wool Bandage at 115 (the skill set).
        class SkillReachedSpells : public ProfessionScenario
        {
        public:
            SkillReachedSpells() : ProfessionScenario("skill-reached-spells", 4421) {}

            void Prepare() override
            {
                Player* p = Stand(CLASS_DEATH_KNIGHT);
                if (!p)
                {
                    Verdict("learned=INVALID(spawn failed)");
                    return;
                }
                p->SetSkill(SKILL_FIRST_AID, 39, 150);
                bool const early = p->HasSpell(3276) || p->HasSpell(3277) || p->HasSpell(3278);
                p->UpdateSkillPro(SKILL_FIRST_AID, 1000, 1);
                bool const linen = p->HasSpell(3276);
                p->SetSkill(SKILL_FIRST_AID, 79, 150);
                bool const before = p->HasSpell(3277);
                p->UpdateSkill(SKILL_FIRST_AID, 1);
                bool const wool = p->HasSpell(3277);
                p->SetSkill(SKILL_FIRST_AID, 115, 150);
                bool const heavy = p->HasSpell(3278);
                Verdict(Judge("learned", !early && linen && !before && wool && heavy, "before 40 " + Num(early) +
                              ", at 40 " + Num(linen) + ", at 79 " + Num(before) + ", at 80 " + Num(wool) + ", at 115 " +
                              Num(heavy)));
            }
        };

        /// 4422: the two primary profession fields follow learning and unlearning at once.
        class ProfessionFields : public ProfessionScenario
        {
        public:
            ProfessionFields() : ProfessionScenario("profession-fields-follow", 4422) {}

            void Prepare() override
            {
                Player* p = Stand();
                if (!p)
                {
                    Verdict("fields=INVALID(spawn failed)");
                    return;
                }
                p->learnSpell(kCooking, false);
                p->learnSpell(kAlchemy, false);
                p->learnSpell(kMining, false);
                std::string const both = Fields(*p);
                Unlearn(*p, SKILL_ALCHEMY);
                std::string const one = Fields(*p);
                p->learnSpell(kTailoring, false);
                std::string const again = Fields(*p);
                Verdict(Judge("fields", both == "171/186" && one == "0/186" && again == "197/186",
                              "learned " + both + ", unlearned " + one + ", learned again " + again));
            }

        private:
            static std::string Fields(Player const& p)
            {
                return Num(p.GetUInt32Value(PLAYER_PROFESSION_SKILL_LINE_1)) + "/" +
                       Num(p.GetUInt32Value(PLAYER_PROFESSION_SKILL_LINE_1 + 1));
            }
        };

        /// 4423: CMSG_UNLEARN_SKILL takes a primary profession only. Cooking and a weapon skill stay; Alchemy goes,
        /// with its recipe, and gives the profession point back.
        class UnlearnPrimaryOnly : public ProfessionScenario
        {
        public:
            UnlearnPrimaryOnly() : ProfessionScenario("unlearn-primary-professions-only", 4423) {}

            void Prepare() override
            {
                Player* p = Stand();
                if (!p)
                {
                    Verdict("kept=INVALID(spawn failed)");
                    return;
                }
                p->learnSpell(kCooking, false);
                p->learnSpell(kAlchemy, false);
                bool const had = p->HasSkill(SKILL_COOKING) && p->HasSkill(kUnarmed) && p->HasSpell(kElixir) &&
                                 p->GetFreePrimaryProfessionPoints() == 1;
                Unlearn(*p, SKILL_COOKING);
                Unlearn(*p, kUnarmed);
                bool const cooking = p->HasSkill(SKILL_COOKING) && p->HasSpell(kCooking);
                bool const unarmed = p->HasSkill(kUnarmed);
                Unlearn(*p, SKILL_ALCHEMY);
                bool const gone = !p->HasSkill(SKILL_ALCHEMY) && !p->HasSpell(kAlchemy) && !p->HasSpell(kElixir);
                uint32 const points = p->GetFreePrimaryProfessionPoints();
                Verdict(Judge("kept", had && cooking && unarmed, "set up " + Num(had) + ", cooking " + Num(cooking) +
                              ", unarmed " + Num(unarmed)) + " | " +
                        Judge("unlearned", gone && points == 2, "alchemy gone " + Num(gone) + ", free points " +
                              Num(points)));
            }
        };

        /// 4424: a craft that gives loot and names no item still gives its skill-up: Abyssal Shatter (69412) and Minor
        /// Inscription Research (61288), each at an orange value.
        class LootCraftSkillUp : public ProfessionScenario
        {
        public:
            LootCraftSkillUp() : ProfessionScenario("loot-craft-skill-up", 4424) {}

            void Prepare() override
            {
                Player* p = Stand();
                if (!p || !Give(*p, 34057, 1) || !Give(*p, 39469, 1) || !Give(*p, 39354, 2))
                {
                    Verdict("shatter=INVALID(spawn or store failed)");
                    return;
                }
                p->SetSkill(SKILL_ENCHANTING, 444, 525);
                p->SetSkill(SKILL_INSCRIPTION, 124, 525);
                p->CastSpell(p, 69412, true);
                p->CastSpell(p, 61288, true);
                m_player = p->GetObjectGuid();
                At(5000, [this]()                           // both take three seconds, triggered or not
                {
                    Player* p = sPlayerRegistry.Find(m_player);
                    if (!p)
                    {
                        Verdict("shatter=INVALID(the player was gone)");
                        return;
                    }
                    uint32 const enchanting = p->GetPureSkillValue(SKILL_ENCHANTING);
                    uint32 const inscription = p->GetPureSkillValue(SKILL_INSCRIPTION);
                    Verdict(Judge("shatter", enchanting == 445, "444 became " + Num(enchanting)) + " | " +
                            Judge("research", inscription == 125, "124 became " + Num(inscription)));
                });
            }

        private:
            static bool Give(Player& p, uint32 entry, uint32 count)
            {
                ItemPosCountVec dest;
                return p.CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, entry, count) == EQUIP_ERR_OK &&
                       p.StoreNewItem(dest, entry, true);
            }

            ObjectGuid m_player;
        };

        /// 4425: a trainer (1215 Alchemy, 1681 Mining, 1103 Tailoring) teaches two primary professions and refuses a
        /// third; unlearning one gives the point back, takes its recipes and lets the third be bought.
        class TrainerProfessionLimit : public ProfessionScenario
        {
        public:
            TrainerProfessionLimit() : ProfessionScenario("trainer-profession-limit", 4425) {}

            void Prepare() override
            {
                Player* p = Stand();
                Creature* alchemy = Trainer(1215);
                Creature* mining = Trainer(1681);
                Creature* tailoring = Trainer(1103);
                if (!p || !alchemy || !mining || !tailoring)
                {
                    Verdict("taught=INVALID(spawn failed)");
                    return;
                }
                SetLevelAsResetDoes(p, 10);                 // a primary profession asks level 5
                p->SetMoney(100000);
                Buy(*p, *alchemy, 2275);
                Buy(*p, *mining, 2581);
                bool const two = p->HasSpell(kAlchemy) && p->HasSpell(kMining) && p->HasSpell(kElixir) &&
                                 !p->GetFreePrimaryProfessionPoints();
                uint32 const money = uint32(p->GetMoney());
                Buy(*p, *tailoring, 3911);
                bool const refused = !p->HasSpell(kTailoring) && uint32(p->GetMoney()) == money;
                Unlearn(*p, SKILL_ALCHEMY);
                bool const back = p->GetFreePrimaryProfessionPoints() == 1 && !p->HasSpell(kElixir) &&
                                  !p->HasSpell(kAlchemy);
                Buy(*p, *tailoring, 3911);
                bool const third = p->HasSpell(kTailoring) && !p->GetFreePrimaryProfessionPoints();
                Verdict(Judge("taught", two, "two bought " + Num(two)) + " | " +
                        Judge("limit", refused, "third refused " + Num(refused)) + " | " +
                        Judge("unlearned", back && third, "point and recipes " + Num(back) + ", then tailoring " +
                              Num(third)));
            }
        };

        /// 4426: a craft always gives a skill-up while its recipe is orange and never once it is grey
        /// (2329, orange below 55, grey from 95).
        class CraftColourSkillUp : public ProfessionScenario
        {
        public:
            CraftColourSkillUp() : ProfessionScenario("craft-colour-skill-up", 4426) {}

            void Prepare() override
            {
                Player* p = Stand();
                if (!p)
                {
                    Verdict("orange=INVALID(spawn failed)");
                    return;
                }
                p->learnSpell(kAlchemy, false);
                uint32 orange = 0, grey = 0;
                for (uint32 i = 0; i < 50; ++i)
                {
                    p->SetSkill(SKILL_ALCHEMY, 54, 150);
                    p->UpdateCraftSkill(kElixir);
                    orange += p->GetPureSkillValue(SKILL_ALCHEMY) > 54 ? 1 : 0;
                    p->SetSkill(SKILL_ALCHEMY, 95, 150);
                    p->UpdateCraftSkill(kElixir);
                    grey += p->GetPureSkillValue(SKILL_ALCHEMY) > 95 ? 1 : 0;
                }
                Verdict(Judge("orange", orange == 50, Num(orange) + " of 50") + " | " +
                        Judge("grey", !grey, Num(grey) + " of 50"));
            }
        };

        /// 4427: First Aid up to Expert asks no character level and Cooking only its first rank (5): a level 1
        /// character buys First Aid to Expert and not Artisan, and Cooking's later ranks at level 5.
        class ProfessionRankLevels : public ProfessionScenario
        {
        public:
            ProfessionRankLevels() : ProfessionScenario("profession-rank-levels", 4427) {}

            void Prepare() override
            {
                Player* p = Stand();
                Creature* medic = Trainer(2326);
                Creature* cook = Trainer(1355);
                if (!p || !medic || !cook || p->getLevel() != 1)
                {
                    Verdict("firstAid=INVALID(spawn failed, or the player is not level 1)");
                    return;
                }
                p->SetMoney(1000000);
                Buy(*p, *medic, 3279);
                p->SetSkill(SKILL_FIRST_AID, 50, 75);
                Buy(*p, *medic, 3280);
                p->SetSkill(SKILL_FIRST_AID, 125, 150);
                Buy(*p, *medic, 54254);
                bool const aid = p->HasSpell(3273) && p->HasSpell(3274) && p->HasSpell(7924);
                p->SetSkill(SKILL_FIRST_AID, 200, 225);
                Buy(*p, *medic, 10847);
                bool const artisan = p->HasSpell(10846);

                Buy(*p, *cook, 2551);
                bool const tooEarly = p->HasSpell(kCooking);
                SetLevelAsResetDoes(p, 5);
                Buy(*p, *cook, 2551);
                p->SetSkill(SKILL_COOKING, 50, 75);
                Buy(*p, *cook, 3412);
                p->SetSkill(SKILL_COOKING, 125, 150);
                Buy(*p, *cook, 54257);
                bool const cooking = p->HasSpell(kCooking) && p->HasSpell(3102) && p->HasSpell(3413);
                Verdict(Judge("firstAid", aid && !artisan, "to Expert at level 1 " + Num(aid) + ", Artisan " +
                              Num(artisan)) + " | " +
                        Judge("cooking", !tooEarly && cooking, "first rank at level 1 " + Num(tooEarly) +
                              ", to Expert at level 5 " + Num(cooking)));
            }
        };
    }

    void RegisterProfessionSkillsScenarios(Runner& r)
    {
        r.Register(new QuestRewardSkill());
        r.Register(new SkillReachedSpells());
        r.Register(new ProfessionFields());
        r.Register(new UnlearnPrimaryOnly());
        r.Register(new LootCraftSkillUp());
        r.Register(new TrainerProfessionLimit());
        r.Register(new CraftColourSkillUp());
        r.Register(new ProfessionRankLevels());
    }
}
