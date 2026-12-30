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

#include "spells/SpellScriptHooks.h"
#include "maps/GridMap.h"
#include "spells/SpellScriptQueries.h"
#include "spells/auras/SpellAuras.h"
#include "spells/data/SpellMgr.h"
#include "spells/pipeline/Spell.h"
#include "spells/pipeline/TargetingRules.h"
#include "entities/object/ObjectLookup.h"
#include "entities/object/WorldObjectNotices.h"
#include "data/dbc/DBCStores.h"
#include "social/groups/Group.h"
#include "maps/grid/GridNotifiers.h"
#include "maps/grid/GridNotifiersImpl.h"
#include "maps/grid/CellImpl.h"
#include "entities/player/inventory/InventoryMgr.h"
#include "SpellCooldownMgr.h"
#include "Utilities/WorldClock.h"
#include "entities/unit/UnitCombat.h"
#include "entities/unit/UnitCasting.h"
#include "combat/DamageInfo.h"

#include <algorithm>
#include <ctime>
#include <functional>
#include <vector>

namespace
{
    /// A unit an area spell of `caster` that strikes enemies takes within `radius` yards of `center`, as the area
    /// fill of SPELL_TARGETS_AOE_DAMAGE takes it around a point: alive and attackable, in the caster's phase, no
    /// totem, not friendly to a player-controlled caster (hostile to any other), and within the radius.
    class AreaEnemyCheck
    {
        public:
            AreaEnemyCheck(Unit const& caster, Unit const& center, float radius)
                : m_caster(caster), m_center(center), m_radius(radius),
                  m_playerControlled(caster.IsControlledByPlayer()) {}

            WorldObject const& GetFocusObject() const { return m_center; }

            bool operator()(Unit* u)
            {
                if (!u->IsTargetableForAttack() || !u->Where().ShareFrame(m_caster.Where()) || u->IsTotem())
                {
                    return false;
                }
                if (m_playerControlled ? m_caster.IsFriendlyTo(u) : !m_caster.IsHostileTo(u))
                {
                    return false;
                }
                Geometry::Placement const& center = m_center.Where();
                return u->Where().WithinDist(Geometry::Vector3(center.X(), center.Y(), center.Z()), m_radius);
            }

        private:
            Unit const& m_caster;
            Unit const& m_center;
            float m_radius;
            bool m_playerControlled;
    };

    /// Fills `out`, cleared first, with the units an area spell of `caster` that strikes enemies takes within `radius`
    /// yards of `center` (AreaEnemyCheck) and that `caster` has a line of sight to, `center` itself among them when it
    /// qualifies; empty when `center` is in no world. The one body of the EnemiesAround of the after-hit and the
    /// aura-remove contexts.
    void FillEnemiesAround(Unit const& caster, Unit const& center, float radius, std::list<Unit*>& out)
    {
        out.clear();
        if (!center.IsInWorld())
        {
            return;
        }
        AreaEnemyCheck check(caster, center, radius);
        MaNGOS::UnitListSearcher<AreaEnemyCheck> searcher(out, check);
        Cell::VisitAllObjects(&center, searcher, radius);
        for (std::list<Unit*>::iterator i = out.begin(); i != out.end();)
        {
            if (!HasLineOfSight(**i, caster))
            {
                i = out.erase(i);
            }
            else
            {
                ++i;
            }
        }
    }

    /// `from` casts `spellId` at `to`, triggered; a non-zero entry of `basePoints` replaces that effect's value.
    /// False when the cast was refused.
    bool CastTriggeredSpell(Unit& from, Unit& to, uint32 spellId, int32 const* basePoints, Item* castItem,
                            Aura* triggeredByAura, ObjectGuid originalCaster, SpellEntry const* triggeredBy)
    {
        if (basePoints && (basePoints[EFFECT_INDEX_0] || basePoints[EFFECT_INDEX_1] || basePoints[EFFECT_INDEX_2]))
        {
            return from.CastCustomSpell(&to, spellId,
                                 basePoints[EFFECT_INDEX_0] ? &basePoints[EFFECT_INDEX_0] : NULL,
                                 basePoints[EFFECT_INDEX_1] ? &basePoints[EFFECT_INDEX_1] : NULL,
                                 basePoints[EFFECT_INDEX_2] ? &basePoints[EFFECT_INDEX_2] : NULL,
                                 true, castItem, triggeredByAura, originalCaster, triggeredBy);
        }
        else
        {
            return from.CastSpell(&to, spellId, true, castItem, triggeredByAura, originalCaster, triggeredBy);
        }
    }

    /// `caster` casts `spellId` at `to`, triggered by his own aura of `auraSpellId` at `auraEffect`; false, casting
    /// nothing, when he holds none.
    bool CastByHeldAura(Unit& caster, Unit& to, uint32 spellId, uint32 auraSpellId, SpellEffectIndex auraEffect,
                        int32 const* basePoints)
    {
        Aura* aura = caster.Auras().GetAura(auraSpellId, auraEffect);
        if (!aura)
        {
            return false;
        }
        CastTriggeredSpell(caster, to, spellId, basePoints, NULL, aura, ObjectGuid(), NULL);
        return true;
    }

