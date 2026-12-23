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

#include "spells/classes/warlock/pets/Doomguard.h"
#include "spells/classes/warlock/pets/Infernal.h"
#include "entities/creature/Creature.h"
#include "entities/unit/UnitCasting.h"

namespace
{
    /// The Doomguard's creature.
    uint32 const DOOMGUARD_CREATURE = 11859;

    /// Doom Bolt, and the range of its client data's range index 4 (medium range), in yards. Its cast time is not set
    /// here: the engine gives a guardian the SpellScaling row's (629), 3.0 s at level 20 and above.
    uint32 const DOOM_BOLT = 85692;
    float const DOOM_BOLT_RANGE = 30.0f;

    /// The name the Doomguard's creature AI is registered under: creature_template 11859's AIName.
    char const* const DOOMGUARD_AI = "DoomguardAI";

    /// The Doomguard's AI: BaneGuardianAI that casts Doom Bolt at its victim whenever it is not casting.
    /// PERMIT_BASE_SPECIAL for a Pet of creature 11859 (Warlock::GuardianAIPermit), PERMIT_BASE_NO for any other creature.
    class DoomguardAI : public Warlock::BaneGuardianAI
    {
        public:
            explicit DoomguardAI(Creature* doomguard) : BaneGuardianAI(doomguard) {}

            static int Permissible(Creature const* creature)
            {
                return Warlock::GuardianAIPermit(creature->IsPet(), creature->GetEntry(), DOOMGUARD_CREATURE);
            }

        protected:
            /// Doom Bolt at `victim`: a cast of the Doomguard's own, as a creature casts a spell of its own, started
            /// when it is not casting and the victim is within range and in sight.
            void Act(Unit& victim) override
            {
                bool const inRange = InReach(*m_creature, victim, DOOM_BOLT_RANGE) && HasLineOfSight(*m_creature, victim);
                if (Warlock::DoomguardCastsDoomBolt(m_creature->Casting().IsNonMeleeSpellCasted(false), inRange))
                {
                    m_creature->StopMoving();
                    m_creature->SetInFront(&victim);
                    m_creature->CastSpell(&victim, DOOM_BOLT, false);
                }
            }
    };
}

bool Warlock::DoomguardCastsDoomBolt(bool casting, bool inRange)
{
    return !casting && inRange;
}

uint32 Warlock::RegisterDoomguard(SpellHandlerRegistry& /*registry*/)
{
    CreatureAIRegistry& ais = CreatureAIRepository::Instance();
    if (!ais.HasItem(DOOMGUARD_AI))
    {
        (new CreatureAIFactory<DoomguardAI>(DOOMGUARD_AI))->RegisterSelf();
    }
    return 0;
}
