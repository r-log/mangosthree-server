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

#include "spells/classes/paladin/ItemSpells.h"
#include "data/dbc/DBCStores.h"
#include "spells/hooks/AuraHandle.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"
#include "combat/ForcedProcRoll.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"
#include "Utilities/Util.h"

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    uint32 const HOLY_POWER_TIER_3[] = { 28789 };
    uint32 const TALISMAN_OF_ZEAL[] = { 40470 };
    uint32 const TIER_8_HOLY_2P[] = { 64890 };
    uint32 const ANGER_CAPACITOR[] = { 71406, 71545 };
    uint32 const HEARTPIERCE[] = { 71880, 71892 };
    uint32 const HEALING_DISCOUNT[] = { 37705 };
    uint32 const SOUL_PRESERVER[] = { 60510 };
    uint32 const CHARGED_TRINKETS[] = { 37657, 54841, 67712, 67758 };
    uint32 const BONUS_HEALING[] = { 40971 };
    uint32 const BLESSING_OF_FAITH[] = { 37877 };

    /// What the auras cast.
    uint32 const HOLY_MENDING = 64891;
    uint32 const MOTE_OF_ANGER = 71432;
    uint32 const MANIFEST_ANGER_MAIN_HAND = 71433;
    uint32 const MANIFEST_ANGER_OFF_HAND = 71434;
    uint32 const HEALING_DISCOUNT_BUFF = 37706;
    uint32 const SOUL_PRESERVER_BUFF = 60515;

    Paladin::ChargedTrinket const TRINKETS[] =
    {
        { 37657, 37658, 37661 },    // Lightning Capacitor
        { 54841, 54842, 54843 },    // Thunder Capacitor
        { 67712, 67713, 67714 },    // Reign of the Unliving and of the Dead
        { 67758, 67759, 67760 },    // the same, heroic
    };

    /// 28789: Holy Power: the proc of its dummy effect: the unit casts a buff at the unit healed by that unit's class,
    /// triggered by the aura. FAILED for an event with no other unit, and for one of a class with no buff.
    ProcOutcome HolyPowerProc(OnProcContext& ctx)
    {
        if (!Paladin::ProcEffectIs(ctx, SPELL_AURA_DUMMY))
        {
            return ProcOutcome::Continue();
        }
        uint32 const buff = ctx.victim ? Paladin::HolyPowerBuff(ctx.victim->getClass()) : 0;
        if (!buff)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        return ProcOutcome::Return(Paladin::CastProcSpell(ctx, *ctx.victim, buff));
    }

    /// 40470: Ashtongue Talisman of Zeal: the proc of its dummy effect: after Holy Light or Flash of Light the unit
    /// casts 40471 at the unit healed at 15 percent, after a Judgement 40472 at its target at 50 percent. FAILED for
    /// any other proc spell or none, a lost roll, or an event with no other unit.
    ProcOutcome TalismanOfZealProc(OnProcContext& ctx)
    {
        if (!Paladin::ProcEffectIs(ctx, SPELL_AURA_DUMMY))
        {
            return ProcOutcome::Continue();
        }
        Paladin::TalismanCast const cast = Paladin::TalismanOfZealCast(ctx.procSpell ? ctx.procSpell->ID : 0);
        if (!cast.spellId || !Combat::ProcChanceLands(ctx.caster.GetObjectGuid(), ctx.spell.ID, cast.chance) ||
            !ctx.victim)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        return ProcOutcome::Return(Paladin::CastProcSpell(ctx, *ctx.victim, cast.spellId));
    }

    /// 64890: Item - Paladin T8 Holy 2P Bonus: the proc of its dummy effect: the unit casts Holy Mending (64891) at
    /// the unit healed, triggered by the aura, for the aura's percent of the heal split over its ticks. FAILED for an
    /// event with no other unit.
    ProcOutcome HolyMendingProc(OnProcContext& ctx)
    {
        if (!Paladin::ProcEffectIs(ctx, SPELL_AURA_DUMMY))
        {
            return ProcOutcome::Continue();
        }
        if (!ctx.victim)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        int32 const basePoints[MAX_EFFECT_INDEX] =
        {
            int32(int32(ctx.triggerAmount * ctx.damage / 100) / GetSpellAuraMaxTicks(HOLY_MENDING)), 0, 0
        };
        return ProcOutcome::Return(Paladin::CastProcSpell(ctx, *ctx.victim, HOLY_MENDING, basePoints));
    }

    /// 71406, 71545: Anger Capacitor: the proc of its dummy effect: the unit casts a Mote of Anger (71432), triggered
    /// by the aura; at the full stack (one fewer for 71545) the motes go and it strikes the victim with 71433, or at
    /// half chance with 71434 when it holds an off-hand weapon, cast with no aura. FAILED with no victim, no 71432, or
    /// a proc from the strike itself.
    ProcOutcome AngerCapacitorProc(OnProcContext& ctx)
    {
        if (!Paladin::ProcEffectIs(ctx, SPELL_AURA_DUMMY))
        {
            return ProcOutcome::Continue();
        }
        SpellEntry const* mote = sSpellStore.LookupEntry(MOTE_OF_ANGER);
        if (!ctx.victim || !mote || Paladin::IsManifestAnger(ctx.procSpell ? ctx.procSpell->ID : 0))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }

        SpellAuraHolder* motes = ctx.caster.Auras().GetSpellAuraHolder(MOTE_OF_ANGER);
        if (motes && uint32(AuraHandle(*motes).Stacks() + 1) >=
                         Paladin::MoteReleaseStack(ctx.spell.ID, mote->GetStackAmount()))
        {
            ctx.caster.Auras().RemoveAurasDueToSpell(MOTE_OF_ANGER);
            ctx.caster.CastSpell(ctx.victim,
                                 !ctx.caster.Combat().haveOffhandWeapon() || roll_chance_i(50)
                                     ? MANIFEST_ANGER_MAIN_HAND : MANIFEST_ANGER_OFF_HAND, true);
            return ProcOutcome::Return(SPELL_AURA_PROC_OK);
        }
        return ProcOutcome::Return(Paladin::CastProcSpell(ctx, *ctx.victim, MOTE_OF_ANGER));
    }

    /// 71880, 71892: Heartpierce: the proc of its dummy effect: a player casts the buff of its power (energy, rage or
    /// mana), triggered by the aura, at the victim. FAILED for a unit that is no player, for another power and for an
    /// event with no victim.
    ProcOutcome HeartpierceProc(OnProcContext& ctx)
    {
        if (!Paladin::ProcEffectIs(ctx, SPELL_AURA_DUMMY))
        {
            return ProcOutcome::Continue();
        }
        uint32 const buff = ctx.caster.GetTypeId() == TYPEID_PLAYER
            ? Paladin::HeartpierceBuff(ctx.spell.ID, ctx.caster.GetPowerType()) : 0;
        if (!buff || !ctx.victim)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        return ProcOutcome::Return(Paladin::CastProcSpell(ctx, *ctx.victim, buff));
    }

    /// 37705: Healing Discount (Eye of Gruul): the proc of its proc-trigger effect: the unit casts 37706 at himself.
    ProcOutcome HealingDiscountProc(OnProcContext& ctx)
    {
        if (!Paladin::ProcEffectIs(ctx, SPELL_AURA_PROC_TRIGGER_SPELL))
        {
            return ProcOutcome::Continue();
        }
        return ProcOutcome::Return(Paladin::CastProcTriggerSpell(ctx, HEALING_DISCOUNT_BUFF, &ctx.caster));
    }

    /// 60510: Soul Preserver: the proc of its proc-trigger effect: the unit casts 60515 at himself.
    ProcOutcome SoulPreserverProc(OnProcContext& ctx)
    {
        if (!Paladin::ProcEffectIs(ctx, SPELL_AURA_PROC_TRIGGER_SPELL))
        {
            return ProcOutcome::Continue();
        }
        return ProcOutcome::Return(Paladin::CastProcTriggerSpell(ctx, SOUL_PRESERVER_BUFF, &ctx.caster));
    }

    /// 37657, 54841, 67712, 67758: the trinkets that gather charges: the proc of their proc-trigger effect: the unit
    /// casts a charge at himself, triggered by the aura; at the aura's amount of charges they go and the release is
    /// cast at the victim. The charge is cast with the proc's cooldown, so that no charge is gained more often than it
    /// ("cannot be gained more often than once every" 2.5 or 2 sec, the trinkets' text). FAILED with no living victim,
    /// for a charge the cooldown refuses, and below the full stack.
    ProcOutcome ChargedTrinketProc(OnProcContext& ctx)
    {
        if (!Paladin::ProcEffectIs(ctx, SPELL_AURA_PROC_TRIGGER_SPELL))
        {
            return ProcOutcome::Continue();
        }
        Paladin::ChargedTrinket const* trinket = Paladin::FindChargedTrinket(ctx.spell.ID);
        if (!trinket || !ctx.victim || !ctx.victim->IsAlive() || !ctx.CastTriggered(ctx.caster, trinket->charge))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        SpellAuraHolder* charges = ctx.caster.Auras().GetSpellAuraHolder(trinket->charge);
        if (!charges || AuraHandle(*charges).Stacks() < uint32(ctx.triggerAmount))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        ctx.caster.Auras().RemoveAurasDueToSpell(trinket->charge);
        return ProcOutcome::Return(Paladin::CastProcTriggerSpell(ctx, trinket->release, ctx.victim));
    }

    /// 40971: Bonus Healing (Crystal Spire of Karabor): the proc of its proc-trigger effect: the engine casts the
    /// trigger spell 40972 when the unit healed is at or below the aura's percent of health. FAILED above it, or with
    /// no unit healed.
    ProcOutcome BonusHealingProc(OnProcContext& ctx)
    {
        if (!Paladin::ProcEffectIs(ctx, SPELL_AURA_PROC_TRIGGER_SPELL))
        {
            return ProcOutcome::Continue();
        }
        if (!ctx.victim || ctx.victim->GetHealth() > ctx.victim->GetMaxHealth() * ctx.triggerAmount / 100)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        return ProcOutcome::Continue();
    }

    /// 37877: Blessing of Faith (Lower City Prayerbook): its dummy effect: the unit casts on itself the Blessing of
    /// Lower City of the target's class, triggered; nothing with no target or for a class with no blessing.
    SpellHandlerOutcome<void> BlessingOfFaithEffect(DummyEffectContext& ctx)
    {
        if (uint32 const buff = ctx.target ? Paladin::BlessingOfFaithBuff(ctx.target->getClass()) : 0)
        {
            ctx.CastTriggered(ctx.caster, buff);
        }
        return SpellHandlerOutcome<void>::Return();
    }
}

