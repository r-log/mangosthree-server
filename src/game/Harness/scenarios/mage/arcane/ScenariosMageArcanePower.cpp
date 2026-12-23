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

#include "Harness/Scenario.h"
#include "Harness/Harness.h"
#include "Harness/RecordedScenario.h"
#include "Harness/SpellRecorder.h"
#include "Harness/QuestFixture.h"
#include "Harness/SpellScenario.h"
#include "Harness/StagedCasterScenario.h"
#include "entities/creature/Creature.h"
#include "data/world/ObjectMgr.h"
#include "entities/player/Player.h"
#include "entities/player/PlayerRegistry.h"
#include "dbscripts/ScriptMgr.h"
#include "spells/pipeline/Spell.h"
#include "spells/pipeline/SpellRules.h"
#include "spells/auras/SpellAuras.h"
#include "spells/data/SpellMgr.h"
#include "combat/HitInheritance.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "combat/SpellBonus.h"
#include "data/hooks/GameConfig.h"
#include "data/dbc/DBCStores.h"
#include "Opcodes.h"
#include "entities/creature/Pet.h"
#include "entities/object/UpdateData.h"
#include "Harness/HarnessAI.h"
#include "session/WorldSession.h"
#include "WorldPacket.h"
#include "maps/Map.h"
#include "maps/MapManager.h"
#include "maps/MapPhase.h"
#include "maps/grid/CellImpl.h"
#include "maps/grid/GridNotifiers.h"
#include "maps/grid/GridNotifiersImpl.h"
#include "movement/MoveSpline.h"
#include "session/handlers/entities/MovementHandlers.h"
#include "session/handlers/entities/PetHandlers.h"
#include "session/handlers/spells/SpellHandlers.h"
#include "session/packets/spells/CastTargetsPacket.h"
#include "Harness/scenarios/mage/MageScenarioHelpers.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosMageArcanePower.cpp
 * @brief Scenarios for Arcane Power (12042) and the other Arcane cooldown spells. No mechanic file mirrors it:
 * MageArcaneCooldowns (1111).
 */

namespace Harness
{
    using namespace MageScenarios;

