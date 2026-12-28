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
#include "Harness/ForcedSeams.h"
#include "entities/creature/Creature.h"
#include "entities/creature/Pet.h"
#include "maps/grid/GridNotifiersImpl.h"
#include "entities/item/Item.h"
#include "data/dbc/DBCStores.h"
#include "spells/pipeline/Spell.h"
#include "entities/player/Player.h"
#include "entities/player/inventory/InventoryMgr.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCasting.h"
#include "entities/unit/UnitCombat.h"
#include "spells/auras/SpellAuras.h"
#include "data/world/ObjectMgr.h"
#include "data/world/GameEventMgr.h"
#include "app/GameEventScheduler.h"
#include "entities/player/PlayerRegistry.h"

#include <cstdio>
#include <string>

// Items, trades and general spells (orders 3640-3669). Every one declares a player.
namespace Harness
{
    namespace
    {
        const Pt IP = { -3122.6f, -261.3f, 46.0f };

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

        class ItemScenario : public Scenario
        {
        public:
            ItemScenario(char const* name, int order) : Scenario(name, order) {}
            bool UsesPlayer() const override { return true; }

        protected:
            Player* Stand(uint8 classId = CLASS_WARRIOR, float offset = 0.0f)
            {
                return SpawnPlayer(IP.x + offset, IP.y, Ground(IP.x + offset, IP.y, IP.z), 0.0f, classId);
            }
        };

        /// 3640: an alchemist's mastery on Cataclysm recipes: over 300 casts a Potion Master gets extra potions, and an
        /// Elixir Master extra elixirs and flasks, but no extra potion.
        class AlchemyMasteries : public ItemScenario
        {
        public:
            AlchemyMasteries() : ItemScenario("alchemy-cataclysm-masteries", 3640) {}

            void Prepare() override
            {
                Player* potions = Stand(CLASS_WARRIOR);
                Player* elixirs = Stand(CLASS_WARRIOR, 2.0f);
                if (!potions || !elixirs)
                {
                    Verdict("potion=INVALID(spawn failed)");
                    return;
                }
                potions->learnSpell(28675, false);              // Potion Master
                elixirs->learnSpell(28677, false);              // Elixir Master
                const uint32 potion = Extras(potions, 80496, 58146);
                const uint32 wrongMaster = Extras(elixirs, 80496, 58146);
                const uint32 elixir = Extras(elixirs, 80497, 58148);
                const uint32 flask = Extras(elixirs, 80719, 58085);
                Verdict(Judge("potion", potion > 0, "crafts with extras " + Num(potion) + " of 300") + " | " +
                        Judge("elixirMasterPotion", wrongMaster == 0, "crafts with extras " + Num(wrongMaster)) + " | " +
                        Judge("elixir", elixir > 0, "crafts with extras " + Num(elixir) + " of 300") + " | " +
                        Judge("flask", flask > 0, "crafts with extras " + Num(flask) + " of 300"));
            }

        private:
            /// How many of 300 crafts of `recipe` gave more than the one `item` the recipe makes.
            static uint32 Extras(Player* p, uint32 recipe, uint32 item)
            {
                uint32 extras = 0;
                SpellEntry const* info = sSpellStore.LookupEntry(recipe);
                for (uint32 craft = 0; info && craft < 300; ++craft)
                {
                    // a craft has a cast time, a triggered one too: made at once, the item is there to be counted
                    Spell* spell = new Spell(p, info, true);
                    spell->m_freeAndInstant = true;
                    SpellCastTargets targets;
                    targets.setUnitTarget(p);
                    spell->SpellStart(&targets);
                    const uint32 held = p->GetInventoryMgr().GetItemCount(item);
                    extras += held > 1 ? 1 : 0;
                    p->DestroyItemCount(item, held, true);
                }
                return extras;
            }
        };