uint32 Paladin::RegisterItemSpells(SpellHandlerRegistry& registry)
{
    return RegisterRanks<OnProcHook>(registry, HOLY_POWER_TIER_3, &HolyPowerProc) +
           RegisterRanks<OnProcHook>(registry, TALISMAN_OF_ZEAL, &TalismanOfZealProc) +
           RegisterRanks<OnProcHook>(registry, TIER_8_HOLY_2P, &HolyMendingProc) +
           RegisterRanks<OnProcHook>(registry, ANGER_CAPACITOR, &AngerCapacitorProc) +
           RegisterRanks<OnProcHook>(registry, HEARTPIERCE, &HeartpierceProc) +
           RegisterRanks<OnProcHook>(registry, HEALING_DISCOUNT, &HealingDiscountProc) +
           RegisterRanks<OnProcHook>(registry, SOUL_PRESERVER, &SoulPreserverProc) +
           RegisterRanks<OnProcHook>(registry, CHARGED_TRINKETS, &ChargedTrinketProc) +
           RegisterRanks<OnProcHook>(registry, BONUS_HEALING, &BonusHealingProc) +
           RegisterRanks<DummyEffectHook>(registry, BLESSING_OF_FAITH, &BlessingOfFaithEffect);
}

uint32 Paladin::BlessingOfFaithBuff(uint8 classId)
{
    switch (classId)
    {
        case CLASS_DRUID:   return 37878;
        case CLASS_PALADIN: return 37879;
        case CLASS_PRIEST:  return 37880;
        case CLASS_SHAMAN:  return 37881;
        default:            return 0;
    }
}

