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

#include <iterator>
#include "Platform/Define.h"
#include "Common/TimeConstants.h"
#include "Utilities/MathDefines.h"
#include <cstdlib>
#include "Database/DatabaseEnv.h"
#include "Log/Log.h"
#include "data/world/ObjectMgr.h"
#include "spells/data/SpellMgr.h"
#include "entities/unit/Unit.h"
#include "spells/pipeline/Spell.h"
#include "spells/auras/SpellAuras.h"
#include "social/groups/Group.h"
#include "data/dbc/SharedDefines.h"
#include "entities/creature/Creature.h"
#include "data/records/Language.h"
#include "Utilities/Util.h"
#include "data/stores/DbScriptStore.h"
#include "data/hooks/ScriptHooks.h"
#include "maps/grid/GridNotifiersImpl.h"
#include "Geometry/Vector3.h"
#include <random>
#include "spells/handlers/SpellEffectScriptHandlers.h"
#include "spells/hooks/DummyEffectHook.h"

/**
 * @brief Executes script-driven spell effect behavior for special cases.
 *
 * @param effect The script effect index.
 */
void Spell::EffectScriptEffect(SpellEffectEntry const* effect)
{
    DummyEffectContext dummyCtx(*m_caster, unitTarget, m_CastItem, gameObjTarget, *m_spellInfo,
                                SpellEffectIndex(effect->EffectIndex), damage, m_originalCasterGUID,
                                m_targets.getUnitTarget(), m_scriptWord, this);
    if (SpellHandlerRegistry::Game().Dispatch<DummyEffectHook>(m_spellInfo->ID, dummyCtx).IsReturn())
    {
        return;
    }

    // TODO: we must implement hunter pet summon at login there (spell 6962)
    switch(m_spellInfo->GetSpellFamilyName())
    {
        case SPELLFAMILY_GENERIC:
        {
            SpellEffectScriptContext ctx(this, m_spellInfo, m_targets, m_caster, m_originalCasterGUID, m_originalCaster,
                                         unitTarget, itemTarget, damage, effect);
            if (SpellHandlerRegistry::Game().Dispatch<SpellEffectScriptGenericSite>(m_spellInfo->ID, ctx).IsReturn())
            {
                return;
            }
            break;
        }
        case SPELLFAMILY_HUNTER:
        {
            SpellEffectScriptContext ctx(this, m_spellInfo, m_targets, m_caster, m_originalCasterGUID, m_originalCaster,
                                         unitTarget, itemTarget, damage, effect);
            if (SpellHandlerRegistry::Game().Dispatch<SpellEffectScriptHunterSite>(m_spellInfo->ID, ctx).IsReturn())
            {
                return;
            }
            break;
        }
        case SPELLFAMILY_POTION:
        {
            SpellEffectScriptContext ctx(this, m_spellInfo, m_targets, m_caster, m_originalCasterGUID, m_originalCaster,
                                         unitTarget, itemTarget, damage, effect);
            if (SpellHandlerRegistry::Game().Dispatch<SpellEffectScriptPotionSite>(m_spellInfo->ID, ctx).IsReturn())
            {
                return;
            }
            break;
        }
        case SPELLFAMILY_DEATHKNIGHT:
        {
            SpellEffectScriptContext ctx(this, m_spellInfo, m_targets, m_caster, m_originalCasterGUID, m_originalCaster,
                                         unitTarget, itemTarget, damage, effect);
            if (SpellHandlerRegistry::Game().Dispatch<SpellEffectScriptDeathKnightSite>(m_spellInfo->ID, ctx).IsReturn())
            {
                return;
            }
            break;
        }
        default:
            break;
    }

    // normal DB scripted effect
    if (!unitTarget)
    {
        return;
    }

    // Script based implementation. Must be used only for not good for implementation in core spell effects
    // So called only for not processed cases
    if (Creature* unitTargetCreature = unitTarget->ToCreature())
    {
        if (sScriptHooks.OnEffectScriptEffect(m_caster, m_spellInfo->ID, SpellEffectIndex(effect->EffectIndex), unitTargetCreature, m_originalCasterGUID))
        {
            return;
        }
    }

    // Previous effect might have started script
    if (!DbScriptStore::CanSpellEffectStartDBScript(m_spellInfo, SpellEffectIndex(effect->EffectIndex)))
    {
        return;
    }

    DEBUG_FILTER_LOG(LOG_FILTER_SPELL_CAST, "Spell ScriptStart spellid %u in EffectScriptEffect", m_spellInfo->ID);
    m_caster->GetMap()->ScriptsStart(DBS_ON_SPELL, m_spellInfo->ID, m_caster, unitTarget);
}