        /// 3641: a Cataclysm feast feeds each eater the buff of his role: the Broiled Dragon Feast gives a warrior
        /// Strength and a priest Intellect, the Seafood Magnifique Feast a protection warrior dodge.
        class SmartFeast : public ItemScenario
        {
        public:
            SmartFeast() : ItemScenario("feast-smart-food", 3641) {}

            void Prepare() override
            {
                Player* arms = Stand(CLASS_WARRIOR);
                Player* priest = Stand(CLASS_PRIEST, 2.0f);
                Player* tank = Stand(CLASS_WARRIOR, 4.0f);
                StagePlan plan;
                plan.level = 85;
                plan.primaryTree = 845;                         // Protection
                if (!arms || !priest || !tank || !StagePlayer(*tank, plan))
                {
                    Verdict("warrior=INVALID(spawn or stage failed)");
                    return;
                }
                m_arms = arms->GetObjectGuid();
                m_priest = priest->GetObjectGuid();
                m_tank = tank->GetObjectGuid();
                arms->CastSpell(arms, 87763, true);             // what the feast object casts on its user
                priest->CastSpell(priest, 87763, true);
                tank->CastSpell(tank, 87806, true);
                At(11000, [this]() { Report(); });
            }

        private:
            void Report()
            {
                Player* arms = sPlayerRegistry.Find(m_arms);
                Player* priest = sPlayerRegistry.Find(m_priest);
                Player* tank = sPlayerRegistry.Find(m_tank);
                if (!arms || !priest || !tank)
                {
                    Verdict("warrior=INVALID(a player was gone)");
                    return;
                }
                Verdict(Fed("warrior", arms, 87556) + " | " + Fed("priest", priest, 87558) + " | " +
                        Fed("tank", tank, 87554));
            }

            static std::string Fed(char const* name, Player* p, uint32 wellFed)
            {
                const bool held = p->Auras().HasAura(wellFed);
                return Judge(name, held, "Well Fed " + Num(wellFed) + " held " + Num(held));
            }

            ObjectGuid m_arms, m_priest, m_tank;
        };

        /// 3642: Flask of Battle gives the drinker the flask of his role: Strength for a warrior, Intellect for a
        /// priest, Stamina for a druid in bear form, and the alchemist's extra to one who knows the flask's recipe.
        class BattleFlaskRoles : public ItemScenario
        {
        public:
            BattleFlaskRoles() : ItemScenario("flask-of-battle", 3642) {}

            void Prepare() override
            {
                Player* arms = Stand(CLASS_WARRIOR);
                Player* priest = Stand(CLASS_PRIEST, 2.0f);
                Player* bear = Stand(CLASS_DRUID, 4.0f);
                Player* alchemist = Stand(CLASS_WARRIOR, 6.0f);
                if (!arms || !priest || !bear || !alchemist)
                {
                    Verdict("warrior=INVALID(spawn failed)");
                    return;
                }
                bear->CastSpell(bear, 5487, true);              // Bear Form
                alchemist->learnSpell(80723, false);            // the recipe of Titanic Strength
                for (Player* p : { arms, priest, bear, alchemist })
                {
                    p->CastSpell(p, 92679, true);
                }
                Verdict(Drank("warrior", arms, 92731, 300) + " | " + Drank("priest", priest, 92730, 300) + " | " +
                        Drank("bear", bear, 92729, 450) + " | " + Drank("alchemist", alchemist, 92731, 380));
            }

        private:
            static std::string Drank(char const* name, Player* p, uint32 flask, int32 amount)
            {
                Aura const* aura = p->Auras().GetAura(flask, EFFECT_INDEX_0);
                const int32 seen = aura ? aura->GetModifier()->m_amount : 0;
                return Judge(name, seen == amount, "flask " + Num(flask) + " amount " + Num(seen));
            }
        };

        /// 3643: Darkmoon Card: Volcano answers a damage over time tick and a direct spell hit alike.
        class VolcanoFromSpells : public ItemScenario
        {
        public:
            VolcanoFromSpells() : ItemScenario("trinket-volcano-spell-damage", 3643) {}