    /// The dispel types the SPELL_EFFECT_DISPEL effects of `spell` name, as the bits of GetDispellMask; 0 for none.
    uint32 DispelMaskOf(SpellEntry const& spell)
    {
        uint32 mask = 0;
        for (int32 i = 0; i < MAX_EFFECT_INDEX; ++i)
        {
            SpellEffectEntry const* effect = spell.GetSpellEffect(SpellEffectIndex(i));
            if (effect && effect->Effect == SPELL_EFFECT_DISPEL)
            {
                mask |= GetDispellMask(DispelType(effect->EffectMiscValue_0));
            }
        }
        return mask;
    }

    /// The player `caster` is: a creature, a pet and a unit another player has charmed are not, whatever player owns or
    /// controls them; NULL for those.
    Player* CooldownOwner(Unit& caster)
    {
        Player* player = caster.GetCharmerOrOwnerPlayerOrPlayerItself();
        return player == &caster ? player : NULL;
    }

    /// Runs `cast`, the caster's cast of `spellId`, so that it neither waits on nor starts a cooldown of the spell or
    /// of its category.
    void CastKeepingCooldowns(Unit& caster, uint32 spellId, std::function<void()> const& cast)
    {
        Player* player = CooldownOwner(caster);
        SpellEntry const* spell = sSpellStore.LookupEntry(spellId);
        if (!player || !spell)
        {
            cast();
            return;
        }

        // the spell and every spell of its category: the cooldowns the cast checks and starts
        std::vector<uint32> ids(1, spellId);
        uint32 const category = spell->GetCategory();
        SpellCategoryStore::const_iterator const set = category ? sSpellCategoryStore.find(category) : sSpellCategoryStore.end();
        if (set != sSpellCategoryStore.end())
        {
            for (uint32 member : set->second)
            {
                if (member != spellId)
                {
                    ids.push_back(member);
                }
            }
        }
        player->Casting().GetSpellCooldownMgr().CastKeepingCooldowns(ids, cast);
    }

    /// Starts a cooldown of `ms` on `spellId` in the store of `caster` and tells his client (the cooldown packet
    /// Player::ProhibitSpellSchool sends, the spell and `ms`), replacing a cooldown the spell holds. Nothing for a caster
    /// that is not a player or an `ms` of 0. The one body of AfterCastContext::StartCooldown and AfterHitContext::StartCooldownOf.
    void StartPlayerCooldown(Unit& caster, uint32 spellId, uint32 ms)
    {
        if (!ms)
        {
            return;
        }

        Player* player = CooldownOwner(caster);
        if (!player)
        {
            return;
        }

        player->Casting().GetSpellCooldownMgr().AddSpellCooldown(spellId, 0, WorldClock::NowUnixMs() + ms);

        SpellCooldownTime cooldown;
        cooldown.spellId = spellId;
        cooldown.remainingMs = ms;
        sWorldObjectNotices.SpellCooldownsTold(*player, caster.GetObjectGuid(), 0x0, std::vector<SpellCooldownTime>(1, cooldown));
    }
}

DispelWatch::DispelWatch(Unit const& unit, uint32 dispelMask)
    : m_unit(unit), m_mask(dispelMask), m_before(Held(unit, dispelMask))
{
}

uint32 DispelWatch::Taken() const
{
    Stacks const now = Held(m_unit, m_mask);
    uint32 taken = 0;
    for (Stacks::const_iterator noted = m_before.begin(); noted != m_before.end(); ++noted)
    {
        Stacks::const_iterator const kept = now.find(noted->first);
        uint32 const left = kept == now.end() ? 0 : kept->second;
        if (left < noted->second)
        {
            taken += noted->second - left;
        }
    }
    return taken;
}

DispelWatch::Stacks DispelWatch::Held(Unit const& unit, uint32 dispelMask)
{
    Stacks held;
    if (!dispelMask)
    {
        return held;
    }
    UnitAuras::SpellAuraHolderMap const& holders = unit.Auras().GetSpellAuraHolderMap();
    for (UnitAuras::SpellAuraHolderMap::const_iterator i = holders.begin(); i != holders.end(); ++i)
    {
        SpellAuraHolder const* holder = i->second;
        uint32 const dispel = holder->GetSpellProto()->GetDispel();
        if (dispel < 32 && ((uint32(1) << dispel) & dispelMask))
        {
            held[std::make_pair(holder->GetId(), holder->GetCasterGuid().GetRawValue())] += holder->GetStackAmount();
        }
    }
    return held;
}

void AuraHandle::Shorten(int32 ms)
{
    int32 const left = m_holder.GetAuraDuration();
    if (ms <= 0 || left < 0 || m_holder.IsPermanent())
    {
        return;
    }
    int32 const rest = left > ms ? left - ms : 0;
    bool const timed = (m_holder.GetAuraFlags() & AFLAG_DURATION) != 0;
    m_holder.KeepAge();
    m_holder.SetAuraMaxDuration(rest);
    m_holder.SetAuraDuration(rest);
    if (timed)
    {
        m_holder.SetAuraFlags(m_holder.GetAuraFlags() | AFLAG_DURATION);
    }
    m_holder.SendAuraUpdate(false);
}

void AuraHandle::Extend(int32 ms)
{
    int32 const left = m_holder.GetAuraDuration();
    if (ms <= 0 || left < 0 || m_holder.IsPermanent())
    {
        return;
    }
    m_holder.KeepAge();
    m_holder.SetAuraMaxDuration(left + ms);
    m_holder.SetAuraDuration(left + ms);
    m_holder.SendAuraUpdate(false);
}

