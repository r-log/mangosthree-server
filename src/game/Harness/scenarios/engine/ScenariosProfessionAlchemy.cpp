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
 * @file ScenariosProfessionAlchemy.cpp
 * @brief Alchemy: the masteries' extra items, transmutes, recipes found while brewing and the mastery quests
 * (4540 to 4549). A craft that is repeated to make a chance certain is cast at once and free.
 */

#include "Harness/Scenario.h"
#include "Harness/Harness.h"
#include "data/dbc/DBCStores.h"
#include "data/world/ObjectMgr.h"
#include "data/world/QuestDef.h"
#include "entities/creature/Creature.h"
#include "entities/player/Player.h"
#include "persistence/characters/quests/QuestStatusRepository.h"
#include "entities/player/PlayerRegistry.h"
#include "entities/player/inventory/InventoryMgr.h"
#include "entities/player/quests/QuestStatusMgr.h"
#include "session/OpcodeTable.h"
#include "session/WorldSession.h"
#include "session/handlers/entities/QuestHandlers.h"
#include "session/handlers/entities/SkillHandlers.h"
#include "session/handlers/spells/SpellHandlers.h"
#include "session/packets/spells/CastTargetsPacket.h"
#include "spells/pipeline/Spell.h"
#include "Opcodes.h"
#include "WorldPacket.h"

#include <string>
#include <vector>

namespace Harness
{
    namespace
    {
        const Pt AP = { -3122.6f, -261.3f, 46.0f };

        uint32 const kTransmutationMaster = 28672;
        uint32 const kPotionMaster = 28675;
        uint32 const kElixirMaster = 28677;
        uint32 const kStone = 9149;                         ///< Philosopher's Stone, the tool of a transmute
        uint32 const kVolatileLife = 52329;
        uint32 const kRandomElement = 54464;                ///< stands for the loot of Transmute: Living Elements
        uint32 const kElements[] = { 52325, 52326, 52327, 52328 };  ///< Volatile Fire, Water, Earth, Air

        std::string Num(uint32 v) { return std::to_string(v); }

        std::string Judge(char const* name, bool ok, std::string const& seen)
        {
            return std::string(name) + (ok ? "=OK(" : "=BUG(") + seen + ")";
        }

        class AlchemyScenario : public Scenario
        {
        public:
            AlchemyScenario(char const* name, int order) : Scenario(name, order) {}
            bool UsesPlayer() const override { return true; }

        protected:
            /// A level 85 player `off` yards along x with Alchemy at `skill`, or without Alchemy at 0.
            Player* Stand(uint32 skill, float off = 0.0f)
            {
                Player* p = SpawnPlayer(AP.x + off, AP.y, Ground(AP.x + off, AP.y, AP.z), 0.0f);
                if (!p)
                {
                    return NULL;
                }
                StagePlan plan;
                plan.level = 85;
                if (!StagePlayer(*p, plan))
                {
                    return NULL;
                }
                if (skill)
                {
                    p->SetSkill(SKILL_ALCHEMY, uint16(skill), 525);
                }
                return p;
            }

            static bool Give(Player& p, uint32 entry, uint32 count)
            {
                ItemPosCountVec dest;
                return p.CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, entry, count) == EQUIP_ERR_OK &&
                       p.StoreNewItem(dest, entry, true);
            }

            static uint32 Held(Player& p, uint32 entry) { return p.GetInventoryMgr().GetItemCount(entry); }

            /// How many of `entry` the player holds, none of them afterwards.
            static uint32 Take(Player& p, uint32 entry)
            {
                uint32 const held = Held(p, entry);
                if (held)
                {
                    p.DestroyItemCount(entry, held, true);
                }
                return held;
            }

            /// The spell cast on himself at once, without reagents: a craft has a cast time, a triggered one too. The
            /// transmutes share a day's cooldown, so it is cleared first; a cast that is refused all the same is counted.
            void Craft(Player& p, uint32 recipe)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(recipe);
                if (!info)
                {
                    ++m_refused;
                    return;
                }
                p.RemoveAllSpellCooldown();
                Spell* spell = new Spell(&p, info, true);
                spell->m_freeAndInstant = true;
                SpellCastTargets targets;
                targets.setUnitTarget(&p);
                m_refused += spell->SpellStart(&targets) == SPELL_CAST_OK ? 0 : 1;
            }

