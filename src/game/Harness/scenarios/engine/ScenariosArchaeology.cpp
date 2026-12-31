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
 * @file ScenariosArchaeology.cpp
 * @brief Archaeology: dig sites and projects, surveys, finds, solving, history, achievements and unlearning
 *        (4740 to 4745). The dig site and the places surveyed from are taken from the loaded catalog.
 */

#include "Harness/Scenario.h"
#include "Harness/Harness.h"
#include "data/dbc/DBCStores.h"
#include "data/hooks/GameConfig.h"
#include "data/world/ArchaeologyStore.h"
#include "economy/LootMgr.h"
#include "entities/gameobject/GameObject.h"
#include "entities/item/Item.h"
#include "entities/player/Player.h"
#include "entities/player/PlayerRegistry.h"
#include "entities/player/achievements/AchievementMgr.h"
#include "entities/player/archaeology/PlayerArchaeology.h"
#include "entities/player/inventory/CurrencyMgr.h"
#include "entities/player/inventory/InventoryMgr.h"
#include "maps/Map.h"
#include "session/WorldSession.h"
#include "session/handlers/economy/LootHandlers.h"
#include "session/handlers/entities/ArchaeologyHandlers.h"
#include "session/handlers/spells/SpellHandlers.h"
#include "session/packets/spells/CastTargetsPacket.h"
#include "spells/pipeline/Spell.h"
#include "Opcodes.h"
#include "WorldPacket.h"

#include <cmath>
#include <cstdio>
#include <set>
#include <string>
#include <vector>

namespace Harness
{
    namespace
    {
        const Pt AP = { -3122.6f, -261.3f, 46.0f };

        uint32 const kSurvey = 80451;
        uint32 const kSearchFind = 73979;               ///< opens a find
        uint32 const kMiningPick = 2901;                ///< fills bags, one a slot
        uint32 const kFirstRareAchievement = 4854;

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

        ArchaeologyCatalog const& Catalog()
        {
            return sArchaeologyStore.Catalog();
        }

        /// A point `distance` yards from the spot that lies inside the site's outline.
        bool PointAt(ArchaeologySite const& site, ArchaeologySpot const& spot, float distance, float& x, float& y)
        {
            for (int i = 0; i < 64; ++i)
            {
                float const angle = float(i) * 6.2831853f / 64.0f;
                x = spot.x + distance * std::cos(angle);
                y = spot.y + distance * std::sin(angle);
                if (ArchaeologyRules::InOutline(site.outline, x, y))
                {
                    return true;
                }
            }
            return false;
        }

        /// The first Kalimdor dig site and spot with room for a survey at every distance.
        bool PickSurveySite(uint32& siteId, uint8& spotIndex)
        {
            for (auto const& [id, site] : Catalog().sites)
            {
                if (site.mapId != 1)
                {
                    continue;
                }
                for (uint32 i = 0; i < site.spots.size(); ++i)
                {
                    float x, y;
                    if (ArchaeologyRules::InOutline(site.outline, site.spots[i].x, site.spots[i].y) &&
                        PointAt(site, site.spots[i], 25.0f, x, y) && PointAt(site, site.spots[i], 60.0f, x, y) &&
                        PointAt(site, site.spots[i], 95.0f, x, y))
                    {
                        siteId = id;
                        spotIndex = uint8(i);
                        return true;
                    }
                }
            }
            return false;
        }

        /// Archaeologists, their dig sites, and the casts and packets as a client has them.
        class DigScenario : public Scenario
        {
        public:
            DigScenario(char const* name, int order) : Scenario(name, order) {}
            bool UsesPlayer() const override { return true; }

        protected:
            /// A player of `level` with `skill` in Archaeology. Empty guid on failure.
            ObjectGuid Digger(uint32 level, uint16 skill)
            {
                Player* p = SpawnPlayer(AP.x, AP.y, Ground(AP.x, AP.y, AP.z), 0.0f);
                if (!p)
                {
                    return ObjectGuid();
                }
                StagePlan plan;
                plan.level = level;
                plan.spells.push_back(kSurvey);
                plan.spells.push_back(kSearchFind);
                if (!StagePlayer(*p, plan))
                {
                    return ObjectGuid();
                }
                p->SetSkill(SKILL_ARCHAEOLOGY, skill, 525);
                SessionOf(*p)->SetSocketlessSink(&DigScenario::Heard, this);
                return p->GetObjectGuid();
            }

