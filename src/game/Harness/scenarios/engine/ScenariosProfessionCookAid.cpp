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
 * @file ScenariosProfessionCookAid.cpp
 * @brief Cooking and First Aid in play (4720 to 4727): cooking at a fire, a feast eaten by two, bandages,
 * anti-venom and the feasts of size. Casts, items and the feast are the client's packets.
 */

#include "Harness/Scenario.h"
#include "Harness/Harness.h"
#include "entities/gameobject/GameObject.h"
#include "entities/item/Item.h"
#include "entities/player/Player.h"
#include "entities/player/PlayerRegistry.h"
#include "entities/player/inventory/InventoryMgr.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCasting.h"
#include "entities/unit/UnitCombat.h"
#include "data/dbc/DBCStores.h"
#include "session/OpcodeTable.h"
#include "session/WorldSession.h"
#include "session/handlers/spells/SpellHandlers.h"
#include "session/packets/spells/CastTargetsPacket.h"
#include "social/groups/Group.h"
#include "spells/auras/SpellAuras.h"
#include "spells/pipeline/Spell.h"
#include "Opcodes.h"
#include "WorldPacket.h"

#include <cmath>
#include <memory>
#include <string>

namespace Harness
{
    namespace
    {
        const Pt AP = { -3122.6f, -261.3f, 46.0f };

        const uint32 kCookingFire = 818;
        const uint32 kWolfMeat = 2538;                      // Charred Wolf Meat, needs a cooking fire
        const uint32 kStringyMeat = 2672;                   // its reagent
        const uint32 kCharredMeat = 2679;
        const uint32 kCozyFire = 7353;
        const uint32 kLinenItem = 1251;
        const uint32 kLinen = 746;                          // the Linen Bandage's heal
        const uint32 kBandaged = 11196;                     // Recently Bandaged
        const uint32 kFeastItem = 62289;                    // Broiled Dragon Feast
        const uint32 kFeast = 87643;
        const uint32 kBarbecueEat = 87916;
        const uint32 kWellFedStrength = 87556;
        const uint32 kWellFedIntellect = 87558;

        std::string Num(int64 v) { return std::to_string(v); }

        std::string Judge(char const* name, bool ok, std::string const& seen)
        {
            return std::string(name) + (ok ? "=OK(" : "=BUG(") + seen + ")";
        }

        class CookAidScenario : public Scenario
        {
        public:
            CookAidScenario(char const* name, int order) : Scenario(name, order) {}
            bool UsesPlayer() const override { return true; }

        protected:
            /// A level 85 player `off` yards along x with both skills at 525, his cast failures heard.
            Player* Stand(float off = 0.0f, uint8 classId = CLASS_WARRIOR)
            {
                Player* p = SpawnPlayer(AP.x + off, AP.y, Ground(AP.x + off, AP.y, AP.z), 0.0f, classId);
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
                p->SetSkill(SKILL_COOKING, 525, 525);
                p->SetSkill(SKILL_FIRST_AID, 525, 525);
                SessionOf(*p)->SetSocketlessSink(&CookAidScenario::Heard, this);
                return p;
            }

            void Done(std::initializer_list<ObjectGuid> players, std::string const& body)
            {
                for (ObjectGuid const& guid : players)
                {
                    if (Player* p = sPlayerRegistry.Find(guid))
                    {
                        SessionOf(*p)->SetSocketlessSink(NULL, NULL);
                    }
                }
                Verdict(body);
            }

            static bool Give(Player& p, uint32 entry, uint32 count = 1)
            {
                ItemPosCountVec dest;
                return p.CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, entry, count) == EQUIP_ERR_OK &&
                       p.StoreNewItem(dest, entry, true);
            }

            static uint32 Held(Player& p, uint32 entry) { return p.GetInventoryMgr().GetItemCount(entry); }