void SelectTargetsContext::RaidOrPartyByHealthWithPets(uint32 count, float radius)
{
    targets.clear();
    if (!m_cast)
    {
        return;
    }
    Unit* center = castTarget ? castTarget : &caster;
    m_cast->FillRaidOrPartyHealthPriorityTargets(targets, &caster, center, radius > 0.0f ? radius : m_radius, count,
                                                 true, true, true);
}

void SelectTargetsContext::GroupByHealthNear(Unit& center, uint32 count)
{
    targets.clear();
    if (!m_cast)
    {
        return;
    }
    // the whole raid first: Spell::CheckTarget drops whom the caster cannot see after the hook, so they go before the cut
    m_cast->FillRaidOrPartyHealthPriorityTargets(targets, &caster, &center, m_radius, MAX_RAID_SIZE, true, false, true);
    if (!spell.HasAttribute(SPELL_ATTR_EX2_IGNORE_LOS))
    {
        targets.remove_if([this](Unit const* unit) { return unit != &caster && !HasLineOfSight(*unit, caster); });
    }
    if (targets.size() > count)
    {
        targets.resize(count);
    }
}

void SelectTargetsContext::EnemiesAround(Unit const& center, float radius, std::list<Unit*>& out) const
{
    FillEnemiesAround(caster, center, radius, out);
}

float SelectTargetsContext::DistanceFromDestination(Unit const& unit) const
{
    if (!m_cast)
    {
        return 0.0f;
    }
    float x, y, z;
    m_cast->m_targets.getDestination(x, y, z);
    return unit.Where().CentreDistanceTo(Geometry::Vector3(x, y, z));
}

void SelectTargetsContext::SetCastWord(int32 value)
{
    if (m_castWord)
    {
        *m_castWord = value;
    }
}

namespace
{
    /// `spell`, the trigger to name for a cast of `spellId` made as `spell` hits or at a point: none when the cast
    /// would take `spell`'s missile speed for its own, having none.
    SpellEntry const* TriggerWithoutItsSpeed(SpellEntry const& spell, uint32 spellId)
    {
        SpellEntry const* made = sSpellStore.LookupEntry(spellId);
        return made && Spells::BorrowsMissileSpeed(spell, *made) ? NULL : &spell;
    }
}

void DummyEffectContext::CastTriggered(Unit& to, uint32 spellId, int32 const* basePoints)
{
    CastTriggeredSpell(caster, to, spellId, basePoints, NULL, NULL, ObjectGuid(),
                       TriggerWithoutItsSpeed(spell, spellId));
}

void DummyEffectContext::CastTriggeredFromAt(Unit& from, float x, float y, float z, uint32 spellId)
{
    from.CastSpell(x, y, z, spellId, true, NULL, NULL, caster.GetObjectGuid(), TriggerWithoutItsSpeed(spell, spellId));
}

void DummyEffectContext::CastTriggeredAtKeepingCooldowns(float x, float y, float z, uint32 spellId)
{
    CastKeepingCooldowns(caster, spellId, [&]() { CastTriggeredFromAt(caster, x, y, z, spellId); });
}

bool DummyEffectContext::CastIsTriggered() const
{
    return !m_cast || m_cast->IsTriggeredCast();
}

void DummyEffectContext::FinishCast()
{
    if (m_cast)
    {
        m_cast->finish(true);
    }
}

uint32 DummyEffectContext::TemporaryEnchantOf(WeaponAttackType hand) const
{
    if (caster.GetTypeId() != TYPEID_PLAYER)
    {
        return 0;
    }
    Item const* weapon = caster.GetWeaponForAttack(hand, true, true);
    return weapon ? weapon->GetEnchantmentId(TEMP_ENCHANTMENT_SLOT) : 0;
}

void DummyEffectContext::CreateItem(uint32 itemId)
{
    SpellEffectEntry const* effect = spell.GetSpellEffect(effIndex);
    if (m_cast && effect)
    {
        m_cast->DoCreateItem(effect, itemId);
    }
}

void DummyEffectContext::EndCooldownsWhere(bool (*picks)(SpellEntry const& spell))
{
    Player* player = CooldownOwner(caster);
    if (!player)
    {
        return;
    }

    const SpellCooldowns& cooldowns = player->Casting().GetSpellCooldownMgr().GetSpellCooldownMap();
    for (SpellCooldowns::const_iterator itr = cooldowns.begin(); itr != cooldowns.end();)
    {
        SpellEntry const* spellInfo = sSpellStore.LookupEntry(itr->first);

        if (spellInfo && picks(*spellInfo))
        {
            caster.Casting().RemoveSpellCooldown((itr++)->first, true);
        }
        else
        {
            ++itr;
        }
    }
}

bool MayStartFlying(Unit const& owner, Unit const& at)
{
    Player const* player = owner.GetCharmerOrOwnerPlayerOrPlayerItself();
    if (!player)
    {
        return false;
    }
    uint32 zone = 0;
    uint32 area = 0;
    at.GetTerrain()->GetZoneAndAreaId(zone, area, at.Where().X(), at.Where().Y(), at.Where().Z());
    return player->CanStartFlyInArea(at.GetMapId(), zone, area);
}

bool CheckCastContext::InCasterRaid(Unit const& unit) const
{
    Player const* casterPlayer = caster.ToPlayer();
    Player const* player = unit.GetCharmerOrOwnerPlayerOrPlayerItself();
    return casterPlayer && player && player->IsInSameRaidWith(casterPlayer);
}