            static Player* Of(ObjectGuid guid) { return sPlayerRegistry.Find(guid); }

            static ArchaeologyMgr& Mgr(Player& p) { return PlayerArchaeology::MgrOf(p); }

            /// Gives the player one known dig site and `project` for its race, as saved rows would.
            void Hold(Player& p, uint32 siteId, uint8 spot, uint32 project = 0)
            {
                ArchaeologyRows rows;
                rows.sites.push_back({ uint16(siteId), 0, spot });
                if (project)
                {
                    ArchaeologyProject const* data = Catalog().Project(project);
                    rows.projects.push_back({ uint8(data->branch), uint16(project) });
                }
                Mgr(p).Load(Catalog(), rows);
                PlayerArchaeology::WriteFields(p);
            }

            void Move(Player& p, float x, float y, float z)
            {
                Load(x, y);
                GetMap()->PlayerRelocation(&p, x, y, Ground(x, y, z), 0.0f);
            }

            /// CMSG_CAST_SPELL at the player itself or at a game object.
            void Cast(Player& p, uint32 spell, ObjectGuid object = ObjectGuid(), ResearchPayment const* payment = NULL)
            {
                m_spell = spell;
                m_answer = 0;
                SpellCastTargets targets;
                if (object)
                {
                    GameObject* go = p.GetMap()->GetGameObject(object);
                    if (!go)
                    {
                        return;
                    }
                    targets.setGOTarget(go);
                    targets.m_targetMask = TARGET_FLAG_OBJECT;
                }
                WorldPacket packet(CMSG_CAST_SPELL, 64);
                packet << uint8(1) << uint32(spell) << uint32(0) << uint8(payment ? 0x08 : 0);
                WriteCastTargets(packet, targets);
                if (payment)
                {
                    packet << uint32((payment->keystoneCount ? 1 : 0) + (payment->currencyCount ? 1 : 0));
                    if (payment->keystoneCount)
                    {
                        packet << uint8(2) << payment->keystoneItem << payment->keystoneCount;
                    }
                    if (payment->currencyCount)
                    {
                        packet << uint8(1) << payment->currencyId << payment->currencyCount;
                    }
                }
                SpellHandlers::HandleCastSpell(*SessionOf(p), packet);
            }

            /// Takes everything in the open loot window and closes it.
            void TakeLoot(Player& p)
            {
                for (uint8 slot = 0; slot < 3; ++slot)
                {
                    WorldPacket take(CMSG_AUTOSTORE_LOOT_ITEM, 1);
                    take << slot;
                    LootHandlers::HandleAutostoreLootItem(*SessionOf(p), take);
                }
                if (p.GetLootGuid())
                {
                    p.GetSession()->DoLootRelease(p.GetLootGuid());
                }
            }

            static uint32 Fragments(Player& p, uint32 branch)
            {
                return p.GetCurrencyMgr().GetCount(Catalog().Branch(branch)->currency);
            }

            void Done(std::string const& body)
            {
                for (OwnedPlayer const& owned : SpawnedPlayers())
                {
                    if (Player* p = sPlayerRegistry.Find(owned.guid))
                    {
                        SessionOf(*p)->SetSocketlessSink(NULL, NULL);
                    }
                }
                Verdict(body);
            }

            uint32 m_spell = 0;
            uint32 m_answer = 0;                        ///< the last cast failure's result, 0 for none
            uint32 m_historyEntries = 0;
            uint32 m_researchDone = 0;                  ///< SMSG_RESEARCH_COMPLETE packets

        private:
            static void Heard(void* context, WorldPacket const& packet)
            {
                DigScenario* self = static_cast<DigScenario*>(context);
                WorldPacket copy(packet);
                if (packet.GetOpcode() == SMSG_CAST_FAILED)
                {
                    uint8 castCount = 0, result = 0;
                    uint32 spell = 0;
                    copy >> castCount >> spell >> result;
                    if (spell == self->m_spell)
                    {
                        self->m_answer = result;
                    }
                }
                else if (packet.GetOpcode() == SMSG_SETUP_RESEARCH_HISTORY)
                {
                    self->m_historyEntries = copy.ReadBits(22);
                }
                else if (packet.GetOpcode() == SMSG_RESEARCH_COMPLETE)
                {
                    ++self->m_researchDone;
                }
            }
        };

