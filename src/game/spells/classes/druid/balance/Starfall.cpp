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

#include "spells/classes/druid/balance/Starfall.h"
#include "combat/ThreatManager.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "data/hooks/GameConfig.h"
#include "entities/motion/MotionMaster.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"
#include "spells/SpellScriptQueries.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/Register.h"
#include "spells/hooks/SelectTargetsHook.h"

#include <algorithm>
#include <list>

namespace
{
    typedef SpellHandlerOutcome<void> Outcome;

    /// A wave casts a star at no more than two enemies.
    uint32 const ENEMIES_PER_WAVE = 2;

    /// Every member of a raid and every pet: twice the largest raid (40 members).
    uint32 const ALL_MEMBERS_AND_PETS = 80;

    /// The spell confuses, stuns, frightens or, as Hex does, pacifies and silences its holder, and damage breaks it. A
    /// root is none of them, so the druid's own Entangling Roots does not stop his stars.
    bool IsControlDamageBreaks(SpellEntry const& spell)
    {
        for (uint32 i = 0; i < MAX_EFFECT_INDEX; ++i)
        {
            SpellEffectEntry const* effect = spell.GetSpellEffect(SpellEffectIndex(i));
            if (effect && (effect->EffectAura == SPELL_AURA_MOD_CONFUSE ||
                           effect->EffectAura == SPELL_AURA_MOD_STUN ||
                           effect->EffectAura == SPELL_AURA_MOD_FEAR ||
                           effect->EffectAura == SPELL_AURA_MOD_PACIFY_SILENCE))
            {
                return Spells::BreaksOnDamage(spell);
            }
        }
        return false;
    }

    bool IsHeld(Unit const& unit)
    {
        for (auto const& holder : unit.Auras().GetSpellAuraHolderMap())
        {
            SpellEntry const* spell = sSpellStore.LookupEntry(holder.first);
            if (spell && IsControlDamageBreaks(*spell))
            {
                return true;
            }
        }
        return false;
    }

    /// The enemy fights one of `ours` (the druid, his group and their pets) or a guardian of theirs: the server keeps
    /// a threat list for a creature only, so a player and a player's unit count as fighting while in combat.
    bool FightsUs(Unit& enemy, std::list<Unit*> const& ours)
    {
        if (enemy.IsCharmerOrOwnerPlayerOrPlayerItself())
        {
            return enemy.IsInCombat();
        }
        ThreatList const& threat = enemy.Combat().GetThreatManager().getThreatList();
        return std::any_of(ours.begin(), ours.end(), [&enemy, &threat](Unit const* member)
        {
            auto const isTheirs = [member](Unit const* unit)
            {
                return unit && (unit == member || unit->GetCharmerOrOwnerOrOwnGuid() == member->GetObjectGuid());
            };
            return isTheirs(enemy.getVictim()) ||
                   std::any_of(threat.begin(), threat.end(), [&isTheirs](HostileReference* ref)
                   {
                       return ref && isTheirs(ref->getTarget());
                   });
        });
    }

    /// 50286, once the area is filled: the enemies a star may fall on, of whom the engine's random cut takes two.
    Outcome WaveTargets(SelectTargetsContext& ctx)
    {
        ctx.maxTargets = ENEMIES_PER_WAVE;
        if (ctx.targets.empty())
        {
            return Outcome::Continue();
        }

        // the druid's group and their pets, wherever they stand, taken through the context's list and put aside
        std::list<Unit*> enemies;
        enemies.swap(ctx.targets);
        ctx.castTarget = NULL;
        ctx.RaidOrPartyByHealthWithPets(ALL_MEMBERS_AND_PETS, MAX_VISIBILITY_DISTANCE);
        std::list<Unit*> ours;
        ours.swap(ctx.targets);
        ctx.targets.swap(enemies);

        ctx.targets.remove_if([&ours](Unit* enemy)
        {
            Druid::StarfallTarget const target = { FightsUs(*enemy, ours),
                                                   enemy->GetCreatureType() == CREATURE_TYPE_CRITTER,
                                                   enemy->Auras().HasStealthAura(), IsHeld(*enemy) };
            return !Druid::StarfallMayHit(target);
        });
        return Outcome::Continue();
    }

    /// 50286 on each enemy: the star, unless the druid has lost control of himself (stunned, feared or feigning
    /// death, among the rest that take free movement).
    Outcome WaveStar(DummyEffectContext& ctx)
    {
        if (ctx.target && !(ctx.caster.GetMotionMaster()->Mobility().reasons & Motion::kNoFreeMoveReasons) &&
            !ctx.caster.IsFeigningDeath())
        {
            ctx.caster.CastSpell(ctx.target, Druid::STARFALL_STAR, true);
        }
        return Outcome::Return();
    }
}

bool Druid::StarfallMayHit(StarfallTarget const& target)
{
    return target.fightsUs && !target.critter && !target.stealthed && !target.held;
}

bool Druid::EndsStarfall(ShapeshiftForm form)
{
    return form == FORM_CAT || form == FORM_BEAR || form == FORM_TRAVEL || form == FORM_AQUA ||
           form == FORM_FLIGHT || form == FORM_FLIGHT_EPIC;
}

void Druid::StarfallOnShift(AuraApplyContext& ctx, ShapeshiftForm form)
{
    if (EndsStarfall(form))
    {
        ctx.target.Auras().RemoveAurasDueToSpell(STARFALL);
    }
}

uint32 Druid::RegisterStarfall(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<SelectTargetsHook>(registry, STARFALL_WAVE, &WaveTargets) ? 1 : 0;
    rows += RegisterScript<DummyEffectHook>(registry, STARFALL_WAVE, &WaveStar) ? 1 : 0;
    return rows;
}