bool DummyEffectContext::CasterMayRecharge(uint32 limitCategory) const
{
    Player* player = CooldownOwner(caster);
    if (!player)
    {
        return false;
    }

    Item* item = player->GetInventoryMgr().GetItemByLimitedCategory(limitCategory);
    return !item || !item->HasMaxCharges();
}

uint32 DummyEffectContext::CastTriggeredDispel(Unit& to, uint32 spellId)
{
    SpellEntry const* dispel = sSpellStore.LookupEntry(spellId);
    if (!dispel)
    {
        return 0;
    }
    DispelWatch const watch(to, DispelMaskOf(*dispel));
    CastTriggered(to, spellId);
    return watch.Taken();
}

void DummyEffectContext::RemoveAura(Unit& from, uint32 spellId)
{
    from.Auras().RemoveAurasDueToSpell(spellId);
}

void AfterHitContext::CastTriggered(Unit& to, uint32 spellId, int32 const* basePoints)
{
    CastTriggeredSpell(caster, to, spellId, basePoints, NULL, NULL, ObjectGuid(),
                       TriggerWithoutItsSpeed(spell, spellId));
}

bool AfterHitContext::CastTriggeredByAura(Unit& to, uint32 spellId, uint32 auraSpellId, SpellEffectIndex auraEffect,
                                          int32 const* basePoints)
{
    return CastByHeldAura(caster, to, spellId, auraSpellId, auraEffect, basePoints);
}

void AfterHitContext::CastTriggeredFrom(Unit& from, Unit& to, uint32 spellId, int32 const* basePoints)
{
    CastTriggeredSpell(from, to, spellId, basePoints, NULL, NULL, caster.GetObjectGuid(),
                       TriggerWithoutItsSpeed(spell, spellId));
}

void AfterHitContext::CastTriggeredKeepingCooldowns(Unit& to, uint32 spellId)
{
    CastKeepingCooldowns(caster, spellId, [&]() { CastTriggered(to, spellId); });
}

void DummyEffectContext::CastTriggeredKeepingCooldowns(Unit& to, uint32 spellId)
{
    CastKeepingCooldowns(caster, spellId, [&]() { CastTriggered(to, spellId); });
}

void AfterHitContext::CastTriggeredAsOwn(Unit& from, Unit& to, uint32 spellId)
{
    CastTriggeredSpell(from, to, spellId, NULL, NULL, NULL, ObjectGuid(), NULL);
}

void AfterHitContext::EnemiesAround(Unit const& center, float radius, std::list<Unit*>& out) const
{
    FillEnemiesAround(caster, center, radius, out);
}

void AfterHitContext::ShowImmune(Unit& to, uint32 spellId)
{
    caster.Combat().SendSpellMiss(&to, spellId, SPELL_MISS_IMMUNE);
}

void AfterHitContext::RemoveAura(Unit& from, uint32 spellId)
{
    from.Auras().RemoveAurasDueToSpell(spellId);
}

void PowerAmountContext::CastTriggered(Unit& to, uint32 spellId, int32 const* basePoints)
{
    CastTriggeredSpell(unit, to, spellId, basePoints, NULL, NULL, ObjectGuid(), NULL);
}

void AuraApplyContext::CastTriggered(Unit& to, uint32 spellId, int32 const* basePoints)
{
    CastTriggeredSpell(target, to, spellId, basePoints, NULL, NULL, aura.CasterGuid(), NULL);
}

void AuraApplyContext::CastTriggeredKeepingCooldowns(Unit& to, uint32 spellId, int32 const* basePoints)
{
    CastKeepingCooldowns(target, spellId, [&]() { CastTriggered(to, spellId, basePoints); });
}

void AuraApplyContext::CastTriggeredFrom(Unit& from, Unit& to, uint32 spellId)
{
    CastTriggeredSpell(from, to, spellId, NULL, NULL, NULL, ObjectGuid(), NULL);
}

void AuraApplyContext::CastTriggeredByAura(Unit& from, Unit& to, uint32 spellId, SpellEffectIndex eff,
                                           int32 const* basePoints)
{
    CastTriggeredSpell(from, to, spellId, basePoints, NULL, aura.Effect(eff), ObjectGuid(), NULL);
}

void AuraApplyContext::RemoveAura(Unit& from, uint32 spellId)
{
    from.Auras().RemoveAurasDueToSpell(spellId);
}

void AuraExpireContext::CastTriggered(Unit& to, uint32 spellId, int32 const* basePoints)
{
    CastTriggeredSpell(target, to, spellId, basePoints, NULL, NULL, aura.CasterGuid(), NULL);
}

void AuraRemoveContext::CastTriggered(Unit& to, uint32 spellId, int32 const* basePoints)
{
    CastTriggeredSpell(target, to, spellId, basePoints, NULL, NULL, aura.CasterGuid(), NULL);
}

void AuraRemoveContext::CastTriggeredKeepingCooldowns(Unit& to, uint32 spellId, int32 const* basePoints)
{
    CastKeepingCooldowns(target, spellId, [&]() { CastTriggered(to, spellId, basePoints); });
}

void AuraRemoveContext::CastTriggeredFrom(Unit& from, Unit& to, uint32 spellId, int32 const* basePoints)
{
    CastTriggeredSpell(from, to, spellId, basePoints, NULL, NULL, aura.CasterGuid(), NULL);
}

void AuraRemoveContext::EnemiesAround(Unit const& center, float radius, std::list<Unit*>& out) const
{
    if (!caster)
    {
        out.clear();
        return;
    }
    FillEnemiesAround(*caster, center, radius, out);
}

