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

#include "spells/classes/shaman/pets/EarthElemental.h"
#include "entities/creature/Creature.h"
#include "entities/creature/Pet.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitCasting.h"
#include "entities/unit/UnitCombat.h"

namespace
{
    /// The Earth Elemental's AI: AssistGuardianAI with the Earth Elemental's numbers, its totem's slot and entry, and
    /// Angered Earth. PERMIT_BASE_SPECIAL for a Pet of creature 15352 (Shaman::AssistGuardianPermit), PERMIT_BASE_NO for
    /// any other creature.
    class EarthElementalAI : public Shaman::AssistGuardianAI
    {
        public:
            explicit EarthElementalAI(Creature* elemental) : AssistGuardianAI(elemental), m_taunt(Shaman::ANGERED_EARTH_MS) {}

            static int Permissible(Creature const* creature)
            {
                return Shaman::AssistGuardianPermit(creature->IsPet(), creature->GetEntry(), Shaman::EARTH_ELEMENTAL_ENTRY);
            }

        protected:
            /// The numbers of its owner's snapshot: his stamina and his nature spell power now (the shaman's earth school).
            void TakeSnapshot(Unit& owner, Pet& guardian) override
            {
                Apply(guardian, Shaman::EarthElementalNumbers(int32(owner.GetStat(STAT_STAMINA)),
                                                              owner.Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_NATURE)));
            }

            /// It lives with the Earth Elemental Totem of its owner's earth slot.
            bool LivesWithTotem(uint32& slot, uint32& entry) const override
            {
                slot = TOTEM_SLOT_EARTH;
                entry = Shaman::EARTH_ELEMENTAL_TOTEM_ENTRY;
                return true;
            }

            /// Angered Earth at its first attack and every 15 s after it: an instant cast around the elemental, started
            /// while its victim stands within the taunt's radius, as the elemental moves.
            void Act(Unit* victim, uint32 diff) override
            {
                m_taunt.Tick(diff);
                bool const casting = m_creature->Casting().IsNonMeleeSpellCasted(false);
                // a stunned, feared or confused elemental keeps its cadence: it does not restart on a cast it cannot make
                if (casting || m_creature->CannotReact())
                {
                    return;
                }
                bool const victimInRange = victim && victim->IsAlive() && InReach(*m_creature, *victim, Shaman::ANGERED_EARTH_RADIUS);
                if (Shaman::CastsAngeredEarth(casting, victimInRange, m_taunt.Ready()))
                {
                    m_taunt.Restart();
                    m_creature->CastSpell(m_creature, Shaman::ANGERED_EARTH, false);
                }
            }

        private:
            Shaman::Cadence m_taunt;                        ///< Angered Earth's
    };
}

uint32 Shaman::RegisterEarthElemental(SpellHandlerRegistry& /*registry*/)
{
    CreatureAIRegistry& ais = CreatureAIRepository::Instance();
    if (!ais.HasItem(EARTH_ELEMENTAL_AI))
    {
        (new CreatureAIFactory<EarthElementalAI>(EARTH_ELEMENTAL_AI))->RegisterSelf();
    }
    return 0;
}

Shaman::GuardianNumbers Shaman::EarthElementalNumbers(int32 ownerStamina, int32 ownerSpellPower)
{
    int32 const stamina = ownerStamina > 0 ? ownerStamina : 0;

    GuardianNumbers numbers;
    numbers.health = uint32(float(EARTH_HEALTH_BASE) + EARTH_HEALTH_PER_STAMINA * float(stamina));
    numbers.mana = 0;
    numbers.weaponMin = EARTH_WEAPON_MIN;
    numbers.weaponMax = EARTH_WEAPON_MAX;
    numbers.swingMs = ELEMENTAL_SWING_MS;
    numbers.bonusDamage = 0;
    numbers.attackPower = ownerSpellPower > 0 ? ownerSpellPower : 0;
    return numbers;
}

bool Shaman::CastsAngeredEarth(bool casting, bool victimInRange, bool ready)
{
    return !casting && victimInRange && ready;
}
