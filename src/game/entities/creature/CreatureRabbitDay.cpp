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
 * @file CreatureRabbitDay.cpp
 * @brief The companion rabbit every creature gets on the day the RabbitDay option names.
 */

#include "Creature.h"
#include "Pet.h"
#include "data/hooks/GameConfig.h"
#include "data/world/ObjectMgr.h"
#include "maps/Map.h"
#include "Log/Log.h"
#include "Time/GameTime.h"
#include "Utilities/Util.h"

#include <ctime>

/**
 * @brief Gives the creature a companion rabbit if today is the day of the RabbitDay option (0: never).
 */
void Creature::SummonRabbitDayCompanion()
{
    uint32 const configured = sGameConfig.getConfig(CONFIG_UINT32_RABBIT_DAY);
    if (!configured)
    {
        return;
    }

    std::tm const rabbitDay = safe_localtime(time_t(configured));
    std::tm const today = safe_localtime(GameTime::GetGameTime());
    if (today.tm_mon == rabbitDay.tm_mon && today.tm_mday == rabbitDay.tm_mday)
    {
        SummonCompanionRabbit();
    }
}

/**
 * @brief Gives a living, visible creature a companion rabbit.
 *
 * The rabbit is made here and not by its companion spell (10710 to 10712), which would report it to the creature's
 * script through JustSummoned(), where many scripts take whatever arrives for a combat add.
 */
void Creature::SummonCompanionRabbit()
{
    if (!IsAlive() || (GetCreatureInfo()->ExtraFlags & CREATURE_FLAG_EXTRA_INVISIBLE))
    {
        return;
    }

    // Cottontail, Spotted and Snowshoe Rabbit
    static uint32 const rabbits[] = { 7558, 7559, 7560 };
    uint32 const entry = rabbits[urand(0, 2)];
    CreatureInfo const* info = ObjectMgr::GetCreatureTemplate(entry);
    if (!info)
    {
        sLog.outErrorDb("Creature::SummonCompanionRabbit: creature entry %u not found.", entry);
        return;
    }

    CreatureCreatePos pos(this, Where().Facing());
    Pet* rabbit = new Pet(MINI_PET);
    if (!rabbit->Create(GetMap()->GenerateLocalLowGuid(HIGHGUID_PET), pos, info, sObjectMgr.GeneratePetNumber()))
    {
        delete rabbit;
        return;
    }

    rabbit->SetSpawn(pos);
    rabbit->SetOwnerGuid(GetObjectGuid());
    rabbit->SetCreatorGuid(GetObjectGuid());
    rabbit->setFaction(getFaction());
    rabbit->SelectLevel(info);
    SetMiniPet(rabbit);
    rabbit->AIM_Initialize();
    Creature* added = rabbit;
    GetMap()->Add(added);
}
