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
 * @file PlayerRune.cpp
 * @brief Decoupling D4k: the character's side of its runes (spells/RuneMgr).
 *
 * RuneMgr holds the six runes and the rules over them and never sees the character. The
 * wrappers here are the part that reads or writes the character: the recharge speed (haste), a
 * convert aura's types and count, the class and the regeneration fields. Each input is computed
 * just before the call into the manager; each write is a callback the manager calls. The
 * forwarders with no such input stay inline in Player.h, and the rune facts go to the callbacks
 * the session installed on the character (ClientCallbacks::runeConverted, runesResynced and
 * runePowerAdded).
 */

#include "entities/player/ClientCallbacks.h"
#include "entities/player/Player.h"
#include "entities/unit/UnitAuras.h"
#include "spells/SpellScriptQueries.h"
#include "spells/auras/SpellAuras.h"

#include <algorithm>
#include <set>

namespace
{
    /// The rune regeneration fields, written where RuneMgr wrote them before decoupling D4k.
    RuneMgr::RegenSink RegenFields(Player* player)
    {
        return [player](uint32 runeType, float value)
        {
            player->SetFloatValue(PLAYER_RUNE_REGEN_1 + runeType, value);
        };
    }
}

float Player::MeleeHasteSpeed() const
{
    // Attack-speed-only auras (319, 342) speed the swing timer and neither the runes nor energy, so they are not read here.
    float speed = 1.0f + GetRatingBonusValue(CR_HASTE_MELEE) / 100.0f;
    for (AuraType type : { SPELL_AURA_MOD_MELEE_HASTE, SPELL_AURA_MOD_MELEE_RANGED_HASTE, SPELL_AURA_HASTE_ALL })
    {
        // one spell's melee and ranged haste from two casters counts once, as the swing timer counts it
        std::set<uint32> counted;
        for (Aura const* aura : Auras().GetAurasByType(type))
        {
            // of a raid group's hastes only the strongest counts (Spells::RaidEffectGroup)
            if (Spells::RaidEffectOutdone(*aura))
            {
                continue;
            }
            speed *= RuneMgr::HasteFactorOnce(counted, aura->GetId(),
                                              type == SPELL_AURA_MOD_MELEE_RANGED_HASTE && !aura->GetHolder()->IsPassive(),
                                              aura->GetModifier()->m_amount);
        }
    }
    return std::max(speed, 0.1f);
}

void Player::UpdateRunes(uint32 diff)
{
    float const speed = MeleeHasteSpeed();
    m_runeMgr->SetSpeed(speed, RegenFields(this));
    m_runeMgr->Recharge(diff, speed);
}

void Player::ConvertRunesFor(Aura const& aura)
{
    SpellEffectEntry const* effect = aura.GetSpellEffect();
    m_runeMgr->ConvertFor(&aura, RuneType(effect->EffectMiscValue_0), RuneType(effect->EffectMiscValue_1),
                          uint32(std::max(1, aura.GetModifier()->m_amount)), m_clientSinks->runeConverted,
                          aura.GetHolder()->IsPermanent());
}

void Player::InitRunes()
{
    m_runeMgr->Init(getClass(), RegenFields(this));
    if (getClass() != CLASS_DEATH_KNIGHT)
    {
        return;
    }

    // The convert auras he already holds take their runes again.
    for (Aura const* aura : Auras().GetAurasByType(SPELL_AURA_CONVERT_RUNE))
    {
        ConvertRunesFor(*aura);
    }
}

void Player::RemoveRunesByAuraEffect(Aura const* aura)
{
    m_runeMgr->RemoveRunesByAuraEffect(aura, m_clientSinks->runeConverted);

    // The convert auras still held are offered the freed slots. The leaving aura is off this list already.
    for (Aura const* held : Auras().GetAurasByType(SPELL_AURA_CONVERT_RUNE))
    {
        ConvertRunesFor(*held);
    }
}

void Player::SendConvertedRune(RuneConvertedFact const& fact)
{
    m_clientSinks->runeConverted(fact);
}

void Player::AddRunePower(uint8 index)
{
    m_runeMgr->AddRunePower(index, m_clientSinks->runePowerAdded);
}

