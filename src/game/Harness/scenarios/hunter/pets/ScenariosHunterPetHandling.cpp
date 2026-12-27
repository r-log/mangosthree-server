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

#include "Harness/StagedHunterPet.h"
#include "Harness/scenarios/hunter/HunterScenarioHelpers.h"
#include "data/dbc/DBCStores.h"
#include "data/world/ItemPrototype.h"
#include "entities/item/Item.h"
#include "entities/player/Player.h"
#include "entities/player/inventory/InventoryMgr.h"
#include "spells/pipeline/Spell.h"

#include <cmath>
#include <string>
#include <vector>

/**
 * @file ScenariosHunterPetHandling.cpp
 * @brief How a hunter comes by his pet and keeps it: the level and stance of a tamed beast (2700), the level that
 * follows his (2701), the pet a new hunter starts with (2702) and what food heals (2703).
 */

namespace Harness
{
    namespace
    {
        /// What the four scenarios share: one step, whose act does the work and whose read keeps the value.
        class HunterPetHandling : public StagedHunterPetScenario
        {
        public:
            HunterPetHandling(char const* name, int order, char const* ownCategory)
                : StagedHunterPetScenario(name, order, ownCategory) {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            static char const* StanceOf(Pet& pet)
            {
                switch (pet.GetCharmInfo()->GetReactState())
                {
                    case REACT_PASSIVE:     return "passive";
                    case REACT_DEFENSIVE:   return "defensive";
                    case REACT_AGGRESSIVE:  return "aggressive";
                    case REACT_ASSIST:      return "assist";
                }
                return "other";
            }

            /// `m_value` against the OK line `expected`; `detail` says what that line means.
            std::string Verdict(char const* expected, char const* detail) const
            {
                EndForced();
                if (m_value.empty())
                {
                    return "BUG(no pet was made and read)";
                }
                return m_value + (m_value == expected ? "(OK: " : "(BUG: ") + detail + ")";
            }

            static constexpr uint32 kActMs = 1500;

            std::string m_value;
        };

        /**
         * S2700 `hunter-pet-tame-level`: a level 85 orc hunter tames a cat of level 60 by 13481, the spell Tame Beast
         * 1515 triggers when its channel ends. The pet is read 1.5 s later and its saved row deleted with it.
         *
         * `level=<n>,stance=<stance>,focus=<n>`. BUG on master `level=80,stance=defensive,focus=0` (at most five levels
         * behind him; a warrior holds no focus), OK `level=85,stance=assist,focus=100`.
         */
        class HunterPetTameLevel : public HunterPetHandling
        {
        public:
            HunterPetTameLevel() : HunterPetHandling("hunter-pet-tame-level", 2700, "hunterPetTameLevel") {}