            /// How many of `casts` crafts of `recipe` gave more than the `base` of `item` the recipe makes.
            uint32 Extras(Player& p, uint32 recipe, uint32 item, uint32 base, uint32 casts)
            {
                uint32 extras = 0;
                for (uint32 i = 0; i < casts; ++i)
                {
                    Craft(p, recipe);
                    extras += Take(p, item) > base ? 1 : 0;
                }
                return extras;
            }

            /// The verdict of a scenario that crafts: a refused cast makes it invalid, so that it cannot pass for a craft
            /// that gave nothing.
            void Judged(std::string const& body)
            {
                Verdict(m_refused ? "cast=INVALID(" + Num(m_refused) + " casts refused)" : body);
            }

            /// The client's CMSG_CAST_SPELL, the caster his own target.
            static void Cast(Player& p, uint32 spell)
            {
                WorldPacket packet(CMSG_CAST_SPELL, 64);
                packet << uint8(1) << uint32(spell) << uint32(0) << uint8(0);
                SpellCastTargets targets;
                targets.setUnitTarget(&p);
                WriteCastTargets(packet, targets);
                SpellHandlers::HandleCastSpell(*SessionOf(p), packet);
            }

        private:
            uint32 m_refused = 0;                           ///< crafts the server refused
        };

        /// 4540: over 400 casts a Transmutation Master gets more than the recipe makes of Truegold, an Inferno Ruby,
        /// Pyrium Bars (3 a cast) and a Shadowspirit Diamond (2 a cast); an alchemist without the mastery never.
        class TransmuteMasterExtra : public AlchemyScenario
        {
        public:
            TransmuteMasterExtra() : AlchemyScenario("transmute-master-extra", 4540) {}

            void Prepare() override
            {
                Player* master = Stand(525);
                Player* plain = Stand(525, 2.0f);
                if (!master || !plain)
                {
                    Verdict("truegold=INVALID(spawn failed)");
                    return;
                }
                master->learnSpell(kTransmutationMaster, false);
                struct Transmute { char const* name; uint32 recipe, item, base; };
                Transmute const list[] =
                {
                    { "truegold", 80243, 58480, 1 }, { "ruby", 80245, 52190, 1 },
                    { "pyrium", 80244, 51950, 3 }, { "diamond", 80237, 52303, 2 },
                };
                std::string body;
                for (Transmute const& t : list)
                {
                    uint32 const with = Extras(*master, t.recipe, t.item, t.base, 400);
                    uint32 const without = Extras(*plain, t.recipe, t.item, t.base, 100);
                    body += (body.empty() ? "" : " | ") +
                            Judge(t.name, with > 0 && !without, "master " + Num(with) + " of 400, plain " + Num(without));
                }
                Judged(body);
            }
        };

        /// 4541: Transmute: Living Elements gives volatiles and nothing of the item that stands for them, and a
        /// Transmutation Master gets 4 to 8 more of a random one.
        class LivingElements : public AlchemyScenario
        {
        public:
            LivingElements() : AlchemyScenario("transmute-living-elements", 4541) {}

            void Prepare() override
            {
                Player* master = Stand(525);
                Player* plain = Stand(525, 2.0f);
                if (!master || !plain)
                {
                    Verdict("volatiles=INVALID(spawn failed)");
                    return;
                }
                master->learnSpell(kTransmutationMaster, false);
                uint32 left = 0, fewest = 1000, most = 0, plainMost = 0;
                for (uint32 i = 0; i < 300; ++i)
                {
                    Craft(*master, 78866);
                    left += Take(*master, kRandomElement);
                    uint32 const made = Volatiles(*master);
                    fewest = made < fewest ? made : fewest;
                    most = made > most ? made : most;
                }
                for (uint32 i = 0; i < 100; ++i)
                {
                    Craft(*plain, 78866);
                    left += Take(*plain, kRandomElement);
                    uint32 const made = Volatiles(*plain);
                    plainMost = made > plainMost ? made : plainMost;
                }
                Judged(Judge("standIn", !left, Num(left) + " of the random element kept") + " | " +
                       Judge("plain", plainMost >= 14 && plainMost <= 16, "most " + Num(plainMost)) + " | " +
                       Judge("extra", fewest >= 18 && most <= 24, "master from " + Num(fewest) + " to " + Num(most)));
            }

        private:
            static uint32 Volatiles(Player& p)
            {
                uint32 made = 0;
                for (uint32 element : kElements)
                {
                    made += Take(p, element);
                }
                return made;
            }
        };

        /// 4542: a Transmutation Master's own casts with the stone and the reagents: Truegold from Pyrium Bars and
        /// volatiles, and by a second alchemist Living Elements from Volatile Life. Judged after the cast time.
        class TransmuteByCast : public AlchemyScenario
        {
        public:
            TransmuteByCast() : AlchemyScenario("transmute-by-cast", 4542) {}

            void Prepare() override
            {
                Player* gold = Stand(525);
                Player* elements = Stand(525, 2.0f);
                if (!gold || !elements || !Give(*gold, kStone, 1) || !Give(*gold, 51950, 3) || !Give(*gold, 52325, 10) ||
                    !Give(*gold, 52326, 10) || !Give(*gold, 52328, 10) || !Give(*elements, kStone, 1) ||
                    !Give(*elements, kVolatileLife, 15))
                {
                    Verdict("truegold=INVALID(spawn or store failed)");
                    return;
                }
                gold->learnSpell(80243, false);
                elements->learnSpell(78866, false);
                Cast(*gold, 80243);
                Cast(*elements, 78866);
                m_gold = gold->GetObjectGuid();
                m_elements = elements->GetObjectGuid();
                At(15000, [this]() { Look(); });
            }

        private:
            void Look()
            {
                Player* gold = sPlayerRegistry.Find(m_gold);
                Player* elements = sPlayerRegistry.Find(m_elements);
                if (!gold || !elements)
                {
                    Verdict("truegold=INVALID(a player was gone)");
                    return;
                }
                uint32 volatiles = 0;
                for (uint32 element : kElements)
                {
                    volatiles += Held(*elements, element);
                }
                uint32 const bars = Held(*gold, 51950);
                uint32 const stand = Held(*elements, kRandomElement);
                Verdict(Judge("truegold", Held(*gold, 58480) >= 1 && !bars, "made " + Num(Held(*gold, 58480)) +
                              ", bars left " + Num(bars)) + " | " +
                        Judge("elements", volatiles >= 14 && volatiles <= 16 && !stand && !Held(*elements, kVolatileLife),
                              "volatiles " + Num(volatiles) + ", random element " + Num(stand)));
            }

            ObjectGuid m_gold;
            ObjectGuid m_elements;
        };

        /// 4543: the potions and the elixir of before Cataclysm that gave no extra: over 300 casts each the Potion
        /// Master gets more of five potions, and the Elixir Master more of Elixir of Minor Accuracy.
        class OldBrewExtras : public AlchemyScenario
        {
        public:
            OldBrewExtras() : AlchemyScenario("mastery-older-brews", 4543) {}

            void Prepare() override
            {
                Player* potions = Stand(525);
                Player* elixirs = Stand(525, 2.0f);
                if (!potions || !elixirs)
                {
                    Verdict("healing=INVALID(spawn failed)");
                    return;
                }
                potions->learnSpell(kPotionMaster, false);
                elixirs->learnSpell(kElixirMaster, false);
                struct Brew { char const* name; uint32 recipe, item; };
                Brew const list[] =
                {
                    { "minorHealing", 2330, 118 }, { "superiorMana", 17553, 13443 }, { "majorHealing", 17556, 13446 },
                    { "superHealing", 28551, 22829 }, { "holyProtection", 17579, 13460 },
                };
                std::string body;
                for (Brew const& b : list)
                {
                    uint32 const extras = Extras(*potions, b.recipe, b.item, 1, 300);
                    body += (body.empty() ? "" : " | ") + Judge(b.name, extras > 0, Num(extras) + " of 300");
                }
                uint32 const accuracy = Extras(*elixirs, 63732, 45621, 1, 300);
                Judged(body + " | " + Judge("accuracy", accuracy > 0, Num(accuracy) + " of 300"));
            }
        };

        /// 4544: a Cataclysm brew does not teach Northrend Alchemy Research, which a trainer teaches.
        class NoResearchByBrewing : public AlchemyScenario
        {
        public:
            NoResearchByBrewing() : AlchemyScenario("discovery-no-research-by-brewing", 4544) {}

            void Prepare() override
            {
                Player* p = Stand(525);
                if (!p)
                {
                    Verdict("research=INVALID(spawn failed)");
                    return;
                }
                for (uint32 i = 0; i < 20; ++i)
                {
                    Craft(*p, 80496);                       // Golemblood Potion
                    Take(*p, 58146);
                }
                bool const learned = p->HasSpell(60893);
                Judged(Judge("research", !learned, learned ? "learned by brewing" : "not learned"));
            }
        };

        /// 4545: recipes found by brewing and by research: Northrend Alchemy Research teaches one, and Transmute:
        /// Titanium teaches an Eternal transmute within 40 casts.
        class Discoveries : public AlchemyScenario
        {
        public:
            Discoveries() : AlchemyScenario("discovery-research-and-titanium", 4545) {}

            void Prepare() override
            {
                Player* research = Stand(450);
                Player* titanium = Stand(450, 2.0f);
                if (!research || !titanium)
                {
                    Verdict("research=INVALID(spawn failed)");
                    return;
                }
                std::vector<uint32> const found = { 53895, 53904, 54020, 54220, 54221, 54222, 56519, 60354, 60355,
                                                    60356, 60357, 60365, 60366, 62410 };
                std::vector<uint32> const eternal = { 53771, 53773, 53774, 53775, 53776, 53777, 53779, 53780, 53781,
                                                      53782, 53783, 53784 };
                Craft(*research, 60893);
                uint32 const taught = Known(*research, found);
                for (uint32 i = 0; i < 40; ++i)
                {
                    Craft(*titanium, 60350);
                    Take(*titanium, 41163);
                }
                uint32 const eternals = Known(*titanium, eternal);
                Judged(Judge("research", taught == 1, Num(taught) + " recipes from one research") + " | " +
                       Judge("titanium", eternals > 0, Num(eternals) + " Eternal transmutes found"));
            }

        private:
            static uint32 Known(Player const& p, std::vector<uint32> const& spells)
            {
                uint32 known = 0;
                for (uint32 spell : spells)
                {
                    known += p.HasSpell(spell) ? 1 : 0;
                }
                return known;
            }
        };

        /// 4549: in Mount Hyjal Living Elements gives Volatile Fire and in Uldum Volatile Air, in Mulgore one of any
        /// element; a master's extra is random also in Hyjal.
        class LivingElementsByZone : public AlchemyScenario
        {
        public:
            LivingElementsByZone() : AlchemyScenario("living-elements-by-zone", 4549) {}

            void Prepare() override
            {
                Player* hyjal = StandAt(5580.16f, -3608.15f, 1570.6f);      // Nordrassil
                Player* uldum = StandAt(-9448.21f, -962.08f, 111.01f);      // Ramkahen
                Player* away = Stand(525);
                Player* master = StandAt(5578.16f, -3608.15f, 1570.6f);
                if (!hyjal || !uldum || !away || !master)
                {
                    Verdict("hyjal=INVALID(spawn failed)");
                    return;
                }
                master->learnSpell(kTransmutationMaster, false);
                uint32 fire[4] = {}, air[4] = {}, any[4] = {}, bonus[4] = {};
                for (uint32 i = 0; i < 100; ++i)
                {
                    Cast78866(*hyjal, fire);
                    Cast78866(*uldum, air);
                    Cast78866(*away, any);
                    Cast78866(*master, bonus);
                }
                uint32 const kinds = (any[0] ? 1 : 0) + (any[1] ? 1 : 0) + (any[2] ? 1 : 0) + (any[3] ? 1 : 0);
                Judged(Judge("hyjal", fire[0] && !fire[1] && !fire[2] && !fire[3], Kinds(fire)) + " | " +
                       Judge("uldum", air[3] && !air[0] && !air[1] && !air[2], Kinds(air)) + " | " +
                       Judge("elsewhere", kinds >= 3, Kinds(any)) + " | " +
                       Judge("masterExtra", bonus[0] >= 1400 && bonus[1] && bonus[3], Kinds(bonus)));
            }

        private:
            Player* StandAt(float x, float y, float z)
            {
                Player* p = SpawnPlayer(x, y, z, 0.0f);
                StagePlan plan;
                plan.level = 85;
                if (!p || !StagePlayer(*p, plan))
                {
                    return NULL;
                }
                p->SetSkill(SKILL_ALCHEMY, 525, 525);
                return p;
            }

            /// One transmute; `made` counts Volatile Fire, Water, Air and Earth.
            void Cast78866(Player& p, uint32 (&made)[4])
            {
                Craft(p, 78866);
                for (uint32 i = 0; i < 4; ++i)
                {
                    made[i] += Take(p, kElements[i]);
                }
            }

            /// Fire, Water, Earth and Air, in the order of the counts.
            static std::string Kinds(uint32 const (&made)[4])
            {
                return "fire " + Num(made[0]) + ", water " + Num(made[1]) + ", earth " + Num(made[2]) + ", air " +
                       Num(made[3]);
            }
        };

        /// What the mastery quests' scenarios share: the three quests and an alchemy trainer's packets.
        class MasteryScenario : public AlchemyScenario
        {
        public:
            MasteryScenario(char const* name, int order) : AlchemyScenario(name, order) {}

        protected:
            static bool Offered(Player& p, uint32 quest)
            {
                Quest const* info = sObjectMgr.GetQuestTemplate(quest);
                return info && p.CanTakeQuest(info, false);
            }

            static void Reward(Player& p, uint32 quest)
            {
                if (Quest const* info = sObjectMgr.GetQuestTemplate(quest))
                {
                    p.RewardQuest(info, 0, &p, false);
                }
            }

            /// CMSG_UNLEARN_SPECIALIZATION; 3 is Potion Master in the client's table.
            static void Forget(Player& p, uint32 index)
            {
                WorldPacket data(CMSG_UNLEARN_SPECIALIZATION, 4);
                data << uint32(index);
                SkillHandlers::HandleUnlearnSpecialization(*SessionOf(p), data);
            }
        };

        /// 4546: the three mastery quests ask for Alchemy 475.
        class MasteryQuestsNeedAlchemy : public MasteryScenario
        {
        public:
            MasteryQuestsNeedAlchemy() : MasteryScenario("mastery-quests-need-alchemy", 4546) {}

            void Prepare() override
            {
                Player* none = Stand(0);
                Player* low = Stand(474, 2.0f);
                Player* able = Stand(475, 4.0f);
                if (!none || !low || !able)
                {
                    Verdict("without=INVALID(spawn failed)");
                    return;
                }
                uint32 refused = 0, offered = 0;
                for (uint32 quest : { 29067u, 29481u, 29482u })
                {
                    refused += (Offered(*none, quest) ? 0 : 1) + (Offered(*low, quest) ? 0 : 1);
                    offered += Offered(*able, quest) ? 1 : 0;
                }
                Verdict(Judge("without", refused == 6, Num(refused) + " of 6 refused") + " | " +
                        Judge("with", offered == 3, Num(offered) + " of 3 offered at 475"));
            }
        };

        /// 4547: one mastery at a time. The Elixir quest, accepted from the trainer and completed, cannot be turned in
        /// by one who meanwhile became Potion Master, and the other two quests are not offered to him; after unlearning
        /// the mastery they are, the turn-in works and he is Elixir Master.
        class OneMasteryAtATime : public MasteryScenario
        {
        public:
            OneMasteryAtATime() : MasteryScenario("mastery-one-at-a-time", 4547) {}

            void Prepare() override
            {
                Player* p = Stand(475);
                Creature* trainer = Spawn(5499, AP.x + 2.0f, AP.y, Ground(AP.x + 2.0f, AP.y, AP.z), 3.14f);
                if (!p || !trainer)
                {
                    Verdict("held=INVALID(spawn failed)");
                    return;
                }
                m_player = p->GetObjectGuid();
                WorldPacket accept(CMSG_QUESTGIVER_ACCEPT_QUEST, 16);
                accept << trainer->GetObjectGuid() << uint32(29481) << uint32(0);
                QuestHandlers::HandleQuestgiverAcceptQuest(*SessionOf(*p), accept);
                for (uint32 flask : { 58085u, 58086u, 58087u, 58088u })
                {
                    Give(*p, flask, 2);
                }
                Reward(*p, 29067);                          // Potion Master
                At(8000, [this]() { Held(); });
                At(16000, [this]() { Changed(); });
            }

        private:
            void Held()
            {
                Player* p = sPlayerRegistry.Find(m_player);
                if (!p)
                {
                    Verdict("held=INVALID(the player was gone)");
                    return;
                }
                Quest const* elixir = sObjectMgr.GetQuestTemplate(29481);
                if (!elixir)
                {
                    Verdict("held=INVALID(quest 29481 is missing)");
                    return;
                }
                bool const master = p->HasSpell(kPotionMaster);
                bool const complete = p->GetQuestStatusMgr().GetQuestStatus(29481) == QUEST_STATUS_COMPLETE;
                bool const none = !Offered(*p, 29067) && !Offered(*p, 29482);
                bool const turnIn = p->CanRewardQuest(elixir, false);
                m_body = Judge("held", master && complete && none && !turnIn, "master " + Num(master) +
                               ", accepted and complete " + Num(complete) + ", none offered " + Num(none) +
                               ", turn-in " + Num(turnIn));
                Forget(*p, 3);
                bool const again = !p->HasSpell(kPotionMaster) && Offered(*p, 29067) && Offered(*p, 29482) &&
                                   p->CanRewardQuest(elixir, false);
                m_body += " | " + Judge("again", again, "offered and turn-in after unlearning " + Num(again));
                Reward(*p, 29481);
            }

            void Changed()
            {
                Player* p = sPlayerRegistry.Find(m_player);
                if (!p)
                {
                    Verdict("held=INVALID(the player was gone)");
                    return;
                }
                bool const changed = p->HasSpell(kElixirMaster) && !p->HasSpell(kPotionMaster);
                Verdict(m_body + " | " + Judge("changed", changed, "Elixir Master " + Num(p->HasSpell(kElixirMaster))));
            }

            ObjectGuid m_player;
            std::string m_body;
        };

        /// 4548: an unlearned mastery stays unlearned when the rewarded quests' spells are restored (at every login),
        /// and unlearning Alchemy takes the mastery with it.
        class MasteryStaysUnlearned : public MasteryScenario
        {
        public:
            MasteryStaysUnlearned() : MasteryScenario("mastery-stays-unlearned", 4548) {}

            void Prepare() override
            {
                Player* one = Stand(475);
                Player* all = Stand(475, 2.0f);
                if (!one || !all)
                {
                    Verdict("alone=INVALID(spawn failed)");
                    return;
                }
                m_one = one->GetObjectGuid();
                m_all = all->GetObjectGuid();
                Reward(*one, 29067);
                Reward(*all, 29067);
                At(8000, [this]() { Look(); });
            }

        private:
            void Look()
            {
                Player* one = sPlayerRegistry.Find(m_one);
                Player* all = sPlayerRegistry.Find(m_all);
                if (!one || !all || !one->HasSpell(kPotionMaster) || !all->HasSpell(kPotionMaster))
                {
                    Verdict("alone=INVALID(a player was gone, or the reward taught nothing)");
                    return;
                }
                Forget(*one, 3);
                bool const kept = one->HasSkill(SKILL_ALCHEMY);
                one->learnQuestRewardedSpells();
                bool const alone = kept && !one->HasSpell(kPotionMaster);

                WorldPacket data(CMSG_UNLEARN_SKILL, 4);
                data << uint32(SKILL_ALCHEMY);
                SkillHandlers::HandleUnlearnSkill(*SessionOf(*all), data);
                bool const gone = !all->HasSpell(kPotionMaster);
                all->learnQuestRewardedSpells();
                bool const stays = gone && !all->HasSpell(kPotionMaster);
                Verdict(Judge("alone", alone, "skill kept " + Num(kept) + ", mastery back " +
                              Num(one->HasSpell(kPotionMaster))) + " | " +
                        Judge("withSkill", stays, "gone " + Num(gone) + ", mastery back " +
                              Num(all->HasSpell(kPotionMaster))));
            }

            ObjectGuid m_one;
            ObjectGuid m_all;
        };

        /// 4550: a mastery quest turned in while it could be done once is saved as complete and rewarded. At login it
        /// takes no place in the quest log of one who holds the mastery.
        class MasteryQuestLeavesTheLog : public MasteryScenario
        {
        public:
            MasteryQuestLeavesTheLog() : MasteryScenario("mastery-quest-done-before-leaves-the-log", 4550) {}

            void Prepare() override
            {
                Player* p = Stand(475);
                if (!p)
                {
                    Verdict("log=INVALID(spawn failed)");
                    return;
                }
                p->learnSpell(kPotionMaster, false);
                QuestStatusRow row;
                row.quest = 29067;
                row.status = QUEST_STATUS_COMPLETE;
                row.rewarded = 1;
                p->_LoadQuestStatus({ row });
                uint16 const slot = p->FindQuestSlot(29067);
                Verdict(Judge("log", slot >= MAX_QUEST_LOG_SIZE, "slot " + Num(slot)));
            }
        };
    }

    void RegisterProfessionAlchemyScenarios(Runner& r)
    {
        r.Register(new TransmuteMasterExtra());
        r.Register(new LivingElements());
        r.Register(new TransmuteByCast());
        r.Register(new OldBrewExtras());
        r.Register(new NoResearchByBrewing());
        r.Register(new Discoveries());
        r.Register(new MasteryQuestsNeedAlchemy());
        r.Register(new OneMasteryAtATime());
        r.Register(new MasteryStaysUnlearned());
        r.Register(new MasteryQuestLeavesTheLog());
        r.Register(new LivingElementsByZone());
    }
}