            void Prepare() override
            {
                Player* ticker = Stand(CLASS_PRIEST);
                Player* smiter = Stand(CLASS_PRIEST, 3.0f);
                Creature* first = Spawn(2958, IP.x + 10.0f, IP.y, Ground(IP.x + 10.0f, IP.y, IP.z), 0.0f);
                Creature* second = Spawn(2958, IP.x + 10.0f, IP.y + 4.0f, Ground(IP.x + 10.0f, IP.y + 4.0f, IP.z), 0.0f);
                StagePlan plan;
                plan.level = 85;
                if (!ticker || !smiter || !first || !second || !StagePlayer(*ticker, plan) || !StagePlayer(*smiter, plan))
                {
                    Verdict("tick=INVALID(spawn or stage failed)");
                    return;
                }
                for (Creature* camel : { first, second })
                {
                    Silence(camel);
                    camel->SetMaxHealth(1000000);
                    camel->SetHealth(1000000);
                }
                m_ticker = ticker->GetObjectGuid();
                m_smiter = smiter->GetObjectGuid();
                ForcedProcs::Install();
                ticker->CastSpell(ticker, 89088, true);         // the trinket's equip aura
                smiter->CastSpell(smiter, 89088, true);
                ticker->CastSpell(first, 589, true);            // Shadow Word: Pain, ticks only
                // armed after the cast: putting a periodic on draws a chance that buys nothing (no damage yet)
                ForcedProcs::Arm(m_ticker, 89088, true);
                ForcedProcs::Arm(m_smiter, 89088, true);        // a direct hit draws in the cast itself
                smiter->CastSpell(second, 585, true);           // Smite
                At(4000, [this]() { Report(); });
            }

        private:
            void Report()
            {
                Player* ticker = sPlayerRegistry.Find(m_ticker);
                Player* smiter = sPlayerRegistry.Find(m_smiter);
                ForcedProcs::Remove();
                if (!ticker || !smiter)
                {
                    Verdict("tick=INVALID(a player was gone)");
                    return;
                }
                const bool tick = ticker->Auras().HasAura(89091), hit = smiter->Auras().HasAura(89091);
                Verdict(Judge("tick", tick, "Volcanic Destruction held " + Num(tick)) + " | " +
                        Judge("hit", hit, "Volcanic Destruction held " + Num(hit)));
            }

            ObjectGuid m_ticker, m_smiter;
        };

        /// 3644: the healing trinkets answer a heal over time tick: Fall of Mortality (also from a direct heal) and
        /// Darkmoon Card: Tsunami; a damage over time tick sets Tsunami off not.
        class HealingTrinketTicks : public ItemScenario
        {
        public:
            HealingTrinketTicks() : ItemScenario("trinket-heal-over-time", 3644) {}

            void Prepare() override
            {
                for (uint32 i = 0; i < 4; ++i)
                {
                    Player* p = Stand(CLASS_PRIEST, 3.0f * i);
                    StagePlan plan;
                    plan.level = 85;
                    if (!p || !StagePlayer(*p, plan))
                    {
                        Verdict("renewMortality=INVALID(spawn or stage failed)");
                        return;
                    }
                    p->SetHealth(p->GetMaxHealth() / 2);
                    m_players[i] = p->GetObjectGuid();
                }
                Creature* camel = Spawn(2958, IP.x + 15.0f, IP.y, Ground(IP.x + 15.0f, IP.y, IP.z), 0.0f);
                if (!camel)
                {
                    Verdict("renewMortality=INVALID(spawn failed)");
                    return;
                }
                Silence(camel);
                camel->SetMaxHealth(1000000);
                camel->SetHealth(1000000);

                ForcedProcs::Install();
                Player* renewer = sPlayerRegistry.Find(m_players[0]);
                Player* wave = sPlayerRegistry.Find(m_players[1]);
                Player* shadow = sPlayerRegistry.Find(m_players[2]);
                Player* direct = sPlayerRegistry.Find(m_players[3]);
                renewer->CastSpell(renewer, 91186, true);       // the trinkets' equip auras
                direct->CastSpell(direct, 91186, true);
                wave->CastSpell(wave, 89183, true);
                shadow->CastSpell(shadow, 89183, true);
                renewer->CastSpell(renewer, 139, true);         // Renew
                wave->CastSpell(wave, 139, true);
                shadow->CastSpell(camel, 589, true);            // Shadow Word: Pain
                // armed after the cast: putting Renew on draws a chance that buys nothing (nothing healed yet)
                ForcedProcs::Arm(m_players[0], 91186, true);
                ForcedProcs::Arm(m_players[3], 91186, true);    // a direct heal draws in the cast itself
                direct->CastSpell(direct, 2061, true);          // Flash Heal
                At(4000, [this]() { Report(); });
            }

