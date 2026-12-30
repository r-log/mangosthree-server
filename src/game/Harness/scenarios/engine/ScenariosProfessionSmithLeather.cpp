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
 * @file ScenariosProfessionSmithLeather.cpp
 * @brief Blacksmithing and Leatherworking (4580 to 4585): a craft at the anvil and a smelt at the forge, a
 * blacksmith's added socket, armour kits and leg armour, and the loot rows of their recipes. Casts and item uses are
 * the client's packets.
 */

#include "Harness/Scenario.h"
#include "Harness/Harness.h"
#include "economy/LootMgr.h"
#include "entities/gameobject/GameObject.h"
#include "entities/item/Item.h"
#include "entities/player/Player.h"
#include "entities/player/PlayerRegistry.h"
#include "entities/player/inventory/InventoryMgr.h"
#include "maps/Map.h"
#include "session/WorldSession.h"
#include "session/handlers/spells/SpellHandlers.h"
#include "session/packets/spells/CastTargetsPacket.h"
#include "spells/pipeline/Spell.h"
#include "Opcodes.h"
#include "WorldPacket.h"

#include <string>

namespace Harness
{
    namespace
    {
        const Pt SP = { -3122.6f, -261.3f, 46.0f };

        const uint32 kHammer = 5956;                        // Blacksmith Hammer
        const uint32 kAnvil = 1744;                         // game object, spell focus 1
        const uint32 kForge = 1685;                         // game object, spell focus 3
        const uint32 kCopperBar = 2840;
        const uint32 kCopperOre = 2770;
        const uint32 kCopperBracers = 2663;                 // Copper Bar x2, a hammer, an anvil
        const uint32 kSmeltCopper = 2657;                   // Copper Ore, a forge
        const uint32 kSocketGloves = 55641;                 // Strong Flux x4, a hammer, an anvil
        const uint32 kSavageKitCraft = 78379;               // Savage Leather x5

        std::string Num(int64 v) { return std::to_string(v); }

        std::string Judge(char const* name, bool ok, std::string const& seen)
        {
            return std::string(name) + (ok ? "=OK(" : "=BUG(") + seen + ")";
        }

        class SmithScenario : public Scenario
        {
        public:
            SmithScenario(char const* name, int order) : Scenario(name, order) {}
            bool UsesPlayer() const override { return true; }

        protected:
            /// A level 85 warrior at 525 in Blacksmithing, Leatherworking and Mining, his cast failures heard. Each
            /// scenario stands `off` yards along x, so that no anvil or forge of another is in reach.
            Player* Stand(float off)
            {
                Player* p = SpawnPlayer(SP.x + off, SP.y, Ground(SP.x + off, SP.y, SP.z), 0.0f);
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
                p->SetSkill(SKILL_BLACKSMITHING, 525, 525);
                p->SetSkill(SKILL_LEATHERWORKING, 525, 525);
                p->SetSkill(SKILL_MINING, 525, 525);
                SessionOf(*p)->SetSocketlessSink(&SmithScenario::Heard, this);
                m_player = p->GetObjectGuid();
                return p;
            }

            /// The player of Stand, or NULL after it has ended the scenario as invalid.
            Player* Find(char const* name)
            {
                Player* p = sPlayerRegistry.Find(m_player);
                if (!p)
                {
                    Verdict(std::string(name) + "=INVALID(the player was gone)");
                }
                return p;
            }

            void Done(Player* p, std::string const& body)
            {
                if (p)
                {
                    if (GameObject* focus = p->GetMap()->GetGameObject(m_focus))
                    {
                        focus->Delete();
                    }
                    SessionOf(*p)->SetSocketlessSink(NULL, NULL);
                }
                Verdict(body);
            }

            bool Summon(Player& p, uint32 entry)
            {
                GameObject* go = p.SummonGameObject(entry, p.Where().X(), p.Where().Y(), p.Where().Z(), 0.0f, 600000);
                m_focus = go ? go->GetObjectGuid() : ObjectGuid();
                return go != NULL;
            }

            static Item* Give(Player& p, uint32 entry, uint32 count = 1)
            {
                ItemPosCountVec dest;
                if (p.CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, entry, count) != EQUIP_ERR_OK)
                {
                    return NULL;
                }
                return p.StoreNewItem(dest, entry, true);
            }

            static uint32 Held(Player& p, uint32 entry) { return p.GetInventoryMgr().GetItemCount(entry); }

            /// The client's CMSG_CAST_SPELL; `item` its item target, or the caster himself without one.
            void Cast(Player& p, uint32 spell, Item* item = NULL)
            {
                m_failure = 0;
                SpellCastTargets targets;
                if (item)
                {
                    targets.setItemTarget(item);
                }
                else
                {
                    targets.setUnitTarget(&p);
                }
                WorldPacket packet(CMSG_CAST_SPELL, 64);
                packet << uint8(1) << uint32(spell) << uint32(0) << uint8(0);
                WriteCastTargets(packet, targets);
                SpellHandlers::HandleCastSpell(*SessionOf(p), packet);
            }

