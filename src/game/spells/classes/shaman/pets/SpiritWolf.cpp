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

#include "spells/classes/shaman/pets/SpiritWolf.h"
#include "entities/Creature.h"
#include "entities/Pet.h"
#include "entities/Unit.h"

namespace
{
    /// The Spirit Wolf's AI: AssistGuardianAI as it is, with no snapshot of its owner's numbers (its numbers are the
    /// Enhancement wave's), no totem to leave with and no spell of its own to cast. PERMIT_BASE_SPECIAL for a Pet of
    /// creature 29264 (Shaman::AssistGuardianPermit), PERMIT_BASE_NO for any other creature.
    class SpiritWolfAI : public Shaman::AssistGuardianAI
    {
        public:
            explicit SpiritWolfAI(Creature* wolf) : AssistGuardianAI(wolf)
            {
                // no pet bar until the Enhancement wave: the wolves take the unit their shaman fights (AssistGuardianAI) and
                // pull nothing that comes in sight, as the single wolf did in its Defensive stance
                if (CharmInfo* charmInfo = wolf->GetCharmInfo())
                {
                    charmInfo->SetReactState(REACT_DEFENSIVE);
                }
            }

            static int Permissible(Creature const* creature)
            {
                return Shaman::AssistGuardianPermit(creature->IsPet(), creature->GetEntry(), Shaman::SPIRIT_WOLF_ENTRY);
            }
    };

    /// 58875: Spirit Walk: before each unit it hits (the wolf and its master) takes the spell's aura and effects, the
    /// caster casts Spirit Walk's immunity (58876) at it, as the engine's precast spell did.
    SpellHandlerOutcome<void> SpiritWalkPreHit(PreHitContext& ctx)
    {
        ctx.CastTriggered(ctx.target, Shaman::SPIRIT_WALK_IMMUNITY_SPELL);
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Shaman::RegisterSpiritWolf(SpellHandlerRegistry& registry)
{
    CreatureAIRegistry& ais = CreatureAIRepository::Instance();
    if (!ais.HasItem(SPIRIT_WOLF_AI))
    {
        (new CreatureAIFactory<SpiritWolfAI>(SPIRIT_WOLF_AI))->RegisterSelf();
    }
    return RegisterScript<PreHitHook>(registry, SPIRIT_WALK_SPELL, &SpiritWalkPreHit) ? 1 : 0;
}