        private:
            void Report()
            {
                ForcedProcs::Remove();
                Player* p[4];
                for (uint32 i = 0; i < 4; ++i)
                {
                    p[i] = sPlayerRegistry.Find(m_players[i]);
                    if (!p[i])
                    {
                        Verdict("renewMortality=INVALID(a player was gone)");
                        return;
                    }
                }
                const bool renew = p[0]->Auras().HasAura(91184), wave = p[1]->Auras().HasAura(89182);
                const bool shadow = p[2]->Auras().HasAura(89182), flash = p[3]->Auras().HasAura(91184);
                Verdict(Judge("renewMortality", renew, "Grounded Soul held " + Num(renew)) + " | " +
                        Judge("renewTsunami", wave, "Giant Wave held " + Num(wave)) + " | " +
                        Judge("painTsunami", !shadow, "Giant Wave held " + Num(shadow)) + " | " +
                        Judge("flashMortality", flash, "Grounded Soul held " + Num(flash)));
            }

            ObjectGuid m_players[4];
        };

        /// 3645: Corrupted Egg Shell's mana: two equal priests start empty, one's shield stands on a third unit; her ticks
        /// give her 420 mana more than the other each. The shield's end gives her 5040 at once: cancelled, used up by damage
        /// or run out; one that is replaced gives none.
        class EggShellMana : public ItemScenario
        {
        public:
            EggShellMana() : ItemScenario("trinket-corrupted-egg-shell", 3645) {}

            void Prepare() override
            {
                Player* wearer = Stand(CLASS_PRIEST);
                Player* control = Stand(CLASS_PRIEST, 3.0f);
                Player* friendUnit = Stand(CLASS_WARRIOR, 6.0f);
                StagePlan plan;
                plan.level = 85;
                if (!wearer || !control || !friendUnit || !StagePlayer(*wearer, plan) || !StagePlayer(*control, plan))
                {
                    Verdict("ticks=INVALID(spawn or stage failed)");
                    return;
                }
                m_wearer = wearer->GetObjectGuid();
                m_control = control->GetObjectGuid();
                m_friend = friendUnit->GetObjectGuid();
                wearer->SetPower(POWER_MANA, 0);
                control->SetPower(POWER_MANA, 0);
                wearer->CastSpell(friendUnit, 91296, true);
                At(11000, [this]() { Report(); });
            }

