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

#include "spells/classes/shaman/Shaman.h"
#include "spells/data/SpellMgr.h"
#include "combat/SpellBonus.h"
#include "entities/Unit.h"
#include "DBCStores.h"

namespace Shaman
{
    // Each mechanic file's registration, Shaman::Register<Mechanic> (ShamanScriptFiles.inc, src/game/CMakeLists.txt).
#define CLASS_SCRIPT_FILE(mechanic) uint32 Register##mechanic(SpellHandlerRegistry& registry);
#include "ShamanScriptFiles.inc"
#undef CLASS_SCRIPT_FILE
}

std::vector<Shaman::ScriptFile> const& Shaman::ScriptFiles()
{
    static std::vector<ScriptFile> const files =
    {
#define CLASS_SCRIPT_FILE(mechanic) { #mechanic, &Shaman::Register##mechanic },
#include "ShamanScriptFiles.inc"
#undef CLASS_SCRIPT_FILE
    };
    return files;
}

uint32 RegisterShamanScripts(SpellHandlerRegistry& registry)
{
    return Shaman::RegisterFiles(registry, Shaman::ScriptFiles());
}

float Shaman::DeepHealingMultiplier(float coefficient, float points, uint32 health, uint32 maxHealth)
{
    if (!maxHealth || coefficient <= 0.0f || points <= 0.0f)
    {
        return 1.0f;
    }
    float const missing = health >= maxHealth ? 0.0f : 1.0f - float(health) / float(maxHealth);
    return 1.0f + Combat::MasteryAmount(coefficient, points) * missing / 100.0f;
}

float Shaman::DeepHealingMultiplier(Unit const& caster, Unit const& target)
{
    // Deep Healing: the Restoration mastery
    uint32 const deepHealing = 77226;
    SpellEntry const* mastery = sSpellStore.LookupEntry(deepHealing);
    if (!mastery || caster.GetTypeId() != TYPEID_PLAYER || !caster.GetSpellAuraHolder(deepHealing))
    {
        return 1.0f;
    }
    float const coefficient = MasteryCoefficient(mastery, mastery->GetSpellEffect(EFFECT_INDEX_0));
    return DeepHealingMultiplier(coefficient, caster.GetFloatValue(PLAYER_MASTERY), target.GetHealth(),
                                 target.GetMaxHealth());
}