void AuraRemoveContext::RemoveAura(Unit& from, uint32 spellId)
{
    from.Auras().RemoveAurasDueToSpell(spellId);
}

void AuraRemoveContext::RemoveAuraOfCaster(Unit& from, uint32 spellId)
{
    from.Auras().RemoveAurasByCasterSpell(spellId, aura.CasterGuid());
}

bool AuraRemoveContext::GiveAuraFor(Unit& to, int32 durationMs, int32 scriptWord)
{
    if (!caster || durationMs <= 0 || !to.IsAlive() || to.IsImmuneToSpell(&spell, false))
    {
        return false;
    }

    SpellAuraHolder* holder = CreateSpellAuraHolder(&spell, &to, caster);
    bool made = false;
    for (int32 i = 0; i < MAX_EFFECT_INDEX; ++i)
    {
        SpellEffectIndex const eff = SpellEffectIndex(i);
        SpellEffectEntry const* effect = spell.GetSpellEffect(eff);
        if (effect && effect->Effect == SPELL_EFFECT_APPLY_AURA && !to.IsImmuneToSpellEffect(&spell, eff, false))
        {
            holder->AddAura(CreateAura(&spell, eff, NULL, holder, &to, caster), eff);
            made = true;
        }
    }
    if (!made)
    {
        delete holder;
        return false;
    }

    holder->SetAuraMaxDuration(durationMs);
    holder->SetAuraDuration(durationMs);
    holder->ScriptWord(EFFECT_INDEX_0) = scriptWord;
    ObjectGuid const casterGuid = caster->GetObjectGuid();
    if (!to.Auras().AddSpellAuraHolder(holder))
    {
        return false;
    }
    if (SpellAuraHolder* added = to.Auras().GetSpellAuraHolder(spell.ID, casterGuid))
    {
        added->SetState(SPELLAURAHOLDER_STATE_READY);
    }
    return true;
}

void DummyAuraContext::CastTriggeredByAura(Unit& from, Unit& to, uint32 spellId, int32 const* basePoints)
{
    CastTriggeredSpell(from, to, spellId, basePoints, NULL, m_aura, ObjectGuid(), NULL);
}

void DummyAuraContext::CastTriggered(Unit& from, Unit& to, uint32 spellId, int32 const* basePoints)
{
    CastTriggeredSpell(from, to, spellId, basePoints, NULL, NULL, ObjectGuid(), NULL);
}

void DummyAuraContext::RemoveAura(Unit& from, uint32 spellId)
{
    from.Auras().RemoveAurasDueToSpell(spellId);
}

void PeriodicTickContext::CastTriggeredAt(float x, float y, float z, uint32 spellId, int32 const* basePoints)
{
    if (!caster)
    {
        return;
    }
    if (!basePoints)
    {
        caster->CastSpell(x, y, z, spellId, true, NULL, NULL, ObjectGuid(), &spell);
        return;
    }
    // no Unit cast takes both a point and its own values, so the cast is made here as Unit::CastCustomSpell makes it
    SpellEntry const* info = sSpellStore.LookupEntry(spellId);
    if (!info)
    {
        return;
    }
    Spell* cast = new Spell(caster, info, true, ObjectGuid(), &spell);
    for (int32 i = 0; i < MAX_EFFECT_INDEX; ++i)
    {
        if (basePoints[i])
        {
            cast->m_currentBasePoints[i] = basePoints[i];
        }
    }
    SpellCastTargets targets;
    targets.setDestination(x, y, z);
    cast->SpellStart(&targets);
}

void PeriodicTickContext::CastTriggeredByAura(Unit& to, uint32 spellId, int32 const* basePoints)
{
    if (caster && m_aura)
    {
        CastTriggeredSpell(*caster, to, spellId, basePoints, NULL, m_aura, ObjectGuid(), NULL);
    }
}

void PeriodicTickContext::LoseHealth(uint32 loss)
{
    uint32 const health = target.GetHealth();
    loss = std::min(loss, health > 1 ? health - 1 : 0);
    if (m_aura)
    {
        SpellPeriodicAuraLogInfo log(m_aura, loss, 0, 0, 0, 0.0f);
        target.Combat().SendPeriodicAuraLog(&log);
    }
    target.ModifyHealth(-int32(loss));
}

void AfterCastContext::CastTriggeredAt(float x, float y, float z, uint32 spellId)
{
    caster.CastSpell(x, y, z, spellId, true, NULL, NULL, ObjectGuid(), TriggerWithoutItsSpeed(spell, spellId));
}

void AfterCastContext::CastTriggered(Unit& to, uint32 spellId, int32 const* basePoints)
{
    CastTriggeredSpell(caster, to, spellId, basePoints, NULL, NULL, ObjectGuid(), &spell);
}

void AfterCastContext::CastTriggeredKeepingCooldowns(Unit& to, uint32 spellId)
{
    CastKeepingCooldowns(caster, spellId, [&]() { CastTriggered(to, spellId); });
}

void AfterCastContext::StartCooldown(uint32 ms)
{
    StartPlayerCooldown(caster, spell.ID, ms);
}

