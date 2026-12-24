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

#include "spells/classes/paladin/retribution/Judgement.h"
#include "spells/classes/paladin/protection/JudgementsOfTheWise.h"
#include "entities/unit/Unit.h"
#include "data/dbc/DBCStores.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/DamageDoneHook.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/Register.h"
#include "spells/data/SpellAuraDefines.h"
#include "entities/unit/UnitAuras.h"

namespace
{
    uint32 const JUDGEMENT = 20271;
    uint32 const JUDGEMENT_OF_TRUTH = 31804;
    /// Censure, the damage over time of Seal of Truth whose stacks Judgement of Truth counts.
    uint32 const CENSURE = 31803;

    /// The judgement of a seal that names none in its third effect: the 4.3.4 data's Judgement (54158).
    uint32 const SEAL_JUDGEMENT = 54158;

    /// The seals, in the order Judgement looks for the one he holds: Truth, Righteousness, Justice and Insight.
    uint32 const SEALS[] = { 31801, 20154, 20164, 20165 };

    /// The percent Judgement of Truth's hit gains for each stack of Censure, from 31804's text: "increased by 20% for
    /// each application of Censure on the target".
    int32 const PERCENT_PER_STACK = 20;

    /// 20271 effect 0: casts the judgement of the first seal the caster holds at the target and leaves the seal on him;
    /// a caster with no seal casts none. The effect ends here whatever the seal is.
    SpellHandlerOutcome<void> JudgementEffect(DummyEffectContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        if (!ctx.target || !ctx.target->IsAlive())
        {
            return SpellHandlerOutcome<void>::Return();
        }

        for (uint32 seal : SEALS)
        {
            if (!ctx.caster.Auras().HasAura(seal))
            {
                continue;
            }
            SpellEntry const* sealSpell = sSpellStore.LookupEntry(seal);
            SpellEffectEntry const* named = sealSpell ? sealSpell->GetSpellEffect(EFFECT_INDEX_2) : NULL;
            ctx.CastTriggered(*ctx.target, named ? Paladin::JudgementOfSeal(named->Effect, named->EffectAura,
                                                                            named->CalculateSimpleValue())
                                                 : Paladin::JudgementOfSeal(0, 0, 0));
            break;
        }
        return SpellHandlerOutcome<void>::Return();
    }

    /// 31804: the hit takes the percent of the caster's Censure stacks on the victim, counted now, before the seal's
    /// proc of this hit casts the next application.
    SpellHandlerOutcome<void> JudgementOfTruthDamage(DamageDoneContext& ctx)
    {
        SpellAuraHolder* censure = ctx.victim.Auras().GetSpellAuraHolder(CENSURE, ctx.caster.GetObjectGuid());
        ctx.doneTotalMod *= Paladin::JudgementOfTruthBonus(censure ? AuraHandle(*censure).Stacks() : 0);
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 20271 at the cast's end: every Judgement used runs the bodies of the talents that pay for one used
    /// (Paladin::JudgementUsedBodies), the official 4.2.0 note names Judgements of the Wise there ("now procs on
    /// attempt rather than on strike") and does not name Judgements of the Bold, which therefore stays behind the
    /// landed test. A Judgement that landed on an enemy then runs the bodies of the talents that hang on it
    /// (Paladin::JudgementAfterCastBodies, in their order) and rolls Divine Purpose (Paladin::RollDivinePurpose, once
    /// for the cast). A Judgement that missed or was avoided casts no judgement and gives none of those parts. That is
    /// a ruling, not a captured fact (every Judgement in the retail capture landed): it follows where the judgement
    /// itself is cast (Judgement's dummy effect, on a hit), and a Judgement that landed is the one whose enemies hit
    /// are above 0, the reading Divine Purpose's roll on it takes too.
    SpellHandlerOutcome<void> JudgementAfterCast(AfterCastContext& ctx)
    {
        for (Paladin::JudgementAfterCastBody body : Paladin::JudgementUsedBodies())
        {
            body(ctx);
        }
        if (ctx.enemiesHit == 0)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        for (Paladin::JudgementAfterCastBody body : Paladin::JudgementAfterCastBodies())
        {
            body(ctx);
        }
        Paladin::RollDivinePurpose(ctx, true);
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Paladin::RegisterJudgement(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<DummyEffectHook>(registry, JUDGEMENT, &JudgementEffect) ? 1 : 0;
    rows += RegisterScript<DamageDoneHook>(registry, JUDGEMENT_OF_TRUTH, &JudgementOfTruthDamage) ? 1 : 0;
    rows += RegisterScript<AfterCastHook>(registry, JUDGEMENT, &JudgementAfterCast) ? 1 : 0;
    return rows;
}

std::vector<Paladin::JudgementAfterCastBody> const& Paladin::JudgementAfterCastBodies()
{
    static std::vector<JudgementAfterCastBody> const bodies =
    {
        &JudgementsOfTheBoldAfter,
        &CommunionAfter,
        &LongArmOfTheLawAfter,
    };
    return bodies;
}

std::vector<Paladin::JudgementAfterCastBody> const& Paladin::JudgementUsedBodies()
{
    static std::vector<JudgementAfterCastBody> const bodies =
    {
        &JudgementsOfTheWiseAfter,
    };
    return bodies;
}

uint32 Paladin::JudgementOfSeal(uint32 effect, uint32 aura, int32 points)
{
    if (effect == SPELL_EFFECT_APPLY_AURA && aura == SPELL_AURA_DUMMY && points > 0)
    {
        return uint32(points);
    }
    return SEAL_JUDGEMENT;
}

float Paladin::JudgementOfTruthBonus(uint32 stacks)
{
    return float(100 + PERCENT_PER_STACK * int32(stacks)) / 100.0f;
}
