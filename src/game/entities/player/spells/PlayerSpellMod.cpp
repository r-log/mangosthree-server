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

#include "entities/player/Player.h"
#include "spells/SpellModMgr.h"
#include "spells/auras/SpellAuras.h"
#include "entities/unit/UnitAuras.h"

/**
 * @brief Applies or removes a spell modifier and notifies the client.
 *
 * @param aura The aura whose modifier should be added or removed.
 * @param apply True to apply the modifier; false to remove it.
 */
void Player::AddSpellMod(Aura* aura, bool apply)
{
    Modifier const* mod = aura->GetModifier();
    SpellModEntry entry = { aura, mod->m_auraname == SPELL_AURA_ADD_FLAT_MODIFIER, &aura->ModifierValue(), mod->m_miscvalue,
                            uint32(aura->GetSpellProto()->GetSpellFamilyName()), &aura->GetAuraSpellClassMask(),
                            aura->GetSpellProto()->HasAttribute(SPELL_ATTR_EX8_MASTERY), aura->GetId(),
                            uint8(aura->GetEffIndex()) };
    m_spellModMgr->Change(entry, apply, m_spellModSink);
}

void UpdateWeaponSpellMods(Player& player, Item const* leaving)
{
    SpellModMgr const& mods = *player.GetSpellMods();
    for (AuraType type : { SPELL_AURA_ADD_FLAT_MODIFIER, SPELL_AURA_ADD_PCT_MODIFIER })
    {
        for (Aura* aura : player.Auras().GetAurasByType(type))
        {
            SpellEntry const& spell = *aura->GetSpellProto();
            if (!IsWeaponConditionedPassive(spell) || aura->GetModifier()->m_miscvalue >= MAX_SPELLMOD)
            {
                continue;
            }

            // asked of the list itself, so that each change is made, and told to the client, once
            bool const fits = WeaponFitsAura(player, spell, BASE_ATTACK, leaving);
            if (fits != mods.Holds(aura))
            {
                player.AddSpellMod(aura, fits);
            }
        }
    }
}
