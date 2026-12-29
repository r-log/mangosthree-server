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
#include "Harness/QuestRecorder.h"
#include "entities/creature/Creature.h"
#include "entities/item/Item.h"
#include "entities/player/Player.h"
#include "entities/player/inventory/InventoryMgr.h"
#include "entities/unit/UnitCombat.h"
#include "entities/unit/UnitAuras.h"
#include "spells/auras/SpellAuras.h"
#include "data/dbc/DB2Stores.h"
#include "data/world/ObjectMgr.h"
#include "data/records/Language.h"
#include "economy/LootMgr.h"
#include "session/WorldSession.h"
#include "session/handlers/economy/LootHandlers.h"
#include "session/handlers/economy/ItemRefundHandlers.h"
#include "session/handlers/entities/NpcHandlers.h"
#include "Opcodes.h"
#include "WorldPacket.h"
#include "entities/unit/UnitCasting.h"

#include <cstdio>
#include <string>
#include <vector>

// Loot windows, vendor and trainer data and two packet layouts (orders 3290-3295, 3767). Every one declares a player, so
// they all sort behind the scenarios that hold none.
namespace Harness
{
    namespace
    {
        const Pt LP = { -3122.6f, -261.3f, 46.0f };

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

        class LootScenario : public Scenario
        {
        public:
            LootScenario(char const* name, int order) : Scenario(name, order) {}
            bool UsesPlayer() const override { return true; }
        };

        /// 3290: a wolf killed by a creature has no one who may loot it, so it is not left skinnable; one the player
        /// killed opens for looting.
        class UntappedCorpse : public LootScenario
        {
        public:
            UntappedCorpse() : LootScenario("loot-untapped-corpse", 3290) {}

            void Prepare() override
            {
                Creature* killer = Spawn(2958, LP.x, LP.y, LP.z, 0.0f);
                Creature* untapped = Spawn(2958, LP.x + 3.0f, LP.y, LP.z, 0.0f);
                Creature* tapped = Spawn(2958, LP.x - 3.0f, LP.y, LP.z, 0.0f);
                Player* p = SpawnPlayer(LP.x, LP.y + 2.0f, Ground(LP.x, LP.y + 2.0f, LP.z), 0.0f);
                if (!killer || !untapped || !tapped || !p)
                {
                    Verdict("untapped=INVALID(spawn failed) | tapped=INVALID(spawn failed)");
                    return;
                }
                killer->Combat().DealDamage(untapped, untapped->GetHealth(), NULL, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL,
                                            NULL, false);
                p->Combat().DealDamage(tapped, tapped->GetHealth(), NULL, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, NULL,
                                       false);
                const bool a = untapped->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_SKINNABLE);
                const bool b = tapped->HasFlag(UNIT_DYNAMIC_FLAGS, UNIT_DYNFLAG_LOOTABLE);
                Verdict(Judge("untapped", !untapped->IsAlive() && !a, "dead " + Num(!untapped->IsAlive()) + ", skinnable " + Num(a)) +
                        " | " + Judge("tapped", !tapped->IsAlive() && b, "dead " + Num(!tapped->IsAlive()) + ", lootable " + Num(b)));
            }
        };

        /// 3291: closing an item's loot window. A prospect and a milling take five of the stack and put what was left
        /// in the window in the bags; a disenchant uses the item up the same way, past a slot already taken; a
        /// container keeps what is left, and each take is marked for saving.
        class ItemWindow : public LootScenario
        {
        public:
            ItemWindow() : LootScenario("loot-item-window", 3291) {}

            void Prepare() override
            {
                Player* p = SpawnPlayer(LP.x, LP.y, Ground(LP.x, LP.y, LP.z), 0.0f);
                if (!p)
                {
                    Verdict("prospect=INVALID(spawn failed)");
                    return;
                }
                std::string body = Stack(p, "prospect", 2770, LOOT_PROSPECTING, { 774, 818, 1210 });
                p->SetSkill(SKILL_INSCRIPTION, 75, 75);        // pigments are shown to a scribe only
                body += " | " + Stack(p, "milling", 765, LOOT_MILLING, { 39151 });
                body += " | " + Disenchant(p);
                body += " | " + Container(p);
                body += " | " + Marks(p);
                Verdict(body);
            }

        private:
            static Item* Give(Player* p, uint32 entry, uint32 count)
            {
                ItemPosCountVec dest;
                if (p->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, entry, count) != EQUIP_ERR_OK)
                {
                    return NULL;
                }
                return p->StoreNewItem(dest, entry, true);
            }