        /// How many sites of the map the character should hold, and whether each held one is one it meets.
        uint32 Expected(uint32 mapId, uint32 skill, uint32 level)
        {
            uint32 count = 0;
            for (auto const& [id, site] : Catalog().sites)
            {
                count += site.mapId == mapId && site.skill <= skill && site.level <= level ? 1 : 0;
            }
            return count < ArchaeologyRules::SITES_PER_CONTINENT ? count : ArchaeologyRules::SITES_PER_CONTINENT;
        }

        bool SitesAsDue(Player& p, uint32 skill, uint32 level, std::string& seen)
        {
            bool ok = true;
            for (uint32 mapId : ArchaeologyRules::CONTINENTS)
            {
                uint32 held = 0;
                for (auto const& [id, state] : PlayerArchaeology::MgrOf(p).Sites())
                {
                    ArchaeologySite const* site = Catalog().Site(id);
                    held += site && site->mapId == mapId ? 1 : 0;
                }
                uint32 const due = Expected(mapId, skill, level);
                seen += Num(held) + "/" + Num(due) + " ";
                ok = ok && held == due;
            }
            return ok;
        }

        /// 4740: learning gives a project to every race and the continents' sites, shown in the fields, and the
        /// saved rows bring the same back. A higher skill and level open the other continents. Unlearning takes all.
        class LearnAndRelog : public DigScenario
        {
        public:
            LearnAndRelog() : DigScenario("arch-learn-relog-unlearn", 4740) {}

            void Prepare() override
            {
                m_who = Digger(20, 1);
                if (!m_who)
                {
                    Done("learn=INVALID(spawn failed)");
                    return;
                }
                At(500, [this]()
                {
                    Player* p = Of(m_who);
                    std::string low;
                    bool const lowOk = SitesAsDue(*p, 1, 20, low);
                    bool const projects = Mgr(*p).Projects().size() == Catalog().branches.size();
                    bool const fields = p->GetUInt16Value(PLAYER_FIELD_RESEARCHING_1, 0) != 0 &&
                                        p->GetUInt16Value(PLAYER_FIELD_RESERACH_SITE_1, 0) != 0;

                    ArchaeologyMgr relog;
                    ArchaeologyChanges const changes = Mgr(*p).TakeChanges();
                    relog.Load(Catalog(), changes.written);
                    bool const same = relog.Sites().size() == Mgr(*p).Sites().size() &&
                                      relog.Projects() == Mgr(*p).Projects();

                    p->SetSkill(SKILL_ARCHAEOLOGY, 450, 525);
                    SetLevelAsResetDoes(p, 85);
                    PlayerArchaeology::Refresh(*p);
                    std::string high;
                    bool const highOk = SitesAsDue(*p, 450, 85, high);

                    p->SetSkill(SKILL_ARCHAEOLOGY, 0, 0);
                    bool const gone = Mgr(*p).Sites().empty() && Mgr(*p).Projects().empty() &&
                                      !p->GetUInt16Value(PLAYER_FIELD_RESEARCHING_1, 0) &&
                                      !p->GetUInt16Value(PLAYER_FIELD_RESERACH_SITE_1, 0);
                    Done(Judge("learned", lowOk && projects && fields, "sites " + low + "projects " + Num(projects) +
                               ", fields " + Num(fields)) + " | " +
                         Judge("relog", same, "same " + Num(same)) + " | " +
                         Judge("opens", highOk, "sites " + high) + " | " +
                         Judge("unlearned", gone, "gone " + Num(gone)));
                });
            }

        private:
            ObjectGuid m_who;
        };

        /// 4741: a survey outside the sites is refused; inside, the tool is red, yellow or green by distance and
        /// faces the find within its cone; near enough the find shows, for its finder alone, who alone can loot it.
        class Surveying : public DigScenario
        {
        public:
            Surveying() : DigScenario("arch-survey", 4741) {}

