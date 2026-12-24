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
#include <vector>
#include <list>
#include <algorithm>
#include <ctime>
#include "Database/DatabaseEnv.h"
#include "Log/Log.h"
#include "data/world/ObjectMgr.h"
#include "spells/data/SpellMgr.h"
#include "entities/player/Player.h"
#include "entities/unit/Unit.h"
#include "spells/pipeline/Spell.h"
#include "spells/auras/SpellAuras.h"
#include "data/dbc/SharedDefines.h"
#include "entities/creature/Creature.h"
#include "entities/creature/Totem.h"
#include "data/records/Language.h"
#include "Utilities/Util.h"
#include "data/stores/DbScriptStore.h"
#include "data/hooks/ScriptHooks.h"
#include "maps/grid/GridNotifiers.h"
#include "maps/grid/GridNotifiersImpl.h"
#include "maps/grid/CellImpl.h"
#include "Geometry/Vector3.h"
#include "entities/motion/MotionMaster.h"
#include <random>
#include "spells/handlers/SpellEffectDummyHandlers.h"
#include "spells/data/tables/ClassSpellTables.h"
#include "spells/hooks/DummyEffectHook.h"

/**
 * @brief Executes spell-specific dummy effect behavior.
 *
 * @param effect The dummy effect index.
 */