        private:
            void Report()
            {
                Player* wearer = sPlayerRegistry.Find(m_wearer);
                Player* control = sPlayerRegistry.Find(m_control);
                Player* friendUnit = sPlayerRegistry.Find(m_friend);
                if (!wearer || !control || !friendUnit)
                {
                    Verdict("ticks=INVALID(a player was gone)");
                    return;
                }
                const int32 ticked = int32(wearer->GetPower(POWER_MANA)) - int32(control->GetPower(POWER_MANA));
                wearer->SetPower(POWER_MANA, 0);
                friendUnit->Auras().RemoveAurasDueToSpellByCancel(91296);
                const uint32 lump = wearer->GetPower(POWER_MANA);
                Renew(*wearer, *friendUnit);
                friendUnit->SetMaxHealth(100000);
                friendUnit->SetHealth(100000);
                friendUnit->EnvironmentalDamage(DAMAGE_LAVA, 50000);
                const bool broken = !friendUnit->Auras().HasAura(91296) && friendUnit->IsAlive();
                const uint32 used = wearer->GetPower(POWER_MANA);
                Renew(*wearer, *friendUnit);
                friendUnit->Auras().RemoveAurasDueToSpell(91296, NULL, AURA_REMOVE_BY_EXPIRE);
                const uint32 ranOut = wearer->GetPower(POWER_MANA);
                Renew(*wearer, *friendUnit);
                friendUnit->Auras().RemoveAurasDueToSpell(91296, NULL, AURA_REMOVE_BY_STACK);
                const uint32 replaced = wearer->GetPower(POWER_MANA);
                Verdict(Judge("ticks", ticked >= 835 && ticked <= 845, "mana above the other priest " + std::to_string(ticked)) + " | " +
                        Judge("cancel", lump == 5040, "mana given " + std::to_string(lump)) + " | " +
                        Judge("usedUp", broken && used == 5040, "broken " + Num(broken) + ", mana given " + std::to_string(used)) + " | " +
                        Judge("ranOut", ranOut == 5040, "mana given " + std::to_string(ranOut)) + " | " +
                        Judge("replaced", replaced == 0, "mana given " + std::to_string(replaced)));
            }

            /// A new shield of the wearer on the friend, her mana at 0 again.
            static void Renew(Player& wearer, Player& friendUnit)
            {
                wearer.CastSpell(&friendUnit, 91296, true);
                wearer.SetPower(POWER_MANA, 0);
            }

            ObjectGuid m_wearer, m_control, m_friend;
        };

        /// 3646: Eternal Belt Buckle goes on a belt of item level 300 and not on one of 346.
        class BeltBuckleCap : public ItemScenario
        {
        public:
            BeltBuckleCap() : ItemScenario("enchant-belt-buckle-item-level", 3646) {}

            void Prepare() override
            {
                Player* p = Stand(CLASS_WARRIOR);
                if (!p)
                {
                    Verdict("atCap=INVALID(spawn failed)");
                    return;
                }
                const int32 atCap = Apply(p, 300), above = Apply(p, 346);
                Verdict(Judge("atCap", atCap == SPELL_CAST_OK, "item level 300, cast result " + std::to_string(atCap)) + " | " +
                        Judge("above", above == SPELL_FAILED_HIGHLEVEL, "item level 346, cast result " + std::to_string(above)));
            }

        private:
            /// What the server answers a cast of the buckle at a belt of item level `level`; -1 when no belt could be given.
            static int32 Apply(Player* p, uint32 level)
            {
                uint32 entry = 0;
                for (uint32 id = 1; id < 80000 && !entry; ++id)
                {
                    ItemPrototype const* proto = ObjectMgr::GetItemPrototype(id);
                    if (proto && proto->Class == ITEM_CLASS_ARMOR && proto->InventoryType == INVTYPE_WAIST &&
                        proto->ItemLevel == level)
                    {
                        entry = id;
                    }
                }
                ItemPosCountVec dest;
                if (!entry || p->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, entry, 1) != EQUIP_ERR_OK)
                {
                    return -1;
                }
                Item* belt = p->StoreNewItem(dest, entry, true);
                SpellEntry const* buckle = sSpellStore.LookupEntry(55655);
                if (!belt || !buckle)
                {
                    return -1;
                }
                Spell spell(p, buckle, false);
                spell.m_targets.setItemTarget(belt);
                return int32(spell.CheckCast(true));
            }
        };