        protected:
            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = HunterPrints({
// 1515: 49 fields, fnv 948418b3
{ 1515, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 23 }, { "eff1.EffectAuraPeriod", 10000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 13481 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 13481: 26 fields, fnv 38f176c1
{ 13481, { { "eff0.present", 1 }, { "eff0.Effect", 55 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1065353216 }, { "eff0.ImplicitTarget_0", 77 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
                AppendPetPrints(prints, FAMILY_CAT);
                return prints;
            }

            void ReadOwn(St& /*st*/, uint32 /*k*/, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (!p)
                {
                    return;
                }
                if (!atRead)
                {
                    float const x = p->Where().X() + kBeastYards * std::cos(p->Where().Facing());
                    float const y = p->Where().Y() + kBeastYards * std::sin(p->Where().Facing());
                    Creature* beast = SpawnTarget(EntryOf(FAMILY_CAT), kBeastLevel, x, y,
                                                  Ground(x, y, p->Where().Z()), 0.0f);
                    if (beast)
                    {
                        p->CastSpell(beast, kTamed, true, NULL, NULL, ObjectGuid(),
                                     sSpellStore.LookupEntry(kTameBeast));
                    }
                    return;
                }
                if (Pet* pet = PetOf(*p))
                {
                    m_value = "level=" + std::to_string(pet->getLevel()) + ",stance=" + StanceOf(*pet) +
                              ",focus=" + std::to_string(PetFocus(*pet));
                    m_rec.Note(m_value);
                    EndSavedPet(*p);
                }
            }

            std::string Own(St const& /*st*/) const override
            {
                return Verdict("level=85,stance=assist,focus=100",
                               "a tamed beast has its hunter's level, assists him and starts with full focus");
            }

        private:
            static constexpr uint32 kTameBeast = 1515;
            static constexpr uint32 kTamed = 13481;
            static constexpr uint32 kBeastLevel = 60;
            static constexpr float kBeastYards = 5.0f;
        };

        /**
         * S2701 `hunter-pet-follows-level`: a level 85 orc hunter's cat of level 82 takes the level it is given
         * (Pet::SynchronizeLevelWithOwner, as at a level-up and a load); then the same pet put at 70.
         *
         * `<level>,<level>`. BUG on master `82,80` (kept within five levels below him), OK `85,85`.
         */
        class HunterPetFollowsLevel : public HunterPetHandling
        {
        public:
            HunterPetFollowsLevel() : HunterPetHandling("hunter-pet-follows-level", 2701, "hunterPetFollowsLevel") {}

        protected:
            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = HunterPrints();
                AppendPetPrints(prints, FAMILY_CAT);
                return prints;
            }

            void ReadOwn(St& /*st*/, uint32 /*k*/, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (atRead || !p)
                {
                    return;
                }
                PetPlan plan;
                plan.level = 82;
                Pet* pet = BuildHunterPet(*p, plan);
                if (!pet)
                {
                    return;
                }
                pet->SynchronizeLevelWithOwner();
                uint32 const fromAbove = pet->getLevel();
                pet->GivePetLevel(70);
                pet->SynchronizeLevelWithOwner();
                m_value = std::to_string(fromAbove) + "," + std::to_string(pet->getLevel());
                m_rec.Note(m_value);
                EndPet(*p);
            }

            std::string Own(St const& /*st*/) const override
            {
                return Verdict("85,85", "a hunter's pet has its hunter's level, from 82 and from 70");
            }
        };

        /**
         * S2702 `hunter-pet-starting`: a second hunter of level 1 casts Summon Pet 79597, the pet a new orc hunter is
         * given. Its power and stance are read 1.5 s later and its saved row deleted with it.
         *
         * `power=<power>,stance=<stance>`. BUG on master `power=rage,stance=passive` (record: its creature's power),
         * OK `power=focus,stance=assist`.
         */
        class HunterPetStarting : public HunterPetHandling
        {
        public:
            HunterPetStarting() : HunterPetHandling("hunter-pet-starting", 2702, "hunterPetStarting") {}

        protected:
            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = HunterPrints({
// 79597: 26 fields, fnv cb740d0f
{ 79597, { { "eff0.present", 1 }, { "eff0.Effect", 153 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 42717 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
                AppendPetPrints(prints, 0);
                return prints;
            }

            void ReadOwn(St& /*st*/, uint32 /*k*/, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (!p)
                {
                    return;
                }
                if (!atRead)
                {
                    m_newHunter = FriendCaster(CLASS_HUNTER, 1);
                    if (m_newHunter)
                    {
                        m_newHunter->CastSpell(m_newHunter, kSummonPet, true);
                    }
                    return;
                }
                if (Pet* pet = m_newHunter ? PetOf(*m_newHunter) : NULL)
                {
                    Powers const type = pet->GetPowerType();
                    std::string const power = type == POWER_FOCUS ? "focus" : type == POWER_RAGE ? "rage" : "other";
                    m_value = "power=" + power + ",stance=" + StanceOf(*pet);
                    m_rec.Note(m_value);
                    EndSavedPet(*m_newHunter);
                }
                GroupBreak(*p);
            }

            std::string Own(St const& /*st*/) const override
            {
                return Verdict("power=focus,stance=assist", "a new hunter's pet holds focus and assists him");
            }

        private:
            static constexpr uint32 kSummonPet = 79597;

            Player* m_newHunter = NULL;
        };

        /**
         * S2703 `hunter-pet-feed`: a level 85 orc hunter's cat at a tenth of its health is fed (6991) food of its diet
         * of item level 85, 75 and 65, each feeding from a tenth again.
         *
         * `85=<v>,75=<v>,65=<v>`, `<v>` the percent of its health afterwards, or `refused` when the food stays in his
         * bags and the health as it was. BUG on master `85=100,75=100,65=refused`, OK `85=60,75=60,65=refused`.
         */
        class HunterPetFeed : public HunterPetHandling
        {
        public:
            HunterPetFeed() : HunterPetHandling("hunter-pet-feed", 2703, "hunterPetFeed") {}

        protected:
            bool Heals() const override { return true; }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = HunterPrints({
// 6991: 49 fields, fnv 099fcf3c
{ 6991, { { "eff0.present", 1 }, { "eff0.Effect", 101 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 1539 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 51284 }, { "eff1.ImplicitTarget_0", 5 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 1539: 26 fields, fnv b3236fae
{ 1539, { { "eff0.present", 1 }, { "eff0.Effect", 136 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 5 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 51284: 26 fields, fnv 9e534de6
{ 51284, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 5 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
                AppendPetPrints(prints, FAMILY_CAT);
                return prints;
            }

            void ReadOwn(St& /*st*/, uint32 /*k*/, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (atRead || !p)
                {
                    return;
                }
                PetPlan plan;
                Pet* pet = BuildHunterPet(*p, plan);
                if (!pet)
                {
                    return;
                }
                std::string value;
                for (uint32 level : { 85u, 75u, 65u })
                {
                    std::string const fed = Feed(*p, *pet, level);
                    if (fed.empty())
                    {
                        value.clear();
                        break;
                    }
                    value += (value.empty() ? "" : ",") + std::to_string(level) + "=" + fed;
                }
                m_value = value;
                m_rec.Note(m_value);
                EndPet(*p);
            }

            std::string Own(St const& /*st*/) const override
            {
                return Verdict("85=60,75=60,65=refused",
                               "food heals half the pet's health; food more than 14 levels below it is refused");
            }

        private:
            static constexpr uint32 kFeedPet = 6991;

            /// The lowest item of `pet`'s diet of item level `level`, else of one at most four levels from it (the same
            /// verdicts); 0 for none.
            static uint32 FoodOf(Pet const& pet, uint32 level)
            {
                uint32 const end = sObjectMgr.GetItemPrototypes().GetMaxEntry();
                uint32 close = 0;
                for (uint32 entry = 1; entry < end; ++entry)
                {
                    ItemPrototype const* proto = ObjectMgr::GetItemPrototype(entry);
                    if (!proto || proto->InventoryType != INVTYPE_NON_EQUIP || !pet.HaveInDiet(proto))
                    {
                        continue;
                    }
                    if (proto->ItemLevel == level)
                    {
                        return entry;
                    }
                    if (!close && proto->ItemLevel + 4 >= level && proto->ItemLevel <= level + 4)
                    {
                        close = entry;
                    }
                }
                return close;
            }

            /// One feeding from a tenth of its health, by a triggered cast of Feed Pet at the food; "" (noted) when no
            /// food could be given to him.
            std::string Feed(Player& p, Pet& pet, uint32 level)
            {
                uint32 const entry = FoodOf(pet, level);
                Item* food = entry ? GiveItem(&p, entry) : NULL;
                SpellEntry const* feed = sSpellStore.LookupEntry(kFeedPet);
                if (!food || !feed)
                {
                    m_rec.Note("no food of item level " + U(level) + " to feed");
                    return std::string();
                }
                uint32 const held = p.GetInventoryMgr().GetItemCount(entry);
                uint32 const before = pet.GetMaxHealth() / 10;
                pet.SetHealth(before);
                ReadyAgain(p, kFeedPet);
                SpellCastTargets targets;
                targets.setItemTarget(food);
                Spell* spell = new Spell(&p, feed, true);
                spell->SpellStart(&targets, NULL);
                if (p.GetInventoryMgr().GetItemCount(entry) == held && pet.GetHealth() == before)
                {
                    p.DestroyItemCount(entry, 1, true);
                    return "refused";
                }
                uint32 const max = pet.GetMaxHealth();
                return std::to_string((uint64(pet.GetHealth()) * 100 + max / 2) / max);
            }
        };
    }

    void RegisterHunterPetHandlingScenarios(Runner& r)
    {
        r.Register(new HunterPetTameLevel());
        r.Register(new HunterPetFollowsLevel());
        r.Register(new HunterPetStarting());
        r.Register(new HunterPetFeed());
    }
}
