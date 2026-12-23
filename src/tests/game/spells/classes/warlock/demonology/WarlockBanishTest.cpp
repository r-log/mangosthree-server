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

/// Tests of the leaves of the warlock's banish (demonology/Banish.cpp).

#include "support/TestHarness.h"
#include "spells/classes/warlock/demonology/Banish.h"
#include "spells/hooks/SelectTargetsHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "data/stores/ServerSpellStore.h"
#include "entities/creature/Creature.h"
#include "data/dbc/DBCStructure.h"
#include "session/WorldSession.h"
#include "spells/SpellCooldownMgr.h"
#include "ai/CreatureAI.h"
#include "data/dbc/SharedDefines.h"
#include "spells/handlers/SpellEffectScriptHandlers.h"
#include "game/spells/classes/warlock/WarlockTestHelpers.h"

#include <cstddef>
#include <list>

using namespace WarlockTests;

namespace
{
    // A holder of Banish (a zeroed spell row the store holds under 710) on `target`, made through its constructor with no
    // caster, so the target is its caster, and put in the target's holder map.
    class StoredBanish
    {
        public:
            StoredBanish()
            {
                m_spell.Entry().ID = BANISH;
                sSpellStore.SetEntry(BANISH, &m_spell.Entry());
            }

            ~StoredBanish()
            {
                sSpellStore.SetEntry(BANISH, NULL);
            }

            SpellAuraHolder* HeldOn(BareCreature& target)
            {
                SpellAuraHolder* holder = new SpellAuraHolder(&m_spell.Entry(), &target, NULL, NULL, NULL);
                target.HoldAura(BANISH, *holder);
                return holder;
            }

        private:
            ServerSpell m_spell;
    };
}

TEST(WarlockControl_BanishEndsTheCastersOwnBanishAndOnlyThat)
{
    StoredBanish store;
    BareCreature warlock;
    warlock.Be(WARLOCK_ENTRY, WARLOCK_COUNTER);
    BareCreature target;
    target.Be(TARGET_ENTRY, TARGET_COUNTER);

    // No target holds none; a target with no Banish holds none; a Banish whose caster is the target itself (another
    // unit's, to the warlock) is not the warlock's.
    CHECK(!Warlock::HoldsBanishOf(NULL, warlock));
    CHECK(!Warlock::EndBanish(NULL, warlock));
    CHECK(!Warlock::HoldsBanishOf(&target, warlock));
    SpellAuraHolder* foreign = store.HeldOn(target);
    CHECK(!Warlock::HoldsBanishOf(&target, warlock));
    CHECK(Warlock::HoldsBanishOf(&target, target));
    CHECK(!Warlock::EndBanish(&target, warlock));
    CHECK(target.Auras().GetSpellAuraHolder(BANISH) == foreign);

    // The hook leaves a list whose targets hold none of the caster's Banish as it was: the target and the holder stay,
    // and the cast goes on to its other checks.
    std::list<Unit*> targets;
    targets.push_back(&target);
    uint32 maxTargets = 0;
    SpellRowStorage castRow;
    SpellEntry const& cast = SpellRow(castRow, BANISH);
    SelectTargetsContext keeps(warlock, cast, EFFECT_INDEX_0, TARGET_CHAIN_DAMAGE, targets, maxTargets);
    CHECK(SpellHandlerRegistry::Game().Dispatch<SelectTargetsHook>(BANISH, keeps).IsContinue());
    CHECK_EQ(targets.size(), std::size_t(1));
    CHECK(target.Auras().GetSpellAuraHolder(BANISH) == foreign);

    // A caster whose own Banish the target holds (here the target is the caster, the one unit whose guid the holder's
    // caster is): the holder goes, the list is cleared and final, so the cast lands on nothing.
    SelectTargetsContext ends(target, cast, EFFECT_INDEX_0, TARGET_CHAIN_DAMAGE, targets, maxTargets);
    CHECK(SpellHandlerRegistry::Game().Dispatch<SelectTargetsHook>(BANISH, ends).IsReturn());
    CHECK(targets.empty());
    CHECK(target.Auras().GetSpellAuraHolder(BANISH) == NULL);
    CHECK(target.Auras().GetSpellAuraHolderMap().empty());

    // The same cast again, with nothing to end: the list is kept.
    targets.push_back(&target);
    SelectTargetsContext again(target, cast, EFFECT_INDEX_0, TARGET_CHAIN_DAMAGE, targets, maxTargets);
    CHECK(SpellHandlerRegistry::Game().Dispatch<SelectTargetsHook>(BANISH, again).IsContinue());
    CHECK_EQ(targets.size(), std::size_t(1));
}