            /// The client's CMSG_USE_ITEM of `used` on `target`.
            void Use(Player& p, Item* used, uint32 spell, Item* target)
            {
                m_failure = 0;
                SpellCastTargets targets;
                targets.setItemTarget(target);
                WorldPacket packet(CMSG_USE_ITEM, 64);
                packet << uint8(used->GetBagSlot()) << uint8(used->GetSlot()) << uint8(1) << uint32(spell);
                packet << used->GetObjectGuid() << uint32(0) << uint8(0);
                WriteCastTargets(packet, targets);
                SpellHandlers::HandleUseItem(*SessionOf(p), packet);
            }

            ObjectGuid m_player, m_focus;
            uint32 m_failure = 0;                           ///< the last SMSG_CAST_FAILED result

        private:
            static void Heard(void* context, WorldPacket const& packet)
            {
                if (packet.GetOpcode() != SMSG_CAST_FAILED)
                {
                    return;
                }
                WorldPacket copy(packet);
                uint8 castCount = 0, result = 0;
                uint32 spell = 0;
                copy >> castCount >> spell >> result;
                static_cast<SmithScenario*>(context)->m_failure = result;
            }
        };

        /// A craft that needs a spell focus: refused without it and keeping its reagent, made beside it.
        class FocusCraft : public SmithScenario
        {
        public:
            FocusCraft(char const* name, int order, float off, uint32 spell, uint32 focus, uint32 reagent, uint32 count,
                       uint32 product)
                : SmithScenario(name, order), m_off(off), m_spell(spell), m_entry(focus), m_reagent(reagent),
                  m_count(count), m_product(product) {}

            void Prepare() override
            {
                Player* p = Stand(m_off);
                if (!p || !Give(*p, kHammer) || !Give(*p, m_reagent, m_count))
                {
                    Done(p, "refused=INVALID(spawn or store failed)");
                    return;
                }
                p->learnSpell(m_spell, false);
                Cast(*p, m_spell);
                At(12000, [this]()
                {
                    Player* p = Find("refused");
                    if (!p)
                    {
                        return;
                    }
                    m_refused = Judge("refused", m_failure == SPELL_FAILED_REQUIRES_SPELL_FOCUS &&
                                      Held(*p, m_reagent) == m_count && !Held(*p, m_product),
                                      "answer " + Num(m_failure) + ", reagent " + Num(Held(*p, m_reagent)));
                    if (!Summon(*p, m_entry))
                    {
                        Done(p, "made=INVALID(no focus object)");
                        return;
                    }
                    Cast(*p, m_spell);
                });
                At(24000, [this]()
                {
                    Player* p = Find("made");
                    if (!p)
                    {
                        return;
                    }
                    Done(p, m_refused + " | " + Judge("made", Held(*p, m_product) == 1 && !Held(*p, m_reagent),
                                                      "product " + Num(Held(*p, m_product)) + ", reagent " +
                                                      Num(Held(*p, m_reagent)) + ", answer " + Num(m_failure)));
                });
            }

        private:
            float m_off;
            uint32 m_spell, m_entry, m_reagent, m_count, m_product;
            std::string m_refused;
        };

        /// 4582: a blacksmith adds a socket to his gloves at the anvil.
        class SocketGloves : public SmithScenario
        {
        public:
            SocketGloves() : SmithScenario("blacksmithing-socket-gloves", 4582) {}

            void Prepare() override
            {
                Player* p = Stand(60.0f);
                Item* gloves = p ? Give(*p, 37261) : NULL;
                if (!gloves || !Give(*p, kHammer) || !Give(*p, 3466, 4) || !Summon(*p, kAnvil))
                {
                    Done(p, "socket=INVALID(spawn, store or anvil failed)");
                    return;
                }
                p->learnSpell(kSocketGloves, false);
                m_gloves = gloves->GetObjectGuid();
                Cast(*p, kSocketGloves, gloves);
                At(12000, [this]()
                {
                    Player* p = Find("socket");
                    if (!p)
                    {
                        return;
                    }
                    Item* gloves = p->GetInventoryMgr().GetItemByGuid(m_gloves);
                    uint32 const added = gloves ? gloves->GetEnchantmentId(PRISMATIC_ENCHANTMENT_SLOT) : 0;
                    Done(p, Judge("socket", added == 3723 && !Held(*p, 3466), "enchantment " + Num(added) +
                                  ", flux " + Num(Held(*p, 3466)) + ", answer " + Num(m_failure)));
                });
            }

        private:
            ObjectGuid m_gloves;
        };

        /// An armour kit or leg armour used on a worn piece's kind: the item is spent and its enchantment lands.
        /// With `craft` set the kit is first made by the player's cast.
        class Kit : public SmithScenario
        {
        public:
            Kit(char const* name, int order, float off, uint32 craft, uint32 kit, uint32 use, uint32 armour,
                uint32 enchantment)
                : SmithScenario(name, order), m_off(off), m_craft(craft), m_kit(kit), m_use(use), m_armour(armour),
                  m_enchantment(enchantment) {}