            void Prepare() override
            {
                m_who = Digger(85, 525);
                m_other = Digger(85, 525);
                if (!m_who || !m_other || !PickSurveySite(m_site, m_spot))
                {
                    Done("survey=INVALID(spawn or site failed)");
                    return;
                }
                At(500, [this]()
                {
                    Hold(*Of(m_who), m_site, m_spot);
                    Cast(*Of(m_who), kSurvey);             // still in Mulgore
                });
                At(1500, [this]()
                {
                    m_outside = m_answer;
                    Stand(95.0f);
                });
                At(6000, [this]() { Look(206590u, m_red); Stand(60.0f); });
                At(11000, [this]() { Look(206589u, m_yellow); Stand(25.0f); });
                At(16000, [this]() { Look(204272u, m_green); Stand(0.0f); });
                At(21000, [this]()
                {
                    Player* p = Of(m_who);
                    Player* other = Of(m_other);
                    Move(*other, p->Where().X(), p->Where().Y(), p->Where().Z());    // beside the find
                    GameObject* find = Mgr(*p).find ? p->GetMap()->GetGameObject(Mgr(*p).find) : NULL;
                    uint32 const due = Catalog().Branch(Catalog().Site(m_site)->branch)->findEntry;
                    bool const shown = find && find->GetEntry() == due;
                    bool const own = find && find->IsVisibleForInState(p, p, false);
                    bool const hidden = find && !find->IsVisibleForInState(other, other, false);
                    if (find)
                    {
                        other->SendLoot(find->GetObjectGuid(), LOOT_CORPSE);
                    }
                    bool const kept = !other->GetLootGuid();
                    Done(Judge("outside", m_outside == SPELL_FAILED_NOT_HERE, "answer " + Num(m_outside)) + " | " +
                         Judge("tools", m_red && m_yellow && m_green,
                               "red " + Num(m_red) + ", yellow " + Num(m_yellow) + ", green " + Num(m_green)) + " | " +
                         Judge("find", shown && own && hidden && kept,
                               "shown " + Num(shown) + ", owner " + Num(own) + ", hidden from another " + Num(hidden) +
                               ", not looted by another " + Num(kept)));
                });
            }

        private:
            void Stand(float distance)
            {
                Player* p = Of(m_who);
                ArchaeologySite const& site = *Catalog().Site(m_site);
                ArchaeologySpot const& spot = site.spots[m_spot];
                float x = spot.x, y = spot.y;
                if (distance > 0.0f)
                {
                    PointAt(site, spot, distance, x, y);
                }
                Move(*p, x, y, spot.z);
                Cast(*p, kSurvey);
            }

            /// Whether the standing tool is of `entry` and faces the find.
            void Look(uint32 entry, bool& ok)
            {
                Player* p = Of(m_who);
                GameObject* tool = Mgr(*p).tool ? p->GetMap()->GetGameObject(Mgr(*p).tool) : NULL;
                if (!tool || tool->GetEntry() != entry)
                {
                    return;
                }
                ArchaeologySpot const& spot = Catalog().Site(m_site)->spots[m_spot];
                float const bearing = std::atan2(spot.y - tool->Where().Y(), spot.x - tool->Where().X());
                float const off = std::remainder(tool->Where().Facing() - bearing, 6.2831853f);
                float const cone = sGameConfig.getConfig(entry == 206590u ? CONFIG_FLOAT_ARCHAEOLOGY_RED_TOOL_CONE
                                                                          : CONFIG_FLOAT_ARCHAEOLOGY_TOOL_CONE);
                ok = std::fabs(off) <= cone * 3.14159265f / 180.0f + 0.01f;
            }

            ObjectGuid m_who, m_other;
            uint32 m_site = 0;
            uint8 m_spot = 0;
            uint32 m_outside = 0;
            bool m_red = false, m_yellow = false, m_green = false;
        };

        /// 4742: three finds give fragments, skill to 50 and none after, and experience; the third ends the site
        /// and another takes its place.
        class Finds : public DigScenario
        {
        public:
            Finds() : DigScenario("arch-finds", 4742) {}