uint32 Paladin::HolyPowerBuff(uint8 classId)
{
    switch (classId)
    {
        case CLASS_PALADIN:
        case CLASS_PRIEST:
        case CLASS_SHAMAN:
        case CLASS_DRUID:
            return 28795;       // mana regeneration
        case CLASS_MAGE:
        case CLASS_WARLOCK:
            return 28793;       // spell power
        case CLASS_HUNTER:
        case CLASS_ROGUE:
            return 28791;       // attack power
        case CLASS_WARRIOR:
            return 28790;       // armor
        default:
            return 0;
    }
}

Paladin::TalismanCast Paladin::TalismanOfZealCast(uint32 procSpellId)
{
    switch (procSpellId)
    {
        case 635:           // Holy Light
        case 19750:         // Flash of Light
            return { 40471, 15.0f };
        case 20187:         // Judgement of Righteousness
        case 31804:         // Judgement of Truth
        case 54158:         // Judgement
            return { 40472, 50.0f };
        default:
            return { 0, 0.0f };
    }
}

uint32 Paladin::HeartpierceBuff(uint32 auraId, uint8 powerType)
{
    bool const heroic = auraId == 71892;
    switch (powerType)
    {
        case POWER_ENERGY: return heroic ? 71887 : 71882;
        case POWER_RAGE:   return heroic ? 71886 : 71883;
        case POWER_MANA:   return heroic ? 71888 : 71881;
        default:           return 0;
    }
}

Paladin::ChargedTrinket const* Paladin::FindChargedTrinket(uint32 auraId)
{
    for (ChargedTrinket const& trinket : TRINKETS)
    {
        if (trinket.aura == auraId)
        {
            return &trinket;
        }
    }
    return NULL;
}

uint32 Paladin::MoteReleaseStack(uint32 auraId, uint32 stackLimit)
{
    return stackLimit - (auraId == 71545 ? 1 : 0);
}

bool Paladin::IsManifestAnger(uint32 spellId)
{
    return spellId == MANIFEST_ANGER_MAIN_HAND || spellId == MANIFEST_ANGER_OFF_HAND;
}