    /**
     * S1111 `mage-arcane-cooldowns`: Arcane Power, Presence of Mind, Glyph of Arcane Power, Improved Arcane Explosion,
     * Arcane Flows and Glyph of Mana Shield on a staged Arcane mage. Staged with Improved Counterspell (11255, rank 1
     * of 2, an Arcane talent that touches none of these spells), so the stage learns the Arcane tree's spells; Arcane
     * Blast (30451), Arcane Explosion (1449), Mana Shield (1463), Blink (1953), Arcane Power (12042: 15 s, +20% damage
     * and +10% mana cost on his damage spells, and a global cooldown modifier on Blink, Mana Shield and Mirror Image of
     * 0 that Glyph of Arcane Power makes -1500), Presence of Mind (12043), Arcane Flows 2 (44379: the cooldowns of
     * Presence of Mind, Arcane Power and Invisibility -25%, Evocation's -120 s) and Improved Arcane Explosion 1 (90787:
     * Arcane Explosion's global cooldown -250 ms) learned through Player::learnSpell, as the stage learns its spells
     * (their talents stand on rows that ask for points this stage does not spend); Glyph of Arcane Power (313) and
     * Glyph of Mana Shield (871: its cooldown -2 s) in major slots; kSpellPower spell power. Once staged his Offensive
     * State and Mana Adept are taken off. The Camel stands kDistance yards ahead, inside Arcane Explosion's 10 yards.
     * Before each cast at the Camel he takes Precision, so nothing misses, and the crit aura at -100. Each Presence of
     * Mind, Arcane Power and Mana Shield cast takes its cooldown off him by call first, past the first Mana Shield.
     * Steps, kEveryMs apart unless named:
     *  1. Arcane Blast; 2. Arcane Power, kShortMs; 3. Arcane Blast;
     *  4. Presence of Mind under Arcane Power, refused, kShortMs;
     *  5. Mana Shield under Arcane Power, kQuickMs; 6. Arcane Blast kQuickMs after it, which a global cooldown left by
     *     Mana Shield would refuse;
     *  7. Arcane Power cancelled, kShortMs; 8. Presence of Mind, kShortMs; 9. Arcane Power under it, refused, kShortMs;
     * 10. Presence of Mind cancelled, kShortMs; 11. Mana Shield, kShieldMs;
     * 12. Arcane Explosion; 13. a wait, kShortMs, at which Power Infusion (10060, cast speed +20%) is put on him as
     *     PutReadyAura puts it; 14. Arcane Explosion;
     * 15. a wait, kShortMs, at which kHasteRating spell haste rating (20%) is added by call; 16. Arcane Explosion;
     * 17. a wait, kShortMs, at which Improved Arcane Explosion 1 is unlearned and 2 (90788: -500 ms) learned;
     * 18. Arcane Explosion; 19. a wait, kShortMs, at which Power Infusion and the rating are taken off;
     * 20. Arcane Explosion;
     * 21. a wait, kShortMs, at which Slow (31589: cast speed -30%) is put on him as PutReadyAura puts it, the Camel its
     *     caster; 22. Arcane Explosion, right after which his cast-haste field is kept and Slow taken off him;
     * 23. Arcane Power, kShortMs; 24. Blink, kQuickMs; 25. Mana Shield, kQuickMs after Blink, kEndMs to the end; right
     *     after it acts the global cooldown a cast of Mirror Image (55342) starts, as the engine's own
     *     Spell::TriggerGlobalCooldown starts it on him for a cast of it that is never prepared (GlobalCooldownProbe),
     *     his running one cancelled first; Mirror Image itself is not cast, since its Initialize Images (58836) holds a
     *     spell_script_target row the guard refuses.
     * Right after each cast acts the scenario keeps his global cooldown (GcdNow); right after step 5 also the seconds
     * left on his cooldown of Mana Shield; at step 2's read Arcane Power's full duration; at step 8's read whether he
     * holds Presence of Mind. Every cast's read is kReadMs after it, and a hit that lands later is read from the step's
     * windows. Right after steps 2 and 5 act his Arcane Blast buff (36032) is taken off him, so each Arcane Blast is
     * cast at no stack. Right after each cast the Camel's health is set to its maximum by call, so it never dies. An
     * Arcane Blast's mana cost is the cast's own (Spell::GetPowerCost right after it starts, with his cost modifiers);
     * Mana Shield's is Spell::CalculatePowerCost's before it, 0 in 15595 (no SpellPower row). The stage read keeps the
     * cooldown each modifier makes of: Presence of Mind's 120 s, Arcane Power's 120 s, Invisibility's (66) 180 s,
     * Evocation's (12051) 240 s and Mana Shield's 12 s.
     *
     * `cooldowns`: `power=<3 over 1>/<6 over 1>@cost<3's cost in percent of 1's>/<Arcane Power's
     * duration>,refused=<4>/<9>, pom=<Presence of Mind at 8's read>,gcd=<5,6,11,24,25>/<Mirror
     * Image's>,explosion=<12,14,16,18,20,22>/x<his cast-haste field at 22>,quick=<the results of 6 and 25>,flows=<the
     * five cooldown reads>,shield=<seconds left after 5>/<5's cost>:<11's cost>`. OK at power x1.20/x1.20 (within
     * kRatioSlack) @cost110/15000, refused CASTER_AURASTATE/CASTER_AURASTATE, pom 1, gcd 0,1500,1500,0,0/0, explosion
     * 1250,1041,1000,1000,1000,1000/x1.300 (under Slow the second rank's 1.0 s stays: a rule that slowed it would give
     * 1300), quick none,none, flows 90000/90000/135000/120000/10000, shield 10 (9 when a wall-clock second turned) with
     * equal costs (0 and 0).
     */
    class MageArcaneCooldowns : public MageArcaneProofScenario
    {
    public:
        MageArcaneCooldowns() : MageArcaneProofScenario("mage-arcane-cooldowns", 1111, "cooldowns") {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override { return { { 9166, 0 } }; }
        std::vector<uint32> Spells() const override
        {
            return { kArcaneBlast, kArcaneExplosion, kManaShield, kBlink, kArcanePower, kPresenceOfMind, kArcaneFlows,
                     kImprovedExplosionOne };
        }
        std::vector<uint32> SpellsLearnedLater() const override { return { kImprovedExplosionTwo }; }
        std::vector<uint32> Glyphs() const override { return { kGlyphOfArcanePowerSlot, kGlyphOfManaShieldSlot }; }
        int32 SpellPower() const override { return kSpellPower; }
        uint32 CasterAura() const override { return kPrecision; }
        int32 NonCritAuraPoints() const override { return -100; }
        float TargetDistance() const override { return kDistance; }
        uint32 CastEveryMs() const override { return kEveryMs; }
        uint32 CastReadMs() const override { return kReadMs; }

        std::vector<ModifierRead> Modifiers() const override
        {
            return { { kPresenceOfMind, SPELLMOD_COOLDOWN, 120000.0f }, { kArcanePower, SPELLMOD_COOLDOWN, 120000.0f },
                     { kInvisibility, SPELLMOD_COOLDOWN, 180000.0f }, { kEvocation, SPELLMOD_COOLDOWN, 240000.0f },
                     { kManaShield, SPELLMOD_COOLDOWN, 12000.0f } };
        }

        void AfterStage(Player& p) override
        {
            TakeOff(p, { kOffensiveState, kManaAdept });
        }

        std::vector<Step> Steps() const override
        {
            const Step blast = Cast(kArcaneBlast, false);
            const Step explosion = Cast(kArcaneExplosion, false);
            Step power = AuraCast(kArcanePower, kShortMs);
            power.clearCooldown = true;
            Step powerRefused = power;
            powerRefused.refusal = true;
            Step presence = AuraCast(kPresenceOfMind, kShortMs);
            presence.clearCooldown = true;
            Step presenceRefused = presence;
            presenceRefused.refusal = true;
            const Step firstShield = AuraCast(kManaShield, kQuickMs);
            Step shield = AuraCast(kManaShield, kShieldMs);
            shield.clearCooldown = true;
            Step lastShield = shield;
            lastShield.everyMs = kEndMs;
            return { blast, power, blast, presenceRefused, firstShield, blast, SelfRemoval(kArcanePower, kShortMs), presence,
                     powerRefused, SelfRemoval(kPresenceOfMind, kShortMs), shield, explosion, Wait(kShortMs), explosion,
                     Wait(kShortMs), explosion, Wait(kShortMs), explosion, Wait(kShortMs), explosion, Wait(kShortMs),
                     explosion, power, AuraCast(kBlink, kQuickMs), lastShield };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return ArcanePrints({
                // 11255: 26 fields, fnv cb63d629
                { 11255, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 18469 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 18469: 26 fields, fnv 3204750c
                { 18469, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 27 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 30451: 49 fields, fnv d3aeb596
                { 30451, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 841 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 137 }, { "eff0.EffectRealPointsPerLevel", 1084227584 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 536870912 }, { "eff1.EffectTriggerSpell", 36032 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 36032: 72 fields, fnv 62406494
                { 36032, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 536875008 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 150 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 14 }, { "eff1.EffectSpellClassMask.Flags", 536870912 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 107 }, { "eff2.EffectBasePoints", -100 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 10 }, { "eff2.EffectSpellClassMask.Flags", 536870912 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 12042: 72 fields, fnv fef7ca60
                { 12042, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.EffectSpellClassMask.Flags", 440114574660343 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 14 }, { "eff1.EffectSpellClassMask.Flags", 721555055319799 }, { "eff1.EffectSpellClassMask.Flags2", 2048 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 107 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 21 }, { "eff2.EffectSpellClassMask.Flags", 9007199254839296 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 12043: 26 fields, fnv dac7da28
                { 12043, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 17593817628725 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 1463: 26 fields, fnv b44f9850
                { 1463, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectAura", 97 }, { "eff0.EffectBasePoints", 120 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 1449: 26 fields, fnv 175668c5
                { 1449, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 31 }, { "eff0.EffectBonusCoefficient", 1044281033 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 5 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.EffectRealPointsPerLevel", 1053609165 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 90787: 72 fields, fnv 082ec51b
                { 90787, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -250 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 21 }, { "eff0.EffectSpellClassMask.Flags", 4096 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", -40 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 2 }, { "eff1.EffectSpellClassMask.Flags", 4096 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", -25 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 14 }, { "eff2.EffectSpellClassMask.Flags", 4096 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 90788: 72 fields, fnv a177a7ff
                { 90788, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -500 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 21 }, { "eff0.EffectSpellClassMask.Flags", 4096 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", -80 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 2 }, { "eff1.EffectSpellClassMask.Flags", 4096 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", -50 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 14 }, { "eff2.EffectSpellClassMask.Flags", 4096 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 44379: 49 fields, fnv 7900453d
                { 44379, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectMiscValue_1", 4 }, { "eff0.EffectSpellClassMask.Flags", 3377837159481344 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -120000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 11 }, { "eff1.EffectSpellClassMask.Flags", 67108864 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 1953: 72 fields, fnv 29f574e1
                { 1953, { { "eff0.present", 1 }, { "eff0.Effect", 29 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 9 }, { "eff0.ImplicitTarget_0", 1 }, { "eff0.ImplicitTarget_1", 55 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 12 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 77 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 7 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 56381: 49 fields, fnv 5b7c4357
                { 56381, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -1500 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 23 }, { "eff0.EffectSpellClassMask.Flags", 2251799813685248 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 2251799813685248 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 70937: 26 fields, fnv 5143864a
                { 70937, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -2000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 32768 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 10060: 49 fields, fnv 4b272597
                { 10060, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 65 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 72 }, { "eff1.EffectBasePoints", -20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.EffectMiscValue_1", 1 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 31589: 72 fields, fnv b6a65259
                { 31589, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -60 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.EffectSpellClassMask.Flags", 14684919 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 218 }, { "eff1.EffectBasePoints", -60 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 12589815 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 216 }, { "eff2.EffectBasePoints", -30 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags", 4194437 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
            });
        }

        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
        {
            std::map<std::string, int64>& reads = st.seen[k].reads;
            Step const& step = st.steps[k];
            if (atRead)
            {
                if (k == kPowerStep)
                {
                    reads["duration"] = HolderDuration(p, kArcanePower);
                }
                if (k == kPresenceStep)
                {
                    reads["presence"] = p->Auras().HasAura(kPresenceOfMind) ? 1 : 0;
                }
                return;
            }
            if (IsCast(step) && !step.refusal)
            {
                reads["gcd"] = GcdNow(p, step.spell);
                m_rec.Note("right after the cast: his global cooldown " + Num(reads["gcd"]) + " ms; " + U(kArcanePower) + " " +
                           HolderOf(p, kArcanePower));
            }
            if (step.spell == kArcaneBlast && IsCast(step))
            {
                Spell const* cast = p->Casting().GetCurrentSpell(CURRENT_GENERIC_SPELL);
                reads["cost"] = cast && cast->m_spellInfo->ID == kArcaneBlast ? int64(cast->GetPowerCost()) : kNone;
                m_rec.Note("the Arcane Blast's own cost right after it starts: " + Num(reads["cost"]));
            }
            if (IsCast(step) && target)
            {
                target->SetHealth(target->GetMaxHealth());
                m_rec.Note("the Camel's health set to its maximum by call: " + U(target->GetHealth()));
            }
            if (k == kPowerStep || k == kFirstShieldStep)
            {
                TakeOff(*p, { kBlastBuff });
            }
            if (k == kLastShieldStep)
            {
                reads["mirrorImage"] = ProbeGcd(p, kMirrorImage);
                m_rec.Note("the global cooldown the engine starts for a cast of " + U(kMirrorImage) + " now: " +
                           Num(reads["mirrorImage"]) + " ms");
            }
            if (k == kFirstShieldStep)
            {
                reads["cooldown"] = int64(p->GetSpellCooldownDelay(kManaShield));
                m_rec.Note("seconds left on his cooldown of " + U(kManaShield) + ": " + Num(reads["cooldown"]));
            }
            switch (k)
            {
                case kInfusionStep:
                    PutReadyAura(p, kPowerInfusion, kAuraMs);
                    NoteSpeed(*p, "Power Infusion put on him");
                    break;
                case kRatingStep:
                    p->ApplyRatingMod(CR_HASTE_SPELL, kHasteRating, true);
                    NoteSpeed(*p, "spell haste rating added");
                    break;
                case kRankStep:
                    p->removeSpell(kImprovedExplosionOne, false, false);
                    p->learnSpell(kImprovedExplosionTwo, false);
                    m_rec.Note(U(kImprovedExplosionOne) + (p->Auras().HasAura(kImprovedExplosionOne) ? " still on him, " : " gone, ") +
                               U(kImprovedExplosionTwo) + (p->Auras().HasAura(kImprovedExplosionTwo) ? " on him" : " not on him"));
                    break;
                case kUnhasteStep:
                    p->Auras().RemoveAurasDueToSpell(kPowerInfusion);
                    p->ApplyRatingMod(CR_HASTE_SPELL, kHasteRating, false);
                    NoteSpeed(*p, "Power Infusion and the rating taken off");
                    break;
                case kSlowStep:
                    PutReadyAura(p, kSlow, kAuraMs, target);
                    NoteSpeed(*p, "Slow put on him, the Camel its caster");
                    break;
                case kSlowedExplosionStep:
                    reads["haste"] = int64(std::lround(p->GetFloatValue(UNIT_MOD_CAST_HASTE) * 1000.0f));
                    p->Auras().RemoveAurasDueToSpell(kSlow);
                    NoteSpeed(*p, "Slow taken off him");
                    break;
                default:
                    break;
            }
        }

        std::string Own(St const& st) const override
        {
            if (st.steps.size() != kSteps)
            {
                return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
            }
            const double power = Ratio(Hit(st, kPoweredBlast), Hit(st, kBaseBlast));
            const double quickPower = Ratio(Hit(st, kQuickBlast), Hit(st, kBaseBlast));
            const int64 baseCost = Kept(st, kBaseBlast, "cost");
            const int64 poweredCost = Kept(st, kPoweredBlast, "cost");
            const int64 costPercent =
                baseCost > 0 && poweredCost >= 0 ? (poweredCost * 200 + baseCost) / (2 * baseCost) : kNone;
            const int64 duration = Kept(st, kPowerStep, "duration");
            const std::string refused = ResultName(CastFailedResult(kPresenceRefusedStep, kPresenceOfMind)) + "/" +
                                        ResultName(CastFailedResult(kPowerRefusedStep, kArcanePower));
            const int64 presence = Kept(st, kPresenceStep, "presence");

            std::string gcd;
            for (uint32 k : { kFirstShieldStep, kQuickBlast, kShieldStep, kBlinkStep, kLastShieldStep })
            {
                gcd += (gcd.empty() ? "" : ",") + Num(Kept(st, k, "gcd"));
            }
            gcd += "/" + Num(Kept(st, kLastShieldStep, "mirrorImage"));
            std::string explosion;
            for (uint32 k : kExplosionSteps)
            {
                explosion += (explosion.empty() ? "" : ",") + Num(Kept(st, k, "gcd"));
            }
            const int64 slowedHaste = Kept(st, kSlowedExplosionStep, "haste");
            char slowed[32];
            snprintf(slowed, sizeof(slowed), "/x%.3f", double(slowedHaste) / 1000.0);
            explosion += slowedHaste >= 0 ? std::string(slowed) : std::string("/x?");
            std::string quick;
            for (uint32 k : { kQuickBlast, kLastShieldStep })
            {
                quick += (quick.empty() ? "" : ",") + ResultName(CastFailedResult(k, st.steps[k].spell));
            }
            std::string flows;
            for (size_t i = 0; i < st.modifiers.size(); ++i)
            {
                char buf[32];
                snprintf(buf, sizeof(buf), "%.0f", st.modifiers[i]);
                flows += (i ? "/" : "") + std::string(buf);
            }
            const int64 left = Kept(st, kFirstShieldStep, "cooldown");
            const std::string shield = Num(left) + "/" + U(st.seen[kFirstShieldStep].cost) + ":" + U(st.seen[kShieldStep].cost);

            const std::string value = "power=" + RatioText(power) + "/" + RatioText(quickPower) + "@cost" + Num(costPercent) + "/" +
                                      Num(duration) + ",refused=" + refused + ",pom=" + Num(presence) + ",gcd=" + gcd + ",explosion=" +
                                      explosion + ",quick=" + quick + ",flows=" + flows + ",shield=" + shield;
            const bool ok = Near(power, 1.20, kRatioSlack) && Near(quickPower, 1.20, kRatioSlack) && costPercent == 110 && duration == 15000 &&
                            refused == "CASTER_AURASTATE/CASTER_AURASTATE" && presence == 1 && gcd == "0,1500,1500,0,0/0" &&
                            explosion == "1250,1041,1000,1000,1000,1000/x1.300" && quick == "none,none" && st.seen[kLastShieldStep].goSeen && flows == "90000/90000/135000/120000/10000" && (left == 9 || left == 10) &&
                            st.seen[kFirstShieldStep].cost == st.seen[kShieldStep].cost;
            return (ok ? "OK(" : "BUG(") + value + "; power: Arcane Blast's damage under Arcane Power over without it, its cost in " +
                   "percent, Arcane Power's duration; gcd: his global cooldown right after Mana Shield, Arcane Blast and Mana Shield " +
                   "outside Arcane Power, then Blink and Mana Shield under the glyphed Arcane Power, / the one the engine starts " +
                   "for a cast of Mirror Image there; explosion: the global cooldowns of the five Arcane Explosions and the one " +
                   "under Slow / his cast-haste field there; quick: the cast " +
                   "results of the casts made 300 ms after another; flows: the cooldowns of 12043, 12042, 66, 12051 and 1463 in ms)";
        }

    private:
        static constexpr uint32 kArcaneBlast = 30451;
        static constexpr uint32 kBlastBuff = 36032;
        static constexpr uint32 kArcaneExplosion = 1449;
        static constexpr uint32 kManaShield = 1463;
        static constexpr uint32 kBlink = 1953;
        static constexpr uint32 kMirrorImage = 55342;
        static constexpr uint32 kArcanePower = 12042;
        static constexpr uint32 kPresenceOfMind = 12043;
        static constexpr uint32 kArcaneFlows = 44379;
        static constexpr uint32 kImprovedExplosionOne = 90787;
        static constexpr uint32 kImprovedExplosionTwo = 90788;
        static constexpr uint32 kInvisibility = 66;
        static constexpr uint32 kEvocation = 12051;
        static constexpr uint32 kPowerInfusion = 10060;
        static constexpr uint32 kSlow = 31589;
        static constexpr uint32 kGlyphOfArcanePowerSlot = 313;
        static constexpr uint32 kGlyphOfManaShieldSlot = 871;
        static constexpr int32 kSpellPower = 20000;
        static constexpr int32 kHasteRating = 2561;
        static constexpr int32 kAuraMs = 120000;
        static constexpr float kDistance = 6.0f;
        static constexpr uint32 kEveryMs = 2400;
        static constexpr uint32 kReadMs = 250;
        static constexpr uint32 kShortMs = 600;
        static constexpr uint32 kQuickMs = 300;
        static constexpr uint32 kShieldMs = 1600;
        static constexpr uint32 kEndMs = 2400;
        static constexpr double kRatioSlack = 0.02;
        static constexpr uint32 kBaseBlast = 0;
        static constexpr uint32 kPowerStep = 1;
        static constexpr uint32 kPoweredBlast = 2;
        static constexpr uint32 kPresenceRefusedStep = 3;
        static constexpr uint32 kFirstShieldStep = 4;
        static constexpr uint32 kQuickBlast = 5;
        static constexpr uint32 kPresenceStep = 7;
        static constexpr uint32 kPowerRefusedStep = 8;
        static constexpr uint32 kShieldStep = 10;
        static constexpr uint32 kInfusionStep = 12;
        static constexpr uint32 kRatingStep = 14;
        static constexpr uint32 kRankStep = 16;
        static constexpr uint32 kUnhasteStep = 18;
        static constexpr uint32 kSlowStep = 20;
        static constexpr uint32 kSlowedExplosionStep = 21;
        static constexpr uint32 kBlinkStep = 23;
        static constexpr uint32 kLastShieldStep = 24;
        static constexpr uint32 kExplosionSteps[6] = { 11, 13, 15, 17, 19, 21 };
        static constexpr size_t kSteps = 25;

        /// A cast of a spell by him that is never prepared: Start runs the engine's own Spell::TriggerGlobalCooldown,
        /// which starts the spell's global cooldown on him as a cast that goes starts it, and nothing else of the cast.
        class GlobalCooldownProbe : public Spell
        {
        public:
            GlobalCooldownProbe(Player* p, SpellEntry const* info) : Spell(p, info, false) {}

            void Start() { TriggerGlobalCooldown(); }
        };

        /// The global cooldown a cast of `spell` by him starts, as the engine starts it (GlobalCooldownProbe), read as
        /// GcdNow reads a cast's; his running global cooldown of the spell's category is cancelled first, so the read is
        /// the probe's own. 0 when it starts none.
        static int64 ProbeGcd(Player* p, uint32 spell)
        {
            SpellEntry const* info = sSpellStore.LookupEntry(spell);
            if (!info)
            {
                return kNone;
            }
            p->GetGlobalCooldownMgr().CancelGlobalCooldown(info);
            GlobalCooldownProbe probe(p, info);
            probe.Start();
            return GcdNow(p, spell);
        }

        /// Notes his two cast fields after `what`.
        void NoteSpeed(Player& p, char const* what)
        {
            char buf[160];
            snprintf(buf, sizeof(buf), "%s: cast-speed field %.6f, cast-haste field %.6f", what, p.GetFloatValue(UNIT_MOD_CAST_SPEED),
                     p.GetFloatValue(UNIT_MOD_CAST_HASTE));
            m_rec.Note(buf);
        }
    };

    void RegisterMageArcanePowerScenarios(Runner& r)
    {
        r.Register(new MageArcaneCooldowns());
    }
}
