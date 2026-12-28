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
 * @file SnakeTrap.cpp
 * @brief The AI of Snake Trap's snakes.
 */

#include "spells/classes/hunter/survival/SnakeTrap.h"
#include "combat/ForcedProcRoll.h"
#include "data/dbc/SharedDefines.h"
#include "entities/creature/Creature.h"
#include "entities/creature/Pet.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCasting.h"
#include "spells/handlers/SpellEffectDamageTeleportHandlers.h"
#include "spells/classes/shared/GuardianAI.h"
#include "Utilities/Util.h"

namespace
{
    uint32 const VENOMOUS_SNAKE = 19833;
    uint32 const VIPER = 19921;

    /// What every snake holds: Deadly Poison's passive, then the pet scaling passives of hit and of crit.
    uint32 const SNAKE_PASSIVES[] = { 34657, 61017, 89446 };

    /// A level 85 snake in the retail capture: 123 health, a swing of 2.4 to 3 s of its own, and hits (after the
    /// target's armor) of 8 to 11 from a Venomous Snake and 18 to 23 from a Viper. The template is level 68 to 70.
    uint32 const SNAKE_HEALTH = 123;
    uint32 const SWING_MIN_MS = 2400;
    uint32 const SWING_MAX_MS = 3000;
    float const VENOMOUS_SNAKE_HIT[] = { 8.0f, 11.0f };
    float const VIPER_HIT[] = { 18.0f, 23.0f };

    uint32 const GLYPH_OF_SNAKE_TRAP = 56849;
    uint32 const PET_AVOIDANCE = 65220;

    uint32 const SNAKE_TRAP_SNAKES = 57879;

    /// 57879, triggered by the trap's activation (45145), which its owner casts at the unit that sprang it: he casts
    /// the summon too, so that the snakes are his. The effect's own choice would be that unit, the summon targeting its
    /// caster alone.
    SpellHandlerOutcome<void> OwnerSummonsSnakes(SpellEffectTriggerSpellContext& ctx)
    {
        ctx.m_caster->CastSpell(ctx.unitTarget, SNAKE_TRAP_SNAKES, true, ctx.m_CastItem, NULL,
                                ctx.m_originalCasterGUID);
        return SpellHandlerOutcome<void>::Return();
    }

    uint32 const CRIPPLING_POISON = 25809;
    uint32 const MIND_NUMBING_POISON = 25810;

    /// The Venomous Snake's first check for a poison, the time between two and a check's chance to cast one. The retail
    /// capture's first cast is 2 s after the trap and the next 0.8 s later, but four snakes cast only 2 times in about
    /// 12 checks, so a check casts one time in six.
    uint32 const FIRST_CHECK_MS = 2000;
    uint32 const CHECK_MS = 800;
    float const CHECK_CHANCE = 100.0f / 6.0f;

    char const* const SNAKE_AI = "SnakeTrapAI";

    class SnakeTrapAI : public Shared::AssistGuardianAI
    {
        public:
            explicit SnakeTrapAI(Creature* snake) : Shared::AssistGuardianAI(snake), m_wait(FIRST_CHECK_MS) {}

            static int Permissible(Creature const* creature)
            {
                bool const snake = creature->IsPet() &&
                                   (creature->GetEntry() == VENOMOUS_SNAKE || creature->GetEntry() == VIPER);
                return snake ? PERMIT_BASE_SPECIAL + 1 : PERMIT_BASE_NO;
            }

        protected:
            bool OwnerFits(Unit const& owner) const override { return owner.getClass() == CLASS_HUNTER; }

            void TakeSnapshot(Unit& owner, Pet& guardian) override
            {
                float const* hit = guardian.GetEntry() == VENOMOUS_SNAKE ? VENOMOUS_SNAKE_HIT : VIPER_HIT;
                // health, mana (none), the weapon, the swing, bonus damage, attack power
                Apply(guardian, { SNAKE_HEALTH, 0, hit[0], hit[1], urand(SWING_MIN_MS, SWING_MAX_MS), 0, 0 });

                for (uint32 passive : SNAKE_PASSIVES)
                {
                    m_creature->CastSpell(m_creature, passive, true);
                }
                if (owner.Auras().HasAura(GLYPH_OF_SNAKE_TRAP))
                {
                    m_creature->CastSpell(m_creature, PET_AVOIDANCE, true);
                }
            }

            void Act(Unit* victim, uint32 diff) override
            {
                if (m_creature->GetEntry() != VENOMOUS_SNAKE)
                {
                    return;
                }
                if (m_wait > diff)
                {
                    m_wait -= diff;
                    return;
                }
                m_wait = 0;
                if (!victim || !victim->IsAlive() || m_creature->Casting().IsNonMeleeSpellCasted(false))
                {
                    return;
                }
                m_wait = CHECK_MS;
                // one roll for either poison, keyed by the first of the two
                if (!Combat::ProcChanceLands(m_creature->GetObjectGuid(), CRIPPLING_POISON, CHECK_CHANCE))
                {
                    return;
                }
                m_creature->CastSpell(victim, urand(0, 1) ? CRIPPLING_POISON : MIND_NUMBING_POISON, false);
            }

        private:
            uint32 m_wait;                                  ///< until the next check
    };
}

uint32 Hunter::RegisterSnakeTrap(SpellHandlerRegistry& registry)
{
    CreatureAIRegistry& ais = CreatureAIRepository::Instance();
    if (!ais.HasItem(SNAKE_AI))
    {
        (new CreatureAIFactory<SnakeTrapAI>(SNAKE_AI))->RegisterSelf();
    }
    static Row<SpellEffectTriggerSpellSite> const TRIGGER[] = { { SNAKE_TRAP_SNAKES, &OwnerSummonsSnakes } };
    return RegisterRows(registry, TRIGGER);
}
