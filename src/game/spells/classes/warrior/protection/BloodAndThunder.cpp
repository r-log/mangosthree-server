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

#include "spells/classes/warrior/protection/BloodAndThunder.h"
#include "spells/classes/warrior/arms/ArmsShared.h"
#include "spells/classes/warrior/arms/Rend.h"
#include "spells/data/SpellMgr.h"
#include "combat/ForcedProcRoll.h"
#include "entities/unit/Unit.h"
#include "data/dbc/DBCStores.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitAuras.h"

#include <list>

namespace
{
    /// 84614, 84615: the ranks of Blood and Thunder, the higher first.
    uint32 const BLOOD_AND_THUNDER_RANKS[] = { Warrior::BLOOD_AND_THUNDER_RANK_2, Warrior::BLOOD_AND_THUNDER_RANK_1 };

    /// The effect of each rank that holds the chance (the dummy aura).
    SpellEffectIndex const CHANCE_EFFECT = EFFECT_INDEX_0;

    /// The script words of the talent's holder: the last Thunder Clap and the server update it came in
    /// (Warrior::FirstOfCast), and the answer of the roll made at its first hit (1 for yes).
    SpellEffectIndex const LAST_SPELL_WORD = EFFECT_INDEX_0;
    SpellEffectIndex const LAST_UPDATE_WORD = EFFECT_INDEX_1;
    SpellEffectIndex const ANSWER_WORD = EFFECT_INDEX_2;

    /// The yards of Thunder Clap's area: its first effect's radius in the client's data (8); 0 when the effect is
    /// missing.
    float ThunderClapRadius(SpellEntry const& thunderClap)
    {
        SpellEffectEntry const* effect = thunderClap.GetSpellEffect(EFFECT_INDEX_0);
        return effect ? GetSpellRadius(sSpellRadiusStore.LookupEntry(effect->GetRadiusIndex())) : 0.0f;
    }

    /// Whether an enemy within Thunder Clap's radius of the warrior holds his Rend (the area fill's rule: the units the
    /// clap itself strikes, the target among them).
    bool HisRendInReach(AfterHitContext& ctx)
    {
        std::list<Unit*> around;
        ctx.EnemiesAround(ctx.caster, ThunderClapRadius(ctx.spell), around);
        for (Unit* enemy : around)
        {
            if (enemy && enemy->Auras().GetSpellAuraHolder(Warrior::REND_BLEED, ctx.caster.GetObjectGuid()))
            {
                return true;
            }
        }
        return false;
    }

    /// 6343 (Thunder Clap), after a hit of it lands: a warrior who holds Blood and Thunder rolls the rank's chance once
    /// for the cast, at its first hit, when an enemy in reach holds his Rend; each hit of a cast whose answer is yes
    /// casts his Rend at the unit it hit, triggered, while that unit lives. A heal and a warrior with no rank do
    /// nothing.
    SpellHandlerOutcome<void> BloodAndThunderAfterHit(AfterHitContext& ctx)
    {
        if (ctx.heal)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        for (uint32 rank : BLOOD_AND_THUNDER_RANKS)
        {
            SpellAuraHolder* const holder = ctx.caster.Auras().GetSpellAuraHolder(rank);
            if (!holder)
            {
                continue;
            }
            AuraHandle talent(*holder);
            bool const first = Warrior::FirstOfCast(talent.ScriptWord(LAST_SPELL_WORD),
                                                    talent.ScriptWord(LAST_UPDATE_WORD),
                                                    Warrior::CastKeyOf(ctx.spell.ID),
                                                    int32(GameTime::GetGameTimeMS()));
            bool lands = false;
            if (Warrior::BloodAndThunderRolls(first, first && HisRendInReach(ctx)))
            {
                lands = Combat::ProcChanceLands(ctx.caster.GetObjectGuid(), rank,
                                                float(talent.Amount(CHANCE_EFFECT)));
            }
            int32& answer = talent.ScriptWord(ANSWER_WORD);
            answer = Warrior::BloodAndThunderAnswer(first, answer, lands);
            if (answer == 1 && ctx.target.IsAlive())
            {
                ctx.CastTriggered(ctx.target, Warrior::REND_BLEED);
            }
            break;
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Warrior::RegisterBloodAndThunder(SpellHandlerRegistry& registry)
{
    return RegisterScript<AfterHitHook>(registry, THUNDER_CLAP, &BloodAndThunderAfterHit) ? 1 : 0;
}

bool Warrior::BloodAndThunderRolls(bool firstHit, bool rendInReach)
{
    return firstHit && rendInReach;
}

int32 Warrior::BloodAndThunderAnswer(bool firstHit, int32 before, bool lands)
{
    if (firstHit)
    {
        return lands ? 1 : 0;
    }
    return before == 1 ? 1 : 0;
}