        /// 3647: a rider may start Running Wild as himself and not while a transform is on him.
        class RunningWildUnderTransform : public ItemScenario
        {
        public:
            RunningWildUnderTransform() : ItemScenario("running-wild-transform", 3647) {}

            void Prepare() override
            {
                Player* p = Stand(CLASS_WARRIOR);
                StagePlan plan;
                plan.level = 85;
                plan.spells = { 33388, 33391, 34090 };          // the riding skill
                SpellEntry const* wild = sSpellStore.LookupEntry(87840);
                if (!p || !wild || !StagePlayer(*p, plan))
                {
                    Verdict("plain=INVALID(spawn or stage failed)");
                    return;
                }
                p->CastSpell(p, 94293, true);                   // the worgen form's allowance: he is staged as a human
                const int32 plain = Check(*p, *wild);
                p->CastSpell(p, 101185, true);                  // Leyara's Locket, a transform
                const int32 changed = Check(*p, *wild);
                Verdict(Judge("plain", plain == SPELL_CAST_OK, "cast result " + std::to_string(plain)) + " | " +
                        Judge("transformed", changed == SPELL_FAILED_NOT_SHAPESHIFT,
                              "cast result " + std::to_string(changed)));
            }

        private:
            static int32 Check(Player& p, SpellEntry const& info)
            {
                Spell spell(&p, &info, false);
                spell.m_targets.setUnitTarget(&p);
                return int32(spell.CheckCast(true));
            }
        };

        /// 3648: Flight Form ends Leyara's Locket's transform.
        class FlightFormAndLocket : public ItemScenario
        {
        public:
            FlightFormAndLocket() : ItemScenario("druid-flight-form-locket", 3648) {}

            void Prepare() override
            {
                Player* p = Stand(CLASS_DRUID);
                StagePlan plan;
                plan.level = 85;
                plan.spells = { 34090, 90267 };                 // flying, and the licence for the old world
                if (!p || !StagePlayer(*p, plan))
                {
                    Verdict("flight=INVALID(spawn or stage failed)");
                    return;
                }
                p->CastSpell(p, 101185, true);                  // Leyara's Locket
                const bool before = p->Auras().HasAura(101185);
                p->CastSpell(p, 33943, true);                   // Flight Form
                const bool form = p->Auras().HasAura(33943), after = p->Auras().HasAura(101185);
                Verdict(Judge("flight", before && form && !after, "locket before " + Num(before) + ", in the form " +
                              Num(form) + ", locket after " + Num(after)));
            }
        };

        /// 3649: the mage's four-piece buff Quad Core goes when the set bonus goes.
        class QuadCoreWithoutTheSet : public ItemScenario
        {
        public:
            QuadCoreWithoutTheSet() : ItemScenario("mage-quad-core-set-bonus", 3649) {}

            void Prepare() override
            {
                Player* p = Stand(CLASS_MAGE);
                StagePlan plan;
                plan.level = 85;
                if (!p || !StagePlayer(*p, plan))
                {
                    Verdict("buff=INVALID(spawn or stage failed)");
                    return;
                }
                p->CastSpell(p, 70748, true);                   // the set bonus
                p->CastSpell(p, 70747, true);                   // Quad Core
                const bool before = p->Auras().HasAura(70747);
                p->Auras().RemoveAurasDueToSpell(70748);
                const bool after = p->Auras().HasAura(70747);
                Verdict(Judge("buff", before && !after, "held with the bonus " + Num(before) + ", without it " +
                              Num(after)));
            }
        };

        /// 3650: the drums' Forgotten Kings and Embrace of the Shale Spider never stand together, and the drums leave a
        /// holder of Blessing of Kings his stronger buff.
        class ForgottenKingsAlone : public ItemScenario
        {
        public:
            ForgottenKingsAlone() : ItemScenario("drums-forgotten-kings-stacking", 3650) {}