bool AfterCastContext::ShortenCooldown(uint32 spellId, uint32 ms)
{
    Player* player = CooldownOwner(caster);
    if (!player || !ms)
    {
        return false;
    }

    // the store's own report of the cut goes to his client as the cut, as the proc path's cut sink sends it
    return player->Casting().GetSpellCooldownMgr().ShortenCooldown(spellId, ms, WorldClock::NowUnixMs(), caster.GetObjectGuid(),
                                                         [player](CooldownModifiedFact const& fact)
    {
        sWorldObjectNotices.SpellCooldownCut(*player, fact.spellId, fact.owner, fact.deltaMs);
    });
}

void AfterCastContext::CastTriggeredAtOwnTargets(uint32 spellId)
{
    if (!m_cast)
    {
        return;
    }
    SpellEntry const* info = sSpellStore.LookupEntry(spellId);
    if (!info)
    {
        sLog.outError("Spell::AddTriggeredSpell: unknown spell id %u used as triggred spell for spell %u)", spellId,
                      spell.ID);
        return;
    }
    Spell* triggered = new Spell(&caster, info, true, m_cast->GetOriginalCasterGuid());
    triggered->SpellStart(&m_cast->m_targets);
}

uint32 AfterCastContext::PowerCost() const
{
    return m_cast ? m_cast->GetPowerCost() : 0;
}

uint32 AfterCastContext::Dispelled() const
{
    return m_cast ? m_cast->GetDispelledStacks() : 0;
}

uint32 AfterCastContext::UsedHolyPower() const
{
    return m_cast ? m_cast->GetUsedHolyPower() : 0;
}

uint32 AfterCastContext::UsedComboPoints() const
{
    return m_cast ? m_cast->GetUsedComboPoints() : 0;
}

int32 AfterCastContext::CastWord() const
{
    return m_castWord ? *m_castWord : 0;
}

uint32 EffectValueContext::PowerCost() const
{
    return m_cast ? m_cast->GetPowerCost() : 0;
}

uint32 EffectValueContext::UsedHolyPower() const
{
    return m_cast ? m_cast->GetUsedHolyPower() : 0;
}

int32 EffectValueContext::CastWord() const
{
    return m_castWord ? *m_castWord : 0;
}

int32 AfterHitContext::CastWord() const
{
    return m_castWord ? *m_castWord : 0;
}

void EffectValueContext::SetCastWord(int32 value)
{
    if (m_castWord)
    {
        *m_castWord = value;
    }
}

int32 DamageDoneContext::CastWord() const
{
    return m_castWord ? *m_castWord : 0;
}

void DamageDoneContext::SetCastWord(int32 value)
{
    if (m_castWord)
    {
        *m_castWord = value;
    }
}

bool AfterHitContext::OnCooldown(uint32 spellId) const
{
    Player* player = CooldownOwner(caster);
    return player && player->Casting().GetSpellCooldownMgr().HasSpellCooldown(spellId, WorldClock::NowUnixMs());
}

void AfterHitContext::StartCooldownOf(uint32 spellId, uint32 ms)
{
    StartPlayerCooldown(caster, spellId, ms);
}

uint32 CastStartContext::CastTriggeredDispel(Unit& to, uint32 spellId)
{
    SpellEntry const* dispel = sSpellStore.LookupEntry(spellId);
    if (!dispel)
    {
        return 0;
    }
    DispelWatch const watch(to, DispelMaskOf(*dispel));
    CastTriggered(to, spellId);
    return watch.Taken();
}

void CastStartContext::CastTriggered(Unit& to, uint32 spellId, int32 const* basePoints)
{
    CastTriggeredSpell(caster, to, spellId, basePoints, NULL, NULL, ObjectGuid(), NULL);
}

void PetDeathContext::CastTriggered(Unit& to, uint32 spellId, int32 const* basePoints)
{
    if (owner)
    {
        CastTriggeredSpell(*owner, to, spellId, basePoints, NULL, NULL, ObjectGuid(), NULL);
    }
}

void PetDeathContext::CastTriggeredAt(float x, float y, float z, uint32 spellId)
{
    if (owner)
    {
        CastKeepingCooldowns(*owner, spellId, [&]()
        {
            owner->CastSpell(x, y, z, spellId, true, NULL, NULL, ObjectGuid(), &summonSpell);
        });
    }
}

void LaunchContext::CastTriggered(Unit& to, uint32 spellId, int32 const* basePoints)
{
    CastTriggeredSpell(caster, to, spellId, basePoints, NULL, NULL, ObjectGuid(), NULL);
}

bool LaunchContext::CastTriggeredByAura(Unit& to, uint32 spellId, uint32 auraSpellId, SpellEffectIndex auraEffect,
                                        int32 const* basePoints)
{
    return CastByHeldAura(caster, to, spellId, auraSpellId, auraEffect, basePoints);
}

void LaunchContext::RemoveSlowsOf(AuraType type)
{
    UnitAuras::AuraList const& auras = caster.Auras().GetAurasByType(type);
    for (UnitAuras::AuraList::const_iterator itr = auras.begin(); itr != auras.end();)
    {
        if ((*itr)->GetModifier()->m_amount < 0)
        {
            caster.Auras().RemoveSpellAuraHolder((*itr)->GetHolder());
            itr = auras.begin();
        }
        else
        {
            ++itr;
        }
    }
}

void PreHitContext::CastTriggered(Unit& to, uint32 spellId, int32 const* basePoints)
{
    CastTriggeredSpell(caster, to, spellId, basePoints, castItem, NULL, ObjectGuid(), NULL);
}

void PreHitContext::SkipEffect(SpellEffectIndex effIndex)
{
    if (m_hitEffects && effIndex < MAX_EFFECT_INDEX)
    {
        *m_hitEffects &= ~(1u << effIndex);
    }
}

