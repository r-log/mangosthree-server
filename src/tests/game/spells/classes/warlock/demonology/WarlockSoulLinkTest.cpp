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

/// Tests of the leaves of the warlock's soul link (demonology/SoulLink.cpp).

#include "support/TestHarness.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "entities/creature/Creature.h"
#include "data/dbc/DBCStructure.h"
#include "Auth/BigNumber.h"
#include "spells/classes/warlock/demonology/SoulLink.h"
#include "entities/player/Player.h"
#include "entities/player/PlayerRegistry.h"
#include "session/WorldSession.h"
#include "entities/creature/Pet.h"
#include "spells/SpellCooldownMgr.h"
#include "Utilities/ObjectGuid.h"
#include "ai/CreatureAI.h"
#include "data/dbc/SharedDefines.h"
#include "spells/handlers/SpellEffectScriptHandlers.h"
#include "game/spells/classes/warlock/WarlockTestHelpers.h"
#include "entities/unit/UnitAuras.h"

using namespace WarlockTests;

namespace
{
    uint32 const GLYPH_ROW = 94584;

    // The guid parts of the units the tests stand a warlock and his demon up as.
    uint32 const WARLOCK_LOW = 600081;

    // A player of the class `classId` and the low guid `guidLow`; once it arrives it is flagged in world and registered, so
    // that a guid lookup finds it, until it leaves.
    class BarePlayer : public Player
    {
        public:
            BarePlayer(WorldSession& session, uint32 guidLow, uint8 classId) : Player(&session), m_arrived(false)
            {
                Object::_Create(guidLow, 0, HIGHGUID_PLAYER);
                SetByteValue(UNIT_FIELD_BYTES_0, 1, classId);
            }

            ~BarePlayer()
            {
                Leave();
                Auras().GetSpellAuraHolderMap().clear();
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }

            void Arrive()
            {
                Object::AddToWorld();
                sPlayerRegistry.Add(this);
                m_arrived = true;
            }

            void Leave()
            {
                if (m_arrived)
                {
                    sPlayerRegistry.Remove(this);
                    Object::RemoveFromWorld();
                    m_arrived = false;
                }
            }

            // Puts `holder` in the holder map under `spellId`, as UnitAuras::AddSpellAuraHolder files it.
            void HoldAura(uint32 spellId, SpellAuraHolder& holder)
            {
                Auras().AddHolder(spellId, &holder);
            }

            // Lets go of every holder, which the caller then owns again.
            void ForgetAuras()
            {
                Auras().GetSpellAuraHolderMap().clear();
            }

        private:
            bool m_arrived;
    };
}

TEST(WarlockDemonKeepers_GlyphOfSoulLinkAddsItsFirstEffectsAmount)
{
    // The client's number, 5: 25 percent for 20.
    CHECK_EQ(Warlock::SoulLinkGlyphBonus(5), 5);
    CHECK_EQ(Warlock::SoulLinkGlyphBonus(0), 0);
    // A negative amount adds nothing.
    CHECK_EQ(Warlock::SoulLinkGlyphBonus(-5), 0);
}

TEST(WarlockDemonKeepers_SoulLinksAmountIsTwentyAndTheGlyphsFiveAtTheDemonsOwner)
{
    SpellRowStorage auraRow;
    SpellEntry const& aura = SpellRow(auraRow, SOUL_LINK_AURA);
    StandIn glyph(GLYPH_ROW, SPELL_AURA_DUMMY, 5, SPELL_AURA_DUMMY, 0);
    WorldSession session(1, "soullink", nullptr, nullptr, SEC_PLAYER, EXPANSION_CATA, 0, LOCALE_enUS, BigNumber());
    BarePlayer warlock(session, WARLOCK_LOW, CLASS_WARLOCK);
    warlock.Arrive();
    BareCreature demon;
    demon.Be(VOIDWALKER_ENTRY, DEMON_COUNTER_DEMON_KEEPERS);
    demon.BeOwnedBy(warlock.GetObjectGuid());
    // The owner's area holder sits on the warlock, but the row reads only the caster (the demon) and its owner, never
    // the holder's target; and a context asserts its target's map, which a unit test's warlock in the world (there so
    // that the demon's owner is found) does not have. A unit out of the world stands for him as that target.
    BareCreature areaTarget;
    areaTarget.Be(WARLOCK_ENTRY_DEMON_KEEPERS, WARLOCK_COUNTER_DEMON_KEEPERS + 2);

    // An owner without the glyph: the amount stays 20, for the demon's own holder and for the owner's.
    int32 own = 20;
    AuraAmountContext plainOwn(&demon, demon, aura, EFFECT_INDEX_0, own);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AuraAmountHook>(SOUL_LINK_AURA, plainOwn).IsContinue());
    CHECK_EQ(own, 20);
    int32 area = 20;
    AuraAmountContext plainArea(&demon, areaTarget, aura, EFFECT_INDEX_0, area);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AuraAmountHook>(SOUL_LINK_AURA, plainArea).IsContinue());
    CHECK_EQ(area, 20);

    // An owner who holds the glyph (the aura's first effect holds 5): 25 on both, the same for the two holders.
    BareCreature carrier;
    carrier.Be(WARLOCK_ENTRY_DEMON_KEEPERS, WARLOCK_COUNTER_DEMON_KEEPERS + 1);
    SpellAuraHolder* glyphHolder = glyph.HolderOn(carrier);
    warlock.HoldAura(GLYPH_OF_SOUL_LINK, *glyphHolder);
    own = 20;
    AuraAmountContext glyphedOwn(&demon, demon, aura, EFFECT_INDEX_0, own);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AuraAmountHook>(SOUL_LINK_AURA, glyphedOwn).IsContinue());
    CHECK_EQ(own, 25);
    area = 20;
    AuraAmountContext glyphedArea(&demon, areaTarget, aura, EFFECT_INDEX_0, area);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AuraAmountHook>(SOUL_LINK_AURA, glyphedArea).IsContinue());
    CHECK_EQ(area, 25);

    // Another effect, and an aura with no caster, are left as they were.
    int32 other = 20;
    AuraAmountContext second(&demon, areaTarget, aura, EFFECT_INDEX_1, other);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AuraAmountHook>(SOUL_LINK_AURA, second).IsContinue());
    CHECK_EQ(other, 20);
    AuraAmountContext orphan(NULL, areaTarget, aura, EFFECT_INDEX_0, other);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AuraAmountHook>(SOUL_LINK_AURA, orphan).IsContinue());
    CHECK_EQ(other, 20);

    // A demon whose owner is not found holds no glyph either.
    BareCreature wild;
    wild.Be(VOIDWALKER_ENTRY, DEMON_COUNTER_DEMON_KEEPERS + 1);
    int32 lost = 20;
    AuraAmountContext noOwner(&wild, areaTarget, aura, EFFECT_INDEX_0, lost);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AuraAmountHook>(SOUL_LINK_AURA, noOwner).IsContinue());
    CHECK_EQ(lost, 20);

    warlock.ForgetAuras();
    delete glyphHolder;
}
