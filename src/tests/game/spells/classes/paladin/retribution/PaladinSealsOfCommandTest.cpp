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

/// Tests of spells/classes/paladin/retribution/SealsOfCommand.cpp and of the leaves it shares with the seals' files:
/// the one row the file registers (in the game's table and the golden too), which fails the proc of every effect for
/// every event; the gates of Paladin::StrikeSealsOfCommand (no talent, no victim, a dead victim: each casts nothing and
/// answers false); and the strike Seal of Righteousness casts (101423 with the talent, 25742 without). The strikes in
/// play (a swing, Crusader Strike and a judgement under each seal, the area strike on four Camels, none under Seal of
/// Insight) are scenario 2086's: a cast needs a map.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/paladin/protection/SealOfRighteousness.h"
#include "spells/classes/paladin/retribution/SealsOfCommand.h"
#include "spells/SpellCooldownMgr.h"
#include "spells/data/SpellMgr.h"
#include "game/spells/classes/paladin/PaladinTestHelpers.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/OnProcHook.h"
#include "entities/unit/UnitAuras.h"

#include <cstddef>
#include <utility>

using namespace PaladinTests;

namespace
{
    uint32 const kSealsOfCommand = 85126;
    uint32 const kSealsOfCommandStrike = 20424;
    uint32 const kAreaStrike = 101423;

    /// A bare creature that can hold the talent without a world: a holder filed in its holder map, as the test's own
    /// (the destructor of BareCreature lets the map go before the holder).
    class CommandPaladin : public BareCreature
    {
        public:
            void HoldTalent(SpellAuraHolder& holder)
            {
                Auras().AddHolder(kSealsOfCommand, &holder);
            }
    };

    /// A bare creature that can be made dead: the update fields and no world.
    class DeadCreature : public BareCreature
    {
        public:
            void Die()
            {
                m_deathState = DEAD;
            }
    };

    /// Whether the row of Seals of Command, run for the event `procSpellId` (0: a swing) at effect `eff`, fails the
    /// proc (Return with SPELL_AURA_PROC_FAILED).
    bool FailsTheProc(SpellHandlerRegistry& registry, BareCreature& owner, BareCreature* victim, SpellEffectIndex eff,
                      uint32 procSpellId, uint32 procFlag)
    {
        SpellRowStorage auraStorage;
        SpellRowStorage procStorage;
        SpellEntry const& aura = SpellRow(auraStorage, kSealsOfCommand);
        SpellEntry const* procSpell = procSpellId ? &SpellRow(procStorage, procSpellId) : NULL;
        HolderStorage holderStorage;
        SpellCooldownMgr cooldowns;
        OnProcContext ctx(owner, victim, aura, eff, AuraHandle(EmptyHolder(holderStorage)), procSpell, procFlag,
                          PROC_EX_NORMAL_HIT, 100, 0, ObjectGuid(), 0, NULL, cooldowns);
        SpellHandlerOutcome<SpellAuraProcResult> outcome = registry.Dispatch<OnProcHook>(kSealsOfCommand, ctx);
        return outcome.IsReturn() && outcome.GetValue() == SPELL_AURA_PROC_FAILED;
    }

    /// What Paladin::StrikeSealsOfCommand answers for a paladin `owner` and a `victim` (NULL for none), the event a
    /// swing; the row's own casts need a map, so every call here ends at a gate.
    bool Strikes(BareCreature& owner, BareCreature* victim)
    {
        SpellRowStorage auraStorage;
        HolderStorage holderStorage;
        SpellCooldownMgr cooldowns;
        OnProcContext ctx(owner, victim, SpellRow(auraStorage, 31801), EFFECT_INDEX_0,
                          AuraHandle(EmptyHolder(holderStorage)), NULL, PROC_FLAG_SUCCESSFUL_MELEE_HIT,
                          PROC_EX_NORMAL_HIT, 100, 0, ObjectGuid(), 0, NULL, cooldowns);
        return Paladin::StrikeSealsOfCommand(ctx);
    }
}