            static uint32 Held(Player* p, std::vector<uint32> const& entries)
            {
                uint32 held = 0;
                for (size_t i = 0; i < entries.size(); ++i)
                {
                    held += p->GetInventoryMgr().GetItemCount(entries[i]);
                }
                return held;
            }

            static std::string Stack(Player* p, char const* name, uint32 entry, LootType type, std::vector<uint32> const& yields)
            {
                Item* item = Give(p, entry, 10);
                if (!item)
                {
                    return std::string(name) + "=INVALID(no room)";
                }
                const ObjectGuid guid = item->GetObjectGuid();
                p->SendLoot(guid, type);
                p->GetSession()->DoLootRelease(guid);
                const uint32 left = p->GetInventoryMgr().GetItemCount(entry), got = Held(p, yields);
                return Judge(name, left == 5 && got > 0, "left " + Num(left) + " of 10, taken from the window " + Num(got));
            }

            static std::string Disenchant(Player* p)
            {
                uint32 entry = 0;
                for (uint32 id = 1; id < 60000 && !entry; ++id)
                {
                    ItemPrototype const* proto = ObjectMgr::GetItemPrototype(id);
                    if (proto && proto->DisenchantID == 4)
                    {
                        entry = id;
                    }
                }
                Item* item = entry ? Give(p, entry, 1) : NULL;
                if (!item)
                {
                    return "disenchant=INVALID(no item of disenchant id 4 stored)";
                }
                const ObjectGuid guid = item->GetObjectGuid();
                p->SendLoot(guid, LOOT_DISENCHANTING);
                LootItem taken(765, LOOT_ITEM_TYPE_ITEM, 1);
                taken.is_looted = true;
                item->loot.items.push_back(taken);
                p->GetSession()->DoLootRelease(guid);
                const bool kept = p->GetInventoryMgr().GetItemByGuid(guid) != NULL;
                const uint32 got = Held(p, { 10938, 10940 });
                return Judge("disenchant", !kept && got > 0, "item " + Num(entry) + " kept " + Num(kept) + ", materials " + Num(got));
            }

            static std::string Container(Player* p)
            {
                Item* item = Give(p, 10834, 1);
                if (!item)
                {
                    return "container=INVALID(no room)";
                }
                const ObjectGuid guid = item->GetObjectGuid();
                p->SendLoot(guid, LOOT_CORPSE);
                p->GetSession()->DoLootRelease(guid);
                item = p->GetInventoryMgr().GetItemByGuid(guid);
                if (!item)
                {
                    return "container=BUG(destroyed with its two items still in it)";
                }
                p->SendLoot(guid, LOOT_CORPSE);
                Take(p, 0);
                Take(p, 1);
                WorldPacket money(CMSG_LOOT_MONEY, 0);
                LootHandlers::HandleLootMoney(*SessionOf(*p), money);
                p->GetSession()->DoLootRelease(guid);
                const bool gone = p->GetInventoryMgr().GetItemByGuid(guid) == NULL;
                const uint32 got = Held(p, { 10831, 10832 });
                return Judge("container", gone && got == 2, "kept when closed, gone when emptied " + Num(gone) + ", items held " + Num(got));
            }

            /// A saved container: taking an item, and taking the money, each mark it to be saved again.
            static std::string Marks(Player* p)
            {
                // the step before left him the one Fel Orb he may carry, and a take that is refused marks nothing
                p->DestroyItemCount(10831, 1, true);
                Item* item = Give(p, 10834, 1);
                if (!item)
                {
                    return "saveMarks=INVALID(no room)";
                }
                const ObjectGuid guid = item->GetObjectGuid();
                p->SendLoot(guid, LOOT_CORPSE);
                item->loot.gold = 100;

                Saved(item);
                Take(p, 0);
                const bool afterItem = item->GetState() == ITEM_CHANGED;

                Saved(item);
                WorldPacket data(CMSG_LOOT_MONEY, 0);
                LootHandlers::HandleLootMoney(*SessionOf(*p), data);
                const bool afterMoney = item->GetState() == ITEM_CHANGED;

                p->GetSession()->DoLootRelease(guid);
                return Judge("saveMarks", afterItem && afterMoney, "marked after an item " + Num(afterItem) + ", after money " + Num(afterMoney));
            }

            /// Leaves the item as a save leaves it, without writing anything.
            static void Saved(Item* item)
            {
                item->SetLootState(ITEM_LOOT_UNCHANGED);
                item->FSetState(ITEM_UNCHANGED);
            }