            void Prepare() override
            {
                Player* p = Stand(m_off);
                if (!p || !Give(*p, m_armour) || !(m_craft ? Give(*p, 52976, 5) : Give(*p, m_kit)))
                {
                    Done(p, "applied=INVALID(spawn or store failed)");
                    return;
                }
                if (m_craft)
                {
                    p->learnSpell(m_craft, false);
                    Cast(*p, m_craft);
                }
                At(12000, [this]()
                {
                    Player* p = Find("applied");
                    if (!p)
                    {
                        return;
                    }
                    Item* kit = p->GetInventoryMgr().GetItemByEntry(m_kit);
                    Item* armour = p->GetInventoryMgr().GetItemByEntry(m_armour);
                    if (!kit || !armour)
                    {
                        Done(p, "applied=BUG(no kit " + Num(m_kit) + " to use, answer " + Num(m_failure) + ")");
                        return;
                    }
                    Use(*p, kit, m_use, armour);
                });
                At(24000, [this]()
                {
                    Player* p = Find("applied");
                    if (!p)
                    {
                        return;
                    }
                    Item* armour = p->GetInventoryMgr().GetItemByEntry(m_armour);
                    uint32 const on = armour ? armour->GetEnchantmentId(PERM_ENCHANTMENT_SLOT) : 0;
                    Done(p, Judge("applied", on == m_enchantment && !Held(*p, m_kit), "enchantment " + Num(on) +
                                  ", kits " + Num(Held(*p, m_kit)) + ", answer " + Num(m_failure)));
                });
            }

        private:
            float m_off;
            uint32 m_craft, m_kit, m_use, m_armour, m_enchantment;
        };

        /// 4585: the recipe drops: Boots of the Protector in Serpentshrine, the two Black Temple patterns on Illidan,
        /// Kael'thas' plans and gloves in Magisters' Terrace, and the Gordok tribute without its two removed patterns.
        class RecipeLoot : public SmithScenario
        {
        public:
            RecipeLoot() : SmithScenario("blacksmithing-leatherworking-recipe-loot", 4585) {}

            void Prepare() override
            {
                Player* p = Stand(150.0f);
                if (!p)
                {
                    Done(p, "loot=INVALID(spawn failed)");
                    return;
                }

                // 3000 kills: the rarest, half a percent, is missed by all of them about twice in ten million runs
                std::string seen;
                bool all = Drops(*p, LootTemplates_Creature, 21212, 30323, seen);
                all = Drops(*p, LootTemplates_Creature, 22917, 32747, seen) && all;
                all = Drops(*p, LootTemplates_Creature, 22917, 32753, seen) && all;
                for (uint32 kael : { 24664u, 24857u })
                {
                    for (uint32 recipe : { 35296u, 35300u, 35301u, 35302u, 35303u })
                    {
                        all = Drops(*p, LootTemplates_Creature, kael, recipe, seen) && all;
                    }
                }

                std::string tribute;
                bool const kept = Drops(*p, LootTemplates_Gameobject, 179501, 18517, tribute);
                bool const hide = Drops(*p, LootTemplates_Gameobject, 179501, 18518, tribute);
                bool const cloak = Drops(*p, LootTemplates_Gameobject, 179501, 18519, tribute);
                Done(p, Judge("drops", all, "seen" + seen) + " | " +
                        Judge("tribute", kept && !hide && !cloak, "seen" + tribute));
            }

        private:
            static bool Drops(Player& p, LootStore const& store, uint32 entry, uint32 itemId, std::string& seen)
            {
                for (uint32 i = 0; i < 3000; ++i)
                {
                    Loot loot(&p);
                    loot.FillLoot(entry, store, &p, false);
                    for (LootItem const& item : loot.items)
                    {
                        if (item.itemid == itemId)
                        {
                            seen += " " + Num(itemId);
                            return true;
                        }
                    }
                }
                seen += " no:" + Num(itemId);
                return false;
            }
        };
    }

    void RegisterProfessionSmithLeatherScenarios(Runner& r)
    {
        r.Register(new FocusCraft("blacksmithing-anvil", 4580, 0.0f, kCopperBracers, kAnvil, kCopperBar, 2, 2853));
        r.Register(new FocusCraft("mining-forge-smelt", 4581, 30.0f, kSmeltCopper, kForge, kCopperOre, 1, kCopperBar));
        r.Register(new SocketGloves());
        r.Register(new Kit("leatherworking-armor-kit", 4583, 90.0f, kSavageKitCraft, 56477, 78165, 56425, 4120));
        r.Register(new Kit("leatherworking-leg-armor", 4584, 120.0f, 0, 56551, 78172, 56283, 4127));
        r.Register(new RecipeLoot());
    }
}
