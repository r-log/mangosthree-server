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
#include "spells/SpellCooldownMgr.h"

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
 * @file ScenariosMageClearcasting.cpp
 * @brief Scenarios mirroring `spells/classes/mage/arcane/Clearcasting.cpp`: MageArcaneClearcasting (1102),
 * MageFireClearcasting (1028).
 */

namespace Harness
{
    using namespace MageScenarios;

    /**
     * S1102 `mage-arcane-clearcasting`: Arcane Concentration (12575, rank 3 of 3), Clearcasting (12536), Arcane Potency
     * (31572, rank 2 of 2, and its buff 57531) and Presence of Mind (12043) on a staged Arcane mage. Arcane
     * Concentration rolls 40% at each hit of his damage spells that deals damage and then casts Clearcasting, at most
     * once every 15 seconds, the 15 seconds starting when Clearcasting comes; a helpful spell's hit and another class's
     * spell never roll it. Clearcasting takes the mana cost off his next damage spell. Arcane Potency casts its buff,
     * two charges of +15% critical strike chance, when he gains Clearcasting or casts Presence of Mind, a new gain
     * setting it back to two; each cast of a damage spell the buff names, Arcane Blast (30451) and Arcane Explosion
     * (1449) here, takes one charge however many targets it hits, and Arcane Missiles (5143), which the buff does not
     * name, takes one as its channel starts and casts the buff's hidden aura (33713) on him; a cast keeps the crit
     * chance of the charge it takes for its own hits, after the buff is gone too. Presence of Mind makes his next
     * Arcane Blast instant and is kept by Arcane Explosion and Arcane Missiles; it and Arcane Power
     * (12042) refuse each other. Arcane Missiles! (79683) is used up by the Arcane Missiles cast and by no missile
     * (7268). Staged with Arcane Concentration 3, the first talent, so the stage learns the Arcane tree's spells;
     * Arcane Blast, Arcane Explosion, Arcane Missiles, Arcane Brilliance (1459), Mage Armor (6117), Presence of Mind,
     * Arcane Power, Arcane Potency 2, Improved Arcane Missiles 2 (83515) and Missile Barrage 2 (54486: five missiles,
     * 0.5 s apart) learned through Player::learnSpell, as the stage learns its spells (their talents stand on rows that
     * ask for points this stage does not spend). Once staged, his Offensive State (79684) and Mana Adept (76547) are
     * taken off, so no Arcane Missiles! comes but the ones the steps cast. Five Camels stand inside Arcane Explosion's
     * 10 yards: the first kDistance yards ahead, four more around it. Before each cast at a Camel he takes Precision
     * (13843, +6% spell hit), so nothing misses, and the crit aura at -100, so nothing crits. The steps' casts do not
     * roll Arcane Concentration's 40%: three waits make kCalls hit procs on him each by call, as
     * Spell::DoAllEffectOnTarget makes one at a hit, so the chance that a roll the row lets through never passes is
     * 0.6^40, below one in a billion. Steps, kEveryMs apart unless named:
     *  1. Arcane Brilliance cast by him at himself, triggered (it casts 79057 on him); then he selects the first Camel,
     *     as a client does before it casts at it;
     *  2. Mage Armor;
     *  3. a wait, kWaitMs, at whose act he takes kCalls helpful-spell hit procs of Mage Armor and kCalls of Arcane
     *     Brilliance at himself, with no damage;
     *  4. a wait: kCalls harmful-spell hit procs of Lightning Bolt (403, a shaman spell) at the first Camel for kDamage
     *     damage each; then Clearcasting and its cooldown taken off him;
     *  5. a wait: kCalls harmful-spell hit procs of Arcane Blast at the first Camel for kDamage damage each, his
     *     Clearcasting and his cooldown of it read after each; then Clearcasting taken off him and kCalls more procs
     *     made, which must not bring it back; then Arcane Concentration taken off him, so no later hit rolls it, the
     *     cooldown taken off, and Clearcasting put back by call (the aura alone, no cast) for step 6 to spend;
     *  6-8. Arcane Blast three times, steps whose crits the steps check leaves to `crits`: right after each acts, once
     *     the crit chance below is read, the amount of 57531's modifier raised by call to kForcedCrit while he holds
     *     it, so under the crit aura at -100 the Arcane Blast's hit crits when it takes that modifier and never when it
     *     does not; at each read his Arcane Blast buff (36032) taken off him, 57531's amount put back while he holds
     *     it, and the first Camel's health set to its maximum by call;
     *  9. Presence of Mind, its cooldown taken off first, as at every Presence of Mind and Arcane Power step;
     * 10. Arcane Explosion;
     * 11. Arcane Missiles! cast by him at himself, triggered;
     * 12. Arcane Missiles at the first Camel; at its read, inside the channel and before the fourth missile lands,
     *     Arcane Missiles! cast by him at himself again;
     * 13. a wait, kSettleMs; 14. a wait, past the last missile, at whose read Arcane Missiles! is taken off him;
     * 15. Presence of Mind while it is up; 16. Arcane Blast;
     * 17. Arcane Power; 18. Presence of Mind, refused; 19. Arcane Power cancelled, kWaitMs;
     * 20. Presence of Mind; 21. Arcane Power, refused.
     * At each read the scenario keeps whether he holds Clearcasting, Presence of Mind, Arcane Power and Arcane
     * Missiles!, and the charges of 57531 (0 for none); right after an Arcane Blast step of 6-8 acts, the Arcane
     * Blast's own mana cost, its modifiers taken (Spell::GetPowerCost), and the critical strike chance his modifiers
     * add to Arcane Blast (SpellModMgr::ApplySpellMod, SPELLMOD_CRITICAL_CHANCE).
     *
     * `clearcasting`: `positive=<12536 casts in the windows of steps 1, 2 and 3, joined by +>,other=<in step 4's>,
     * mage=<in step 5's>/kCalls@<the call after which he first held 12536>,cooldown=<1 when a cooldown of 12536 stood
     * before that call, else 0>/<`held` when, 12536 taken off him by call after the calls, kCalls more hit procs at the
     * same instant bring it back no more, else `open`>,potency=<SMSG_AURA_UPDATE packets in
     * step 5's windows that put 57531 on him at its two charges>@<charges at its read>,free=<step 6's Arcane Blast's
     * own cost>/<12536 at its read>,blasts=<for steps 6, 7 and 8: the crit chance added, `:`, the charges at the
     * read>,crits=<for steps 6, 7 and 8: 1 when the step's Arcane Blast damage log is a crit, 0 when not, -1 with
     * none>,held=<for steps 6 and 7: whether 57531 stood on him when the Arcane Blast's damage log came: `kept` when
     * the client saw no slot of it cleared in the step's windows, `cast` when the clear came before the damage log,
     * `hit` when after it>,pom=<charges at step 9's read>,explosion=<step 10's damage logs>:<charges>:<12043 at its
     * read>,missiles=<79683 at step 12's read, before the new one>/<79683 at step 14's
     * read>:<charges>:<12043>,again=<charges at step 15's read>,instant=<step 16's cast time>/<12043 at its
     * read>:<charges>,refusals=<step 18's cast result>/<step 21's>,pomAfter=<12043 at step 20's read>:<charges>`.
     * OK at `positive=0+0+0,other=0,mage=1/40@<any call>,cooldown=0/held,potency=1@2,free=0/0,blasts=15:1,15:0,0:0,
     * crits=1,1,0,held=kept/cast,pom=2,explosion=5:1:1,missiles=0/1:0:1,again=2,instant=0/0:1,
     * refusals=CASTER_AURASTATE/CASTER_AURASTATE,pomAfter=1:2`: the charge is still taken at each Arcane Blast's cast
     * end (`held`), and the second Arcane Blast's hit still takes the crit chance of the last one (`crits`).
     */
    class MageArcaneClearcasting : public MageProcScenario
    {
    public:
        MageArcaneClearcasting() : MageProcScenario("mage-arcane-clearcasting", 1102, "clearcasting") {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override { return { { 9154, 2 } }; }
        std::vector<uint32> Spells() const override
        {
            return { kArcaneBlast, kArcaneExplosion, kArcaneMissiles, kArcaneBrilliance, kMageArmor, kPresenceOfMind,
                     kArcanePower, kArcanePotency, kImprovedArcaneMissiles, kMissileBarrage };
        }
        uint32 CasterAura() const override { return kPrecision; }
        int32 NonCritAuraPoints() const override { return -100; }
        float TargetDistance() const override { return kDistance; }
        std::vector<std::pair<float, float> > ExtraTargets() const override
        {
            return { { 0.0f, 3.0f }, { 0.0f, -3.0f }, { 2.0f, 2.0f }, { 2.0f, -2.0f } };
        }
        uint32 CastEveryMs() const override { return kEveryMs; }
        uint32 CastReadMs() const override { return kReadMs; }
        uint32 Watched() const override { return kPotencyBuff; }
        bool NotesBeforeStep() const override { return true; }

        void AfterStage(Player& p) override
        {
            for (uint32 spell : { kOffensiveState, kManaAdept })
            {
                const bool held = p.Auras().HasAura(spell);
                p.Auras().RemoveAurasDueToSpell(spell);
                m_rec.Note("his " + U(spell) + (held ? " taken off" : " was not on him"));
            }
            m_rec.Note("his " + U(kConcentration) + (p.Auras().HasAura(kConcentration) ? " on him" : " not on him") + "; " +
                       U(kArcanePotency) + (p.Auras().HasAura(kArcanePotency) ? " on him" : " not on him") + "; " + U(kPresenceOfMind) +
                       (p.HasSpell(kPresenceOfMind) ? " known" : " unknown") + "; " + U(kArcanePower) +
                       (p.HasSpell(kArcanePower) ? " known" : " unknown"));
        }

        std::vector<Step> Steps() const override
        {
            const Step blast = Cast(kArcaneBlast, false);
            Step forcedBlast = blast;
            forcedBlast.critAllowed = true;
            Step presence = AuraCast(kPresenceOfMind, 0);
            presence.clearCooldown = true;
            Step power = AuraCast(kArcanePower, 0);
            power.clearCooldown = true;
            Step presenceRefused = presence;
            presenceRefused.refusal = true;
            Step powerRefused = power;
            powerRefused.refusal = true;
            return { SelfAura(kArcaneBrilliance), AuraCast(kMageArmor, 0), Wait(kWaitMs), Wait(kWaitMs), Wait(kWaitMs), forcedBlast,
                     forcedBlast, forcedBlast, presence, Cast(kArcaneExplosion, false), SelfAura(kMissilesBuff), AuraCast(kArcaneMissiles, 0),
                     Wait(kSettleMs), Wait(kWaitMs), presence, blast, power, presenceRefused, SelfRemoval(kArcanePower, kWaitMs),
                     presence, powerRefused };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return {
                // 12575: 26 fields, fnv a496fe3b
                { 12575, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 12536 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 12536: 26 fields, fnv 1683686a
                { 12536, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -1000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 721555055317751 }, { "eff0.EffectSpellClassMask.Flags2", 2048 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 31572: 26 fields, fnv fcbab467
                { 31572, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 12 }, { "eff0.EffectSpellClassMask.Flags", 146028888064 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 57531: 26 fields, fnv f488a708
                { 57531, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 158639453246071 }, { "eff0.EffectSpellClassMask.Flags2", 132 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 33713: 26 fields, fnv 785b1272
                { 33713, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 2097280 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 12043: 26 fields, fnv dac7da28
                { 12043, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 17593817628725 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 12042: 72 fields, fnv fef7ca60
                { 12042, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.EffectSpellClassMask.Flags", 440114574660343 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 14 }, { "eff1.EffectSpellClassMask.Flags", 721555055319799 }, { "eff1.EffectSpellClassMask.Flags2", 2048 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 107 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 21 }, { "eff2.EffectSpellClassMask.Flags", 9007199254839296 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 30451: 49 fields, fnv d3aeb596
                { 30451, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 841 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 137 }, { "eff0.EffectRealPointsPerLevel", 1084227584 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 536870912 }, { "eff1.EffectTriggerSpell", 36032 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 36032: 72 fields, fnv 62406494
                { 36032, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 536875008 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 150 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 14 }, { "eff1.EffectSpellClassMask.Flags", 536870912 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 107 }, { "eff2.EffectBasePoints", -100 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 10 }, { "eff2.EffectSpellClassMask.Flags", 536870912 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 1449: 26 fields, fnv 175668c5
                { 1449, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 31 }, { "eff0.EffectBonusCoefficient", 1044281033 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 5 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.EffectRealPointsPerLevel", 1053609165 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 5143: 72 fields, fnv e5fc61f3
                { 5143, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 23 }, { "eff1.EffectAuraPeriod", 750 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 7268 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", 100 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 9 }, { "eff2.EffectSpellClassMask.Flags", 2048 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 7268: 26 fields, fnv ac6e503b
                { 7268, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 24 }, { "eff0.EffectBonusCoefficient", 1049515524 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1050253722 }, { "eff0.ImplicitTarget_0", 77 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 79683: 26 fields, fnv 0d0f7f9c
                { 79683, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 79808: 26 fields, fnv 0d0f7f9c
                { 79808, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 79684: 26 fields, fnv 8068d7f8
                { 79684, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 79683 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 71761: 26 fields, fnv 6b2bec1a
                { 71761, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 71757 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 71757: 26 fields, fnv 73f2d232
                { 71757, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1468 }, { "eff0.EffectBonusCoefficient", 1073985094 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 273 }, { "eff0.EffectRealPointsPerLevel", 1110704128 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 1459: 26 fields, fnv b11e2ffc
                { 1459, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 79057 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.EffectRadiusIndex_1", 12 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 79057: 49 fields, fnv b5d9c704
                { 79057, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 35 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 317 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 6117: 72 fields, fnv d9ab2b59
                { 6117, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 22 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 21 }, { "eff1.EffectAuraPeriod", 5000 }, { "eff1.EffectBasePoints", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 245 }, { "eff2.EffectBasePoints", -35 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 1 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 403: 26 fields, fnv f4bb39fb
                { 403, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectBonusCoefficient", 1060554932 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.EffectRealPointsPerLevel", 1053609165 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 83515: 26 fields, fnv 03bdeeb0
                { 83515, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 1500 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 2048 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 54486: 49 fields, fnv eae84c61
                { 54486, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -250 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 19 }, { "eff0.EffectSpellClassMask.Flags", 2048 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -1250 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectSpellClassMask.Flags", 2048 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 13843: 49 fields, fnv c66a1548
                { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 23434: 26 fields, fnv 6bb46cc2
                { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
        }

        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
        {
            std::map<std::string, int64>& reads = st.seen[k].reads;
            if (!atRead)
            {
                Act(st, k, p, target);
                return;
            }
            SpellAuraHolder const* buff = p->Auras().GetSpellAuraHolder(kPotencyBuff);
            reads["clearcasting"] = p->Auras().HasAura(kClearcasting) ? 1 : 0;
            reads["charges"] = buff ? int64(buff->GetAuraCharges()) : 0;
            reads["presence"] = p->Auras().HasAura(kPresenceOfMind) ? 1 : 0;
            reads["power"] = p->Auras().HasAura(kArcanePower) ? 1 : 0;
            reads["missilesBuff"] = p->Auras().HasAura(kMissilesBuff) ? 1 : 0;
            m_rec.Note("at the read: " + U(kClearcasting) + " " + HolderOf(p, kClearcasting) + "; " + U(kPotencyBuff) + " " +
                       HolderOf(p, kPotencyBuff) + "; " + U(kPresenceOfMind) + " " + HolderOf(p, kPresenceOfMind) + "; " +
                       U(kArcanePower) + " " + HolderOf(p, kArcanePower) + "; " + U(kMissilesBuff) + " " + HolderOf(p, kMissilesBuff));
            if (st.steps[k].spell == kArcaneBlast)
            {
                const bool held = p->Auras().HasAura(kBlastBuff);
                p->Auras().RemoveAurasDueToSpell(kBlastBuff);
                m_rec.Note("his " + U(kBlastBuff) + (held ? " taken off" : " was not on him"));
            }
            if (IsBlastStep(k))
            {
                if (Aura* potency = PotencyModifier(p))
                {
                    potency->SetModifierValue(m_potencyAmount);
                    m_rec.Note(U(kPotencyBuff) + "'s crit chance put back by call: " + Amount(potency->ModifierValue()));
                }
                if (target)
                {
                    target->SetHealth(target->GetMaxHealth());
                    m_rec.Note("the first Camel's health set to its maximum by call: " + U(target->GetHealth()));
                }
            }
            if (k == kMissilesStep)
            {
                p->CastSpell(p, kMissilesBuff, true);
                m_rec.Note("inside the channel he casts " + U(kMissilesBuff) + " at himself, triggered: " + HolderOf(p, kMissilesBuff));
            }
            if (k == kMissilesKeptStep)
            {
                p->Auras().RemoveAurasDueToSpell(kMissilesBuff);
                m_rec.Note("his " + U(kMissilesBuff) + " taken off by call: " + HolderOf(p, kMissilesBuff));
            }
        }

        std::string Own(St const& st) const override
        {
            if (st.steps.size() != kSteps)
            {
                return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
            }
            const uint32 positiveCasts[] = { Count(st.seen[0].triggered, kClearcasting), Count(st.seen[1].triggered, kClearcasting),
                                             Count(st.seen[kPositiveStep].triggered, kClearcasting) };
            const std::string positive = U(positiveCasts[0]) + "+" + U(positiveCasts[1]) + "+" + U(positiveCasts[2]);
            const uint32 other = Count(st.seen[kOtherClassStep].triggered, kClearcasting);
            const uint32 mage = Count(st.seen[kMageStep].triggered, kClearcasting);
            const std::string cooldown = Num(Kept(st, kMageStep, "keyBefore")) + "/" + (Kept(st, kMageStep, "held") == 1 ? "held" : "open");
            const std::string potency = U(PotencyGains(kMageStep)) + "@" + Num(Kept(st, kMageStep, "charges"));
            const std::string free = Num(Kept(st, kBlasts[0], "cost")) + "/" +
                                     Num(Kept(st, kBlasts[0], "clearcasting"));
            std::string blasts;
            for (uint32 n = 0; n < kBlastCount; ++n)
            {
                blasts += (n ? "," : "") + Num(Kept(st, kBlasts[n], "mod")) + ":" + Num(Kept(st, kBlasts[n], "charges"));
            }
            const std::string pom = Num(Kept(st, kPresenceStep, "charges"));
            const std::string explosion = U(uint32(HitAmounts(kExplosionStep, kArcaneExplosion).size())) + ":" +
                                          Num(Kept(st, kExplosionStep, "charges")) + ":" + Num(Kept(st, kExplosionStep, "presence"));
            const std::string missiles = Num(Kept(st, kMissilesStep, "missilesBuff")) + "/" + Num(Kept(st, kMissilesKeptStep, "missilesBuff")) +
                                         ":" + Num(Kept(st, kMissilesKeptStep, "charges")) + ":" + Num(Kept(st, kMissilesKeptStep, "presence"));
            const std::string again = Num(Kept(st, kPresenceAgainStep, "charges"));
            const std::string instant = U(CastPathOf(kInstantStep).castTime) + "/" + Num(Kept(st, kInstantStep, "presence")) + ":" +
                                        Num(Kept(st, kInstantStep, "charges"));
            const std::string refusals = CastResultName(CastFailedResult(kPresenceRefusedStep, kPresenceOfMind)) + "/" +
                                         CastResultName(CastFailedResult(kPowerRefusedStep, kArcanePower));
            const std::string pomAfter = Num(Kept(st, kPresenceLastStep, "presence")) + ":" + Num(Kept(st, kPresenceLastStep, "charges"));
            std::string crits;
            for (uint32 n = 0; n < kBlastCount; ++n)
            {
                const std::vector<std::string> hits = HitAmounts(kBlasts[n], kArcaneBlast);
                crits += std::string(n ? "," : "") + (hits.empty() ? "-1" : hits[0].back() == 'c' ? "1" : "0");
            }
            const std::string held = BuffClearOrder(kBlasts[0]) + "/" + BuffClearOrder(kBlasts[1]);

            const std::string value = "positive=" + positive + ",other=" + U(other) + ",mage=" + U(mage) + "/" + U(kCalls) + "@" +
                                      Num(Kept(st, kMageStep, "first")) + ",cooldown=" + cooldown + ",potency=" + potency + ",free=" + free +
                                      ",blasts=" + blasts + ",crits=" + crits + ",held=" + held + ",pom=" + pom + ",explosion=" + explosion +
                                      ",missiles=" + missiles + ",again=" + again + ",instant=" + instant + ",refusals=" + refusals +
                                      ",pomAfter=" + pomAfter;
            const bool ok = positive == "0+0+0" && other == 0 && mage == 1 && cooldown == "0/held" && potency == "1@2" && free == "0/0" &&
                            blasts == "15:1,15:0,0:0" && crits == "1,1,0" && held == "kept/cast" && pom == "2" && explosion == "5:1:1" &&
                            missiles == "0/1:0:1" && again == "2" && instant == "0/0:1" &&
                            refusals == "CASTER_AURASTATE/CASTER_AURASTATE" && pomAfter == "1:2";
            return (ok ? "OK(" : "BUG(") + value + "; recorded: the crits of the first three Arcane Blasts' damage logs with " +
                   "57531's crit chance at " + Amount(kForcedCrit) + "; Clearcasting counted in SPELL_GO packets, 57531 in " +
                   "SMSG_AURA_UPDATE packets at two charges, charges of 57531 at the reads, 1 held)";
        }

    private:
        static constexpr uint32 kConcentration = 12575;
        static constexpr uint32 kClearcasting = 12536;
        static constexpr uint32 kArcanePotency = 31572;
        static constexpr uint32 kPotencyBuff = 57531;
        static constexpr uint32 kPotencyCharges = 2;
        static constexpr uint32 kPresenceOfMind = 12043;
        static constexpr uint32 kArcanePower = 12042;
        static constexpr uint32 kArcaneBlast = 30451;
        static constexpr uint32 kBlastBuff = 36032;
        static constexpr uint32 kArcaneExplosion = 1449;
        static constexpr uint32 kArcaneMissiles = 5143;
        static constexpr uint32 kMissilesBuff = 79683;
        static constexpr uint32 kArcaneBrilliance = 1459;
        static constexpr uint32 kMageArmor = 6117;
        static constexpr uint32 kLightningBolt = 403;
        static constexpr uint32 kImprovedArcaneMissiles = 83515;
        static constexpr uint32 kMissileBarrage = 54486;
        static constexpr uint32 kOffensiveState = 79684;
        static constexpr uint32 kManaAdept = 76547;
        static constexpr uint32 kPrecision = 13843;
        static constexpr uint32 kCalls = 40;
        static constexpr uint32 kDamage = 1000;
        static constexpr float kDistance = 6.0f;
        static constexpr uint32 kEveryMs = 2400;
        static constexpr uint32 kReadMs = 2200;
        static constexpr uint32 kWaitMs = 600;
        static constexpr uint32 kSettleMs = 1000;
        static constexpr uint32 kPositiveStep = 2;
        static constexpr uint32 kOtherClassStep = 3;
        static constexpr uint32 kMageStep = 4;
        static constexpr uint32 kBlastCount = 3;
        static constexpr uint32 kBlasts[kBlastCount] = { 5, 6, 7 };
        static constexpr uint32 kPresenceStep = 8;
        static constexpr uint32 kExplosionStep = 9;
        static constexpr uint32 kMissilesStep = 11;
        static constexpr uint32 kMissilesKeptStep = 13;
        static constexpr uint32 kPresenceAgainStep = 14;
        static constexpr uint32 kInstantStep = 15;
        static constexpr uint32 kPresenceRefusedStep = 17;
        static constexpr uint32 kPresenceLastStep = 19;
        static constexpr uint32 kPowerRefusedStep = 20;
        static constexpr size_t kSteps = 21;
        static constexpr int64 kNone = -1;
        static constexpr float kForcedCrit = 300.0f;

        float m_potencyAmount = 0.0f;   ///< the amount of 57531's modifier before an Arcane Blast step raised it

        static std::string Num(int64 v)
        {
            return std::to_string(v);
        }

        /// A modifier amount with no fraction digits.
        static std::string Amount(float v)
        {
            char buf[32];
            snprintf(buf, sizeof(buf), "%.0f", v);
            return buf;
        }

        /// The effect-0 aura of his 57531, the one holding its crit chance modifier; NULL when he holds none.
        static Aura* PotencyModifier(Player* p)
        {
            SpellAuraHolder* buff = p->Auras().GetSpellAuraHolder(kPotencyBuff);
            return buff ? buff->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
        }

        /// A read ReadOwn kept for step k; kNone when it kept none of that name.
        static int64 Kept(St const& st, uint32 k, char const* name)
        {
            std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
            return i == st.seen[k].reads.end() ? kNone : i->second;
        }

        /// Whether step k is one of the three Arcane Blasts of steps 6-8.
        static bool IsBlastStep(uint32 k)
        {
            for (uint32 n = 0; n < kBlastCount; ++n)
            {
                if (kBlasts[n] == k)
                {
                    return true;
                }
            }
            return false;
        }

        /// How many of `spells` are `spellId`.
        static uint32 Count(std::vector<uint32> const& spells, uint32 spellId)
        {
            return uint32(std::count(spells.begin(), spells.end(), spellId));
        }

        /// Whether his cooldown map holds a key of `spellId`, read from the spell store's keys (a proc's own cooldown is
        /// in the proc store, so this is a note and the first-call read, never the cooldown's judgement).
        static bool HasCooldownKey(Player* p, uint32 spellId)
        {
            auto const& cooldowns = p->Casting().GetSpellCooldownMgr().GetSpellCooldownMap();
            return cooldowns.find(spellId) != cooldowns.end();
        }

        /// kCalls hit procs on him by call, each the one Spell::DoAllEffectOnTarget makes at a hit of `spellId` at
        /// `at`: `procAttacker`, no victim flags, a normal hit of `damage`. Answers the call, from 1, after which he
        /// first held Clearcasting, 0 when he never did, kNone when the spell is not in the store; `keyBefore` is set
        /// when his cooldown map held Clearcasting after a call before that one.
        int64 HitProcsByCall(Player* p, Unit* at, uint32 spellId, uint32 procAttacker, uint32 damage, bool& keyBefore)
        {
            keyBefore = false;
            SpellEntry const* info = sSpellStore.LookupEntry(spellId);
            if (!info)
            {
                return kNone;
            }
            int64 first = 0;
            for (uint32 call = 1; call <= kCalls; ++call)
            {
                p->Auras().ProcDamageAndSpell(at, procAttacker, PROC_FLAG_NONE, PROC_EX_NORMAL_HIT, damage, BASE_ATTACK, info);
                if (!first && p->Auras().HasAura(kClearcasting))
                {
                    first = int64(call);
                }
                else if (!first && HasCooldownKey(p, kClearcasting))
                {
                    keyBefore = true;
                }
            }
            return first;
        }

        /// What a step does right after it acts: the selection at step 1; the calls of steps 3-5 and their reads; the
        /// Arcane Blast's own cost and the critical strike chance his modifiers add to Arcane Blast at an Arcane Blast
        /// step, then 57531's raised.
        void Act(St& st, uint32 k, Player* p, Creature* target)
        {
            std::map<std::string, int64>& reads = st.seen[k].reads;
            if (k == 0)
            {
                p->SetSelectionGuid(target->GetObjectGuid());
                m_rec.Note("he selects the first Camel, as a client does before it casts at it");
            }
            else if (k == kPositiveStep)
            {
                bool keyBefore = false;
                std::string text;
                for (uint32 spell : { kMageArmor, kArcaneBrilliance })
                {
                    const int64 first = HitProcsByCall(p, p, spell, PROC_FLAG_SUCCESSFUL_POSITIVE_SPELL, 0, keyBefore);
                    text += (text.empty() ? "" : "; ") + U(spell) + ": first " + Num(first);
                }
                reads["key"] = HasCooldownKey(p, kClearcasting) ? 1 : 0;
                m_rec.Note(U(kCalls) + " helpful-spell hit procs at himself by call, no damage, of each: " + text + "; " +
                           U(kClearcasting) + " " + HolderOf(p, kClearcasting) + "; his cooldown keys [" + CooldownKeys(p) + "]");
            }
            else if (k == kOtherClassStep)
            {
                bool keyBefore = false;
                const int64 first = HitProcsByCall(p, target, kLightningBolt, PROC_FLAG_SUCCESSFUL_NEGATIVE_SPELL_HIT, kDamage, keyBefore);
                reads["first"] = first;
                reads["key"] = HasCooldownKey(p, kClearcasting) ? 1 : 0;
                m_rec.Note(U(kCalls) + " harmful-spell hit procs of " + U(kLightningBolt) + " at the Camel by call, " + U(kDamage) +
                           " damage each: first " + U(kClearcasting) + " after call " + Num(first) + "; his cooldown keys [" +
                           CooldownKeys(p) + "]");
                p->Auras().RemoveAurasDueToSpell(kClearcasting);
                p->Casting().RemoveSpellCooldown(kClearcasting, false);
                m_rec.Note(U(kClearcasting) + " and its cooldown taken off him: " + HolderOf(p, kClearcasting) + "; keys [" + CooldownKeys(p) + "]");
            }
            else if (k == kMageStep)
            {
                bool keyBefore = false;
                const int64 first = HitProcsByCall(p, target, kArcaneBlast, PROC_FLAG_SUCCESSFUL_NEGATIVE_SPELL_HIT, kDamage, keyBefore);
                reads["first"] = first;
                reads["keyBefore"] = keyBefore ? 1 : 0;
                m_rec.Note(U(kCalls) + " harmful-spell hit procs of " + U(kArcaneBlast) + " at the Camel by call, " + U(kDamage) +
                           " damage each: first " + U(kClearcasting) + " after call " + Num(first) + "; a cooldown of it before that " +
                           (keyBefore ? "yes" : "no") + "; " + U(kClearcasting) + " " + HolderOf(p, kClearcasting) + ", " +
                           U(kPotencyBuff) + " " + HolderOf(p, kPotencyBuff));
                // the proc's cooldown is judged by what it does: with 12536 taken off him, kCalls more procs at the same
                // instant must not bring it back
                p->Auras().RemoveAurasDueToSpell(kClearcasting);
                bool againKey = false;
                const int64 again = HitProcsByCall(p, target, kArcaneBlast, PROC_FLAG_SUCCESSFUL_NEGATIVE_SPELL_HIT, kDamage, againKey);
                reads["held"] = again == 0 ? 1 : 0;
                m_rec.Note("12536 taken off him by call, " + U(kCalls) + " more procs at the same instant: it came back after call " + Num(again) +
                           " (0 for never); " + U(kClearcasting) + " " + HolderOf(p, kClearcasting));
                const bool held = p->Auras().HasAura(kConcentration);
                p->Auras().RemoveAurasDueToSpell(kConcentration);
                p->Casting().RemoveSpellCooldown(kClearcasting, false);
                m_rec.Note("his " + U(kConcentration) + (held ? " taken off" : " was not on him") + "; the cooldown of " +
                           U(kClearcasting) + " taken off: keys [" + CooldownKeys(p) + "]");
                // Clearcasting put back as the first proc left it, the aura alone and no cast, so that step 5's SPELL_GO
                // count stays the proc's: the next Arcane Blast spends it, as `free` judges
                PutAura(p, kClearcasting);
                m_rec.Note(U(kClearcasting) + " put back on him by call: " + HolderOf(p, kClearcasting));
            }
            else if (IsBlastStep(k))
            {
                Spell const* cast = p->Casting().GetCurrentSpell(CURRENT_GENERIC_SPELL);
                reads["cost"] = cast && cast->m_spellInfo->ID == kArcaneBlast ? int64(cast->GetPowerCost()) : kNone;
                m_rec.Note("the Arcane Blast's own cost right after it starts: " + Num(reads["cost"]));
                float added = 0.0f;
                if (SpellModMgr* mods = p->GetSpellMods())
                {
                    mods->ApplySpellMod(kArcaneBlast, SPELLMOD_CRITICAL_CHANCE, added);
                }
                reads["mod"] = int64(added + 0.5f);
                char buf[96];
                snprintf(buf, sizeof(buf), "critical strike chance his modifiers add to %u: %.2f", kArcaneBlast, added);
                m_rec.Note(buf);
                if (Aura* potency = PotencyModifier(p))
                {
                    m_potencyAmount = potency->ModifierValue();
                    potency->SetModifierValue(kForcedCrit);
                    m_rec.Note(U(kPotencyBuff) + "'s crit chance raised by call from " + Amount(m_potencyAmount) + " to " +
                               Amount(potency->ModifierValue()));
                }
            }
        }

        /// The SMSG_AURA_UPDATE packets sent to him in step k's windows that put 57531 on him at its two charges, one
        /// for each cast of the buff (a triggered spell with no visual, which sends no SMSG_SPELL_GO).
        uint32 PotencyGains(uint32 k) const
        {
            Trace::Roles const& roles = m_rec.Roles();
            uint32 gains = 0;
            for (std::string const& window : StepWindows(k))
            {
                for (Recorder::Seen const* seen : m_rec.SeenIn(window, SMSG_AURA_UPDATE))
                {
                    std::string text;
                    uint32 slot = 0, spell = 0, flags = 0, level = 0, stack = 0;
                    if (!seen->payload.empty() &&
                        Trace::DecodeAuraUpdate(&seen->payload[0], seen->payload.size(), roles, text) &&
                        sscanf(text.c_str(), "target=self slot=%u spell=%u flags=0x%x level=%u stack=%u", &slot,
                               &spell, &flags, &level, &stack) == 5 &&
                        spell == kPotencyBuff && stack == kPotencyCharges)
                    {
                        ++gains;
                    }
                }
            }
            return gains;
        }

        /// Whether 57531 stood on him when step k's Arcane Blast damage log came, as the client saw it: following his
        /// SMSG_AURA_UPDATE packets from the record's start, the slot 57531 was last put in; `cast` when the packet that
        /// clears that slot came in the step's windows before his first damage log of Arcane Blast there (or with no
        /// such log), `hit` when after it, `kept` when no such packet came in the step's windows.
        std::string BuffClearOrder(uint32 k) const
        {
            Trace::Roles const& roles = m_rec.Roles();
            const std::vector<std::string> windows = StepWindows(k);
            const std::string hit = "hit self.hit." + U(kArcaneBlast) + "=";
            int32 slot = -1;
            bool hitSeen = false;
            for (Recorder::Seen const& seen : m_rec.Packets())
            {
                if (seen.payload.empty())
                {
                    continue;
                }
                const bool inStep = std::find(windows.begin(), windows.end(), seen.window) != windows.end();
                if (seen.opcode == SMSG_AURA_UPDATE)
                {
                    std::string text;
                    uint32 updateSlot = 0, spell = 0;
                    if (!Trace::DecodeAuraUpdate(&seen.payload[0], seen.payload.size(), roles, text) ||
                        sscanf(text.c_str(), "target=self slot=%u spell=%u", &updateSlot, &spell) != 2)
                    {
                        continue;
                    }
                    if (spell == kPotencyBuff)
                    {
                        slot = int32(updateSlot);
                    }
                    else if (spell == 0 && int32(updateSlot) == slot)
                    {
                        slot = -1;
                        if (inStep)
                        {
                            return hitSeen ? "hit" : "cast";
                        }
                    }
                }
                else if (inStep && seen.opcode == SMSG_SPELLNONMELEEDAMAGELOG && !hitSeen)
                {
                    std::vector<std::string> fields = Trace::CombatLogFields(SMSG_SPELLNONMELEEDAMAGELOG, &seen.payload[0], seen.payload.size(), roles);
                    hitSeen = fields.size() == 1 && fields[0].compare(0, hit.size(), hit) == 0;
                }
            }
            return "kept";
        }
    };

    /**
     * S1028 `mage-fire-clearcasting`: Clearcasting (12536) is used up only by a spell it makes cheaper, a mage spell of
     * its class mask with a mana cost. A Fire mage staged as 1027 stages him, without Pyroblast!. Before each act but
     * the first and the Blizzard's, Clearcasting is cast at himself, so he holds its one charge. Steps, kActMs apart
     * unless named, every cast by call and triggered unless named:
     *  1. a wait of kAuraEveryMs: Precision (13843) and the crit aura at -100 cast at him, before any Clearcasting;
     *  2. a wait: Blood Fury (33702, an orc mage's racial, a spell with no class options) cast at himself;
     *  3. a wait: the free Flamestrike (88148, no mana cost) cast at the Camel's point, as Blast Wave casts it;
     *  4. a wait of kChannelMs: Blizzard (10) cast at the Camel's point, then Clearcasting: a Blizzard cast by call
     *     runs no channel, and its damage (42208, no mana cost) comes every second from the aura it puts on him;
     *  5. a wait: Clearcasting read, then cast again;
     *  6. Fireball (133) through the handler's calls, which costs mana; it must not crit.
     * Steps 2, 3 and 5 read Clearcasting on him right after the act (step 5 before it casts Clearcasting again), step 6
     * at its read.
     *
     * `clearcasting`: `racial=<kept or gone>,flamestrike=<kept or gone>/<its hits on the Camel in step 3's
     * windows>,blizzard=<kept or gone>/<42208's hits in steps 4 and 5>,fireball=<kept or gone>`. OK when Clearcasting
     * is kept through Blood Fury, the free Flamestrike and Blizzard's damage, each of the two hit the Camel, and
     * the Fireball, whose spell go came, used it up.
     */
    class MageFireClearcasting : public MageFireProofScenario
    {
    public:
        MageFireClearcasting() : MageFireProofScenario("mage-fire-clearcasting", 1028, "clearcasting") {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override
        {
            return { { 10531, 2 }, { 10523, 1 }, { 10529, 2 } };
        }
        uint32 Watched() const override { return kClearcasting; }

        std::vector<Step> Steps() const override
        {
            return { Wait(kAuraEveryMs), Wait(kActMs), Wait(kActMs), Wait(kChannelMs), Wait(kActMs),
                     Cast(kFireball, false) };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return ProofPrints({
                // 133: 26 fields, fnv 81dba6e7
                { 133, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 13 }, { "eff0.EffectBonusCoefficient", 1067332927 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 9 }, { "eff0.EffectRealPointsPerLevel", 1058642330 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 84254: 26 fields, fnv 68c83b92
                { 84254, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 70 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 9 }, { "eff0.EffectSpellClassMask.Flags", 26389977761973 }, { "eff0.EffectSpellClassMask.Flags2", 192 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 11080: 49 fields, fnv ce553bfe
                { 11080, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 5 }, { "eff1.EffectSpellClassMask.Flags", 2 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 12846: 26 fields, fnv 378f106d
                { 12846, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 12654: 49 fields, fnv ac3e5e56
                { 12654, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 12536: 26 fields, fnv 1683686a
                { 12536, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -1000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 721555055317751 }, { "eff0.EffectSpellClassMask.Flags2", 2048 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 33702: 49 fields, fnv 7b0ec03a
                { 33702, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 135 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 13 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.EffectRealPointsPerLevel", 1073741824 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 88148: 49 fields, fnv d69ff162
                { 88148, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 51 }, { "eff0.EffectBonusCoefficient", 1041596678 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 17 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.EffectRealPointsPerLevel", 1058642330 }, { "eff0.ImplicitTarget_0", 16 }, { "eff1.present", 1 }, { "eff1.Effect", 27 }, { "eff1.EffectAura", 3 }, { "eff1.EffectAuraPeriod", 2000 }, { "eff1.EffectBasePoints", 12 }, { "eff1.EffectBonusCoefficient", 1031396131 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 14 }, { "eff1.ImplicitTarget_0", 28 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 10: 49 fields, fnv 5c992065
                { 10, { { "eff0.present", 1 }, { "eff0.Effect", 27 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectBonusCoefficient", 1039382086 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.EffectRealPointsPerLevel", 1036831949 }, { "eff0.ImplicitTarget_0", 28 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 23 }, { "eff1.EffectAuraPeriod", 1000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 42208 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 42208: 26 fields, fnv 6c68b897
                { 42208, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 36 }, { "eff0.EffectBonusCoefficient", 1042670420 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.EffectRadiusIndex_1", 14 }, { "eff0.EffectRealPointsPerLevel", 1036831949 }, { "eff0.ImplicitTarget_0", 76 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
        }

        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
        {
            if (atRead)
            {
                return;
            }
            Seen& seen = st.seen[k];
            if (k == kPrecisionStep)
            {
                p->CastSpell(p, kPrecision, true);
                int32 points = NonCritAuraPoints();
                p->CastCustomSpell(p, kCritAura, &points, NULL, NULL, true);
                m_rec.Note("Precision and the crit aura at " + std::to_string(points) + " cast at him");
            }
            else if (k == kRacialStep)
            {
                PutClearcasting(p);
                p->CastSpell(p, kBloodFury, true);
                seen.reads["clearcasting"] = Holds(p);
                m_rec.Note("Blood Fury cast at him; 12536 on him right after: " + HolderOf(p, kClearcasting));
            }
            else if (k == kFlamestrikeStep)
            {
                PutClearcasting(p);
                p->CastSpell(target->Where().X(), target->Where().Y(), target->Where().Z(), kFreeFlamestrike, true);
                seen.reads["clearcasting"] = Holds(p);
                m_rec.Note("the free Flamestrike cast at the Camel's point; 12536 on him right after: " +
                           HolderOf(p, kClearcasting));
            }
            else if (k == kBlizzardStep)
            {
                p->CastSpell(target->Where().X(), target->Where().Y(), target->Where().Z(), kBlizzard, true);
                const bool channel = p->Casting().GetCurrentSpell(CURRENT_CHANNELED_SPELL) != NULL;
                PutClearcasting(p);
                m_rec.Note(std::string("Blizzard cast at the Camel's point, his channel ") + (channel ? "on" : "off") +
                           "; then 12536 cast at him: " + HolderOf(p, kClearcasting));
            }
            else if (k == kBlizzardReadStep)
            {
                seen.reads["clearcasting"] = Holds(p);
                m_rec.Note("12536 on him after Blizzard's damage: " + HolderOf(p, kClearcasting));
                PutClearcasting(p);
            }
        }

        std::string Own(St const& st) const override
        {
            const int64 racial = Kept(st, kRacialStep, "clearcasting");
            const int64 flamestrike = Kept(st, kFlamestrikeStep, "clearcasting");
            const int64 blizzard = Kept(st, kBlizzardReadStep, "clearcasting");
            const uint32 flamestrikeHits = HitsOf(kFreeFlamestrike, kFlamestrikeStep, kFlamestrikeStep);
            const uint32 blizzardHits = HitsOf(kBlizzardDamage, kBlizzardStep, kBlizzardReadStep);
            Seen const& cast = st.seen[kFireballStep];
            const bool fireballRead = cast.read && !cast.holder.empty();
            const bool fireballKept = fireballRead && cast.holder != "none";

            const std::string value = "racial=" + KeptText(racial) + ",flamestrike=" + KeptText(flamestrike) + "/" +
                                      U(flamestrikeHits) + ",blizzard=" + KeptText(blizzard) + "/" + U(blizzardHits) +
                                      ",fireball=" + (!fireballRead ? "unread" : fireballKept ? "kept" : "gone");
            char buf[320];
            snprintf(buf, sizeof(buf),
                     "12536 on him right after Blood Fury: %s, the free Flamestrike: %s (its hits %u), Blizzard's "
                     "damage: %s (42208 hits %u); at the Fireball's read: %s, its spell go %s",
                     KeptText(racial).c_str(), KeptText(flamestrike).c_str(), flamestrikeHits,
                     KeptText(blizzard).c_str(), blizzardHits, cast.holder.empty() ? "unread" : cast.holder.c_str(),
                     cast.goSeen ? "seen" : "not seen");
            const bool ok = racial == 1 && flamestrike == 1 && blizzard == 1 && flamestrikeHits >= 1 &&
                            blizzardHits >= 1 && fireballRead && !fireballKept && cast.goSeen;
            return ok ? value + "(OK: " + buf + ")" : "BUG(" + value + ": " + buf + ")";
        }

    private:
        static constexpr uint32 kFireball = 133;
        static constexpr uint32 kClearcasting = 12536;
        static constexpr uint32 kBloodFury = 33702;
        static constexpr uint32 kFreeFlamestrike = 88148;
        static constexpr uint32 kBlizzard = 10;
        static constexpr uint32 kBlizzardDamage = 42208;
        static constexpr uint32 kAuraEveryMs = 500;
        static constexpr uint32 kActMs = 1000;
        static constexpr uint32 kChannelMs = 2600;
        static constexpr uint32 kPrecisionStep = 0;
        static constexpr uint32 kRacialStep = 1;
        static constexpr uint32 kFlamestrikeStep = 2;
        static constexpr uint32 kBlizzardStep = 3;
        static constexpr uint32 kBlizzardReadStep = 4;
        static constexpr uint32 kFireballStep = 5;

        /// Clearcasting cast at him, triggered: one charge.
        static void PutClearcasting(Player* p)
        {
            p->CastSpell(p, kClearcasting, true);
        }

        /// 1 when he holds Clearcasting, 0 when not.
        static int64 Holds(Player* p)
        {
            return p->Auras().GetSpellAuraHolder(kClearcasting) ? 1 : 0;
        }

        /// "kept" for 1, "gone" for 0, "unread" otherwise.
        static std::string KeptText(int64 held)
        {
            return held == 1 ? "kept" : held == 0 ? "gone" : "unread";
        }

        /// The damage logs of `spell` on the Camel from him in the windows of steps `from` to `to` (0-based).
        uint32 HitsOf(uint32 spell, uint32 from, uint32 to) const
        {
            Trace::Roles const& roles = m_rec.Roles();
            uint32 hits = 0;
            for (uint32 k = from; k <= to; ++k)
            {
                const std::vector<std::string> windows = StepWindows(k);
                for (size_t w = 0; w < windows.size(); ++w)
                {
                    std::vector<Recorder::Seen const*> logs = m_rec.SeenIn(windows[w], SMSG_SPELLNONMELEEDAMAGELOG);
                    for (size_t i = 0; i < logs.size(); ++i)
                    {
                        if (logs[i]->payload.empty())
                        {
                            continue;
                        }
                        std::vector<std::string> fields = Trace::CombatLogFields(SMSG_SPELLNONMELEEDAMAGELOG,
                                                                                 &logs[i]->payload[0],
                                                                                 logs[i]->payload.size(), roles);
                        uint32 logged = 0, amount = 0, crit = 0, absorbed = 0, resisted = 0;
                        if (fields.size() == 1 &&
                            sscanf(fields[0].c_str(), "hit self.hit.%u=%u/%u/%u/%u", &logged, &amount, &crit,
                                   &absorbed, &resisted) == 5 &&
                            logged == spell)
                        {
                            ++hits;
                        }
                    }
                }
            }
            return hits;
        }
    };

    void RegisterMageClearcastingScenarios(Runner& r)
    {
        r.Register(new MageArcaneClearcasting());
        r.Register(new MageFireClearcasting());
    }
}
