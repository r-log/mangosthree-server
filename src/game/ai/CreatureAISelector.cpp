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

#include "Utilities/Errors.h"
#include <string>
#include <vector>
#include "CreatureAISelector.h"
#include "CharmedPetAI.h"
#include "entities/creature/Creature.h"
#include "NullCreatureAI.h"
#include "Utilities/Singleton.h"
#include "data/hooks/ScriptHooks.h"
#include "spells/data/tables/SummonPetTables.h"
#include "entities/creature/Pet.h"
#include "Log/Log.h"
#include "entities/unit/UnitAuras.h"


namespace
{
    /**
     * @brief Whether a creature takes the pet bar's AI for the charm it is under.
     *
     * The creature's charmer is a living player and the creature holds, cast by that player, a charm spell
     * Spells::CharmRunsPetAI names (Enslave Demon). Aura::HandleModCharm sets the charmer and then re-initialises the AI
     * (Creature::AIM_Initialize) while the holder is already on the creature, so that the selection it makes finds both;
     * at the charm's end it clears the charmer first, and the creature's own AI returns.
     *
     * @param creature The creature requiring an AI instance.
     * @return true when the creature is charmed by such a spell; otherwise false.
     */
    bool ObeysPetBar(Creature const& creature)
    {
        Unit* charmer = creature.GetCharmer();
        if (!charmer || charmer->GetTypeId() != TYPEID_PLAYER || !charmer->IsAlive())
        {
            return false;
        }

        uint32 charm = Spells::PetBarCharmAt(0);
        for (uint32 index = 1; charm; charm = Spells::PetBarCharmAt(index++))
        {
            if (creature.Auras().GetSpellAuraHolder(charm, charmer->GetObjectGuid()))
            {
                return true;
            }
        }
        return false;
    }
}

namespace FactorySelector
{
    /**
     * @brief Selects the most appropriate AI implementation for a creature.
     *
     * @param creature The creature requiring an AI instance.
     * @return The selected AI implementation.
     */
    CreatureAI* selectAI(Creature* creature)
    {
        Pet const* pet = ToPet(creature);
        CreatureAI* scriptedAI = sScriptHooks.GetCreatureAI(creature);
        if (scriptedAI)
        {
            // charmed creature may have some script even if its not supposed to be that way (ex: Eye of Acherus)
            if (creature->IsCharmed())
            {
                return scriptedAI;
            }

            // Allow scripting AI for normal creatures and not controlled pets (guardians and mini-pets)
            if (!pet || !pet->isControlled())
            {
                return scriptedAI;
            }
        }

        // the creature a player holds by Enslave Demon: the pet bar's AI, which obeys its stance and command buttons
        if (!pet && ObeysPetBar(*creature))
        {
            DEBUG_FILTER_LOG(LOG_FILTER_AI_AND_MOVEGENSS, "Creature %u used AI is CharmedPetAI.", creature->GetGUIDLow());
            return new CharmedPetAI(creature);
        }

        CreatureAIRegistry& ai_registry(CreatureAIRepository::Instance());

        SelectableAI const* ai_factory = NULL;

        std::string ainame = creature->GetAIName();

        // select by NPC flags _first_ - otherwise EventAI might be choosen for pets/totems
        // excplicit check for isControlled() and owner type to allow guardian, mini-pets and pets controlled by NPCs to be scripted by EventAI
        if (pet && pet->isControlled())
        {
            Unit* controler = creature->GetOwner() ? creature->GetOwner() : creature->GetCharmer();
            if (controler && controler->GetTypeId() == TYPEID_PLAYER && controler->IsAlive())
            {
                ai_factory = ai_registry.GetRegistryItem("PetAI");
            }
        }
        else if (creature->IsTotem())
        {
            ai_factory = ai_registry.GetRegistryItem("TotemAI");
        }

        // select by script name
        if (!ai_factory && !ainame.empty())
        {
            ai_factory = ai_registry.GetRegistryItem(ainame.c_str());
            if (ai_factory && ai_factory->Permit(creature) == PERMIT_BASE_NO)
            {
                sLog.outErrorDb("Creature (Entry: %u) has AIName '%s' in creature_template, which does not fit it; another AI is selected.", creature->GetEntry(), ainame.c_str());
                ai_factory = NULL;
            }
        }

        if (!ai_factory && creature->IsGuard())
        {
            ai_factory = ai_registry.GetRegistryItem("GuardAI");
        }

        // select by permit check
        if (!ai_factory)
        {
            int best_val = PERMIT_BASE_NO;
            typedef CreatureAIRegistry::RegistryMapType RMT;
            RMT const& l = ai_registry.GetRegisteredItems();
            for (RMT::const_iterator iter = l.begin(); iter != l.end(); ++iter)
            {
                SelectableAI const* factory = iter->second;
                int val = factory->Permit(creature);
                if (val > best_val)
                {
                    best_val = val;
                    ai_factory = factory;
                }
            }
        }

        // select NullCreatureAI if not another cases
        ainame = (ai_factory == NULL) ? "NullCreatureAI" : ai_factory->key();

        DEBUG_FILTER_LOG(LOG_FILTER_AI_AND_MOVEGENSS, "Creature %u used AI is %s.", creature->GetGUIDLow(), ainame.c_str());
        return (ai_factory == NULL ? new NullCreatureAI(creature) : ai_factory->Create(creature));
    }
}