uint32 PreHitContext::InterruptibleSchools() const
{
    for (uint32 i = 0; m_hitEffects && i < MAX_EFFECT_INDEX; ++i)
    {
        SpellEffectEntry const* effect = spell.GetSpellEffect(SpellEffectIndex(i));
        if ((*m_hitEffects & (1u << i)) && effect && effect->Effect == SPELL_EFFECT_INTERRUPT_CAST)
        {
            return Spell::InterruptibleSchools(target);
        }
    }
    return 0;
}

void DamageTakenContext::CastTriggeredFrom(Unit& from, Unit& to, uint32 spellId, int32 const* basePoints)
{
    CastTriggeredSpell(from, to, spellId, basePoints, NULL, NULL, ObjectGuid(), NULL);
}

namespace
{
    /// The hits being held, the innermost last; one list to a thread, as each map runs on one.
    thread_local std::vector<std::pair<Unit const*, uint32> > pendingHits;
}

Spells::PendingHit::PendingHit(Unit const& victim, uint32 damage)
{
    pendingHits.push_back(std::make_pair(&victim, damage));
}

Spells::PendingHit::~PendingHit()
{
    pendingHits.pop_back();
}

uint32 Spells::PendingHit::On(Unit const& victim)
{
    uint32 pending = 0;
    for (std::size_t i = 0; i < pendingHits.size(); ++i)
    {
        if (pendingHits[i].first == &victim)
        {
            pending += pendingHits[i].second;
        }
    }
    return pending;
}

namespace
{
    /// The innermost scope of a hit being dealt; one chain to a thread.
    thread_local Spells::AfterDamageCasts* afterDamage = NULL;
}

Spells::AfterDamageCasts::AfterDamageCasts(Unit& victim) : m_victim(victim), m_outer(afterDamage)
{
    afterDamage = this;
}

Spells::AfterDamageCasts::~AfterDamageCasts()
{
    afterDamage = m_outer;
    for (Cast& cast : m_casts)
    {
        if (m_victim.IsAlive() && m_victim.IsInWorld())
        {
            CastTriggeredSpell(m_victim, m_victim, cast.spellId, cast.basePoints, NULL, cast.aura, ObjectGuid(), NULL);
        }
        cast.aura->GetHolder()->SetInUse(false);
        cast.aura->SetInUse(false);
    }
}

bool Spells::AfterDamageCasts::Hold(Unit& victim, Aura& aura, uint32 spellId, int32 const* basePoints)
{
    for (AfterDamageCasts* scope = afterDamage; scope; scope = scope->m_outer)
    {
        if (&scope->m_victim == &victim)
        {
            Cast cast = { &aura, spellId, { 0, 0, 0 } };
            for (int32 i = 0; basePoints && i < MAX_EFFECT_INDEX; ++i)
            {
                cast.basePoints[i] = basePoints[i];
            }
            aura.SetInUse(true);                    // the proc may take the holder's last charge before the cast
            aura.GetHolder()->SetInUse(true);
            scope->m_casts.push_back(cast);
            return true;
        }
    }
    return false;
}

uint32 DamageTakenContext::HealthBeforeHit() const
{
    uint32 const pending = Spells::PendingHit::On(victim);
    return victim.GetHealth() > pending ? victim.GetHealth() - pending : 0;
}

std::vector<uint32> Spells::DamageTakenSpells(SpellHandlerRegistry const& registry)
{
    std::vector<uint32> ids;
    std::vector<std::pair<uint32, uint32> > const keys = registry.Keys();
    for (std::vector<std::pair<uint32, uint32> >::const_iterator key = keys.begin(); key != keys.end(); ++key)
    {
        if (key->first == DamageTakenHook::Key)
        {
            ids.push_back(key->second);
        }
    }
    return ids;
}

void Spells::DispatchDamageTaken(SpellHandlerRegistry const& registry, std::vector<uint32> const& spellIds,
                                 Unit& victim, Unit& attacker, uint32 damage, uint32 absorbed)
{
    // every holder is collected and held in use before the first row runs: a row may remove a holder (the engine then
    // keeps it until it is no longer in use) or add one (not dispatched for this hit)
    std::vector<SpellAuraHolder*> held;
    for (std::vector<uint32>::const_iterator id = spellIds.begin(); id != spellIds.end(); ++id)
    {
        UnitAuras::SpellAuraHolderBounds bounds = victim.Auras().GetSpellAuraHolderBounds(*id);
        for (UnitAuras::SpellAuraHolderMap::iterator itr = bounds.first; itr != bounds.second; ++itr)
        {
            SpellAuraHolder* holder = itr->second;
            if (holder->GetState() != SPELLAURAHOLDER_STATE_READY || holder->IsDeleted())
            {
                continue;
            }
            holder->SetInUse(true);
            held.push_back(holder);
        }
    }

    for (std::vector<SpellAuraHolder*>::const_iterator itr = held.begin(); itr != held.end(); ++itr)
    {
        SpellAuraHolder* holder = *itr;
        if (holder->IsDeleted())
        {
            continue;
        }
        DamageTakenContext context(victim, attacker, *holder->GetSpellProto(), AuraHandle(*holder), damage, absorbed);
        registry.Dispatch<DamageTakenHook>(holder->GetId(), context);
    }

    for (std::vector<SpellAuraHolder*>::const_iterator itr = held.begin(); itr != held.end(); ++itr)
    {
        (*itr)->SetInUse(false);
    }
}