            void Prepare() override
            {
                m_who = Digger(80, 49);
                if (!m_who || !PickSurveySite(m_site, m_spot))
                {
                    Done("finds=INVALID(spawn or site failed)");
                    return;
                }
                At(500, [this]() { Hold(*Of(m_who), m_site, m_spot); });
                uint32 at = 1000;
                for (int i = 0; i < 3; ++i, at += 14000)
                {
                    At(at, [this]() { Survey(); });
                    At(at + 4000, [this]()
                    {
                        Player* p = Of(m_who);
                        m_xpBefore = p->GetUInt32Value(PLAYER_XP);
                        Cast(*p, kSearchFind, Mgr(*p).find);
                    });
                    At(at + 10000, [this]() { Take(); });
                }
                At(at + 1000, [this]()
                {
                    Player* p = Of(m_who);
                    bool const replaced = !Mgr(*p).Sites().count(m_site) && !Mgr(*p).Sites().empty();
                    Done(Judge("fragments", m_taken == 3 && m_fragmentsOk == 3, "taken " + Num(m_taken) +
                               ", with fragments " + Num(m_fragmentsOk)) + " | " +
                         Judge("skill", m_skills == "50 50 50 ", m_skills) + " | " +
                         Judge("experience", m_xpOk == 3, "right " + Num(m_xpOk)) + " | " +
                         Judge("replaced", replaced, "old site gone " + Num(replaced)));
                });
            }

        private:
            void Survey()
            {
                Player* p = Of(m_who);
                auto const itr = Mgr(*p).Sites().find(m_site);
                if (itr == Mgr(*p).Sites().end())
                {
                    return;
                }
                ArchaeologySpot const& spot = Catalog().Site(m_site)->spots[itr->second.spot];
                Move(*p, spot.x, spot.y, spot.z);
                Cast(*p, kSurvey);
            }

            void Take()
            {
                Player* p = Of(m_who);
                uint32 const branch = Catalog().Site(m_site)->branch;
                uint32 const before = Fragments(*p, branch);
                bool const open = p->GetLootGuid() != ObjectGuid();
                TakeLoot(*p);
                uint32 const gained = Fragments(*p, branch) - before;
                m_taken += open ? 1 : 0;
                m_fragmentsOk += gained >= 5 && gained <= 9 ? 1 : 0;
                m_skills += Num(p->GetPureSkillValue(SKILL_ARCHAEOLOGY)) + " ";

                QuestXPLevel const* row = sQuestXPLevelStore.LookupEntry(80);
                uint32 const due = row ? uint32(row->Difficulty[2] * sGameConfig.getConfig(CONFIG_FLOAT_RATE_XP_KILL)) : 0;
                m_xpOk += due && p->GetUInt32Value(PLAYER_XP) - m_xpBefore == due ? 1 : 0;
            }

            ObjectGuid m_who;
            uint32 m_site = 0;
            uint8 m_spot = 0;
            uint32 m_xpBefore = 0, m_taken = 0, m_fragmentsOk = 0, m_xpOk = 0;
            std::string m_skills;
        };

        /// 4743: solving. Too few fragments, a keystone of another race and full bags are refused and nothing is
        /// taken; fragments with a keystone make the artifact, count it in the history and bring the next project.
        class Solving : public DigScenario
        {
        public:
            Solving() : DigScenario("arch-solve", 4743) {}

