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

/// Tests of priest/shadow/VampiricTouch.cpp: the one proc row it registers on Vampiric Touch (34914), in the game's
/// table too, and the events it refuses: its periodic damage effect (left to the engine's handler), an event with no
/// other unit, a unit that is not the aura's caster, and its third effect. The cast of Replenishment needs a map:
/// scenario 1238 records it in play. The scripts run on bare Creatures (update fields allocated; no world, map,
/// template or AI), and the effect rows of the client's data the proc reads are put into the effect store once.

#include "support/TestHarness.h"
#include "spells/classes/priest/shadow/VampiricTouch.h"
#include "spells/classes/priest/shadow/SinAndPunishment.h"
#include "spells/classes/priest/shadow/VampiricEmbrace.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "game/spells/classes/priest/PriestTestHelpers.h"

#include <cstddef>

using namespace PriestTests;

namespace
{
    // A creature whose guid is not the zero one a holder with no caster names: a player's guid on a creature's fields.
    class GuidedCreature : public BareCreature
    {
        public:
            explicit GuidedCreature(uint32 counter)
            {
                Object::_Create(counter, 0, HIGHGUID_PLAYER);
            }
    };
}

TEST(PriestVampiricTouch_TheFileHoldsOneProcRowInTheGameAndTheOthersHoldNone)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Priest::RegisterVampiricTouch(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(1));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<OnProcHook>(VAMPIRIC_TOUCH) != NULL);
    CHECK(game.Find<OnProcHook>(VAMPIRIC_TOUCH) == registry.Find<OnProcHook>(VAMPIRIC_TOUCH));

    // The row is the only proc row of 34914: Vampiric Embrace's and Sin and Punishment's files hold none, and
    // Sin and Punishment's remove row (the dispel's fear) stays its own.
    SpellHandlerRegistry embrace;
    Priest::RegisterVampiricEmbrace(embrace);
    SpellHandlerRegistry sin;
    Priest::RegisterSinAndPunishment(sin);
    CHECK(embrace.Find<OnProcHook>(VAMPIRIC_TOUCH) == NULL);
    CHECK(sin.Find<OnProcHook>(VAMPIRIC_TOUCH) == NULL);
    CHECK(sin.Find<AuraRemoveHook>(VAMPIRIC_TOUCH) != NULL);
    CHECK(registry.Find<AuraRemoveHook>(VAMPIRIC_TOUCH) == NULL);
}

TEST(PriestVampiricTouch_ItRefusesWhatIsNotTheCastersHitAndLeavesThePeriodicDamageToTheEngine)
{
    AddPriestProcEffectRows();
    SpellHandlerRegistry registry;
    Priest::RegisterVampiricTouch(registry);
    BareCreature priest;
    GuidedCreature stranger(77);

    // Effect 1 is the periodic damage, whose proc handler is the engine's own: the row lets it through.
    CHECK(DispatchProc(registry, priest, VAMPIRIC_TOUCH, EFFECT_INDEX_1, &priest, NULL, 900, 0).IsContinue());

    // The dummy effects: no other unit in the event, then a unit that is not the aura's caster (the test's holder
    // names none), fail the proc, whichever effect runs.
    for (SpellEffectIndex eff : { EFFECT_INDEX_0, EFFECT_INDEX_2 })
    {
        SpellHandlerOutcome<SpellAuraProcResult> noVictim = DispatchProc(registry, priest, VAMPIRIC_TOUCH, eff, NULL,
                                                                         NULL, 900, 0);
        CHECK(noVictim.IsReturn());
        CHECK_EQ(int(noVictim.GetValue()), int(SPELL_AURA_PROC_FAILED));
        SpellHandlerOutcome<SpellAuraProcResult> notTheCaster = DispatchProc(registry, priest, VAMPIRIC_TOUCH, eff,
                                                                             &stranger, NULL, 900, 0);
        CHECK(notTheCaster.IsReturn());
        CHECK_EQ(int(notTheCaster.GetValue()), int(SPELL_AURA_PROC_FAILED));
    }

    // The third effect with a unit that does fit (the test's holder names the zero guid, which a bare creature holds):
    // the proc fails before anything is cast, only the first effect casts.
    BareCreature caster;
    SpellHandlerOutcome<SpellAuraProcResult> third = DispatchProc(registry, priest, VAMPIRIC_TOUCH, EFFECT_INDEX_2,
                                                                  &caster, NULL, 900, 0);
    CHECK(third.IsReturn());
    CHECK_EQ(int(third.GetValue()), int(SPELL_AURA_PROC_FAILED));
    CHECK(priest.Auras().GetSpellAuraHolderMap().empty());
    CHECK(caster.Auras().GetSpellAuraHolderMap().empty());
}