void Spells::DispatchDamageTaken(Unit& victim, Unit& attacker, uint32 damage, uint32 absorbed)
{
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    static std::vector<uint32> const spellIds = DamageTakenSpells(game);
    if (!spellIds.empty())
    {
        DispatchDamageTaken(game, spellIds, victim, attacker, damage, absorbed);
    }
}

void AbsorbContext::Reflect(uint32 spellId, int32 damage)
{
    if (!canReflect || ReflectTaken())
    {
        return;
    }
    m_reflectDamage = damage;
    m_reflectSpell = spellId;
    if (m_aura)
    {
        m_reflectAura = m_aura;
        m_aura->SetInUse(true);                     // lock the aura from final deletion until the engine's cast
        m_aura->GetHolder()->SetInUse(true);        // and its holder
    }
}

void AbsorbContext::CastTriggered(uint32 spellId, int32 const* basePoints)
{
    if (m_aura)
    {
        CastTriggeredSpell(target, target, spellId, basePoints, NULL, m_aura, ObjectGuid(), NULL);
    }
}

Item* OnProcContext::CastItem() const
{
    return m_castItemGuid ? caster.GetItemByGuid(m_castItemGuid) : NULL;
}

bool OnProcContext::CastTriggered(Unit& to, uint32 spellId, int32 const* basePoints)
{
    if (&to != &caster && !to.IsAlive())
    {
        return false;
    }

    bool const playerCooldown = cooldown && caster.GetTypeId() == TYPEID_PLAYER;
    if (playerCooldown && (m_cooldowns.HasSpellCooldown(spellId, WorldClock::NowUnixMs()) || m_cooldowns.HasProcCooldown(spellId, getMSTime())))
    {
        return false;
    }

    if (!CastTriggeredSpell(caster, to, spellId, basePoints, CastItem(), m_triggeredByAura, ObjectGuid(), NULL))
    {
        return false;
    }

    if (playerCooldown)
    {
        m_cooldowns.AddProcCooldown(spellId, getMSTime(), cooldown);
    }
    return true;
}

bool OnProcContext::CastTriggeredAfterHit(uint32 spellId, int32 const* basePoints)
{
    bool const playerCooldown = cooldown && caster.GetTypeId() == TYPEID_PLAYER;
    if (playerCooldown && (m_cooldowns.HasSpellCooldown(spellId, WorldClock::NowUnixMs()) || m_cooldowns.HasProcCooldown(spellId, getMSTime())))
    {
        return false;
    }
    if (!m_triggeredByAura || !Spells::AfterDamageCasts::Hold(caster, *m_triggeredByAura, spellId, basePoints))
    {
        return CastTriggered(caster, spellId, basePoints);
    }
    if (playerCooldown)
    {
        m_cooldowns.AddProcCooldown(spellId, getMSTime(), cooldown);
    }
    return true;
}

void OnProcContext::CastTriggeredFrom(Unit& from, Unit& to, uint32 spellId, int32 const* basePoints)
{
    CastTriggeredSpell(from, to, spellId, basePoints, NULL, m_triggeredByAura, ObjectGuid(), NULL);
}

void OnProcContext::CastTriggeredFor(Unit& from, Unit& to, Unit& giver, uint32 spellId, int32 const* basePoints)
{
    CastTriggeredSpell(from, to, spellId, basePoints, NULL, m_triggeredByAura, giver.GetObjectGuid(), NULL);
}

namespace
{
    /// The generic cast `caster` runs and has not finished; NULL for none.
    Spell* RunningCast(Unit& caster)
    {
        // an instant cast is running while it executes, a missile's while it is in flight
        Spell* running = caster.Casting().GetCurrentSpell(CURRENT_GENERIC_SPELL);
        bool const runs = running && running->getState() != SPELL_STATE_FINISHED &&
                          (running->IsExecutedCurrently() || running->getState() == SPELL_STATE_DELAYED);
        return runs ? running : NULL;
    }
}

bool OnProcContext::WaitsForFinish(uint32 spellId) const
{
    Spell const* running = RunningCast(caster);
    return running && running->WaitsForFinish(spellId);
}

bool OnProcContext::KeepComboPoints(uint32 finisher)
{
    Spell* running = RunningCast(caster);
    if (!running || running->m_spellInfo->ID != finisher)
    {
        return false;
    }
    running->KeepComboPoints();
    return true;
}

void OnProcContext::CastAfterFinish(Unit& to, uint32 spellId)
{
    if (Spell* running = RunningCast(caster))
    {
        running->CastAfterFinish(spellId, to.GetObjectGuid());
        return;
    }
    CastTriggered(to, spellId);
}

Unit* OnProcContext::ComboTarget() const
{
    Player const* player = caster.ToPlayer();
    return player ? ObjectLookup::GetUnit(caster, player->GetComboTargetGuid()) : NULL;
}

bool OnProcContext::OnCooldown(uint32 spellId) const
{
    return m_cooldowns.HasSpellCooldown(spellId, WorldClock::NowUnixMs()) || m_cooldowns.HasProcCooldown(spellId, getMSTime());
}

bool OnProcContext::ShortenCooldown(uint32 spellId, uint32 ms)
{
    if (!m_cutSink)
    {
        return false;
    }
    return m_cooldowns.ShortenCooldown(spellId, ms, WorldClock::NowUnixMs(), caster.GetObjectGuid(), *m_cutSink);
}
