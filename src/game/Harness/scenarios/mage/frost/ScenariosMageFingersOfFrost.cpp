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
 * @file ScenariosMageFingersOfFrost.cpp
 * @brief Scenarios mirroring `spells/classes/mage/frost/FingersOfFrost.cpp`: MageFrostProcRows (993), MageFrostFingers
 * (994), MageFrostFingersOnHit (1116), MageFrostFingersEdges (1474).
 */

namespace Harness
{
    using namespace MageScenarios;

    /**
     * S993 `mage-frost-proc-rows`: the spell_proc_event rows of Fingers of Frost (44543), Brain Freeze (44546) and
     * Enduring Winter (44561) at work for a staged Frost mage (Early Frost 2, Piercing Ice 3, Ice Floes 3 and Improved
     * Cone of Cold 2, then Fingers of Frost 3, Ice Shards 2, Brain Freeze 3 and Enduring Winter 3; Glyph of Ice Block),
     * with Fingers of Frost's refusals. Steps: twenty Frostbolts (116); five Fire Blasts (2136), the cooldown taken off
     * before each; a wait at whose act the scenario makes kCalls hit procs on him by call, the event Fingers of Frost's
     * row takes, as a hit that lands makes one (UnitAuras::ProcDamageAndSpell with the harmful-spell flag and
     * PROC_EX_NORMAL_HIT), each with Fingers of Frost (44544) taken off him first, for Blizzard's Chilled (12484),
     * Frost Armor's Chilled (7321), Frostfire Bolt (44614), and Frostfire Bolt again with Glyph of Frostfire (61205)
     * cast on him, triggered, as a staged glyph is; then Frost Nova (122) and Ice Block (45438), whose glyph is to take
     * Frost Nova's cooldown off.
     *
     * `procRows`: `bolts=<44544 casts in the Frostbolts' windows>,blasts=<in the Fire Blasts'>,brainFreeze=<57761 casts
     * in the Frostbolts' windows>,replenishment=<57669 casts in the Frostbolts' windows>,chill=,frostArmor=,bolt=,
     * glyphedBolt=<the by-call procs that left him holding 44544, of kCalls each>,novaReset=<1 when Frost Nova was off
     * cooldown at Ice Block's read>`; OK when the Frostbolts, Blizzard's Chilled and the Frostfire Bolt, bare and
     * glyphed, gave charges, the Fire Blasts and Frost Armor's Chilled none, and Enduring Winter gave Replenishment.
     * `novaReset` is recorded, not judged.
     */
    class MageFrostProcRows : public MageProcScenario
    {
    public:
        MageFrostProcRows() : MageProcScenario("mage-frost-proc-rows", 993, "procRows") {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override
        {
            return { { 9862, 1 }, { 11157, 2 }, { 9846, 2 }, { 11325, 1 }, { 9876, 2 }, { 9860, 1 }, { 9890, 2 },
                     { 9894, 2 } };
        }
        std::vector<uint32> Spells() const override { return { kFrostbolt, kFireBlast, kFrostNova, kIceBlock }; }
        std::vector<uint32> Glyphs() const override { return { kGlyphOfIceBlockSlot }; }
        uint32 Watched() const override { return kFingersOfFrost; }
        int32 NonCritAuraPoints() const override { return -100; }
        uint32 CastEveryMs() const override { return 3000; }
        uint32 CastReadMs() const override { return 2700; }

        std::vector<Step> Steps() const override
        {
            std::vector<Step> steps;
            for (uint32 i = 0; i < kBolts; ++i)
            {
                steps.push_back(Cast(kFrostbolt, false));
            }
            for (uint32 i = 0; i < kBlasts; ++i)
            {
                Step blast = Cast(kFireBlast, false);
                blast.clearCooldown = true;
                steps.push_back(blast);
            }
            steps.push_back(Wait(300));
            steps.push_back(Cast(kFrostNova, false));
            steps.push_back(AuraCast(kIceBlock, 3000));
            return steps;
        }

        std::vector<SpellPrint> Prints() const override
        {
            return {
                // 116: 72 fields, fnv e7ba11a7
                { 116, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 17 }, { "eff1.EffectBonusCoefficient", 1064396915 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 3 }, { "eff1.EffectRealPointsPerLevel", 1056964608 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 118 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                // 2136: 26 fields, fnv 30ec504c
                { 2136, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 23 }, { "eff0.EffectBonusCoefficient", 1054582243 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 9 }, { "eff0.EffectRealPointsPerLevel", 1058642330 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 122: 49 fields, fnv 2ec0d9e1
                { 122, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 18 }, { "eff0.EffectBonusCoefficient", 1044750795 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.EffectRadiusIndex_1", 32 }, { "eff0.EffectRealPointsPerLevel", 1056964608 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 26 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 7 }, { "eff1.EffectRadiusIndex_1", 32 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 45438: 72 fields, fnv b987a018
                { 45438, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 39 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 39 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 126 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 41425: 26 fields, fnv ba87eed9
                { 41425, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 56372: 26 fields, fnv d884c4b5
                { 56372, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 32 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 83074: 26 fields, fnv ab3597ca
                { 83074, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 44544 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 44544: 26 fields, fnv 65bc81c5
                { 44544, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 262 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.EffectSpellClassMask.Flags", 4503599627370496 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 44549: 26 fields, fnv 1f60c47d
                { 44549, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 23 }, { "eff0.EffectSpellClassMask.Flags", 2199023255616 }, { "eff0.EffectTriggerSpell", 57761 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 57761: 49 fields, fnv 704e7b99
                { 57761, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -1000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 17592186044417 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", -100000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 10 }, { "eff1.EffectSpellClassMask.Flags", 17592186044417 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 86508: 72 fields, fnv afbb619a
                { 86508, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 72 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 84 }, { "eff0.EffectMiscValue_1", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 42 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 8 }, { "eff1.EffectSpellClassMask.Flags", 4398046511104 }, { "eff1.EffectTriggerSpell", 57669 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
                // 57669: 26 fields, fnv b2f8c526
                { 57669, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 24 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 12487: 49 fields, fnv 1f5c0d29
                { 12487, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 112 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 988 }, { "eff0.EffectSpellClassMask.Flags", 128 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 5 }, { "eff1.EffectSpellClassMask.Flags", 131072 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 12484: 49 fields, fnv d6a49feb
                { 12484, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 118 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                // 7321: 72 fields, fnv 80d7371c
                { 7321, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 342 }, { "eff1.EffectBasePoints", -20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 8 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 118 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                // 44614: 72 fields, fnv 0aade896
                { 44614, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 628 }, { "eff1.EffectBonusCoefficient", 1064967340 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 103 }, { "eff1.EffectRealPointsPerLevel", 1081711002 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 3 }, { "eff2.EffectAuraPeriod", 3000 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectBonusCoefficient", 1005596799 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                // 61205: 72 fields, fnv a41173db
                { 61205, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 17592186044416 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 3000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectSpellClassMask.Flags", 17592186044416 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 4 }, { "eff2.EffectBasePoints", 3 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 76613: 49 fields, fnv a5f94991
                { 76613, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1075838976 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 911 }, { "eff0.EffectSpellClassMask.Flags", 4943714068337271 }, { "eff0.EffectSpellClassMask.Flags2", 32 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 250 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 79684: 26 fields, fnv 8068d7f8
                { 79684, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 79683 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 79683: 26 fields, fnv 0d0f7f9c
                { 79683, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 71761: 26 fields, fnv 6b2bec1a
                { 71761, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 71757 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 71757: 26 fields, fnv 73f2d232
                { 71757, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1468 }, { "eff0.EffectBonusCoefficient", 1073985094 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 273 }, { "eff0.EffectRealPointsPerLevel", 1110704128 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 83050: 49 fields, fnv 59d245f9
                { 83050, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -600 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 32 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -600 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 21 }, { "eff1.EffectSpellClassMask.Flags", 32 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 12953: 26 fields, fnv 5ddaf0d2
                { 12953, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 17592186175520 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 55094: 26 fields, fnv 74d9d345
                { 55094, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -20 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 70939974828608 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 12489: 26 fields, fnv 24d98121
                { 12489, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 512 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
        }

        /// The wait's act: kCalls hit procs of each source by call, with the grants kept. Ice Block's read: whether
        /// Frost Nova is off cooldown.
        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
        {
            Seen& seen = st.seen[k];
            if (!atRead && st.steps[k].wait)
            {
                seen.reads["chill"] = GrantsByCall(p, target, kBlizzardChill);
                seen.reads["frostArmor"] = GrantsByCall(p, target, kFrostArmorChill);
                seen.reads["bolt"] = GrantsByCall(p, target, kFrostfireBolt);
                p->CastSpell(p, kGlyphOfFrostfire, true);
                m_rec.Note(std::string("Glyph of Frostfire on him: ") + (p->Auras().HasAura(kGlyphOfFrostfire) ? "yes" : "no"));
                seen.reads["glyphedBolt"] = GrantsByCall(p, target, kFrostfireBolt);
                p->Auras().RemoveAurasDueToSpell(kGlyphOfFrostfire);
                m_rec.Note("hit procs by call, " + U(kCalls) + " each: Blizzard's Chilled " +
                           U(uint64(seen.reads["chill"])) + ", Frost Armor's Chilled " +
                           U(uint64(seen.reads["frostArmor"])) + ", Frostfire Bolt " + U(uint64(seen.reads["bolt"])) +
                           ", with Glyph of Frostfire's aura " + U(uint64(seen.reads["glyphedBolt"])));
            }
            else if (atRead && st.steps[k].spell == kIceBlock)
            {
                seen.reads["novaReset"] = p->HasSpellCooldown(kFrostNova) ? 0 : 1;
                m_rec.Note(std::string("Frost Nova ") + (seen.reads["novaReset"] ? "off cooldown" : "on cooldown"));
            }
        }

        std::string Own(St const& st) const override
        {
            uint32 bolts = 0, blasts = 0, brainFreeze = 0, replenishment = 0;
            int64 chill = kNone, frostArmor = kNone, bolt = kNone, glyphedBolt = kNone, novaReset = kNone;
            for (uint32 k = 0; k < st.steps.size(); ++k)
            {
                Seen const& seen = st.seen[k];
                const uint32 fingers = Count(seen.triggered, kFingersOfFrost);
                if (st.steps[k].spell == kFrostbolt)
                {
                    bolts += fingers;
                    brainFreeze += Count(seen.triggered, kBrainFreeze);
                    replenishment += Count(seen.triggered, kReplenishment);
                }
                else if (st.steps[k].spell == kFireBlast)
                {
                    blasts += fingers;
                }
                chill = std::max(chill, Kept(st, k, "chill"));
                frostArmor = std::max(frostArmor, Kept(st, k, "frostArmor"));
                bolt = std::max(bolt, Kept(st, k, "bolt"));
                glyphedBolt = std::max(glyphedBolt, Kept(st, k, "glyphedBolt"));
                novaReset = std::max(novaReset, Kept(st, k, "novaReset"));
            }
            auto shown = [](int64 v) { return v == kNone ? std::string("none") : std::to_string(v); };
            const std::string value = "bolts=" + U(bolts) + ",blasts=" + U(blasts) + ",brainFreeze=" + U(brainFreeze) +
                                      ",replenishment=" + U(replenishment) + ",chill=" + shown(chill) +
                                      ",frostArmor=" + shown(frostArmor) + ",bolt=" + shown(bolt) +
                                      ",glyphedBolt=" + shown(glyphedBolt) + ",novaReset=" + shown(novaReset);
            const bool ok = bolts >= 1 && blasts == 0 && replenishment >= 1 && chill >= 1 && frostArmor == 0 &&
                            bolt >= 1 && glyphedBolt >= 1;
            const std::string detail = "Fingers of Frost from " + U(kBolts) + " Frostbolts and none from " +
                                       U(kBlasts) + " Fire Blasts; Replenishment from Enduring Winter; by call, "
                                       "charges from Blizzard's Chilled and a Frostfire Bolt, bare and glyphed, and "
                                       "none from Frost Armor's Chilled)";
            return ok ? value + "(OK: " + detail : "BUG(" + value + ": " + detail;
        }

    private:
        static constexpr uint32 kFrostbolt = 116;
        static constexpr uint32 kFireBlast = 2136;
        static constexpr uint32 kFrostNova = 122;
        static constexpr uint32 kIceBlock = 45438;
        static constexpr uint32 kGlyphOfIceBlockSlot = 321;
        static constexpr uint32 kFingersOfFrost = 44544;
        static constexpr uint32 kBrainFreeze = 57761;
        static constexpr uint32 kReplenishment = 57669;
        static constexpr uint32 kBlizzardChill = 12484;
        static constexpr uint32 kFrostArmorChill = 7321;
        static constexpr uint32 kFrostfireBolt = 44614;
        static constexpr uint32 kGlyphOfFrostfire = 61205;
        static constexpr uint32 kBolts = 20;
        static constexpr uint32 kBlasts = 5;
        static constexpr uint32 kCalls = 40;
        static constexpr int64 kNone = -1;

        /// A read kept by ReadOwn for step k, kNone when the step kept none of that name.
        static int64 Kept(St const& st, uint32 k, char const* name)
        {
            if (k >= st.seen.size())
            {
                return kNone;
            }
            std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
            return i == st.seen[k].reads.end() ? kNone : i->second;
        }

        /// Of kCalls hit procs of `spellId` on him by call, each made with Fingers of Frost taken off him first, the
        /// ones that left him holding it; it is taken off at the end.
        int64 GrantsByCall(Player* p, Creature* target, uint32 spellId)
        {
            SpellEntry const* info = sSpellStore.LookupEntry(spellId);
            if (!info)
            {
                return kNone;
            }
            int64 grants = 0;
            for (uint32 call = 0; call < kCalls; ++call)
            {
                p->Auras().RemoveAurasDueToSpell(kFingersOfFrost);
                p->Auras().ProcDamageAndSpell(target, PROC_FLAG_SUCCESSFUL_NEGATIVE_SPELL_HIT, PROC_FLAG_NONE,
                                      PROC_EX_NORMAL_HIT, 0, BASE_ATTACK, info);
                grants += p->Auras().HasAura(kFingersOfFrost) ? 1 : 0;
            }
            p->Auras().RemoveAurasDueToSpell(kFingersOfFrost);
            return grants;
        }

        /// How many of `spells` are `spellId`.
        static uint32 Count(std::vector<uint32> const& spells, uint32 spellId)
        {
            return uint32(std::count(spells.begin(), spells.end(), spellId));
        }
    };

    /**
     * S994 `mage-frost-fingers`: Fingers of Frost's charges (44544, two stacks at most) and the spells that use them,
     * for a staged Frost mage with Piercing Ice 3 and Shatter 2, so no talent of his gives a charge: each charge is a
     * wait at whose act he casts 44544 at himself, triggered, and Brain Freeze's buff (57761) is cast the same way. Ice
     * Lance (30455) and Frostfire Bolt (44614) travel kDistance yards to the Camel at 38 and 28 yards a second (0.66
     * and 0.89 s); Deep Freeze (44572), learned as a spell, lands as it is cast. He holds kSpellPower spell power, so
     * an Ice Lance's own spread is small beside it, and the crit aura at -100, so no cast crits; each cast's read sets
     * the Camel's health back to its maximum. Steps: two charges and three Ice Lances; a charge and Deep Freeze at the
     * unfrozen Camel; Ice Lance at the Camel Deep Freeze froze; a charge and Ice Lance at the frozen Camel; a wait for
     * the stun to end; a charge and an Ice Lance at whose act he casts a copy of it at the Camel, triggered, while the
     * first flies, as a Dragonwrath copy is cast; a charge, with Wily Wits (75533, 100 less chance for a spell to hit
     * its holder) put on the Camel after it as PutReadyAura puts it, an Ice Lance that misses (the aura taken off at
     * its read) and one that lands; a charge, a Frostfire Bolt cast in full and a wait for it to land; Brain Freeze's
     * buff and a Frostfire Bolt it makes instant; the buff again, with Glyph of Frostfire (61205) cast on him after it,
     * triggered, as a staged glyph is, and the earlier bolts' holder taken off the Camel, and a second instant bolt,
     * whose new holder keeps the periodic damage the glyph keeps, at whose act, after its launch and before it lands,
     * he casts a charge at himself; Brain Freeze's buff a third time, at whose act the scenario rolls
     * UnitCombat::IsSpellCrit for Frostfire Bolt at the unfrozen Camel kRolls times as a hit and kRolls times as a
     * periodic tick (DOT), with the crit aura at kRollCritPoints for the rolls, while he holds Fingers of Frost and
     * Brain Freeze's buff.
     *
     * `fingers`: `lance=<each Ice Lance's damage over the third one's, in hundredths, or miss; the two of the copy's
     * step, the larger first>,stacks=<the stack of 44544 at the read of each step that may use a charge, and at the
     * last wait's>,deepFreeze=<1 when Deep Freeze went and the Camel was frozen right after>,brainFreezeLeft=<1 when
     * Brain Freeze's buff was still on him right after the first instant bolt's act>,sheet=<his crit chance for the
     * bolt's first school at the rolls>,hit=,tick=<the share of each kind of roll that crit>`, the last three in
     * hundredths of a percent. OK at `lance=250,250,100,200,250,250,100,miss,100`, each within kTolerance, with two
     * hits in the copy's step, `stacks=1,0,0,0,0,0,0,0,0,1,0,1,1`, `deepFreeze=1`, `tick` within kRollTolerance of
     * `sheet` and `hit` of three times it: a charge adds a quarter to the double damage at an unfrozen and at a frozen
     * Camel and is taken as the spell is cast, so a miss takes it and the copy cast while the first Ice Lance flies
     * finds none; a Frostfire Bolt takes one only when Brain Freeze made it instant, and a charge he gets after its
     * launch stays, the glyphed bolt's periodic damage put on the Camel after it too; under the two buffs the bolt's
     * hit takes Shatter's factor and its tick does not. `brainFreezeLeft` is recorded, not judged.
     */
    class MageFrostFingers : public MageProcScenario
    {
    public:
        MageFrostFingers() : MageProcScenario("mage-frost-fingers", 994, "fingers") {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override { return { { 11157, 2 }, { 11158, 1 } }; }
        std::vector<uint32> Spells() const override { return { kIceLance, kDeepFreeze, kFrostfireBolt }; }
        int32 SpellPower() const override { return kSpellPower; }
        int32 NonCritAuraPoints() const override { return -100; }
        float TargetDistance() const override { return kDistance; }
        uint32 CastEveryMs() const override { return 1600; }
        uint32 CastReadMs() const override { return 1200; }
        uint32 Watched() const override { return kFingersOfFrost; }
        bool NotesBeforeStep() const override { return true; }

        std::vector<Step> Steps() const override
        {
            Step charge = Wait(300);
            charge.spell = kFingersOfFrost;
            Step brainFreeze = Wait(300);
            brainFreeze.spell = kBrainFreeze;
            Step const lance = Cast(kIceLance, false);
            Step missed = lance;
            missed.refusal = true;
            return { charge, charge, lance, lance, lance,
                     charge, AuraCast(kDeepFreeze, 1600), lance, charge, lance, Wait(1000),
                     charge, lance,
                     charge, missed, lance,
                     charge, AuraCast(kFrostfireBolt, 4500), Wait(300),
                     brainFreeze, Cast(kFrostfireBolt, false),
                     brainFreeze, Cast(kFrostfireBolt, false), brainFreeze };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return {
                // 30455: 49 fields, fnv c88f610e
                { 30455, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 160 }, { "eff0.EffectBonusCoefficient", 1052870967 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 27 }, { "eff0.EffectRealPointsPerLevel", 1078774989 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 44572: 26 fields, fnv 8e0a4500
                { 44572, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 12 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 44614: 72 fields, fnv 0aade896
                { 44614, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 628 }, { "eff1.EffectBonusCoefficient", 1064967340 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 103 }, { "eff1.EffectRealPointsPerLevel", 1081711002 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 3 }, { "eff2.EffectAuraPeriod", 3000 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectBonusCoefficient", 1005596799 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                // 44544: 26 fields, fnv 65bc81c5
                { 44544, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 262 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.EffectSpellClassMask.Flags", 4503599627370496 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 57761: 49 fields, fnv 704e7b99
                { 57761, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -1000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 17592186044417 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", -100000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 10 }, { "eff1.EffectSpellClassMask.Flags", 17592186044417 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 75533: 26 fields, fnv 5234ff32
                { 75533, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 186 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 61205: 72 fields, fnv a41173db
                { 61205, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 17592186044416 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 3000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectSpellClassMask.Flags", 17592186044416 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 4 }, { "eff2.EffectBasePoints", 3 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 12953: 26 fields, fnv 5ddaf0d2
                { 12953, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 17592186175520 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 12982: 49 fields, fnv 78c33ea5
                { 12982, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 112 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 911 }, { "eff0.EffectSpellClassMask.Flags", 5506664021758583 }, { "eff0.EffectSpellClassMask.Flags2", 160 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 76613: 49 fields, fnv a5f94991
                { 76613, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1075838976 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 911 }, { "eff0.EffectSpellClassMask.Flags", 4943714068337271 }, { "eff0.EffectSpellClassMask.Flags2", 32 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 250 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 79684: 26 fields, fnv 8068d7f8
                { 79684, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 79683 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 79683: 26 fields, fnv 0d0f7f9c
                { 79683, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 71761: 26 fields, fnv 6b2bec1a
                { 71761, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 71757 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 71757: 26 fields, fnv 73f2d232
                { 71757, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1468 }, { "eff0.EffectBonusCoefficient", 1073985094 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 273 }, { "eff0.EffectRealPointsPerLevel", 1110704128 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
        }

        /// At a step's act: a wait that names a spell casts it at him, triggered; then the Camel's frozen state and
        /// whether he holds Brain Freeze's buff. At the act of the copy's step, a copy of Ice Lance cast at the Camel,
        /// triggered; at the act of Brain Freeze's buff before the second instant bolt, Glyph of Frostfire cast at
        /// him, triggered, and his Frostfire Bolt taken off the Camel by call; at the second instant bolt's, a charge
        /// cast at him, triggered; at the act of the charge before the missed Ice Lance, Wily Wits put on the Camel,
        /// taken off at that Ice Lance's read; at the last step's, the rolls (RollBolt). At each read: the stack of
        /// 44544 he holds, and the Camel's health set back to its maximum.
        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
        {
            Seen& seen = st.seen[k];
            if (!atRead)
            {
                if (st.steps[k].wait && st.steps[k].spell)
                {
                    p->CastSpell(p, st.steps[k].spell, true);
                }
                seen.reads["frozenAfter"] = target->Auras().IsFrozen() ? 1 : 0;
                seen.reads["brainFreezeAfter"] = p->Auras().HasAura(kBrainFreeze) ? 1 : 0;
                if (k == kPairStep)
                {
                    p->CastSpell(target, kIceLance, true);
                    m_rec.Note("a copy of Ice Lance cast at the Camel, triggered, while the first flies");
                }
                else if (k == kInstantBoltStep)
                {
                    m_rec.Note(std::string("Brain Freeze's buff on him after the bolt's launch: ") +
                               (seen.reads["brainFreezeAfter"] ? "yes" : "no"));
                }
                else if (k == kKeptBoltStep - 1)
                {
                    p->CastSpell(p, kGlyphOfFrostfire, true);
                    target->Auras().RemoveAurasDueToSpell(kFrostfireBolt);
                    m_rec.Note(std::string("Glyph of Frostfire on him: ") +
                               (p->Auras().HasAura(kGlyphOfFrostfire) ? "yes" : "no") + "; Frostfire Bolt on the Camel: " +
                               (target->Auras().HasAura(kFrostfireBolt) ? "yes" : "no"));
                }
                else if (k == kKeptBoltStep)
                {
                    p->CastSpell(p, kFingersOfFrost, true);
                    SpellAuraHolder* holder = p->Auras().GetSpellAuraHolder(kFingersOfFrost);
                    m_rec.Note("a charge cast on him, triggered, after the bolt's launch: stack " +
                               U(holder ? holder->GetStackAmount() : 0));
                }
                else if (k == kMissStep - 1)
                {
                    PutReadyAura(target, kWilyWits, kWilyWitsMs);
                    m_rec.Note(std::string("Wily Wits on the Camel: ") + (target->Auras().HasAura(kWilyWits) ? "yes" : "no"));
                }
                else if (k == kRollStep)
                {
                    RollBolt(seen, p, target);
                }
                return;
            }
            SpellAuraHolder* holder = p->Auras().GetSpellAuraHolder(kFingersOfFrost);
            seen.reads["stack"] = holder ? int64(holder->GetStackAmount()) : 0;
            if (k == kMissStep)
            {
                target->Auras().RemoveAurasDueToSpell(kWilyWits);
            }
            target->SetHealth(target->GetMaxHealth());
        }

        std::string Own(St const& st) const override
        {
            uint32 const plain = st.seen.size() > kPlainStep && st.seen[kPlainStep].logRead ?
                                 st.seen[kPlainStep].amount : 0;
            auto ratioOf = [plain](uint32 amount) { return plain ? int64(amount) * 100 / plain : int64(0); };
            static const int64 wantedLance[] = { 250, 250, 100, 200, 250, 250, 100, -1, 100 };
            static const int64 wantedStacks[] = { 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 1, 1 };
            std::vector<int64> lances;
            size_t pairHits = 0;
            std::string stacks;
            uint32 stackReads = 0;
            bool stacksOk = true;
            for (uint32 k = 0; k < st.steps.size(); ++k)
            {
                Step const& step = st.steps[k];
                Seen const& seen = st.seen[k];
                if (step.spell == kIceLance && k == kPairStep)
                {
                    std::vector<uint32> hits = LanceHits(st, k);
                    pairHits = hits.size();
                    if (hits.size() >= 2 && hits[1] > hits[0])
                    {
                        std::swap(hits[0], hits[1]);
                    }
                    for (size_t i = 0; i < 2; ++i)
                    {
                        lances.push_back(i < hits.size() ? ratioOf(hits[i]) : 0);
                    }
                }
                else if (step.spell == kIceLance)
                {
                    lances.push_back(seen.missed ? -1 : seen.logRead ? ratioOf(seen.amount) : 0);
                }
                if (step.spell == kIceLance || step.spell == kDeepFreeze || step.spell == kFrostfireBolt || step.wait)
                {
                    if (step.wait && k + 1 < st.steps.size())
                    {
                        continue;
                    }
                    const int64 stack = Kept(st, k, "stack");
                    stacks += (stacks.empty() ? "" : ",") +
                              (stack == kNone ? std::string("none") : std::to_string(stack));
                    stacksOk = stacksOk && stackReads < 13 && stack == wantedStacks[stackReads];
                    ++stackReads;
                }
            }
            std::string lance;
            bool lanceOk = plain > 0 && lances.size() == 9 && pairHits == 2;
            for (size_t i = 0; i < lances.size(); ++i)
            {
                lance += (i ? "," : "") + (lances[i] < 0 ? std::string("miss") : std::to_string(lances[i]));
                const int64 wanted = i < 9 ? wantedLance[i] : -2;
                const bool inBand = lances[i] >= wanted - kTolerance && lances[i] <= wanted + kTolerance;
                lanceOk = lanceOk && (wanted < 0 ? lances[i] == wanted : inBand);
            }
            const bool deepFreeze = st.seen.size() > kDeepFreezeStep && st.seen[kDeepFreezeStep].goSeen &&
                                    Kept(st, kDeepFreezeStep, "frozenAfter") == 1;
            const int64 brainFreezeLeft = Kept(st, kInstantBoltStep, "brainFreezeAfter");
            const int64 sheet = Kept(st, kRollStep, "sheet");
            const int64 hit = Kept(st, kRollStep, "hitShare");
            const int64 tick = Kept(st, kRollStep, "tickShare");
            const int64 hitWanted = std::min<int64>(10000, 3 * sheet);
            auto within = [](int64 value, int64 wanted)
            {
                return value >= 0 && (value > wanted ? value - wanted : wanted - value) <= kRollTolerance;
            };
            const bool rollsOk = Kept(st, kRollStep, "held") == 1 && sheet > 0 && within(tick, sheet) &&
                                 within(hit, hitWanted);
            auto shown = [](int64 v) { return v == kNone ? std::string("none") : std::to_string(v); };
            const std::string value = "lance=" + lance + ",stacks=" + stacks + ",deepFreeze=" +
                                      (deepFreeze ? "1" : "0") + ",brainFreezeLeft=" + shown(brainFreezeLeft) +
                                      ",sheet=" + shown(sheet) + ",hit=" + shown(hit) + ",tick=" + shown(tick);
            const bool ok = lanceOk && stacksOk && stackReads == 13 && deepFreeze && rollsOk;
            const std::string detail = "Ice Lance against the plain one " + U(plain) +
                                       ", wanted 250,250,100,200,250,250,100,miss,100 within " + U(uint32(kTolerance)) +
                                       " and two hits in the copy's step, " + U(uint32(pairHits)) +
                                       " seen; stacks wanted 1,0,0,0,0,0,0,0,0,1,0,1,1; the bolt's tick share wanted "
                                       "at the sheet chance and its hit share at three times it, within " +
                                       U(uint32(kRollTolerance)) + ")";
            return ok ? value + "(OK: " + detail : "BUG(" + value + ": " + detail;
        }

    private:
        static constexpr uint32 kIceLance = 30455;
        static constexpr uint32 kDeepFreeze = 44572;
        static constexpr uint32 kFrostfireBolt = 44614;
        static constexpr uint32 kFingersOfFrost = 44544;
        static constexpr uint32 kBrainFreeze = 57761;
        static constexpr uint32 kWilyWits = 75533;
        static constexpr uint32 kGlyphOfFrostfire = 61205;
        static constexpr int32 kWilyWitsMs = 5000;
        static constexpr int32 kSpellPower = 2000;
        static constexpr float kDistance = 25.0f;
        static constexpr int64 kTolerance = 5;
        static constexpr uint32 kRolls = 2000;
        static constexpr int32 kRollCritPoints = 20;
        static constexpr int64 kRollTolerance = 350;
        static constexpr uint32 kPlainStep = 4;
        static constexpr uint32 kDeepFreezeStep = 6;
        static constexpr uint32 kPairStep = 12;
        static constexpr uint32 kMissStep = 14;
        static constexpr uint32 kInstantBoltStep = 20;
        static constexpr uint32 kKeptBoltStep = 22;
        static constexpr uint32 kRollStep = 23;
        static constexpr int64 kNone = -1;

        /// A read kept by ReadOwn for step k, kNone when the step kept none of that name.
        static int64 Kept(St const& st, uint32 k, char const* name)
        {
            if (k >= st.seen.size())
            {
                return kNone;
            }
            std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
            return i == st.seen[k].reads.end() ? kNone : i->second;
        }

        /// The amounts of the Ice Lance hits whose damage logs came in step k's windows, in the order they came.
        std::vector<uint32> LanceHits(St const& st, uint32 k) const
        {
            std::vector<std::string> const windows = StepWindows(k);
            Trace::Roles const roles = RolesAt(st, st.steps[k].target);
            std::vector<uint32> amounts;
            for (Recorder::Seen const& packet : m_rec.Packets())
            {
                if (packet.opcode != SMSG_SPELLNONMELEEDAMAGELOG || packet.payload.empty() ||
                    std::find(windows.begin(), windows.end(), packet.window) == windows.end())
                {
                    continue;
                }
                std::vector<std::string> fields = Trace::CombatLogFields(SMSG_SPELLNONMELEEDAMAGELOG,
                                                                         &packet.payload[0], packet.payload.size(),
                                                                         roles);
                uint32 spell = 0, amount = 0, crit = 0, absorbed = 0, resisted = 0;
                if (fields.size() == 1 &&
                    sscanf(fields[0].c_str(), "hit self.hit.%u=%u/%u/%u/%u", &spell, &amount, &crit, &absorbed,
                           &resisted) == 5 &&
                    spell == kIceLance)
                {
                    amounts.push_back(amount);
                }
            }
            return amounts;
        }

        /// kRolls rolls of UnitCombat::IsSpellCrit for Frostfire Bolt at the Camel as a hit, and kRolls as a periodic
        /// tick (DOT), with the crit aura held at kRollCritPoints for them and put back as it was after; kept with his
        /// crit chance for the bolt's first school at the rolls and whether he held Fingers of Frost and Brain Freeze's
        /// buff.
        void RollBolt(Seen& seen, Player* p, Creature* target)
        {
            SpellEntry const* bolt = sSpellStore.LookupEntry(kFrostfireBolt);
            if (!bolt)
            {
                return;
            }
            Aura const* critAura = p->Auras().GetAura(kCritAura, EFFECT_INDEX_0);
            int32 points = critAura ? critAura->GetModifier()->m_amount : 0;
            if (critAura)
            {
                p->Auras().RemoveAurasDueToSpell(kCritAura);
            }
            int32 rollPoints = kRollCritPoints;
            p->CastCustomSpell(p, kCritAura, &rollPoints, NULL, NULL, true);
            SpellSchoolMask const mask = GetSpellSchoolMask(bolt);
            float const sheet = p->GetFloatValue(PLAYER_SPELL_CRIT_PERCENTAGE1 + GetFirstSchoolInMask(mask));
            uint32 hits = 0;
            uint32 ticks = 0;
            for (uint32 roll = 0; roll < kRolls; ++roll)
            {
                hits += p->Combat().IsSpellCrit(target, bolt, mask) ? 1 : 0;
                ticks += p->Combat().IsSpellCrit(target, bolt, mask, BASE_ATTACK, DOT) ? 1 : 0;
            }
            p->Auras().RemoveAurasDueToSpell(kCritAura);
            if (points)
            {
                p->CastCustomSpell(p, kCritAura, &points, NULL, NULL, true);
            }
            seen.reads["held"] = p->Auras().HasAura(kFingersOfFrost) && p->Auras().HasAura(kBrainFreeze) ? 1 : 0;
            seen.reads["sheet"] = int64(std::lround(sheet * 100.0f));
            seen.reads["hitShare"] = int64(hits) * 10000 / kRolls;
            seen.reads["tickShare"] = int64(ticks) * 10000 / kRolls;
            m_rec.Note(std::string("Fingers of Frost and Brain Freeze's buff on him: ") +
                       (seen.reads["held"] ? "yes" : "no") + "; the Camel " +
                       (target->Auras().IsFrozen() ? "frozen" : "not frozen") + "; his crit chance for the bolt " +
                       U(uint64(seen.reads["sheet"])) + " hundredths of a percent with the crit aura at " +
                       std::to_string(kRollCritPoints) + "; of " + U(kRolls) + " IsSpellCrit rolls " + U(hits) +
                       " crit as a hit and " + U(ticks) + " as a periodic tick");
        }
    };

    /**
     * S1116 `mage-frost-fingers-on-hit`: Fingers of Frost (83074, its third rank: a 20% roll) on a staged Frost mage
     * (MageFrostProofScenario): Piercing Ice 3 and Shatter 2, Piercing Chill 2 and Ice Floes 3 (the ten points the
     * third tier asks), then Fingers of Frost 3 and Ice Shards 2 (12487); Frostbolt (116), Cone of Cold (120) and
     * Blizzard (10) learned. Camel 1 stands kBoltYards in front of him, so a Frostbolt (speed 28) flies about 1.07 s to
     * it, and Camel 2 three yards to its side; Camels 3 and 4 stand kConeYards in front of him, three yards apart,
     * inside Cone of Cold's twelve yards and outside Blizzard's eight around Camel 1 (ExtraTargets). A cast step is
     * read kCastReadMs after it acts and the next step comes kCastEveryMs after it. Steps:
     *  1. a wait at whose act the scenario makes kCalls procs of Frostbolt on him by call, as Spell::cast makes one at
     *     a launch (UnitAuras::ProcDamageAndSpell at Camel 1 with the harmful-spell flag and PROC_EX_CAST_END), each with
     *     Fingers of Frost's charge (44544) taken off him first, and keeps the calls that left him holding it;
     *  2. the same with PROC_EX_NORMAL_HIT, the hit kind of a hit that lands;
     *  3. Frostbolt at Camel 1, 44544 taken off him at its act; its read, after the bolt's launch and before it lands,
     *     notes whether he holds 44544 and Camel 1's health (recorded, not judged);
     *  4. a wait at whose act Ice Block (45438) is put on Camel 2 for kIceBlockMs, as PutReadyAura puts it;
     *  5-14. ten Frostbolts at Camel 2, which its Ice Block makes immune to them, 44544 taken off him at each act;
     *  15. Ice Block taken off Camel 2;
     *  16. Cone of Cold at Camels 3 and 4; at its read the scenario keeps the Camels that hold his slow (120);
     *  17. a wait at whose act 44544 is taken off him and he casts Blizzard at Camel 1's point; its first tick (42208)
     *      hits Camels 1 and 2, and Ice Shards casts its chill (12485) at each;
     *  18. a wait at whose act his channel is ended by call (UnitCasting::InterruptSpell(CURRENT_CHANNELED_SPELL)), one
     *      tick in.
     *
     * `fingersOnHit`: `castEnd=<the cast-end calls that left him holding 44544>/<kCalls>,hit=<the same for the hit
     * calls>/<kCalls>,immune=<44544 SPELL_GO in steps 5-14's windows>,coc=<the Camels holding his slow at step 16's
     * read>/<44544 SPELL_GO in its windows>,blizzard=<12485 SPELL_GO in steps 17 and 18's windows>/<44544 SPELL_GO
     * there>`. OK when `castEnd` is 0 and `hit` above 0; `immune` is 0 and each of the ten Frostbolts' SPELL_GO names
     * Camel 2 Immune; the cone chilled Camels 3 and 4 and gave at most two charges; Blizzard chilled one Camel or more
     * and gave at most one charge for each chill: the talent's row takes a hit and not the end of a cast, a Frostbolt
     * that meets an immunity rolls nothing, and a Cone of Cold and a Blizzard tick roll once for each unit they chill,
     * Blizzard's Chilled reaching the talent although an aura casts it.
     */
    class MageFrostFingersOnHit : public MageFrostProofScenario
    {
    public:
        MageFrostFingersOnHit() : MageFrostProofScenario("mage-frost-fingers-on-hit", 1116, "fingersOnHit") {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override
        {
            return { { 11157, 2 }, { 11158, 1 }, { 11156, 1 }, { 9846, 2 }, { 9876, 2 }, { 9860, 1 } };
        }
        std::vector<uint32> Spells() const override { return { kFrostbolt, kConeOfCold, kBlizzard }; }
        float TargetDistance() const override { return kBoltYards; }
        std::vector<std::pair<float, float> > ExtraTargets() const override
        {
            return { { 0.0f, 3.0f }, { kConeYards - kBoltYards, -1.5f }, { kConeYards - kBoltYards, 1.5f } };
        }
        uint32 CastEveryMs() const override { return kCastEveryMs; }
        uint32 CastReadMs() const override { return kCastReadMs; }

        std::vector<Step> Steps() const override
        {
            std::vector<Step> steps = { Wait(kWaitMs), Wait(kWaitMs), Cast(kFrostbolt, false) };
            Step block = Wait(kWaitMs);
            block.target = kCamelTwo;
            steps.push_back(block);
            for (uint32 i = 0; i < kImmuneCasts; ++i)
            {
                Step bolt = Cast(kFrostbolt, false);
                bolt.target = kCamelTwo;
                bolt.refusal = true;
                steps.push_back(bolt);
            }
            Step thaw = Removal(kIceBlock, AURA_REMOVE_BY_DEFAULT, kWaitMs);
            thaw.target = kCamelTwo;
            steps.push_back(thaw);
            Step cone = Cast(kConeOfCold, false);
            cone.target = kCamelThree;
            steps.push_back(cone);
            steps.push_back(Wait(kBlizzardMs));
            steps.push_back(Wait(kWaitMs));
            return steps;
        }

        std::vector<SpellPrint> Prints() const override
        {
            return ProofPrints({
                // 116: 72 fields, fnv e7ba11a7
                { 116, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 17 }, { "eff1.EffectBonusCoefficient", 1064396915 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 3 }, { "eff1.EffectRealPointsPerLevel", 1056964608 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 118 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                // 120: 72 fields, fnv 491702bc
                { 120, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -60 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.EffectRadiusIndex_0", 32 }, { "eff0.ImplicitTarget_0", 104 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 97 }, { "eff1.EffectBonusCoefficient", 1046160081 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 11 }, { "eff1.EffectRadiusIndex_0", 32 }, { "eff1.EffectRealPointsPerLevel", 1061997773 }, { "eff1.ImplicitTarget_0", 104 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 118 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.EffectRadiusIndex_0", 32 }, { "eff2.ImplicitTarget_0", 104 }, { "eff2.EffectIndex", 2 } } },
                // 10: 49 fields, fnv 5c992065
                { 10, { { "eff0.present", 1 }, { "eff0.Effect", 27 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectBonusCoefficient", 1039382086 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.EffectRealPointsPerLevel", 1036831949 }, { "eff0.ImplicitTarget_0", 28 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 23 }, { "eff1.EffectAuraPeriod", 1000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 42208 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 42208: 26 fields, fnv 6c68b897
                { 42208, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 36 }, { "eff0.EffectBonusCoefficient", 1042670420 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.EffectRadiusIndex_1", 14 }, { "eff0.EffectRealPointsPerLevel", 1036831949 }, { "eff0.ImplicitTarget_0", 76 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 12485: 49 fields, fnv 3e9d5de6
                { 12485, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 118 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                // 12487: 49 fields, fnv 1f5c0d29
                { 12487, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 112 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 988 }, { "eff0.EffectSpellClassMask.Flags", 128 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 5 }, { "eff1.EffectSpellClassMask.Flags", 131072 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 83074: 26 fields, fnv ab3597ca
                { 83074, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 44544 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 44544: 26 fields, fnv 65bc81c5
                { 44544, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 262 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.EffectSpellClassMask.Flags", 4503599627370496 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 45438: 72 fields, fnv b987a018
                { 45438, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 39 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 39 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 126 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 83157: 26 fields, fnv 70304e41
                { 83157, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 15 }, { "eff0.EffectSpellClassMask.Flags", 4521191813546720 }, { "eff0.EffectSpellClassMask.Flags2", 96 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 83154: 49 fields, fnv 8662bd20
                { 83154, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.ImplicitTarget_0", 53 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 118 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.EffectRadiusIndex_1", 13 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.ImplicitTarget_1", 16 }, { "eff2.EffectIndex", 2 } } },
                // 12953: 26 fields, fnv 5ddaf0d2
                { 12953, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 17592186175520 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 12982: 49 fields, fnv 78c33ea5
                { 12982, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 112 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 911 }, { "eff0.EffectSpellClassMask.Flags", 5506664021758583 }, { "eff0.EffectSpellClassMask.Flags2", 160 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 55094: 26 fields, fnv 74d9d345
                { 55094, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -20 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 70939974828608 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
        }

        /// Steps 1 and 2's acts: the procs by call. Step 3's act and each immune cast's: 44544 taken off him; step 3's
        /// read: what he holds with the bolt in flight. Step 4's act: Ice Block on Camel 2. Step 16's read: the Camels
        /// holding his slow. Step 17's act: Blizzard; step 18's: the channel ended.
        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
        {
            std::map<std::string, int64>& reads = st.seen[k].reads;
            const bool immuneStep = k >= kFirstImmuneStep && k < kFirstImmuneStep + kImmuneCasts;
            if (!atRead && (k == kCastEndStep || k == kHitStep))
            {
                const uint32 procEx = k == kCastEndStep ? uint32(PROC_EX_CAST_END) : uint32(PROC_EX_NORMAL_HIT);
                reads["fingers"] = FingersByCall(p, target, procEx);
                m_rec.Note(std::string(k == kCastEndStep ? "cast-end" : "hit") + " procs of " + U(kFrostbolt) +
                           " by call, " + U(kCalls) + ": " + Shown(reads["fingers"]) + " left him holding " +
                           U(kFingers));
            }
            else if (!atRead && (k == kFlightStep || immuneStep))
            {
                const bool held = p->Auras().HasAura(kFingers);
                p->Auras().RemoveAurasDueToSpell(kFingers);
                m_rec.Note("his " + U(kFingers) + (held ? " taken off him" : " was not on him") +
                           " as the cast begins");
            }
            else if (atRead && k == kFlightStep)
            {
                reads["flight"] = p->Auras().HasAura(kFingers) ? 1 : 0;
                m_rec.Note("his bolt in flight: " + U(kFingers) + (reads["flight"] ? " on him" : " not on him") +
                           "; Camel 1's health " + U(st.seen[k].healthBefore) + " at the cast, " +
                           U(target->GetHealth()) + " now");
            }
            else if (!atRead && k == kIceBlockStep)
            {
                PutReadyAura(target, kIceBlock, kIceBlockMs);
                m_rec.Note("Camel 2's " + U(kIceBlock) + ": " + HolderOf(target, kIceBlock));
            }
            else if (atRead && k == kConeStep)
            {
                int64 chilled = 0;
                std::string text;
                for (uint32 camel = 0; camel < st.targets.size(); ++camel)
                {
                    Creature* unit = Get(st.targets[camel]);
                    const bool held = unit && unit->Auras().GetSpellAuraHolder(kConeOfCold, st.player);
                    chilled += held ? 1 : 0;
                    text += (camel ? "; " : "") + std::string("Camel ") + U(camel + 1) + (held ? " holds it" : " not");
                }
                reads["chilled"] = chilled;
                m_rec.Note("his " + U(kConeOfCold) + " on each Camel: " + text);
            }
            else if (!atRead && k == kBlizzardStep)
            {
                p->Auras().RemoveAurasDueToSpell(kFingers);
                ReadyToCast(p);
                CastAtPoint(p, kBlizzard, target->Where().X(), target->Where().Y(), target->Where().Z(), uint8(k + 1));
            }
            else if (!atRead && k == kStopStep)
            {
                const bool channel = p->Casting().GetCurrentSpell(CURRENT_CHANNELED_SPELL) != NULL;
                p->Casting().InterruptSpell(CURRENT_CHANNELED_SPELL);
                m_rec.Note(std::string("his channel ") + (channel ? "ended by call" : "was already over"));
            }
        }

        std::string Own(St const& st) const override
        {
            if (st.steps.size() != kSteps || st.seen.size() != kSteps)
            {
                return "BUG(the steps did not run)";
            }
            const int64 castEnd = Kept(st, kCastEndStep, "fingers");
            const int64 hit = Kept(st, kHitStep, "fingers");
            uint32 immune = 0, immuneGos = 0;
            for (uint32 k = kFirstImmuneStep; k < kFirstImmuneStep + kImmuneCasts; ++k)
            {
                immune += GoCount(st.seen[k].triggered, kFingers);
                immuneGos += ImmuneGo(st, k) ? 1 : 0;
            }
            const int64 chilled = Kept(st, kConeStep, "chilled");
            const uint32 coneFingers = GoCount(st.seen[kConeStep].triggered, kFingers);
            uint32 chills = 0, blizzardFingers = 0;
            for (uint32 k = kBlizzardStep; k <= kStopStep; ++k)
            {
                chills += GoCount(st.seen[k].triggered, kBlizzardChill);
                blizzardFingers += GoCount(st.seen[k].triggered, kFingers);
            }
            const std::string value = "castEnd=" + Shown(castEnd) + "/" + U(kCalls) + ",hit=" + Shown(hit) + "/" +
                                      U(kCalls) + ",immune=" + U(immune) + ",coc=" + Shown(chilled) + "/" +
                                      U(coneFingers) + ",blizzard=" + U(chills) + "/" + U(blizzardFingers);
            const bool ok = castEnd == 0 && hit > 0 && immune == 0 && immuneGos == kImmuneCasts && chilled == 2 &&
                            coneFingers <= 2 && chills >= 1 && blizzardFingers <= chills;
            const std::string detail = "wanted no charge from the cast-end calls and some from the hit calls, none "
                                       "from the ten Frostbolts at Camel 2, " + U(immuneGos) + " of whose SPELL_GO "
                                       "name it Immune, the cone's slow on Camels 3 and 4 with at most a charge for "
                                       "each, and Blizzard's chills with at most a charge for each)";
            return ok ? value + "(OK: " + detail : "BUG(" + value + ": " + detail;
        }

    private:
        static constexpr uint32 kFrostbolt = 116;
        static constexpr uint32 kConeOfCold = 120;
        static constexpr uint32 kBlizzard = 10;
        static constexpr uint32 kBlizzardChill = 12485;
        static constexpr uint32 kFingers = 44544;
        static constexpr uint32 kIceBlock = 45438;
        static constexpr float kBoltYards = 30.0f;
        static constexpr float kConeYards = 8.0f;
        static constexpr uint32 kCalls = 200;
        static constexpr uint32 kImmuneCasts = 10;
        static constexpr uint32 kCastEveryMs = 3500;
        static constexpr uint32 kCastReadMs = 2400;
        static constexpr uint32 kWaitMs = 300;
        static constexpr uint32 kBlizzardMs = 1500;
        static constexpr int32 kIceBlockMs = 40000;
        static constexpr uint32 kCamelTwo = 1;
        static constexpr uint32 kCamelThree = 2;
        static constexpr uint32 kCastEndStep = 0;
        static constexpr uint32 kHitStep = 1;
        static constexpr uint32 kFlightStep = 2;
        static constexpr uint32 kIceBlockStep = 3;
        static constexpr uint32 kFirstImmuneStep = 4;
        static constexpr uint32 kConeStep = 15;
        static constexpr uint32 kBlizzardStep = 16;
        static constexpr uint32 kStopStep = 17;
        static constexpr size_t kSteps = 18;

        /// Of kCalls procs of Frostbolt with the hit kind `procEx` on him by call at `victim`, each made with 44544
        /// taken off him first, the ones that left him holding it; it is taken off at the end. kNone when the spell
        /// store lacks Frostbolt.
        int64 FingersByCall(Player* p, Creature* victim, uint32 procEx)
        {
            SpellEntry const* bolt = sSpellStore.LookupEntry(kFrostbolt);
            if (!bolt)
            {
                return kNone;
            }
            int64 held = 0;
            for (uint32 call = 0; call < kCalls; ++call)
            {
                p->Auras().RemoveAurasDueToSpell(kFingers);
                p->Auras().ProcDamageAndSpell(victim, PROC_FLAG_SUCCESSFUL_NEGATIVE_SPELL_HIT, PROC_FLAG_NONE, procEx, 0,
                                      BASE_ATTACK, bolt);
                held += p->Auras().HasAura(kFingers) ? 1 : 0;
            }
            p->Auras().RemoveAurasDueToSpell(kFingers);
            return held;
        }

        /// Whether the SPELL_GO of his Frostbolt in step k's windows names the step's Camel missed for an immunity
        /// (SPELL_MISS_IMMUNE).
        bool ImmuneGo(St const& st, uint32 k) const
        {
            const Trace::Roles roles = RolesAt(st, st.steps[k].target);
            const std::string immune = "miss=[target:" + U(uint32(SPELL_MISS_IMMUNE)) + "]";
            const std::vector<std::string> windows = StepWindows(k);
            for (size_t w = 0; w < windows.size(); ++w)
            {
                std::vector<Recorder::Seen const*> gos = m_rec.SeenIn(windows[w], SMSG_SPELL_GO);
                for (size_t i = 0; i < gos.size(); ++i)
                {
                    std::string go;
                    uint32 spell = 0;
                    if (!gos[i]->payload.empty() &&
                        Trace::DecodeSpellCast(true, &gos[i]->payload[0], gos[i]->payload.size(), roles, go) &&
                        sscanf(go.c_str(), "spell=%u", &spell) == 1 && spell == kFrostbolt &&
                        go.find(immune) != std::string::npos)
                    {
                        return true;
                    }
                }
            }
            return false;
        }

        /// How many of `spells` are `spellId`.
        static uint32 GoCount(std::vector<uint32> const& spells, uint32 spellId)
        {
            return uint32(std::count(spells.begin(), spells.end(), spellId));
        }
    };

    /**
     * S1474 `mage-frost-fingers-immune-dead`: when Ice Lance spends a Fingers of Frost charge. The claim
     * (frost-mage/pr3-rereview.md:149): "the spend on a miss, an immunity or a dead target" (994 proves the miss). The
     * charge (44544) is taken as the cast goes off (FingersOfFrost.cpp:57, FrostLaunch), so a cast that meets an
     * immunity takes it, and a cast whose target dies in flight takes it too (FingersOfFrost.cpp:52-55: a cast that
     * "finds its target dead takes both all the same"). The server accepts an Ice Lance at a dead target: the
     * dead-target check is the pets' only (SpellChecks.cpp:371, :1350), the handler and CheckTarget have none, and
     * SelectMagnetTarget hands back the corpse. So "a refused cast at a dead target keeps the charge" is the
     * client's refusal and is not provable here; it goes to the dev-client list. What the server proves is the
     * charge spent at launch even when the target dies in flight. A staged Frost mage (Piercing Ice 1, so the stage
     * teaches the Frost tree's spells; Ice Lance learned), Precision on him before each cast and the crit aura at
     * -100, as every Frost proof scenario. Steps:
     *  1. a wait, at whose act he casts 44544 at himself, triggered (994's way), and the Camel is made immune to frost
     *     (UnitAuras::ApplySpellImmune(0, IMMUNITY_SCHOOL, SPELL_SCHOOL_MASK_FROST, true));
     *  2. Ice Lance at the Camel, which the immunity turns away (the step is flagged `refusal`: no hit is logged);
     *  3. a wait, at whose act the immunity is taken off and 44544 is cast at himself again;
     *  4. Ice Lance at the Camel, flagged `refusal`; at its act, right after the base's cast, the Camel is killed by
     *     call (UnitCombat::DealDamage of its health), while the Lance is in flight (speed 38, 10 yd is about 260 ms).
     * After steps 2 and 4 the scenario keeps the stack of 44544 he holds. Step 2's SPELL_GO names the Camel's miss
     * condition (995's read, SPELL_MISS_IMMUNE is 7); step 4's read is whether a SPELL_GO of 30455 came in its
     * windows (CastPathOf).
     *
     * `fingersEdges`: `immune=<stack after step 2>/<the miss condition: immune, none or the number>,dead=<stack after
     * step 4>/<1 when a SPELL_GO of 30455 came in step 4>`. OK at `immune=0/immune,dead=0/1`: the charge goes at
     * the launch for the cast the immunity turns away and for the cast whose target dies in flight. A pin: the text
     * names no code.
     * On master, without the Mage stack's launch hook, no charge is spent and the record reads `immune=1/immune,dead=1/1`
     * (from the code, not run).
     */
    class MageFrostFingersEdges : public MageFrostProofScenario
    {
    public:
        MageFrostFingersEdges() : MageFrostProofScenario("mage-frost-fingers-immune-dead", 1474, "fingersEdges") {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override { return { { 11157, 0 } }; }
        std::vector<uint32> Spells() const override { return { kIceLance }; }

        std::vector<Step> Steps() const override
        {
            Step lance = Cast(kIceLance, false);
            lance.refusal = true;
            Step charge = Wait(kShortMs);
            charge.spell = kFingers;
            return { charge, lance, charge, lance };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return ProofPrints({
// 30455: 49 fields, fnv c88f610e
{ 30455, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 160 }, { "eff0.EffectBonusCoefficient", 1052870967 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 27 }, { "eff0.EffectRealPointsPerLevel", 1078774989 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 44544: 26 fields, fnv 65bc81c5
{ 44544, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 262 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.EffectSpellClassMask.Flags", 4503599627370496 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 11151: 26 fields, fnv 4b0a6fa0
{ 11151, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 17592186175520 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
        }

        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
        {
            std::map<std::string, int64>& reads = st.seen[k].reads;
            if (atRead)
            {
                if (k == kImmuneLanceStep || k == kDeadLanceStep)
                {
                    SpellAuraHolder const* charge = p->Auras().GetSpellAuraHolder(kFingers);
                    reads["stacks"] = charge ? int64(charge->GetStackAmount()) : 0;
                    m_rec.Note("at the read: " + U(kFingers) + " " + HolderOf(p, kFingers) + ", stack " +
                               std::to_string(reads["stacks"]));
                }
                return;
            }
            if (k == kImmuneStep)
            {
                p->CastSpell(p, kFingers, true);
                target->Auras().ApplySpellImmune(0, IMMUNITY_SCHOOL, SPELL_SCHOOL_MASK_FROST, true);
                m_rec.Note("a charge cast on him, triggered: " + HolderOf(p, kFingers) +
                           "; the Camel made immune to frost");
            }
            else if (k == kRechargeStep)
            {
                target->Auras().ApplySpellImmune(0, IMMUNITY_SCHOOL, SPELL_SCHOOL_MASK_FROST, false);
                p->CastSpell(p, kFingers, true);
                m_rec.Note("the immunity taken off; a charge cast on him, triggered: " + HolderOf(p, kFingers));
            }
            else if (k == kDeadLanceStep)
            {
                p->Combat().DealDamage(target, target->GetHealth(), NULL, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, NULL, false);
                m_rec.Note(std::string("the Camel killed by call, the Lance in flight: ") + (target->IsAlive() ? "still alive" : "dead"));
            }
        }

        std::string Own(St const& st) const override
        {
            if (st.steps.size() != kSteps || st.seen.size() != kSteps)
            {
                return "BUG(the steps did not run)";
            }
            const int64 immuneStack = Kept(st, kImmuneLanceStep, "stacks");
            const int64 deadStack = Kept(st, kDeadLanceStep, "stacks");
            const int64 miss = MissOf(st, kImmuneLanceStep);
            const std::string missText = miss == kNone ? std::string("none") : miss == kImmuneMiss ? std::string("immune")
                                                                                                : U(uint32(miss));
            const CastPath dead = CastPathOf(kDeadLanceStep);
            const bool went = dead.go == kIceLance;
            const std::string value = "immune=" + Shown(immuneStack) + "/" + missText + ",dead=" + Shown(deadStack) + "/" +
                                      (went ? "1" : "0");
            const bool ok = immuneStack == 0 && miss == kImmuneMiss && deadStack == 0 && went;
            const std::string detail = "wanted the charge gone after the Ice Lance the frost immunity turned away "
                                       "(SPELL_MISS_IMMUNE " + U(uint32(kImmuneMiss)) + ") and gone after the one "
                                       "whose Camel died in flight (" + (went ? "a SPELL_GO of 30455" : "no SPELL_GO") +
                                       ", a refusal " + (dead.failed ? CastResultName(dead.result) : std::string("none")) + ")";
            return ok ? value + "(OK: " + detail + ")" : "BUG(" + value + ": " + detail + ")";
        }

    private:
        static constexpr uint32 kIceLance = 30455;
        static constexpr uint32 kFingers = 44544;
        static constexpr uint32 kShortMs = 1000;
        static constexpr int64 kImmuneMiss = int64(SPELL_MISS_IMMUNE);
        static constexpr uint32 kImmuneStep = 0;
        static constexpr uint32 kImmuneLanceStep = 1;
        static constexpr uint32 kRechargeStep = 2;
        static constexpr uint32 kDeadLanceStep = 3;
        static constexpr size_t kSteps = 4;

        /// The miss condition the Camel took in the SMSG_SPELL_GO of his Ice Lance in step k's windows; kNone when it
        /// listed no miss.
        int64 MissOf(St const& st, uint32 k) const
        {
            const Trace::Roles roles = RolesAt(st, st.steps[k].target);
            const std::vector<std::string> windows = StepWindows(k);
            for (size_t w = 0; w < windows.size(); ++w)
            {
                std::vector<Recorder::Seen const*> gos = m_rec.SeenIn(windows[w], SMSG_SPELL_GO);
                for (size_t i = 0; i < gos.size(); ++i)
                {
                    std::string go;
                    uint32 spell = 0;
                    unsigned condition = 0;
                    if (gos[i]->payload.empty() ||
                        !Trace::DecodeSpellCast(true, &gos[i]->payload[0], gos[i]->payload.size(), roles, go) ||
                        sscanf(go.c_str(), "spell=%u", &spell) != 1 || spell != kIceLance)
                    {
                        continue;
                    }
                    const size_t at = go.find("miss=[target:");
                    if (at != std::string::npos && sscanf(go.c_str() + at, "miss=[target:%u", &condition) == 1)
                    {
                        return int64(condition);
                    }
                }
            }
            return kNone;
        }
    };

    void RegisterMageFingersOfFrostScenarios(Runner& r)
    {
        r.Register(new MageFrostProcRows());
        r.Register(new MageFrostFingers());
        r.Register(new MageFrostFingersOnHit());
        r.Register(new MageFrostFingersEdges());
    }
}