            void Prepare() override
            {
                Player* spider = Stand(CLASS_WARRIOR);
                Player* kings = Stand(CLASS_WARRIOR, 3.0f);
                if (!spider || !kings)
                {
                    Verdict("spider=INVALID(spawn failed)");
                    return;
                }
                spider->CastSpell(spider, 72586, true);         // Forgotten Kings
                spider->CastSpell(spider, 90363, true);         // Embrace of the Shale Spider
                const bool drums = spider->Auras().HasAura(72586), pet = spider->Auras().HasAura(90363);
                kings->CastSpell(kings, 79063, true);           // Blessing of Kings
                kings->CastSpell(kings, 69378, true);           // the drums
                const bool full = kings->Auras().HasAura(79063), weak = kings->Auras().HasAura(72586);
                Verdict(Judge("spider", !drums && pet, "drums " + Num(drums) + ", spider " + Num(pet)) + " | " +
                        Judge("kings", full && !weak, "Kings " + Num(full) + ", drums " + Num(weak)));
            }
        };

        /// 3651: a holiday's reward container leaves the bags when its holiday ends, and the Darkmoon Firework is not
        /// used outside the Faire.
        class HolidayItemsEnd : public ItemScenario
        {
        public:
            HolidayItemsEnd() : ItemScenario("holiday-items-end", 3651) {}

            void Prepare() override
            {
                Player* p = Stand(CLASS_WARRIOR);
                Item* chest = p ? Give(*p, 54535) : NULL;       // Keg-Shaped Treasure Chest, Brewfest
                Item* firework = p ? Give(*p, 74142) : NULL;    // Darkmoon Firework
                SpellEntry const* launch = sSpellStore.LookupEntry(103740);
                if (!chest || !firework || !launch)
                {
                    Verdict("chest=INVALID(spawn or items failed)");
                    return;
                }
                const bool brewfest = sGameEventMgr.IsActiveEvent(26), faire = sGameEventMgr.IsActiveEvent(75);
                if (!brewfest)
                {
                    sGameEventScheduler.StartEvent(26);
                }
                sGameEventScheduler.StopEvent(26);
                if (faire)
                {
                    sGameEventScheduler.StopEvent(75);
                }
                const uint32 held = p->GetInventoryMgr().GetItemCount(54535, true);
                Spell spell(p, launch, false, ObjectGuid(), NULL);
                spell.m_CastItem = firework;
                const int32 lit = int32(spell.CheckCast(true));
                if (brewfest)
                {
                    sGameEventScheduler.StartEvent(26);
                }
                if (faire)
                {
                    sGameEventScheduler.StartEvent(75);
                }
                Verdict(Judge("chest", held == 0, "chests held after Brewfest " + Num(held)) + " | " +
                        Judge("firework", lit == SPELL_FAILED_NOT_HERE, "cast result " + std::to_string(lit)));
            }

