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
#include "entities/creature/Creature.h"
#include "entities/creature/Pet.h"
#include "maps/Map.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCasting.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/PreHitHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// The Spirit Wolf's AI: AssistGuardianAI with a share of its owner's attack power, the three spells of its bar, Spirit
    /// Hunt and Spirit Wolf Leap. PERMIT_BASE_SPECIAL for a Pet of creature 29264 (Shaman::AssistGuardianPermit),
    /// PERMIT_BASE_NO for any other creature.
    class SpiritWolfAI : public Shaman::AssistGuardianAI
    {
        public:
            explicit SpiritWolfAI(Creature* wolf)
                : AssistGuardianAI(wolf), m_leap(Shaman::SPIRIT_WOLF_LEAP_MS), m_swingMs(0)
            {
            }

            static int Permissible(Creature const* creature)
            {
                return Shaman::AssistGuardianPermit(creature->IsPet(), creature->GetEntry(), Shaman::SPIRIT_WOLF_ENTRY);
            }

        protected:
            /// At its first update: the wolf's attack power raised by its owner's share (the glyph's effect 0 amount, read
            /// from his holder, on top of the base share), its other numbers as the guardian rule made them; the three spells
            /// of its bar learnt with no learning notice (each learning sends the owner the bar again) and Spirit Hunt cast
            /// at itself.
            void TakeSnapshot(Unit& owner, Pet& wolf) override
            {
                int32 glyphShare = 0;
                if (SpellAuraHolder* glyph = owner.Auras().GetSpellAuraHolder(Shaman::GLYPH_OF_FERAL_SPIRIT))
                {
                    glyphShare = AuraHandle(*glyph).Amount(EFFECT_INDEX_0);
                }
                Shaman::GuardianNumbers numbers;
                numbers.health = wolf.GetMaxHealth();
                numbers.mana = 0;
                numbers.weaponMin = wolf.GetWeaponDamageRange(BASE_ATTACK, MINDAMAGE);
                numbers.weaponMax = wolf.GetWeaponDamageRange(BASE_ATTACK, MAXDAMAGE);
                numbers.swingMs = wolf.GetAttackTime(BASE_ATTACK);
                numbers.bonusDamage = wolf.GetBonusDamage();
                numbers.attackPower = int32(wolf.GetTotalAttackPowerValue(BASE_ATTACK)) +
                                      Shaman::SpiritWolfAttackPower(owner.GetTotalAttackPowerValue(BASE_ATTACK),
                                                                    Shaman::SPIRIT_WOLF_ATTACK_POWER_SHARE, glyphShare);
                Apply(wolf, numbers);
                m_swingMs = numbers.swingMs;

                wolf.learnSpell(Shaman::SPIRIT_WOLF_BASH, false);
                wolf.learnSpell(Shaman::SPIRIT_WOLF_TWIN_HOWL, false);
                wolf.learnSpell(Shaman::SPIRIT_WALK_SPELL, false);
                wolf.CastSpell(&wolf, Shaman::SPIRIT_HUNT_AURA, true);
                wolf.CastSpell(&wolf, Shared::CREATURE_AREA_AVOIDANCE, true);
            }

            /// Its owner's melee haste and crit, then Spirit Wolf Leap at the victim it cannot reach, within the leap's range,
            /// every 20 s; none while it casts or cannot act.
            void Act(Unit* victim, uint32 diff) override
            {
                Unit* owner = m_creature->GetOwner();
                Pet* wolf = m_creature->GetMap()->GetPet(m_creature->GetObjectGuid());
                if (owner && wolf && m_swingMs)
                {
                    FollowOwnersHasteAndCrit(*wolf, *owner, m_swingMs, owner->GetFloatValue(PLAYER_CRIT_PERCENTAGE));
                }
                m_leap.Tick(diff);
                if (!victim || !victim->IsAlive() || m_creature->Casting().IsNonMeleeSpellCasted(false) || m_creature->CannotReact())
                {
                    return;
                }
                if (Shaman::WolfLeaps(m_creature->Where().DistanceTo(victim->Where()), CombatReachBetween(*m_creature, *victim),
                                      m_leap.Ready()))
                {
                    m_leap.Restart();
                    m_creature->CastSpell(victim, Shaman::SPIRIT_WOLF_LEAP, false);
                }
            }

        private:
            Shaman::Cadence m_leap;                         ///< Spirit Wolf Leap's: ready from the start
            uint32 m_swingMs;                               ///< its swing time before haste, 0 before its snapshot
    };

    /// 58875: Spirit Walk: before each unit it hits (the wolf and its master) takes the spell's aura and effects, the
    /// caster casts Spirit Walk's immunity (58876) at it, as the engine's precast spell did.
    SpellHandlerOutcome<void> SpiritWalkPreHit(PreHitContext& ctx)
    {
        ctx.CastTriggered(ctx.target, Shaman::SPIRIT_WALK_IMMUNITY_SPELL);
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 58877 effect 0: Spirit Hunt: a hit of the wolf's attack heals it and its master, each for the aura's percent of the
    /// damage (58879, cast by the wolf; the spell has no scaling row, so the points given hold). A wolf with no owner heals
    /// itself alone; a hit that dealt nothing heals nothing. The row answers the proc done: no other handler of the dummy
    /// aura runs.
    SpellHandlerOutcome<SpellAuraProcResult> SpiritHuntProc(OnProcContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return SpellHandlerOutcome<SpellAuraProcResult>::Continue();
        }
        int32 const heal = Shaman::SpiritHuntHeal(ctx.damage, ctx.triggerAmount);
        if (heal > 0)
        {
            int32 const points[MAX_EFFECT_INDEX] = { heal, 0, 0 };
            ctx.CastTriggered(ctx.caster, Shaman::SPIRIT_HUNT_HEAL, points);
            if (Unit* owner = ctx.caster.GetOwner())
            {
                ctx.CastTriggeredFrom(ctx.caster, *owner, Shaman::SPIRIT_HUNT_HEAL, points);
            }
        }
        return SpellHandlerOutcome<SpellAuraProcResult>::Return(SPELL_AURA_PROC_OK);
    }
}

uint32 Shaman::RegisterSpiritWolf(SpellHandlerRegistry& registry)
{
    CreatureAIRegistry& ais = CreatureAIRepository::Instance();
    if (!ais.HasItem(SPIRIT_WOLF_AI))
    {
        (new CreatureAIFactory<SpiritWolfAI>(SPIRIT_WOLF_AI))->RegisterSelf();
    }
    uint32 rows = 0;
    rows += RegisterScript<PreHitHook>(registry, SPIRIT_WALK_SPELL, &SpiritWalkPreHit) ? 1 : 0;
    rows += RegisterScript<OnProcHook>(registry, SPIRIT_HUNT_AURA, &SpiritHuntProc) ? 1 : 0;
    return rows;
}

int32 Shaman::SpiritWolfAttackPower(float ownerAp, int32 share, int32 glyphShare)
{
    int32 const percent = (share > 0 ? share : 0) + (glyphShare > 0 ? glyphShare : 0);
    return ownerAp > 0.0f ? int32(ownerAp * float(percent) / 100.0f) : 0;
}

int32 Shaman::SpiritHuntHeal(uint32 damage, int32 percent)
{
    return percent > 0 ? int32(uint64(damage) * uint64(percent) / 100) : 0;
}

bool Shaman::WolfLeaps(float distance, float reach, bool ready)
{
    return ready && distance > reach && distance <= SPIRIT_WOLF_LEAP_RANGE;
}