            /// CMSG_CAST_SPELL on the caster himself.
            void Cast(Player& p, uint32 spell)
            {
                m_failure = 0;
                SpellCastTargets targets;
                targets.setUnitTarget(&p);
                WorldPacket packet(CMSG_CAST_SPELL, 64);
                packet << uint8(1) << uint32(spell) << uint32(0) << uint8(0);
                WriteCastTargets(packet, targets);
                SpellHandlers::HandleCastSpell(*SessionOf(p), packet);
            }

            /// CMSG_USE_ITEM of an item he holds, aimed at `target`.
            void Use(Player& p, uint32 itemEntry, uint32 spell, Unit& target)
            {
                m_failure = 0;
                Item* item = p.GetInventoryMgr().GetItemByEntry(itemEntry);
                if (!item)
                {
                    return;
                }
                SpellCastTargets targets;
                targets.setUnitTarget(&target);
                WorldPacket packet(CMSG_USE_ITEM, 32);
                packet << uint8(item->GetBagSlot()) << uint8(item->GetSlot()) << uint8(1) << uint32(spell);
                packet << item->GetObjectGuid() << uint32(0) << uint8(0);
                WriteCastTargets(packet, targets);
                SpellHandlers::HandleUseItem(*SessionOf(p), packet);
            }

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
                static_cast<CookAidScenario*>(context)->m_failure = result;
            }
        };

        /// 4720: without a cooking fire a dish is refused and keeps its meat; at a fire of one's own it is made, and
        /// the fire warms (Cozy Fire).
        class CookAtAFire : public CookAidScenario
        {
        public:
            CookAtAFire() : CookAidScenario("cook-at-a-fire", 4720) {}

            void Prepare() override
            {
                Player* p = Stand();
                if (!p || !Give(*p, kStringyMeat, 2))
                {
                    Done({}, "refused=INVALID(spawn or store failed)");
                    return;
                }
                p->learnSpell(kWolfMeat, false);
                p->learnSpell(kCookingFire, false);
                m_player = p->GetObjectGuid();
                Cast(*p, kWolfMeat);
                At(6000, [this]()
                {
                    Player* p = sPlayerRegistry.Find(m_player);
                    if (!p)
                    {
                        Done({}, "refused=INVALID(the player was gone)");
                        return;
                    }
                    m_refused = Judge("refused", Held(*p, kStringyMeat) == 2 && !Held(*p, kCharredMeat) &&
                                      m_failure == SPELL_FAILED_REQUIRES_SPELL_FOCUS,
                                      "meat " + Num(Held(*p, kStringyMeat)) + ", answer " + Num(m_failure));
                    Cast(*p, kCookingFire);
                });
                At(12000, [this]()
                {
                    if (Player* p = sPlayerRegistry.Find(m_player))
                    {
                        Cast(*p, kWolfMeat);
                    }
                });
                At(20000, [this]()
                {
                    Player* p = sPlayerRegistry.Find(m_player);
                    if (!p)
                    {
                        Done({}, "cooked=INVALID(the player was gone)");
                        return;
                    }
                    Done({ m_player }, m_refused + " | " +
                         Judge("cooked", Held(*p, kCharredMeat) >= 1 && Held(*p, kStringyMeat) == 1,
                               "dishes " + Num(Held(*p, kCharredMeat)) + ", meat " + Num(Held(*p, kStringyMeat)) +
                               ", answer " + Num(m_failure)) + " | " +
                         Judge("warm", p->Auras().HasAura(kCozyFire),
                               "Cozy Fire " + Num(p->Auras().HasAura(kCozyFire))));
                });
            }

        private:
            ObjectGuid m_player;
            std::string m_refused;
        };

        /// 4721: a Broiled Dragon Feast set out is eaten by its cook and by a second member of his party, each well fed
        /// by his role after ten seconds; a stranger gets nothing from it.
        class FeastForTwo : public CookAidScenario
        {
        public:
            FeastForTwo() : CookAidScenario("feast-eaten-by-two", 4721) {}

            void Prepare() override
            {
                Player* cook = Stand();
                Player* friendly = Stand(1.0f, CLASS_PRIEST);
                Player* stranger = Stand(-1.0f);
                if (!cook || !friendly || !stranger || !Give(*cook, kFeastItem))
                {
                    Done({}, "feast=INVALID(spawn or store failed)");
                    return;
                }
                m_group.reset(new Group());
                cook->SetGroup(m_group.get(), 0);
                friendly->SetGroup(m_group.get(), 0);
                m_cook = cook->GetObjectGuid();
                m_friend = friendly->GetObjectGuid();
                m_stranger = stranger->GetObjectGuid();
                Use(*cook, kFeastItem, kFeast, *cook);
                At(2000, [this]()
                {
                    Player* cook = sPlayerRegistry.Find(m_cook);
                    Player* friendly = sPlayerRegistry.Find(m_friend);
                    Player* stranger = sPlayerRegistry.Find(m_stranger);
                    GameObject* table = cook ? cook->Casting().GetGameObject(kFeast) : NULL;
                    if (!table || !friendly || !stranger)
                    {
                        return;
                    }
                    m_setOut = true;
                    for (Player* eater : { cook, friendly, stranger })
                    {
                        WorldPacket packet(CMSG_GAMEOBJ_USE, 8);
                        packet << table->GetObjectGuid();
                        opcodeTable[CMSG_GAMEOBJ_USE].handler(*SessionOf(*eater), packet);
                    }
                });
                At(16000, [this]()
                {
                    Player* cook = sPlayerRegistry.Find(m_cook);
                    Player* friendly = sPlayerRegistry.Find(m_friend);
                    Player* stranger = sPlayerRegistry.Find(m_stranger);
                    std::string body = "feast=INVALID(a player was gone)";
                    if (cook && friendly && stranger)
                    {
                        bool const fed = cook->Auras().HasAura(kWellFedStrength);
                        bool const second = friendly->Auras().HasAura(kWellFedIntellect);
                        bool const none = !stranger->Auras().HasAura(kWellFedStrength);
                        body = Judge("feast", m_setOut, "set out " + Num(m_setOut)) + " | " +
                               Judge("cook", fed, "Well Fed " + Num(fed)) + " | " +
                               Judge("second", second, "Well Fed " + Num(second)) + " | " +
                               Judge("stranger", none, "refused " + Num(none));
                        cook->SetGroup(NULL);
                        friendly->SetGroup(NULL);
                    }
                    Done({ m_cook, m_friend, m_stranger }, body);
                });
            }

        private:
            ObjectGuid m_cook, m_friend, m_stranger;
            std::unique_ptr<Group> m_group;
            bool m_setOut = false;
        };

        /// 4722: eating from a Goblin Barbecue gives the Well Fed of one's role after ten seconds.
        class BarbecueWellFed : public CookAidScenario
        {
        public:
            BarbecueWellFed() : CookAidScenario("goblin-barbecue-well-fed", 4722) {}

            void Prepare() override
            {
                Player* arms = Stand();
                Player* priest = Stand(2.0f, CLASS_PRIEST);
                if (!arms || !priest)
                {
                    Done({}, "warrior=INVALID(spawn failed)");
                    return;
                }
                m_arms = arms->GetObjectGuid();
                m_priest = priest->GetObjectGuid();
                arms->CastSpell(arms, kBarbecueEat, true);  // what the barbecue object casts on its user
                priest->CastSpell(priest, kBarbecueEat, true);
                At(11000, [this]()
                {
                    Player* arms = sPlayerRegistry.Find(m_arms);
                    Player* priest = sPlayerRegistry.Find(m_priest);
                    if (!arms || !priest)
                    {
                        Done({}, "warrior=INVALID(a player was gone)");
                        return;
                    }
                    bool const strength = arms->Auras().HasAura(kWellFedStrength);
                    bool const intellect = priest->Auras().HasAura(kWellFedIntellect);
                    Done({ m_arms, m_priest }, Judge("warrior", strength, "Well Fed " + Num(strength)) + " | " +
                         Judge("priest", intellect, "Well Fed " + Num(intellect)));
                });
            }

        private:
            ObjectGuid m_arms, m_priest;
        };

        /// 4723: a Linen Bandage on oneself channels, leaves Recently Bandaged, and is refused while that holds,
        /// keeping the bandage.
        class BandageOnce : public CookAidScenario
        {
        public:
            BandageOnce() : CookAidScenario("bandage-recently-bandaged", 4723) {}

            void Prepare() override
            {
                Player* p = Stand();
                if (!p || !Give(*p, kLinenItem, 3))
                {
                    Done({}, "used=INVALID(spawn or store failed)");
                    return;
                }
                p->SetHealth(p->GetMaxHealth() / 2);
                m_player = p->GetObjectGuid();
                Use(*p, kLinenItem, kLinen, *p);
                At(2000, [this]()
                {
                    Player* p = sPlayerRegistry.Find(m_player);
                    if (!p)
                    {
                        Done({}, "used=INVALID(the player was gone)");
                        return;
                    }
                    bool const channel = p->Auras().HasAura(kLinen);
                    bool const marked = p->Auras().HasAura(kBandaged);
                    m_used = Judge("used", channel && marked && Held(*p, kLinenItem) == 2,
                                   "healing " + Num(channel) + ", Recently Bandaged " + Num(marked) + ", left " +
                                   Num(Held(*p, kLinenItem)));
                });
                At(10000, [this]()
                {
                    Player* p = sPlayerRegistry.Find(m_player);
                    if (!p)
                    {
                        Done({}, "again=INVALID(the player was gone)");
                        return;
                    }
                    Use(*p, kLinenItem, kLinen, *p);
                    Done({ m_player }, m_used + " | " +
                         Judge("again", m_failure == SPELL_FAILED_TARGET_AURASTATE && !p->Auras().HasAura(kLinen) &&
                               Held(*p, kLinenItem) == 2,
                               "answer " + Num(m_failure) + ", left " + Num(Held(*p, kLinenItem))));
                });
            }

        private:
            ObjectGuid m_player;
            std::string m_used;
        };

        /// 4724: a bandage on another player heals him over its time and marks him, not the one who bandaged, who may
        /// still bandage himself. The heal is measured against a third player as hurt who is not bandaged.
        class BandageAnother : public CookAidScenario
        {
        public:
            BandageAnother() : CookAidScenario("bandage-another-player", 4724) {}

            void Prepare() override
            {
                Player* medic = Stand();
                Player* hurt = Stand(2.0f);
                Player* control = Stand(4.0f);
                if (!medic || !hurt || !control || !Give(*medic, kLinenItem, 3))
                {
                    Done({}, "marked=INVALID(spawn or store failed)");
                    return;
                }
                hurt->SetHealth(hurt->GetMaxHealth() / 2);
                control->SetHealth(control->GetMaxHealth() / 2);
                m_medic = medic->GetObjectGuid();
                m_hurt = hurt->GetObjectGuid();
                m_control = control->GetObjectGuid();
                Use(*medic, kLinenItem, kLinen, *hurt);
                At(9000, [this]()
                {
                    Player* medic = sPlayerRegistry.Find(m_medic);
                    Player* hurt = sPlayerRegistry.Find(m_hurt);
                    Player* control = sPlayerRegistry.Find(m_control);
                    if (!medic || !hurt || !control)
                    {
                        Done({}, "marked=INVALID(a player was gone)");
                        return;
                    }
                    int64 const healed = int64(hurt->GetHealth()) - int64(control->GetHealth());
                    bool const marked = hurt->Auras().HasAura(kBandaged) && !medic->Auras().HasAura(kBandaged);
                    std::string const first = Judge("marked", marked, "only the hurt one " + Num(marked)) + " | " +
                                              Judge("healed", healed >= 66 && healed <= 90, "over the other " +
                                                    Num(healed));
                    Use(*medic, kLinenItem, kLinen, *hurt);
                    bool const refused = m_failure == SPELL_FAILED_TARGET_AURASTATE;
                    Use(*medic, kLinenItem, kLinen, *medic);
                    bool const own = !m_failure;
                    Done({ m_medic, m_hurt, m_control }, first + " | " +
                         Judge("refused", refused, "second on him refused " + Num(refused)) + " | " +
                         Judge("own", own, "on himself allowed " + Num(own)));
                });
            }

        private:
            ObjectGuid m_medic, m_hurt, m_control;
        };

        /// 4725: damage breaks a bandage, and Recently Bandaged stays.
        class BandageBroken : public CookAidScenario
        {
        public:
            BandageBroken() : CookAidScenario("bandage-broken-by-damage", 4725) {}

            void Prepare() override
            {
                Player* p = Stand();
                Player* other = Stand(2.0f);
                if (!p || !other || !Give(*p, kLinenItem))
                {
                    Done({}, "broken=INVALID(spawn or store failed)");
                    return;
                }
                p->SetHealth(p->GetMaxHealth() / 2);
                m_player = p->GetObjectGuid();
                m_other = other->GetObjectGuid();
                Use(*p, kLinenItem, kLinen, *p);
                At(2000, [this]()
                {
                    Player* p = sPlayerRegistry.Find(m_player);
                    Player* other = sPlayerRegistry.Find(m_other);
                    if (!p || !other)
                    {
                        return;
                    }
                    m_held = p->Auras().HasAura(kLinen);
                    other->Combat().DealDamage(p, 10, NULL, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, NULL, false);
                });
                At(3000, [this]()
                {
                    Player* p = sPlayerRegistry.Find(m_player);
                    if (!p)
                    {
                        Done({}, "broken=INVALID(the player was gone)");
                        return;
                    }
                    bool const gone = !p->Auras().HasAura(kLinen);
                    bool const marked = p->Auras().HasAura(kBandaged);
                    Done({ m_player, m_other }, Judge("broken", m_held && gone, "held " + Num(m_held) + ", gone " +
                         Num(gone)) + " | " + Judge("marked", marked, "Recently Bandaged " + Num(marked)));
                });
            }

        private:
            ObjectGuid m_player, m_other;
            bool m_held = false;
        };

        /// 4726: Anti-Venom (poisons to level 25) takes a poison of level 17 and leaves one of 30 and one of 50; Strong
        /// Anti-Venom (35) then takes the 30, and Powerful (60) the 50. Three icons, as poisons of one icon replace each
        /// other.
        class AntiVenom : public CookAidScenario
        {
        public:
            AntiVenom() : CookAidScenario("anti-venom-by-level", 4726) {}

            void Prepare() override
            {
                Player* p = Stand();
                if (!p || !Give(*p, 6452) || !Give(*p, 6453) || !Give(*p, 19440) || !Poison(*p, kLow) ||
                    !Poison(*p, kMiddle) || !Poison(*p, kHigh) || Held(*p) != "111")
                {
                    Done({}, "weak=INVALID(spawn, store or poison failed)");
                    return;
                }
                m_player = p->GetObjectGuid();
                Use(*p, 6452, 7932, *p);
                Step(3000, "weak", "011", 6453, 7933);
                Step(6000, "strong", "001", 19440, 23786);
                At(9000, [this]()
                {
                    Player* p = sPlayerRegistry.Find(m_player);
                    if (!p)
                    {
                        Done({}, "powerful=INVALID(the player was gone)");
                        return;
                    }
                    Done({ m_player }, m_seen + Judge("powerful", Held(*p) == "000", "poisons " + Held(*p)));
                });
            }

        private:
            static const uint32 kLow = 3396;                // Corrosive Poison, level 17
            static const uint32 kMiddle = 14795;            // Venomhide Poison, level 30
            static const uint32 kHigh = 18949;              // Atal'ai Poison, level 50

            /// The poison's auras on him, as the poisoner's cast would leave them.
            static bool Poison(Player& p, uint32 spell)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                if (!info)
                {
                    return false;
                }
                SpellAuraHolder* holder = CreateSpellAuraHolder(info, &p, &p);
                for (uint32 i = 0; i < MAX_EFFECT_INDEX; ++i)
                {
                    SpellEffectEntry const* effect = info->GetSpellEffect(SpellEffectIndex(i));
                    if (effect && effect->EffectAura)
                    {
                        holder->AddAura(CreateAura(info, SpellEffectIndex(i), NULL, holder, &p), SpellEffectIndex(i));
                    }
                }
                if (!p.Auras().AddSpellAuraHolder(holder))
                {
                    delete holder;
                    return false;
                }
                return true;
            }

            /// Which of the three he still has, low to high, one digit each.
            static std::string Held(Player& p)
            {
                return Num(p.Auras().HasAura(kLow)) + Num(p.Auras().HasAura(kMiddle)) + Num(p.Auras().HasAura(kHigh));
            }

            /// At `ms`: judges the poisons left against `expected`, then uses the next anti-venom.
            void Step(uint32 ms, char const* name, char const* expected, uint32 nextItem, uint32 nextSpell)
            {
                At(ms, [this, name, expected, nextItem, nextSpell]()
                {
                    Player* p = sPlayerRegistry.Find(m_player);
                    if (p)
                    {
                        m_seen += Judge(name, Held(*p) == expected, "poisons " + Held(*p)) + " | ";
                        Use(*p, nextItem, nextSpell, *p);
                    }
                });
            }

            ObjectGuid m_player;
            std::string m_seen;
        };

        /// 4727: after ten seconds of a Gigantic Feast the eater is three tenths larger, of a Small Feast three tenths
        /// smaller.
        class FeastsOfSize : public CookAidScenario
        {
        public:
            FeastsOfSize() : CookAidScenario("feasts-of-size", 4727) {}

            void Prepare() override
            {
                Player* big = Stand();
                Player* little = Stand(2.0f);
                if (!big || !little)
                {
                    Done({}, "larger=INVALID(spawn failed)");
                    return;
                }
                m_big = big->GetObjectGuid();
                m_little = little->GetObjectGuid();
                m_bigScale = big->GetFloatValue(OBJECT_FIELD_SCALE_X);
                m_littleScale = little->GetFloatValue(OBJECT_FIELD_SCALE_X);
                big->CastSpell(big, 58466, true);           // what the feast object casts on its user
                little->CastSpell(little, 58475, true);
                At(11000, [this]()
                {
                    Player* big = sPlayerRegistry.Find(m_big);
                    Player* little = sPlayerRegistry.Find(m_little);
                    if (!big || !little)
                    {
                        Done({}, "larger=INVALID(a player was gone)");
                        return;
                    }
                    Done({ m_big, m_little }, Sized("larger", *big, 58468, m_bigScale * 1.3f) + " | " +
                         Sized("smaller", *little, 58479, m_littleScale * 0.7f));
                });
            }

        private:
            static std::string Sized(char const* name, Player& p, uint32 buff, float expected)
            {
                float const scale = p.GetFloatValue(OBJECT_FIELD_SCALE_X);
                bool const held = p.Auras().HasAura(buff);
                return Judge(name, held && std::fabs(scale - expected) < 0.01f,
                             "buff " + Num(held) + ", size in percent " + Num(int64(scale * 100.0f + 0.5f)));
            }

            ObjectGuid m_big, m_little;
            float m_bigScale = 0.0f;
            float m_littleScale = 0.0f;
        };
    }

    void RegisterProfessionCookAidScenarios(Runner& r)
    {
        r.Register(new CookAtAFire());
        r.Register(new FeastForTwo());
        r.Register(new BarbecueWellFed());
        r.Register(new BandageOnce());
        r.Register(new BandageAnother());
        r.Register(new BandageBroken());
        r.Register(new AntiVenom());
        r.Register(new FeastsOfSize());
    }
}