        private:
            static Item* Give(Player& p, uint32 entry)
            {
                ItemPosCountVec dest;
                if (p.CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, entry, 1) != EQUIP_ERR_OK)
                {
                    return NULL;
                }
                return p.StoreNewItem(dest, entry, true);
            }
        };

        /// 3652: a hostile creature does not notice the pet of a mounted owner; on foot it does.
        class PetOfAMountedOwner : public ItemScenario
        {
        public:
            PetOfAMountedOwner() : ItemScenario("mounted-owner-pet-aggro", 3652) {}

            void Prepare() override
            {
                Player* p = Stand(CLASS_HUNTER);
                Pet* pet = p ? BuildOwnedPet(p, 416, IP.x + 20.0f, IP.y, 0.0f) : NULL;    // an imp
                Creature* hostile = Spawn(2958, IP.x + 24.0f, IP.y, Ground(IP.x + 24.0f, IP.y, IP.z), 3.14159f);
                if (!pet || !hostile)
                {
                    Verdict("mounted=INVALID(spawn failed)");
                    return;
                }
                hostile->setFaction(14);                        // Monster: hostile to players and their pets
                // a mount spell's call: without one this is the taxi's, which takes the pet out of the world
                p->Mount(14584, 458);                           // Brown Horse
                CreatureCreatureRelocationWorker(hostile, pet);
                const bool mounted = hostile->getVictim() == pet;
                p->Unmount();
                CreatureCreatureRelocationWorker(hostile, pet);
                const bool onFoot = hostile->getVictim() == pet;
                hostile->Combat().CombatStop(true);
                pet->SetOwnerGuid(ObjectGuid());
                pet->Unsummon(PET_SAVE_NOT_IN_SLOT);
                Verdict(Judge("mounted", !mounted, "attacked the pet " + Num(mounted)) + " | " +
                        Judge("onFoot", onFoot, "attacked the pet " + Num(onFoot)));
            }
        };

        /// 3653: a damage over time tick that a shield takes whole still breaks a root.
        class AbsorbedTickBreaksRoot : public ItemScenario
        {
        public:
            AbsorbedTickBreaksRoot() : ItemScenario("absorbed-tick-breaks-root", 3653) {}

            void Prepare() override
            {
                Player* p = Stand(CLASS_PRIEST);
                Creature* camel = Spawn(2958, IP.x + 10.0f, IP.y, Ground(IP.x + 10.0f, IP.y, IP.z), 0.0f);
                StagePlan plan;
                plan.level = 85;
                if (!p || !camel || !StagePlayer(*p, plan))
                {
                    Verdict("root=INVALID(spawn or stage failed)");
                    return;
                }
                Silence(camel);
                camel->SetMaxHealth(1000000);
                camel->SetHealth(1000000);
                m_camel = camel->GetObjectGuid();
                ForcedProcs::Install();
                p->CastSpell(camel, 122, true);                 // Frost Nova's root
                camel->CastSpell(camel, 17, true);              // the rooted unit's Power Word: Shield, made to last
                if (Aura* shield = camel->Auras().GetAura(17, EFFECT_INDEX_0))
                {
                    shield->GetModifier()->m_amount = 1000000;
                }
                camel->SetHealth(1000000);                      // the Nova's own damage landed before the shield
                p->CastSpell(camel, 589, true);                 // Shadow Word: Pain
                m_rooted = camel->Auras().HasAura(122);
                // armed after the casts: an earlier draw on the root would answer for the tick's
                ForcedProcs::Arm(m_camel, 122, true);
                At(4500, [this]() { Report(); });
            }

        private:
            void Report()
            {
                ForcedProcs::Remove();
                Creature* camel = Get(m_camel);
                if (!camel)
                {
                    Verdict("root=INVALID(the creature was gone)");
                    return;
                }
                const bool shield = camel->Auras().HasAura(17), root = camel->Auras().HasAura(122);
                const uint32 lost = 1000000 - camel->GetHealth();
                Verdict(!m_rooted || !shield || lost ? "root=INVALID(no root, or the tick was not absorbed, rooted " + Num(m_rooted) + ", shield " + Num(shield) + ", health lost " + Num(lost) + ")"
                                        : Judge("root", !root, "root held after the absorbed tick " + Num(root)));
            }

            ObjectGuid m_camel;
            bool m_rooted = false;
        };
    }

    void RegisterItemFixesScenarios(Runner& r)
    {
        r.Register(new AlchemyMasteries());
        r.Register(new SmartFeast());
        r.Register(new BattleFlaskRoles());
        r.Register(new VolcanoFromSpells());
        r.Register(new HealingTrinketTicks());
        r.Register(new EggShellMana());
        r.Register(new BeltBuckleCap());
        r.Register(new RunningWildUnderTransform());
        r.Register(new FlightFormAndLocket());
        r.Register(new QuadCoreWithoutTheSet());
        r.Register(new ForgottenKingsAlone());
        r.Register(new HolidayItemsEnd());
        r.Register(new PetOfAMountedOwner());
        r.Register(new AbsorbedTickBreaksRoot());
    }
}