            void Prepare() override
            {
                m_who = Digger(85, 525);
                for (auto const& [id, project] : Catalog().projects)
                {
                    ArchaeologyBranch const* branch = Catalog().Branch(project.branch);
                    if (!project.rare && project.sockets && project.fragments > 12 && branch->keystoneItem)
                    {
                        m_project = id;
                        break;
                    }
                }
                Player* p = Of(m_who);
                if (!p || !m_project)
                {
                    Done("solve=INVALID(spawn or project failed)");
                    return;
                }
                At(500, [this]()
                {
                    Player* p = Of(m_who);
                    ArchaeologyProject const& project = *Catalog().Project(m_project);
                    ArchaeologyBranch const& branch = *Catalog().Branch(project.branch);
                    uint32 siteId = 0;
                    uint8 spot = 0;
                    PickSurveySite(siteId, spot);
                    Hold(*p, siteId, spot, m_project);
                    Store(*p, branch.keystoneItem);
                    p->ModifyCurrencyCount(branch.currency, int32(project.fragments - 13));
                    Cast(*p, project.spell, ObjectGuid(), Offer(project.fragments - 12, branch.keystoneItem, 1));
                });
                At(1500, [this]()
                {
                    Player* p = Of(m_who);
                    ArchaeologyProject const& project = *Catalog().Project(m_project);
                    ArchaeologyBranch const& branch = *Catalog().Branch(project.branch);
                    m_tooFew = m_answer;
                    p->ModifyCurrencyCount(branch.currency, 1);
                    Cast(*p, project.spell, ObjectGuid(), Offer(project.fragments - 12, branch.keystoneItem + 1, 1));
                });
                At(2500, [this]()
                {
                    Player* p = Of(m_who);
                    ArchaeologyProject const& project = *Catalog().Project(m_project);
                    ArchaeologyBranch const& branch = *Catalog().Branch(project.branch);
                    m_foreign = m_answer;
                    Fill(*p);
                    Cast(*p, project.spell, ObjectGuid(), Offer(project.fragments - 12, branch.keystoneItem, 1));
                });
                At(7000, [this]()                           // past the solve's cast time
                {
                    Player* p = Of(m_who);
                    ArchaeologyProject const& project = *Catalog().Project(m_project);
                    ArchaeologyBranch const& branch = *Catalog().Branch(project.branch);
                    m_full = m_answer;
                    m_kept = Fragments(*p, project.branch) == project.fragments - 12 &&
                             p->GetInventoryMgr().GetItemCount(branch.keystoneItem) == 1 && !m_researchDone;
                    p->DestroyItemCount(kMiningPick, 200, true);
                    Cast(*p, project.spell, ObjectGuid(), Offer(project.fragments - 12, branch.keystoneItem, 1));
                });
                At(12000, [this]()
                {
                    Player* p = Of(m_who);
                    ArchaeologyProject const& project = *Catalog().Project(m_project);
                    ArchaeologyBranch const& branch = *Catalog().Branch(project.branch);
                    SpellEntry const* spell = sSpellStore.LookupEntry(project.spell);
                    SpellEffectEntry const* effect = spell ? spell->GetSpellEffect(EFFECT_INDEX_0) : NULL;
                    uint32 const made = effect ? p->GetInventoryMgr().GetItemCount(effect->EffectItemType) : 0;
                    bool const taken = !Fragments(*p, project.branch) &&
                                       !p->GetInventoryMgr().GetItemCount(branch.keystoneItem);
                    bool const next = Mgr(*p).CurrentProject(project.branch) != 0 &&
                                      Mgr(*p).Solved().count(m_project) == 1;

                    WorldPacket ask(CMSG_REQUEST_RESEARCH_HISTORY, 0);
                    ArchaeologyHandlers::HandleRequestResearchHistory(*SessionOf(*p), ask);

                    Done(Judge("refused", m_tooFew == SPELL_FAILED_CURRENCY_WEIGHT_NOT_ENOUGH &&
                               m_foreign == SPELL_FAILED_CURRENCY_WEIGHT_MISMATCH && m_full && m_kept,
                               "too few " + Num(m_tooFew) + ", other keystone " + Num(m_foreign) + ", full bags " +
                               Num(m_full) + ", kept " + Num(m_kept)) + " | " +
                         Judge("solved", made == 1 && taken && next && m_researchDone == 1,
                               "made " + Num(made) + ", taken " + Num(taken) + ", next " + Num(next) + ", told " +
                               Num(m_researchDone)) + " | " +
                         Judge("history", m_historyEntries == 1, "entries " + Num(m_historyEntries)));
                });
            }

        private:
            ResearchPayment const* Offer(uint32 fragments, uint32 keystone, uint32 keystones)
            {
                m_offer.currencyId = Catalog().Branch(Catalog().Project(m_project)->branch)->currency;
                m_offer.currencyCount = fragments;
                m_offer.keystoneItem = keystone;
                m_offer.keystoneCount = keystones;
                return &m_offer;
            }

            static bool Store(Player& p, uint32 item)
            {
                ItemPosCountVec dest;
                return p.CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, item, 1) == EQUIP_ERR_OK &&
                       p.StoreNewItem(dest, item, true);
            }

            static void Fill(Player& p)
            {
                for (int i = 0; i < 200 && Store(p, kMiningPick); ++i)
                {
                }
            }

            ObjectGuid m_who;
            uint32 m_project = 0;
            ResearchPayment m_offer;
            uint32 m_tooFew = 0, m_foreign = 0, m_full = 0;
            bool m_kept = false;
        };