TEST(PaladinSealsOfCommand_TheFileHoldsItsOneRowInTheGameAndTheGolden)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Paladin::RegisterSealsOfCommand(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(1));
    CHECK(registry.Find<OnProcHook>(kSealsOfCommand) != NULL);
    CHECK(SpellHandlerRegistry::Game().Find<OnProcHook>(kSealsOfCommand) == registry.Find<OnProcHook>(kSealsOfCommand));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), kSealsOfCommand)));
    // The strike and the area strike of Seal of Righteousness hold no row, and the constants are the talent's.
    CHECK(registry.Find<OnProcHook>(kSealsOfCommandStrike) == NULL);
    CHECK(registry.Find<OnProcHook>(kAreaStrike) == NULL);
    CHECK_EQ(Paladin::SEALS_OF_COMMAND, kSealsOfCommand);
    CHECK_EQ(Paladin::SEALS_OF_COMMAND_STRIKE, kSealsOfCommandStrike);
}

TEST(PaladinSealsOfCommand_TheRowFailsTheProcOfEveryEffectForEveryEvent)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterSealsOfCommand(registry);
    BareCreature owner;
    owner.Be(50249, 2);
    BareCreature victim;
    victim.Be(50249, 3);

    for (SpellEffectIndex eff : { EFFECT_INDEX_0, EFFECT_INDEX_1, EFFECT_INDEX_2 })
    {
        // A swing, Crusader Strike, a judgement and Seal of Righteousness' strike, each with a victim and with none.
        CHECK(FailsTheProc(registry, owner, &victim, eff, 0, PROC_FLAG_SUCCESSFUL_MELEE_HIT));
        CHECK(FailsTheProc(registry, owner, &victim, eff, CRUSADER_STRIKE, PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT));
        CHECK(FailsTheProc(registry, owner, &victim, eff, JUDGEMENT, PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT));
        CHECK(FailsTheProc(registry, owner, &victim, eff, SEAL_OF_RIGHTEOUSNESS_STRIKE,
                           PROC_FLAG_SUCCESSFUL_NEGATIVE_SPELL_HIT));
        CHECK(FailsTheProc(registry, owner, NULL, eff, 0, PROC_FLAG_SUCCESSFUL_MELEE_HIT));
    }
}

TEST(PaladinSealsOfCommand_TheStrikeCastsNothingWithNoTalentNoVictimOrADeadOne)
{
    BareCreature victim;
    victim.Be(50249, 3);

    // No talent: a paladin with no holder of 85126 casts nothing, with a victim and with none.
    BareCreature plain;
    plain.Be(50249, 2);
    CHECK(!plain.Auras().HasAura(kSealsOfCommand));
    CHECK(!Strikes(plain, &victim));
    CHECK(!Strikes(plain, NULL));

    // The talent on him: no victim, and a dead one, cast nothing too.
    HolderStorage holderStorage;
    CommandPaladin talented;
    talented.Be(50249, 4);
    talented.HoldTalent(EmptyHolder(holderStorage));
    CHECK(talented.Auras().HasAura(kSealsOfCommand));
    CHECK(!Strikes(talented, NULL));

    DeadCreature dead;
    dead.Be(50249, 5);
    dead.Die();
    CHECK(!dead.IsAlive());
    CHECK(!Strikes(talented, &dead));
}

TEST(PaladinSealsOfCommand_SealOfRighteousnessCastsTheAreaStrikeOnlyWithTheTalent)
{
    // 101423 is Seal of Righteousness' own name and school with the area targets (every enemy within 8 yards of the
    // paladin); 25742 hits the one victim.
    CHECK_EQ(Paladin::SealOfRighteousnessStrike(true, false), kAreaStrike);
    CHECK_EQ(Paladin::SealOfRighteousnessStrike(false, false), SEAL_OF_RIGHTEOUSNESS_STRIKE);
    CHECK(Paladin::SealOfRighteousnessStrike(true, false) != Paladin::SealOfRighteousnessStrike(false, false));
    // A hit of Divine Storm takes the strike of one victim, talent or not.
    CHECK_EQ(Paladin::SealOfRighteousnessStrike(true, true), SEAL_OF_RIGHTEOUSNESS_STRIKE);
    CHECK_EQ(Paladin::SealOfRighteousnessStrike(false, true), SEAL_OF_RIGHTEOUSNESS_STRIKE);
}
