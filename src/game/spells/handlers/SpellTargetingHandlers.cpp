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

#include "spells/handlers/SpellTargetingHandlers.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "maps/grid/GridNotifiers.h"
#include "maps/Map.h"
#include "data/dbc/DBCStores.h"
#include "spells/data/SpellMgr.h"
#include "spells/pipeline/Spell.h"
#include "spells/pipeline/SpellTargetDistanceOrder.h"
#include "entities/player/Player.h"
#include "entities/player/PlayerRegistry.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCasting.h"
#include "data/records/CreatureRecords.h"
#include "data/world/ObjectMgr.h"
#include "maps/grid/CellImpl.h"
#include "maps/grid/GridNotifiersImpl.h"
#include "spells/hooks/Register.h"
#include "spells/hooks/SelectTargetsHook.h"
#include "spells/pipeline/SpellRules.h"

#include <algorithm>
#include <list>

/// 30769, 30843, 31347, 37676, 38028, 40618, 41376, 62166, 63981: the caster's victim is not a target
static SpellHandlerOutcome<void> TargetAllEnemyInAreaSkipVictim(SpellTargetAllEnemyInAreaContext& ctx)
{
    // Do not target current victim
    if (Unit* pVictim = ctx.m_caster->getVictim())
    {
        ctx.targetUnitMap.remove(pVictim);
    }
    return SpellHandlerOutcome<void>::Continue();
// Other special cases
}

/// 42005: Bloodboil: only the targets furthest from the caster, as many as the effect may hit
static SpellHandlerOutcome<void> TargetAllEnemyInAreaBloodboil(SpellTargetAllEnemyInAreaContext& ctx)
{
    if (ctx.targetUnitMap.size() > ctx.unMaxTargets)
    {
        ctx.targetUnitMap.sort(TargetDistanceOrderFarAway(ctx.m_caster));
        ctx.targetUnitMap.resize(ctx.unMaxTargets);
    }
    return SpellHandlerOutcome<void>::Continue();
}

/// Any other id: the area's targets as filled
static SpellHandlerOutcome<void> TargetAllEnemyInAreaDefault(SpellTargetAllEnemyInAreaContext& /*ctx*/)
{
    return SpellHandlerOutcome<void>::Continue();
}

/// 20577: Cannibalize: the first match the corpse search finds in range is the target, a dead unit or a corpse and
/// its owner; with none, a player caster's cooldown is cleared and the cast fails
static SpellHandlerOutcome<void> TargetEffectDummyCannibalize(SpellTargetEffectDummyContext& ctx)
{
    WorldObject* result = ctx.spell->FindCorpseUsing<MaNGOS::CannibalizeObjectCheck> ();

    if (result)
    {
        switch (result->GetTypeId())
        {
            case TYPEID_UNIT:
            case TYPEID_PLAYER:
                ctx.targetUnitMap.push_back((Unit*)result);
                break;
            case TYPEID_CORPSE:
                ctx.m_targets.setCorpseTarget((Corpse*)result);
                if (Player* owner = sPlayerRegistry.Find(((Corpse*)result)->GetOwnerGuid()))
                {
                    ctx.targetUnitMap.push_back(owner);
                }
                break;
        }
    }
    else
    {
        // clear cooldown at fail
        if (ctx.m_caster->GetTypeId() == TYPEID_PLAYER)
        {
            ctx.m_caster->Casting().RemoveSpellCooldown(ctx.m_spellInfo->ID, true);
        }
        ctx.spell->SendCastResult(SPELL_FAILED_NO_EDIBLE_CORPSES);
        ctx.spell->finish(false);
    }
    return SpellHandlerOutcome<void>::Continue();
}

/// Any other id: the unit target, if any
static SpellHandlerOutcome<void> TargetEffectDummyDefault(SpellTargetEffectDummyContext& ctx)
{
    if (ctx.m_targets.getUnitTarget())
    {
        ctx.targetUnitMap.push_back(ctx.m_targets.getUnitTarget());
    }
    return SpellHandlerOutcome<void>::Continue();
}

/// The channels that cast Divine Hymn's heal (64844) and Hymn of Hope's mana (64904); each holds in its effect 1 how
/// many units the spell it casts picks.
static uint32 const DIVINE_HYMN_CHANNEL = 64843;
static uint32 const HYMN_OF_HOPE_CHANNEL = 64901;

/// The value of effect 1 of `channelSpellId` in the client's data, the most units the spell the channel casts picks:
/// 5 for Divine Hymn, 3 for Hymn of Hope; 0 when the store lacks the channel or the value is not positive.
static uint32 HymnTargetCount(uint32 channelSpellId)
{
    SpellEntry const* channel = sSpellStore.LookupEntry(channelSpellId);
    int32 const count = channel ? channel->CalculateSimpleValue(EFFECT_INDEX_1) : 0;
    return count > 0 ? uint32(count) : 0;
}