        /// 4744: the first rare artifact solved earns its achievement; a race's bonus raises a find's fragments.
        class RareAndBonus : public DigScenario
        {
        public:
            RareAndBonus() : DigScenario("arch-rare-achievement-bonus", 4744) {}

            void Prepare() override
            {
                m_who = Digger(85, 525);
                for (auto const& [id, project] : Catalog().projects)
                {
                    if (project.rare && project.fragments && project.fragments <= 200)
                    {
                        m_project = id;
                        break;
                    }
                }
                Player* p = Of(m_who);
                if (!p || !m_project)
                {
                    Done("rare=INVALID(spawn or project failed)");
                    return;
                }
                At(500, [this]()
                {
                    Player* p = Of(m_who);
                    ArchaeologyProject const& project = *Catalog().Project(m_project);
                    uint32 siteId = 0;
                    uint8 spot = 0;
                    PickSurveySite(siteId, spot);
                    Hold(*p, siteId, spot, m_project);
                    p->ModifyCurrencyCount(Catalog().Branch(project.branch)->currency, int32(project.fragments));
                    m_payment.currencyId = Catalog().Branch(project.branch)->currency;
                    m_payment.currencyCount = project.fragments;
                    Cast(*p, project.spell, ObjectGuid(), &m_payment);
                });
                At(8000, [this]()
                {
                    Player* p = Of(m_who);
                    bool const earned = p->GetAchievementMgr().HasAchievement(kFirstRareAchievement);
                    bool const again = Mgr(*p).CurrentProject(Catalog().Project(m_project)->branch) == m_project;

                    Loot loot(p);
                    loot.items.push_back(LootItem(385, 1, 20));
                    loot.items.back().currency = true;
                    p->learnSpell(92682, false);
                    PlayerArchaeology::BoostFind(*p, loot);
                    Done(Judge("rare", earned && !again, "earned " + Num(earned) + ", offered again " + Num(again)) +
                         " | " + Judge("bonus", loot.items[0].count == 23, "20 became " + Num(loot.items[0].count)));
                });
            }

        private:
            ObjectGuid m_who;
            uint32 m_project = 0;
            ResearchPayment m_payment;
        };

        /// 4745: a solve's skill opens the continent it reaches: from 298 a common artifact brings 303 and with it
        /// the dig sites of Outland, which ask 300.
        class SolveOpensContinent : public DigScenario
        {
        public:
            SolveOpensContinent() : DigScenario("arch-solve-opens-a-continent", 4745) {}

            void Prepare() override
            {
                m_who = Digger(80, 298);
                for (auto const& [id, project] : Catalog().projects)
                {
                    if (!project.rare && project.fragments && project.fragments <= 200)
                    {
                        m_project = id;
                        break;
                    }
                }
                Player* p = Of(m_who);
                if (!p || !m_project)
                {
                    Done("opens=INVALID(spawn or project failed)");
                    return;
                }
                At(500, [this]()
                {
                    Player* p = Of(m_who);
                    ArchaeologyProject const& project = *Catalog().Project(m_project);
                    uint32 siteId = 0;
                    uint8 spot = 0;
                    PickSurveySite(siteId, spot);
                    Hold(*p, siteId, spot, m_project);
                    m_payment.currencyId = Catalog().Branch(project.branch)->currency;
                    m_payment.currencyCount = project.fragments;
                    p->ModifyCurrencyCount(m_payment.currencyId, int32(project.fragments));
                    Cast(*p, project.spell, ObjectGuid(), &m_payment);
                });
                At(8000, [this]()
                {
                    Player* p = Of(m_who);
                    uint32 const skill = p->GetPureSkillValue(SKILL_ARCHAEOLOGY);
                    uint32 const outland = Expected(530, skill, 80);
                    std::string seen;
                    bool const due = SitesAsDue(*p, skill, 80, seen);
                    Done(Judge("opens", skill == 303 && outland && due, "skill " + Num(skill) + ", sites " + seen));
                });
            }

        private:
            ObjectGuid m_who;
            uint32 m_project = 0;
            ResearchPayment m_payment;
        };
    }

    void RegisterArchaeologyScenarios(Runner& r)
    {
        r.Register(new LearnAndRelog());
        r.Register(new Surveying());
        r.Register(new Finds());
        r.Register(new Solving());
        r.Register(new RareAndBonus());
        r.Register(new SolveOpensContinent());
    }
}