void Spell::EffectDummy(SpellEffectEntry const* effect)
{
    Creature* const targetCreature = unitTarget ? unitTarget->ToCreature() : NULL;

    if (!unitTarget && !gameObjTarget && !itemTarget)
    {
        return;
    }

    DummyEffectContext dummyCtx(*m_caster, unitTarget, m_CastItem, gameObjTarget, *m_spellInfo,
                                SpellEffectIndex(effect->EffectIndex), damage, m_originalCasterGUID,
                                m_targets.getUnitTarget(), m_scriptWord, this);
    if (SpellHandlerRegistry::Game().Dispatch<DummyEffectHook>(m_spellInfo->ID, dummyCtx).IsReturn())
    {
        return;
    }

    // selection by spell family
    switch(m_spellInfo->GetSpellFamilyName())
    {
        case SPELLFAMILY_DRUID:
        {
            // Starfall
            if (m_spellInfo->IsFitToFamilyMask(UI64LIT(0x0000000000000000), 0x00000100))
            {
                // Shapeshifting into an animal form or mounting cancels the effect.
                if (m_caster->GetCreatureType() == CREATURE_TYPE_BEAST || m_caster->IsMounted())
                {
                    if (m_triggeredByAuraSpell)
                    {
                        m_caster->Auras().RemoveAurasDueToSpell(m_triggeredByAuraSpell->ID);
                    }
                    return;
                }

                // Any effect which causes you to lose control of your character will supress the starfall effect.
                // The same two-part test CanFreeMove() runs (Unit.h): kNoFreeMoveReasons plus the
                // published feign (IsFeigningDeath); CanFreeMove() itself does not apply here, as its
                // extra owner-guid check has no place in this caster-state test.
                if ((m_caster->GetMotionMaster()->Mobility().reasons & Motion::kNoFreeMoveReasons) ||
                    m_caster->IsFeigningDeath())
                {
                    return;
                }

                if (uint32 star = GetStarfallStarSpell(m_spellInfo->ID))
                {
                    m_caster->CastSpell(unitTarget, star, true);
                    return;
                }
                sLog.outError("Spell::EffectDummy: Unhandeled Starfall spell rank %u", m_spellInfo->ID);
                return;
            }

            SpellEffectDummyDruidContext ctx(this, m_caster, unitTarget);
            if (SpellHandlerRegistry::Game().Dispatch<SpellEffectDummyDruidSite>(m_spellInfo->ID, ctx).IsReturn())
            {
                return;
            }
            break;
        }
        case SPELLFAMILY_ROGUE:
        {
            SpellEffectDummyRogueContext ctx(m_caster, unitTarget);
            if (SpellHandlerRegistry::Game().Dispatch<SpellEffectDummyRogueSite>(m_spellInfo->ID, ctx).IsReturn())
            {
                return;
            }
            break;
        }
        case SPELLFAMILY_HUNTER:
        {
            SpellClassOptionsEntry const* huntClassOptions = m_spellInfo->GetSpellClassOptions();
            // Steady Shot
            if (huntClassOptions && huntClassOptions->SpellClassMask & UI64LIT(0x100000000))
            {
                if (!unitTarget || !unitTarget->IsAlive())
                {
                    return;
                }

                bool found = false;

                // check dazed affect
                UnitAuras::AuraList const& decSpeedList = unitTarget->Auras().GetAurasByType(SPELL_AURA_MOD_DECREASE_SPEED);
                for (UnitAuras::AuraList::const_iterator iter = decSpeedList.begin(); iter != decSpeedList.end(); ++iter)
                {
                    if ((*iter)->GetSpellProto()->SpellIconID==15 && (*iter)->GetSpellProto()->GetDispel()==0)
                    {
                        found = true;
                        break;
                    }
                }

                if (found)
                {
                    m_damage += damage;
                }
                return;
            }

            // Disengage
            if (huntClassOptions && huntClassOptions->SpellClassMask & UI64LIT(0x0000400000000000))
            {
                Unit* target = unitTarget;
                uint32 spellid = GetDisengageSpell(m_spellInfo->ID);
                if (!spellid)
                {
                    sLog.outError("Spell %u not handled propertly in EffectDummy(Disengage)", m_spellInfo->ID);
                    return;
                }
                if (!target || !target->IsAlive())
                {
                    return;
                }
                m_caster->CastSpell(target, spellid, true, NULL);
            }

            SpellEffectDummyHunterContext ctx(m_caster, unitTarget, effect);
            if (SpellHandlerRegistry::Game().Dispatch<SpellEffectDummyHunterSite>(m_spellInfo->ID, ctx).IsReturn())
            {
                return;
            }
            break;
        }
        default:
        {
            SpellEffectDummyGenericContext ctx(this, m_spellInfo, m_currentBasePoints, m_CastItem, m_caster,
                                               m_originalCasterGUID, m_originalCaster, m_duration, unitTarget,
                                               itemTarget, damage, m_UniqueTargetInfo, m_triggeredByAuraSpell, effect);
            if (SpellHandlerRegistry::Game().Dispatch<SpellEffectDummyGenericSite>(m_spellInfo->ID, ctx).IsReturn())
            {
                return;
            }
            break;
        }
    }

    // pet auras
    if (PetAura const* petSpell = sSpellMgr.GetPetAura(m_spellInfo->ID, SpellEffectIndex(effect->EffectIndex)))
    {
        m_caster->Auras().AddPetAura(petSpell);
        return;
    }

    // Script based implementation. Must be used only for not good for implementation in core spell effects
    // So called only for not processed cases
    bool libraryResult = false;
    if (gameObjTarget)
    {
        libraryResult = sScriptHooks.OnEffectDummy(m_caster, m_spellInfo->ID, SpellEffectIndex(effect->EffectIndex), gameObjTarget, m_originalCasterGUID);
    }
    else if (targetCreature)
    {
        libraryResult = sScriptHooks.OnEffectDummy(m_caster, m_spellInfo->ID, SpellEffectIndex(effect->EffectIndex), targetCreature, m_originalCasterGUID);
    }
    else if (itemTarget)
    {
        libraryResult = sScriptHooks.OnEffectDummy(m_caster, m_spellInfo->ID, SpellEffectIndex(effect->EffectIndex), itemTarget, m_originalCasterGUID);
    }

    if (libraryResult || !unitTarget)
    {
        return;
    }

    // Previous effect might have started script
    if (!DbScriptStore::CanSpellEffectStartDBScript(m_spellInfo, SpellEffectIndex(effect->EffectIndex)))
    {
        return;
    }

    DEBUG_FILTER_LOG(LOG_FILTER_SPELL_CAST, "Spell ScriptStart spellid %u in EffectDummy", m_spellInfo->ID);
    m_caster->GetMap()->ScriptsStart(DBS_ON_SPELL, m_spellInfo->ID, m_caster, unitTarget);
}