/// 64844: Divine Hymn: the raid or party members around the caster with the lowest health, him included, as many as
/// Divine Hymn's channel (64843) names in its effect 1
static SpellHandlerOutcome<void> TargetAllFriendlyUnitsAroundCaster64844(SpellTargetAllFriendlyUnitsAroundCasterContext& ctx)
{
    ctx.spell->FillRaidOrPartyHealthPriorityTargets(ctx.targetUnitMap, ctx.m_caster, ctx.m_caster, ctx.radius,
                                                    HymnTargetCount(DIVINE_HYMN_CHANNEL), true, false, true);
    return SpellHandlerOutcome<void>::Continue();
}

/// 64904: Hymn of Hope: the raid or party members around the caster with the lowest mana, him included, as many as
/// Hymn of Hope's channel (64901) names in its effect 1
static SpellHandlerOutcome<void> TargetAllFriendlyUnitsAroundCaster64904(SpellTargetAllFriendlyUnitsAroundCasterContext& ctx)
{
    ctx.spell->FillRaidOrPartyManaPriorityTargets(ctx.targetUnitMap, ctx.m_caster, ctx.m_caster, ctx.radius,
                                                  HymnTargetCount(HYMN_OF_HOPE_CHANNEL), true, false, true);
    return SpellHandlerOutcome<void>::Continue();
}

/// 74452: Conflagration (Saviana, Ruby Sanctum)
static SpellHandlerOutcome<void> MaxTargetsGeneric74452(SpellRangeAndRadiusContext& ctx)
{
    if (ctx.m_caster)
    {
        switch (ctx.m_caster->GetMap()->GetDifficulty())
        {
            case RAID_DIFFICULTY_10MAN_NORMAL:
            case RAID_DIFFICULTY_10MAN_HEROIC:
                ctx.unMaxTargets = 2;
                break;
            case RAID_DIFFICULTY_25MAN_NORMAL:
            case RAID_DIFFICULTY_25MAN_HEROIC:
                ctx.unMaxTargets = 5;
                break;
        }
    }
    return SpellHandlerOutcome<void>::Continue();
}

/// 24811: Draw Spirit (Lethon)
static SpellHandlerOutcome<void> RadiusGeneric24811(SpellRangeAndRadiusContext& ctx)
{
    if (ctx.spellEffect->EffectIndex == EFFECT_INDEX_0)         // Copy range from EFF_1 to 0
    {
        ctx.radius = GetSpellRadius(sSpellRadiusStore.LookupEntry(ctx.spellEffect->GetRadiusIndex()));
    }
    return SpellHandlerOutcome<void>::Continue();
}

/// one body for 2 labels: 28241: Poison (Naxxramas, Grobbulus Cloud), 54363: Poison (Naxxramas, Grobbulus Cloud) (H)
static SpellHandlerOutcome<void> RadiusGenericGrobbulusPoison(SpellRangeAndRadiusContext& ctx)
{
    uint32 auraId = (ctx.m_spellInfo->ID == 28241 ? 28158 : 54362);
    if (ctx.m_caster->Auras().HasAura(auraId))
    {
        ctx.radius = 0.5f * (60000 - ctx.m_caster->Auras().GetAuraDuration(auraId)) * 0.001f;
    }
    return SpellHandlerOutcome<void>::Continue();
}

/// one body for 4 labels: 66881: Slime Pool (ToCrusader, Acidmaw & DreadScale), 67638, 67639, 67640: Slime Pool
/// (Modes 1, 2 and 3)
static SpellHandlerOutcome<void> RadiusGenericSlimePool(SpellRangeAndRadiusContext& ctx)
{
    if (ctx.m_caster->Auras().HasAura(66882))
    {
        ctx.radius = 0.5f * (60000 - ctx.m_caster->Auras().GetAuraDuration(66882)) * 0.001f;
    }
    return SpellHandlerOutcome<void>::Continue();
}

/// 56438: Arcane Overload
static SpellHandlerOutcome<void> RadiusGeneric56438(SpellRangeAndRadiusContext& ctx)
{
    if (Unit* realCaster = ctx.spell->GetAffectiveCaster())
    {
        ctx.radius = ctx.radius * realCaster->GetObjectScale();
    }
    return SpellHandlerOutcome<void>::Continue();
}

template <class Site>
struct SpellTargetingRow
{
    uint32 spellId;
    typename SpellHandler<Site>::Function function;
};

/// Registers every row of one site's table on `registry`; answers the number of rows.
template <class Site, std::size_t N>
static uint32 RegisterSpellTargetingRows(SpellHandlerRegistry& registry, SpellTargetingRow<Site> const (&rows)[N])
{
    for (SpellTargetingRow<Site> const& row : rows)
    {
        registry.Register<Site>(row.spellId, row.function);
    }
    return uint32(N);
}

/// The faction `unit` holds with no charm on it: a player's race's, a summoned unit's owner's, else its template's.
static FactionTemplateEntry const* OwnFaction(Unit const& unit)
{
    if (unit.GetTypeId() == TYPEID_PLAYER)
    {
        return sFactionTemplateStore.LookupEntry(Player::getFactionForRace(unit.getRace()));
    }
    if (Unit const* owner = unit.GetOwner())
    {
        return sFactionTemplateStore.LookupEntry(owner->getFaction());
    }
    CreatureInfo const* info = ObjectMgr::GetCreatureTemplate(unit.GetEntry());
    return info ? sFactionTemplateStore.LookupEntry(info->FactionAlliance) : NULL;
}