            static void Take(Player* p, uint8 slot)
            {
                WorldPacket data(CMSG_AUTOSTORE_LOOT_ITEM, 1);
                data << uint8(slot);
                LootHandlers::HandleAutostoreLootItem(*SessionOf(*p), data);
            }
        };

        /// 3292: the vendor check refuses an item its template list already holds.
        class TemplateDuplicate : public LootScenario
        {
        public:
            TemplateDuplicate() : LootScenario("vendor-template-duplicate", 3292) {}

            void Prepare() override
            {
                for (uint32 entry = 1; entry < 100000; ++entry)
                {
                    CreatureInfo const* info = ObjectMgr::GetCreatureTemplate(entry);
                    if (!info || !(info->NpcFlags & UNIT_NPC_FLAG_VENDOR) || !info->VendorTemplateId)
                    {
                        continue;
                    }
                    VendorItemData const* listed = sObjectMgr.GetNpcVendorTemplateItemList(info->VendorTemplateId);
                    if (!listed || listed->Empty() || listed->GetItem(0)->type != VENDOR_ITEM_TYPE_ITEM)
                    {
                        continue;
                    }
                    const uint32 item = listed->GetItem(0)->item;
                    VendorItemData const* own = sObjectMgr.GetNpcVendorItemList(entry);
                    if (item <= listed->GetItemCount() || (own && own->FindItem(item)))
                    {
                        continue;
                    }
                    std::vector<VendorItemProblem> problems;
                    const bool accepted = sObjectMgr.IsVendorItemValid(false, "npc_vendor", entry, item, 0, 0, 0, 0, &problems);
                    const bool said = !problems.empty() && problems[0].entry == int32(LANG_ITEM_ALREADY_IN_LIST);
                    Verdict(Judge("duplicate", !accepted && said, "creature " + Num(entry) + " item " + Num(item) + " accepted " +
                                  Num(accepted)));
                    return;
                }
                Verdict("duplicate=INVALID(no vendor with a template list)");
            }
        };

        /// 3293: a trainer's Archaeology teach spell resolves to the rank it teaches.
        class ArchaeologyTrainer : public LootScenario
        {
        public:
            ArchaeologyTrainer() : LootScenario("archaeology-trainer-spell", 3293) {}

            void Prepare() override
            {
                TrainerSpellData const* spells = sObjectMgr.GetNpcTrainerSpells(39718);
                TrainerSpell const* apprentice = spells ? spells->Find(80836) : NULL;
                if (!apprentice)
                {
                    Verdict("taught=INVALID(trainer 39718 has no 80836)");
                    return;
                }
                Verdict(Judge("taught", apprentice->learnedSpell == 78670 && apprentice->reqLevel == 20,
                              "spell " + Num(apprentice->learnedSpell) + ", level " + Num(apprentice->reqLevel)));
            }
        };

        /// 3294: the word after a spell start's cast flags is its second cast flags, and an item's purchase data is
        /// laid out as the client reads it.
        class Layouts : public LootScenario
        {
        public:
            Layouts() : LootScenario("packet-layouts", 3294) {}

            void Prepare() override
            {
                Player* p = SpawnPlayer(LP.x, LP.y, Ground(LP.x, LP.y, LP.z), 0.0f);
                if (!p)
                {
                    Verdict("castFlagsEx=INVALID(spawn failed) | purchaseData=INVALID(spawn failed)");
                    return;
                }
                uint32 entry = 0;
                for (uint32 id = 1; id < 100000 && !entry; ++id)
                {
                    ItemPrototype const* proto = ObjectMgr::GetItemPrototype(id);
                    if (proto && (proto->Flags & ITEM_FLAG_REFUNDABLE))
                    {
                        entry = id;
                    }
                }
                ItemPosCountVec dest;
                Item* item = NULL;
                if (entry && p->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, entry, 1) == EQUIP_ERR_OK)
                {
                    item = p->StoreNewItem(dest, entry, true);
                }

                m_rec.Begin(Name(), p, ObjectGuid(), TraceWatch());
                m_rec.Open("cast");
                p->CastSpell(p, 8690, false);
                std::vector<Recorder::Seen const*> starts = m_rec.SeenIn("cast", SMSG_SPELL_START);
                const std::string flags = CastFlagsEx(starts);
                p->Casting().InterruptNonMeleeSpells(false);

                m_rec.Open("purchase");
                std::string purchase = "purchaseData=INVALID(no refundable item stored)";
                if (item)
                {
                    WorldPacket data(CMSG_GET_ITEM_PURCHASE_DATA, 8);
                    data << item->GetObjectGuid();
                    // The data is told for a purchase that still holds its refund right.
                    uint32 cost = 1;
                    while (cost < sItemExtendedCostStore.GetNumRows() && !sItemExtendedCostStore.LookupEntry(cost))
                    {
                        ++cost;
                    }
                    item->SetRefund({ p->GetGUIDLow(), p->GetTotalPlayedTime(), 100, cost });
                    ItemRefundHandlers::HandlePurchaseData(*SessionOf(*p), data);
                    purchase = Purchase(m_rec.SeenIn("purchase", SMSG_SET_ITEM_PURCHASE_DATA), item->GetObjectGuid());
                }
                m_rec.End();
                Verdict(flags + " | " + purchase);
            }

        private:
            /// The word after the cast flags of a SPELL_START: two packed guids, the cast count, the spell, the flags.
            static std::string CastFlagsEx(std::vector<Recorder::Seen const*> const& starts)
            {
                if (starts.empty())
                {
                    return "castFlagsEx=INVALID(no SPELL_START)";
                }
                std::vector<uint8> const& d = starts[0]->payload;
                size_t at = 0;
                for (int g = 0; g < 2 && at < d.size(); ++g)
                {
                    uint8 mask = d[at++];
                    for (; mask; mask &= mask - 1)
                    {
                        ++at;
                    }
                }
                at += 1 + 4 + 4;
                if (at + 4 > d.size())
                {
                    return "castFlagsEx=INVALID(short packet)";
                }
                const uint32 ex = uint32(d[at]) | (uint32(d[at + 1]) << 8) | (uint32(d[at + 2]) << 16) | (uint32(d[at + 3]) << 24);
                return Judge("castFlagsEx", ex == 0, Num(ex));
            }

            /// The client's reading: a mask byte, then the guid bytes spread between the fields, then nothing left.
            static std::string Purchase(std::vector<Recorder::Seen const*> const& sent, ObjectGuid expected)
            {
                if (sent.empty())
                {
                    return "purchaseData=INVALID(no answer)";
                }
                std::vector<uint8> const& d = sent[0]->payload;
                const int maskOrder[8] = { 3, 5, 7, 6, 2, 4, 0, 1 };
                uint8 present[8] = { 0 };
                uint8 bytes[8] = { 0 };
                size_t at = 0;
                for (int i = 0; i < 8 && !d.empty(); ++i)
                {
                    present[maskOrder[i]] = (d[0] >> (7 - i)) & 1;
                }
                at = 1;
                size_t guidBytes = 0;
                for (int i = 0; i < 8; ++i)
                {
                    guidBytes += present[i];
                }
                const size_t length = 1 + guidBytes + 4 + 5 * 8 + 5 * 8 + 4 + 4;
                auto take = [&](int i)
                {
                    if (present[i] && at < d.size())
                    {
                        bytes[i] = d[at++] ^ 1;
                    }
                };
                take(7);
                at += 4 + 5 * 8;
                take(6); take(4); take(3); take(2);
                at += 5 * 8;
                take(1); take(5);
                at += 4;
                take(0);
                at += 4;

                uint64 raw = 0;
                for (int i = 0; i < 8; ++i)
                {
                    raw |= uint64(bytes[i]) << (8 * i);
                }
                const bool ok = d.size() == length && at == length && raw == expected.GetRawValue();
                return Judge("purchaseData", ok, "bytes " + Num(uint32(d.size())) + " of " + Num(uint32(length)) +
                             ", guid read " + Num(raw == expected.GetRawValue()));
            }

            QuestRecorder m_rec;
        };
    }

    namespace
    {
        /// 3295: an alchemist who knows a flask's recipe gets 80 more of its stat for two hours; a flask whose recipe
        /// they do not know gives what anyone gets. An older flask and an elixir whose recipes they know give their
        /// own extra (47 spell power on the Frost Wyrm's 125, 650 health on Stoneblood's 1300, 40 mastery rating on the
        /// Master's 225), and an older
        /// flask they cannot brew gives the normal amount.
        class OwnFlask : public LootScenario
        {
        public:
            OwnFlask() : LootScenario("mixology-own-flask", 3295) {}

            void Prepare() override
            {
                Player* p = SpawnPlayer(LP.x, LP.y, Ground(LP.x, LP.y, LP.z), 0.0f);
                if (!p)
                {
                    Verdict("known=INVALID(spawn failed) | unknown=INVALID(spawn failed)");
                    return;
                }
                p->learnSpell(80723, false);                    // the recipe of Titanic Strength
                p->learnSpell(53901, false);                    // the recipe of the Frost Wyrm
                p->learnSpell(80497, false);                    // the recipe of the Master
                p->learnSpell(53902, false);                    // the recipe of Stoneblood
                std::string verdict = Drink(p, "known", 79472, 380, 7200000);
                verdict += " | " + Drink(p, "unknown", 79470, 300, 3600000);
                verdict += " | " + Drink(p, "olderKnown", 53755, 172, 7200000);
                verdict += " | " + Drink(p, "olderUnknown", 53760, 180, 3600000);
                verdict += " | " + Drink(p, "elixirKnown", 79635, 265, 7200000);
                verdict += " | " + Drink(p, "healthKnown", 53758, 1950, 7200000);
                Verdict(verdict);
            }

        private:
            static std::string Drink(Player* p, char const* name, uint32 flask, int32 amount, int32 duration)
            {
                p->RemoveAllSpellCooldown();              // the flasks share a category cooldown of a second
                p->CastSpell(p, flask, true);
                Aura const* aura = p->Auras().GetAura(flask, EFFECT_INDEX_0);
                if (!aura)
                {
                    return std::string(name) + "=INVALID(no aura)";
                }
                const int32 seen = aura->GetModifier()->m_amount, lasts = aura->GetAuraMaxDuration();
                return Judge(name, seen == amount && lasts == duration, "amount " + Num(seen) + ", ms " + Num(lasts));
            }
        };

        /// 3767: a purchase at a trainer (50567, spell 2551, which teaches Cooking, 2550) shows the trainer's visual kit
        /// (179) and the buyer's (362) to the buyer and to a player who stands near, once each.
        class TrainerEffectsSeen : public LootScenario
        {
        public:
            TrainerEffectsSeen() : LootScenario("trainer-effects-seen", 3767) {}

            void Prepare() override
            {
                Player* buyer = SpawnPlayer(LP.x, LP.y, Ground(LP.x, LP.y, LP.z), 0.0f);
                Player* other = SpawnPlayer(LP.x, LP.y + 8.0f, Ground(LP.x, LP.y + 8.0f, LP.z), 0.0f);
                Creature* trainer = Spawn(50567, LP.x + 2.0f, LP.y, Ground(LP.x + 2.0f, LP.y, LP.z), 3.14f);
                if (!buyer || !other || !trainer)
                {
                    Verdict("effects=INVALID(spawn failed)");
                    return;
                }
                StagePlan plan;
                plan.level = 85;
                if (!StagePlayer(*buyer, plan))
                {
                    Verdict("effects=INVALID(stage)");
                    return;
                }
                buyer->SetMoney(100000);
                Kits own, beside;
                SessionOf(*buyer)->SetSocketlessSink(&Count, &own);
                SessionOf(*other)->SetSocketlessSink(&Count, &beside);
                WorldPacket data(CMSG_TRAINER_BUY_SPELL, 16);
                data << trainer->GetObjectGuid() << uint32(0) << uint32(2551);
                NpcHandlers::HandleTrainerBuySpell(*SessionOf(*buyer), data);
                SessionOf(*buyer)->SetSocketlessSink(NULL, NULL);
                SessionOf(*other)->SetSocketlessSink(NULL, NULL);
                Verdict(Judge("effects", buyer->HasSpell(2550) && own.trainer == 1 && own.buyer == 1 &&
                              beside.trainer == 1 && beside.buyer == 1,
                              "learned " + Num(buyer->HasSpell(2550)) + ", buyer " + Num(own.trainer) + "/" + Num(own.buyer) +
                              ", near " + Num(beside.trainer) + "/" + Num(beside.buyer)));
            }

        private:
            struct Kits
            {
                uint32 trainer = 0;
                uint32 buyer = 0;
            };

            static void Count(void* context, WorldPacket const& packet)
            {
                if (packet.GetOpcode() != SMSG_PLAY_SPELL_VISUAL_KIT || packet.size() < 8)
                {
                    return;
                }
                uint8 const* d = packet.contents();
                uint32 const kit = uint32(d[4]) | (uint32(d[5]) << 8) | (uint32(d[6]) << 16) | (uint32(d[7]) << 24);
                static_cast<Kits*>(context)->trainer += kit == 179 ? 1 : 0;
                static_cast<Kits*>(context)->buyer += kit == 362 ? 1 : 0;
            }
        };
    }

    void RegisterLootAndPacketsScenarios(Runner& r)
    {
        r.Register(new UntappedCorpse());
        r.Register(new ItemWindow());
        r.Register(new TemplateDuplicate());
        r.Register(new ArchaeologyTrainer());
        r.Register(new Layouts());
        r.Register(new OwnFlask());
        r.Register(new TrainerEffectsSeen());
    }
}