/// 16171: Empower Will's dispels also reach the allies in its area that a charm took from the caster's side
/// (Spells::CharmTookAlly); such a unit counts as an enemy, so the friendly fill never picks it
static SpellHandlerOutcome<void> EmpowerWillTargets(SelectTargetsContext& ctx)
{
    SpellEffectEntry const* effect = ctx.spell.GetSpellEffect(ctx.effIndex);
    FactionTemplateEntry const* mine = ctx.caster.getFactionTemplateEntry();
    if (ctx.targetMode != TARGET_ALL_FRIENDLY_UNITS_AROUND_CASTER || !effect || !mine)
    {
        return SpellHandlerOutcome<void>::Continue();
    }

    float const radius = GetSpellRadius(sSpellRadiusStore.LookupEntry(effect->GetRadiusIndex()));
    std::list<Unit*> around;
    MaNGOS::AnyUnitInObjectRangeCheck check(&ctx.caster, radius);
    MaNGOS::UnitListSearcher<MaNGOS::AnyUnitInObjectRangeCheck> searcher(around, check);
    Cell::VisitAllObjects(&ctx.caster, searcher, radius);

    for (Unit* unit : around)
    {
        Unit const* charmer = unit->IsCharmed() ? unit->GetCharmer() : NULL;
        FactionTemplateEntry const* own = charmer ? OwnFaction(*unit) : NULL;
        if (own && Spells::CharmTookAlly(true, ctx.caster.IsFriendlyTo(charmer), mine->IsFriendlyTo(*own)) &&
            std::find(ctx.targets.begin(), ctx.targets.end(), unit) == ctx.targets.end())
        {
            ctx.targets.push_back(unit);
        }
    }
    return SpellHandlerOutcome<void>::Continue();
}

uint32 RegisterSpellTargetingHandlers(SpellHandlerRegistry& registry)
{
    static SpellTargetingRow<SpellTargetAllEnemyInAreaSite> const allEnemyInArea[] =
    {
        { 30769, &TargetAllEnemyInAreaSkipVictim },
        { 30843, &TargetAllEnemyInAreaSkipVictim },
        { 31347, &TargetAllEnemyInAreaSkipVictim },
        { 37676, &TargetAllEnemyInAreaSkipVictim },
        { 38028, &TargetAllEnemyInAreaSkipVictim },
        { 40618, &TargetAllEnemyInAreaSkipVictim },
        { 41376, &TargetAllEnemyInAreaSkipVictim },
        { 62166, &TargetAllEnemyInAreaSkipVictim },
        { 63981, &TargetAllEnemyInAreaSkipVictim },
        { 42005, &TargetAllEnemyInAreaBloodboil },
    };

    static SpellTargetingRow<SpellTargetEffectDummySite> const effectDummy[] =
    {
        { 20577, &TargetEffectDummyCannibalize },
    };

    static SpellTargetingRow<SpellTargetAllFriendlyUnitsAroundCasterSite> const allFriendlyUnitsAroundCaster[] =
    {
        { 64844, &TargetAllFriendlyUnitsAroundCaster64844 },
        { 64904, &TargetAllFriendlyUnitsAroundCaster64904 },
    };

    static SpellTargetingRow<SpellMaxTargetsGenericSite> const maxTargetsGeneric[] =
    {
        { 74452, &MaxTargetsGeneric74452 },
    };

    static SpellTargetingRow<SpellRadiusGenericSite> const radiusGeneric[] =
    {
        { 24811, &RadiusGeneric24811 },
        { 28241, &RadiusGenericGrobbulusPoison },
        { 54363, &RadiusGenericGrobbulusPoison },
        { 66881, &RadiusGenericSlimePool },
        { 67638, &RadiusGenericSlimePool },
        { 67639, &RadiusGenericSlimePool },
        { 67640, &RadiusGenericSlimePool },
        { 56438, &RadiusGeneric56438 },
    };

    static uint32 const empowerWill[] = { 16171 };

    uint32 rows = RegisterSpellTargetingRows(registry, allEnemyInArea);
    registry.RegisterDefault<SpellTargetAllEnemyInAreaSite>(&TargetAllEnemyInAreaDefault);
    ++rows;
    rows += RegisterSpellTargetingRows(registry, effectDummy);
    registry.RegisterDefault<SpellTargetEffectDummySite>(&TargetEffectDummyDefault);
    ++rows;
    rows += RegisterSpellTargetingRows(registry, allFriendlyUnitsAroundCaster);
    rows += RegisterSpellTargetingRows(registry, maxTargetsGeneric);
    rows += RegisterSpellTargetingRows(registry, radiusGeneric);
    rows += RegisterRanks<SelectTargetsHook>(registry, empowerWill, &EmpowerWillTargets);
    return rows;
}
