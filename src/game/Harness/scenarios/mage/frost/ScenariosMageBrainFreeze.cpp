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
 * @file ScenariosMageBrainFreeze.cpp
 * @brief Scenarios mirroring `spells/classes/mage/frost/BrainFreeze.cpp`: MageFrostBrainFreeze (995) and MageFrostBrainFreezeT10 (1480).
 */

namespace Harness
{
    /**
     * S995 `mage-frost-brain-freeze`: Brain Freeze's buff (57761) and Arcane Missiles! for a staged Frost mage with
     * Brain Freeze: Early Frost 2, Piercing Ice 3, Ice Floes 3 and Improved Cone of Cold 2, then Fingers of Frost 3,
     * Ice Shards 2 and Brain Freeze 3 (44549); Frostbolt (116), Fireball (133) and Frostfire Bolt (44614) learned, and
     * the crit aura at -100, so no cast crits. Before his first cast Precision (13843, +6% spell hit) is put on him
     * without a cast, so no cast misses a level-85 Camel but the one that is to. His mana is set to its maximum before
     * each cast, and each read sets the Camel's health back to its maximum. Steps:
     *  1-8. eight Frostbolts, each a chance for Brain Freeze, and for Arcane Missiles! but for the talent;
     *  9. a wait at whose act he casts the buff at himself, triggered;
     *  10. a Frostfire Bolt the buff makes instant;
     *  11. the buff on him cancelled as the client's right-click does, so the next cast starts without it;
     *  12. a Fireball cast in full, at whose act, right after the cast starts, he casts the buff at himself, triggered;
     *  13. a Fireball the buff of step 12 makes instant;
     *  14. a Frostfire Bolt;
     *  15. a Frostfire Bolt cast in full, at whose act, right after the cast starts, Fingers of Frost's talent aura
     *      (83074) is taken off him, so the bolt's hit gives no charge, and he casts a Fingers of Frost
     *      charge (44544) and the buff at himself, triggered; then, with Shatter's second rank (12982) cast at him,
     *      triggered, and the crit aura at kRollCritPoints, the scenario rolls UnitCombat::IsSpellCrit for Frostfire
     *      Bolt at the unfrozen Camel kRolls times while his bolt is cast, after which Shatter is taken off him and the
     *      crit aura set back; at its read the charge is taken off him and the talent aura cast at him again,
     *      triggered;
     *  16. a wait at whose act he casts the buff at himself, triggered, and Wily Wits (75533, 100 less chance for a
     *      spell to hit its holder) is put on the Camel as PutReadyAura puts it;
     *  17. a Frostfire Bolt the buff makes instant, cast with Precision taken off him, which misses; the Camel's aura
     *      is taken off at its read;
     *  18. a wait at whose act the scenario makes kCalls cast-end procs on him by call, as Spell::cast makes one at a
     *      launch (UnitAuras::ProcDamageAndSpell with the harmful-spell flag and PROC_EX_CAST_END), each with the buff taken
     *      off him first, for Frostbolt and for Frost Armor's Chilled (7321).
     *
     * `brainFreeze`: `instant=<steps 10, 13 and 17: 1 when the cast's SPELL_GO came in the step's first window and no
     * mana was gone right after its act>,used=<the same steps: 1 when the buff was gone right after the cast's act>,
     * missed=<1 when step 17's SPELL_GO listed the Camel as missed>,hard=<steps 12 and 15: 1 when the cast's SPELL_GO
     * came after its first window, the cast was under way when the buff came and its mana was gone at its read>,
     * kept=<the same steps: 1 when the buff was on him at the read>,fingers=<the stack of 44544 he held right after
     * step 15's act>:<at its read>,crit=<his crit chance for the bolt's first school at step 15's rolls>:<the share of
     * the rolls that crit>,after=<the mana gone at step 14's read>,missiles=<the reads, right after each step's act and
     * at its read, at which he held Arcane Missiles! (79683)>,procs=<the Frostbolts at whose read he held the buff he
     * did not hold right after their act>,chill=,frostArmor=<the by-call procs of Frostbolt and of Frost Armor's
     * Chilled that left him holding the buff, of kCalls each>`, the crit values in hundredths of a percent. OK at
     * `instant=1,1,1`, `used=1,1,1`, `missed=1`, `hard=1,1`, `kept=1,1`, `fingers` the same stack, 1 or more, at both,
     * `crit` with the share within kRollTolerance of the chance, `after` above 0, `missiles=0`, `chill` at 1 or more
     * and `frostArmor=0`: the buff is taken off as the Fireball or Frostfire Bolt it made instant is cast, one that
     * misses too, and the bolt after it costs mana; a Fireball and a Frostfire Bolt that took their cast time keep the
     * buff that came during the cast, and the bolt the Fingers of Frost charge, and that bolt does not count the Camel
     * as frozen, so Shatter leaves its crit chance as it is; a Brain Freeze mage gets no Arcane Missiles!, and Frost
     * Armor's Chilled gives no Brain Freeze. `procs` is recorded, not judged.
     */
    class MageFrostBrainFreeze : public MageProcScenario
    {
    public:
        MageFrostBrainFreeze() : MageProcScenario("mage-frost-brain-freeze", 995, "brainFreeze") {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override
        {
            return { { 9862, 1 }, { 11157, 2 }, { 9846, 2 }, { 11325, 1 }, { 9876, 2 }, { 9860, 1 }, { 9890, 2 } };
        }
        std::vector<uint32> Spells() const override { return { kFrostbolt, kFireball, kFrostfireBolt }; }
        uint32 Watched() const override { return kBrainFreeze; }
        bool NotesBeforeStep() const override { return true; }
        int32 NonCritAuraPoints() const override { return -100; }
        uint32 CasterAura() const override { return kPrecision; }
        bool CasterAuraPut() const override { return true; }
        uint32 CastEveryMs() const override { return 3800; }
        uint32 CastReadMs() const override { return 3500; }

        std::vector<Step> Steps() const override
        {
            Step buff = Wait(300);
            buff.spell = kBrainFreeze;
            Step missed = Cast(kFrostfireBolt, false);
            missed.refusal = true;
            missed.noCasterAura = true;
            std::vector<Step> steps;
            for (uint32 i = 0; i < kBolts; ++i)
            {
                steps.push_back(Cast(kFrostbolt, false));
            }
            steps.push_back(buff);
            steps.push_back(Cast(kFrostfireBolt, false));
            steps.push_back(SelfRemoval(kBrainFreeze, 300));
            steps.push_back(Cast(kFireball, false));
            steps.push_back(Cast(kFireball, false));
            steps.push_back(Cast(kFrostfireBolt, false));
            steps.push_back(Cast(kFrostfireBolt, false));
            steps.push_back(buff);
            steps.push_back(missed);
            steps.push_back(Wait(300));
            return steps;
        }

        std::vector<SpellPrint> Prints() const override
        {
            return {
                // 116: 72 fields, fnv e7ba11a7
                { 116, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 17 }, { "eff1.EffectBonusCoefficient", 1064396915 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 3 }, { "eff1.EffectRealPointsPerLevel", 1056964608 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 118 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                // 133: 26 fields, fnv 81dba6e7
                { 133, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 13 }, { "eff0.EffectBonusCoefficient", 1067332927 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 9 }, { "eff0.EffectRealPointsPerLevel", 1058642330 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 44614: 72 fields, fnv 0aade896
                { 44614, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 628 }, { "eff1.EffectBonusCoefficient", 1064967340 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 103 }, { "eff1.EffectRealPointsPerLevel", 1081711002 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 3 }, { "eff2.EffectAuraPeriod", 3000 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectBonusCoefficient", 1005596799 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                // 83074: 26 fields, fnv ab3597ca
                { 83074, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 44544 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 44544: 26 fields, fnv 65bc81c5
                { 44544, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 262 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.EffectSpellClassMask.Flags", 4503599627370496 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 44549: 26 fields, fnv 1f60c47d
                { 44549, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 23 }, { "eff0.EffectSpellClassMask.Flags", 2199023255616 }, { "eff0.EffectTriggerSpell", 57761 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 57761: 49 fields, fnv 704e7b99
                { 57761, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -1000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 17592186044417 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", -100000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 10 }, { "eff1.EffectSpellClassMask.Flags", 17592186044417 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 12487: 49 fields, fnv 1f5c0d29
                { 12487, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 112 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 988 }, { "eff0.EffectSpellClassMask.Flags", 128 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 5 }, { "eff1.EffectSpellClassMask.Flags", 131072 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 7321: 72 fields, fnv 80d7371c
                { 7321, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 342 }, { "eff1.EffectBasePoints", -20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 8 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 118 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                // 75533: 26 fields, fnv 5234ff32
                { 75533, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 186 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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
                // 13843: 49 fields, fnv c66a1548
                { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 12982: 49 fields, fnv 78c33ea5
                { 12982, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 112 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 911 }, { "eff0.EffectSpellClassMask.Flags", 5506664021758583 }, { "eff0.EffectSpellClassMask.Flags2", 160 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            };
        }

        /// At a step's act: a wait that names a spell casts it at him, triggered; at the act of the Fireball and of
        /// the Frostfire Bolt cast in full, the buff cast at him, triggered, with whether his cast was under way, and
        /// at the bolt's, before the buff, Fingers of Frost's talent aura taken off him and a charge cast at him,
        /// triggered, with its stack, and after the buff the rolls (RollAtFullCast); at the act of the buff before the
        /// missed bolt, Wily Wits put on the Camel; at the last wait's, the by-call procs (GrantsByCall). Then whether
        /// he holds the buff and Arcane Missiles!, and the mana gone from his maximum. At each read: the same three; at
        /// the read of the bolt cast in full the charge's stack, then the charge taken off him and the talent aura cast
        /// at him, triggered; Wily Wits taken off the Camel at the missed bolt's read, and the Camel's health set back
        /// to its maximum.
        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
        {
            Seen& seen = st.seen[k];
            Step const& step = st.steps[k];
            const int64 manaGone = int64(p->GetMaxPower(POWER_MANA)) - int64(p->GetPower(POWER_MANA));
            if (!atRead)
            {
                if (step.wait && step.spell)
                {
                    p->CastSpell(p, step.spell, true);
                }
                if (k == kHardFireballStep || k == kHardBoltStep)
                {
                    seen.reads["castingAtBuff"] = p->Casting().IsNonMeleeSpellCasted(false) ? 1 : 0;
                    if (k == kHardBoltStep)
                    {
                        p->Auras().RemoveAurasDueToSpell(kFingersTalent);
                        p->CastSpell(p, kFingersOfFrost, true);
                        seen.reads["fingersAfterAct"] = FingersStack(p);
                        m_rec.Note(std::string("Fingers of Frost's talent aura on him: ") +
                                   (p->Auras().HasAura(kFingersTalent) ? "yes" : "no") + "; a charge cast on him, triggered, "
                                   "during the cast: stack " + std::to_string(seen.reads["fingersAfterAct"]));
                    }
                    p->CastSpell(p, kBrainFreeze, true);
                    m_rec.Note(std::string("his cast under way: ") + (seen.reads["castingAtBuff"] ? "yes" : "no") +
                               "; Brain Freeze's buff cast on him, triggered, during the cast");
                    if (k == kHardBoltStep)
                    {
                        RollAtFullCast(seen, p, target);
                    }
                }
                else if (k == kMissedBoltStep - 1)
                {
                    PutReadyAura(target, kWilyWits, kWilyWitsMs);
                    m_rec.Note(std::string("Wily Wits on the Camel: ") + (target->Auras().HasAura(kWilyWits) ? "yes" : "no"));
                }
                else if (k == kByCallStep)
                {
                    seen.reads["chill"] = GrantsByCall(p, target, kFrostbolt);
                    seen.reads["frostArmor"] = GrantsByCall(p, target, kFrostArmorChill);
                    m_rec.Note("cast-end procs by call, " + U(kCalls) + " each: Frostbolt " +
                               U(uint64(seen.reads["chill"])) + ", Frost Armor's Chilled " +
                               U(uint64(seen.reads["frostArmor"])));
                }
                seen.reads["buffAfterAct"] = p->Auras().HasAura(kBrainFreeze) ? 1 : 0;
                seen.reads["missilesAfterAct"] = p->Auras().HasAura(kArcaneMissilesBuff) ? 1 : 0;
                seen.reads["manaAfterAct"] = manaGone;
                m_rec.Note(std::string("right after the act: Brain Freeze's buff on him ") +
                           (seen.reads["buffAfterAct"] ? "yes" : "no") + ", Arcane Missiles! " +
                           (seen.reads["missilesAfterAct"] ? "yes" : "no") + ", mana gone " + std::to_string(manaGone));
                return;
            }
            seen.reads["buffAtRead"] = p->Auras().HasAura(kBrainFreeze) ? 1 : 0;
            seen.reads["missilesAtRead"] = p->Auras().HasAura(kArcaneMissilesBuff) ? 1 : 0;
            seen.reads["manaAtRead"] = manaGone;
            if (k == kHardBoltStep)
            {
                seen.reads["fingersAtRead"] = FingersStack(p);
                p->Auras().RemoveAurasDueToSpell(kFingersOfFrost);
                p->CastSpell(p, kFingersTalent, true);
                m_rec.Note("Fingers of Frost's stack at the read " + std::to_string(seen.reads["fingersAtRead"]) +
                           "; the charge taken off him; the talent aura on him again: " +
                           (p->Auras().HasAura(kFingersTalent) ? "yes" : "no"));
            }
            if (k == kMissedBoltStep)
            {
                target->Auras().RemoveAurasDueToSpell(kWilyWits);
            }
            target->SetHealth(target->GetMaxHealth());
        }

        std::string Own(St const& st) const override
        {
            uint32 missiles = 0, procs = 0;
            for (uint32 k = 0; k < st.steps.size(); ++k)
            {
                missiles += (Kept(st, k, "missilesAfterAct") == 1 ? 1 : 0) +
                            (Kept(st, k, "missilesAtRead") == 1 ? 1 : 0);
                if (st.steps[k].spell == kFrostbolt && IsCast(st.steps[k]) && Kept(st, k, "buffAfterAct") == 0 &&
                    Kept(st, k, "buffAtRead") == 1)
                {
                    ++procs;
                }
            }
            std::string instant, used;
            bool instantOk = true, usedOk = true;
            for (uint32 k : { kInstantBoltStep, kInstantFireballStep, kMissedBoltStep })
            {
                const bool fast = k < st.seen.size() && st.seen[k].goSeen && GoInFirstWindow(st, k) &&
                                  Kept(st, k, "manaAfterAct") == 0;
                const bool gone = Kept(st, k, "buffAfterAct") == 0;
                instant += (instant.empty() ? "" : ",") + std::string(fast ? "1" : "0");
                used += (used.empty() ? "" : ",") + std::string(gone ? "1" : "0");
                instantOk = instantOk && fast;
                usedOk = usedOk && gone;
            }
            const bool missed = st.seen.size() > kMissedBoltStep && st.seen[kMissedBoltStep].missed;
            std::string hard, kept;
            bool hardOk = true, keptOk = true;
            for (uint32 k : { kHardFireballStep, kHardBoltStep })
            {
                const bool slow = st.seen.size() > k && st.seen[k].goSeen && !GoInFirstWindow(st, k) &&
                                  Kept(st, k, "castingAtBuff") == 1 && Kept(st, k, "manaAtRead") > 0;
                const bool held = Kept(st, k, "buffAtRead") == 1;
                hard += (hard.empty() ? "" : ",") + std::string(slow ? "1" : "0");
                kept += (kept.empty() ? "" : ",") + std::string(held ? "1" : "0");
                hardOk = hardOk && slow;
                keptOk = keptOk && held;
            }
            const int64 fingersAct = Kept(st, kHardBoltStep, "fingersAfterAct");
            const int64 fingersRead = Kept(st, kHardBoltStep, "fingersAtRead");
            const bool fingers = fingersAct >= 1 && fingersRead == fingersAct;
            const int64 sheet = Kept(st, kHardBoltStep, "sheet");
            const int64 hitShare = Kept(st, kHardBoltStep, "hitShare");
            const bool crit = Kept(st, kHardBoltStep, "rollHeld") == 1 && sheet > 0 && hitShare >= 0 &&
                              (hitShare > sheet ? hitShare - sheet : sheet - hitShare) <= kRollTolerance;
            const int64 after = Kept(st, kAfterStep, "manaAtRead");
            const int64 chill = Kept(st, kByCallStep, "chill");
            const int64 frostArmor = Kept(st, kByCallStep, "frostArmor");
            auto shown = [](int64 v) { return v == kNone ? std::string("none") : std::to_string(v); };
            const std::string value = "instant=" + instant + ",used=" + used + ",missed=" + (missed ? "1" : "0") +
                                      ",hard=" + hard + ",kept=" + kept + ",fingers=" + shown(fingersAct) + ":" +
                                      shown(fingersRead) + ",crit=" + shown(sheet) + ":" + shown(hitShare) +
                                      ",after=" + shown(after) + ",missiles=" + U(missiles) + ",procs=" + U(procs) +
                                      ",chill=" + shown(chill) + ",frostArmor=" + shown(frostArmor);
            const bool ok = instantOk && usedOk && missed && hardOk && keptOk && fingers && crit && after > 0 &&
                            missiles == 0 && chill >= 1 && frostArmor == 0;
            const std::string detail = "the instant Fireball and Frostfire Bolts, the missed one too, free and taking "
                                       "Brain Freeze's buff as they are cast, the bolt after them paying; the Fireball "
                                       "and the Frostfire Bolt cast in full keeping the buff that came during their "
                                       "cast, and the bolt the Fingers of Frost charge, its crit chance not raised "
                                       "by Shatter, within " + U(uint32(kRollTolerance)) + "; no Arcane Missiles! in " +
                                       U(uint32(st.steps.size())) + " steps; by call, the buff from Frostbolt and none "
                                       "from Frost Armor's Chilled)";
            return ok ? value + "(OK: " + detail : "BUG(" + value + ": " + detail;
        }

    private:
        static constexpr uint32 kFrostbolt = 116;
        static constexpr uint32 kFireball = 133;
        static constexpr uint32 kFrostfireBolt = 44614;
        static constexpr uint32 kBrainFreeze = 57761;
        static constexpr uint32 kArcaneMissilesBuff = 79683;
        static constexpr uint32 kFrostArmorChill = 7321;
        static constexpr uint32 kWilyWits = 75533;
        static constexpr uint32 kPrecision = 13843;
        static constexpr uint32 kFingersOfFrost = 44544;
        static constexpr uint32 kFingersTalent = 83074;
        static constexpr uint32 kShatter = 12982;
        static constexpr int32 kWilyWitsMs = 5000;
        static constexpr uint32 kBolts = 8;
        static constexpr uint32 kCalls = 40;
        static constexpr uint32 kRolls = 2000;
        static constexpr int32 kRollCritPoints = 20;
        static constexpr int64 kRollTolerance = 350;
        static constexpr uint32 kInstantBoltStep = 9;
        static constexpr uint32 kHardFireballStep = 11;
        static constexpr uint32 kInstantFireballStep = 12;
        static constexpr uint32 kAfterStep = 13;
        static constexpr uint32 kHardBoltStep = 14;
        static constexpr uint32 kMissedBoltStep = 16;
        static constexpr uint32 kByCallStep = 17;
        static constexpr int64 kNone = -1;

        /// The stack of Fingers of Frost (44544) he holds; 0 for none.
        static int64 FingersStack(Player* p)
        {
            SpellAuraHolder* holder = p->Auras().GetSpellAuraHolder(kFingersOfFrost);
            return holder ? int64(holder->GetStackAmount()) : 0;
        }

        /// With Shatter's second rank cast at him, triggered, and the crit aura at kRollCritPoints: his crit chance
        /// for Frostfire Bolt's first school, and kRolls rolls of UnitCombat::IsSpellCrit for the bolt at the Camel,
        /// while his own bolt is cast; then Shatter taken off him and the crit aura set back to its points.
        void RollAtFullCast(Seen& seen, Player* p, Creature* target)
        {
            SpellEntry const* bolt = sSpellStore.LookupEntry(kFrostfireBolt);
            if (!bolt)
            {
                return;
            }
            p->CastSpell(p, kShatter, true);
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
            seen.reads["rollHeld"] = p->Auras().HasAura(kFingersOfFrost) && p->Auras().HasAura(kBrainFreeze) && p->Auras().HasAura(kShatter) &&
                                     p->Casting().IsNonMeleeSpellCasted(false) ? 1 : 0;
            uint32 hits = 0;
            for (uint32 roll = 0; roll < kRolls; ++roll)
            {
                hits += p->Combat().IsSpellCrit(target, bolt, mask) ? 1 : 0;
            }
            p->Auras().RemoveAurasDueToSpell(kCritAura);
            if (points)
            {
                p->CastCustomSpell(p, kCritAura, &points, NULL, NULL, true);
            }
            p->Auras().RemoveAurasDueToSpell(kShatter);
            seen.reads["sheet"] = int64(std::lround(sheet * 100.0f));
            seen.reads["hitShare"] = int64(hits) * 10000 / kRolls;
            m_rec.Note(std::string("Fingers of Frost, Brain Freeze's buff and Shatter on him, his bolt under way: ") +
                       (seen.reads["rollHeld"] ? "yes" : "no") + "; the Camel " +
                       (target->Auras().IsFrozen() ? "frozen" : "not frozen") + "; his crit chance for the bolt " +
                       U(uint64(seen.reads["sheet"])) + " hundredths of a percent with the crit aura at " +
                       std::to_string(kRollCritPoints) + "; of " + U(kRolls) + " IsSpellCrit rolls " + U(hits) +
                       " crit; Shatter on him after: " + (p->Auras().HasAura(kShatter) ? "yes" : "no"));
        }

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

        /// Whether the SPELL_GO of step k's own spell came in the step's first window, the one its act opens.
        bool GoInFirstWindow(St const& st, uint32 k) const
        {
            const Trace::Roles roles = RolesAt(st, st.steps[k].target);
            for (Recorder::Seen const* go : m_rec.SeenIn("step" + U(k + 1), SMSG_SPELL_GO))
            {
                std::string text;
                uint32 spell = 0;
                if (!go->payload.empty() &&
                    Trace::DecodeSpellCast(true, &go->payload[0], go->payload.size(), roles, text) &&
                    sscanf(text.c_str(), "spell=%u", &spell) == 1 && spell == st.steps[k].spell)
                {
                    return true;
                }
            }
            return false;
        }

        /// Of kCalls cast-end procs of `spellId` on him by call, each made with Brain Freeze's buff taken off him
        /// first, the ones that left him holding it; it is taken off at the end.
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
                p->Auras().RemoveAurasDueToSpell(kBrainFreeze);
                p->Auras().ProcDamageAndSpell(target, PROC_FLAG_SUCCESSFUL_NEGATIVE_SPELL_HIT, PROC_FLAG_NONE, PROC_EX_CAST_END,
                                      0, BASE_ATTACK, info);
                grants += p->Auras().HasAura(kBrainFreeze) ? 1 : 0;
            }
            p->Auras().RemoveAurasDueToSpell(kBrainFreeze);
            return grants;
        }
    };

    /**
     * S1480 `mage-frost-brain-freeze-t10`: Item - Mage T10 2P Bonus (70752) and Brain Freeze's buff (57761) put on a
     * staged mage by call, as the GM aura command puts them, with himself as their caster, with Fireball (133) learned,
     * the crit aura at -100 and Precision (13843) put on him, so the Fireball neither crits nor misses a level-85 Camel.
     * His mana is set to its maximum before each cast, and each read sets the Camel's health back to its maximum. Steps:
     *  1. a wait at whose act the bonus and the buff are put on him;
     *  2. a Fireball the buff makes instant, which uses the buff up: at its read he holds Pushing the Limit (70753);
     *  3. a wait at whose act Pushing the Limit and the bonus are taken off him by call and the buff is put on him
     *     again;
     *  4. a Fireball the buff makes instant: no Pushing the Limit follows;
     *  5. a wait that ends the run.
     *
     * `brainFreezeT10`: `first=<step 2: 1 when he held the bonus, 1 when the buff was gone right after the cast's act,
     * 1 when he held Pushing the Limit at the read>,second=<step 4: 0 when he held the bonus, 1 when the buff was gone
     * right after the cast's act, 0 when he held Pushing the Limit right after it, 0 at the read>`. OK at
     * `first=1:1:1,second=0:1:0:0`: the buff used up by a mage holding the bonus gives Pushing the Limit, and the same
     * buff used up without the bonus gives nothing.
     */
    class MageFrostBrainFreezeT10 : public MageProcScenario
    {
    public:
        MageFrostBrainFreezeT10() : MageProcScenario("mage-frost-brain-freeze-t10", 1480, "brainFreezeT10") {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override { return std::vector<std::pair<uint32, uint32> >(); }
        std::vector<uint32> Spells() const override { return { kFireball }; }
        uint32 Watched() const override { return kPushingTheLimit; }
        bool NotesBeforeStep() const override { return true; }
        int32 NonCritAuraPoints() const override { return -100; }
        uint32 CasterAura() const override { return kPrecision; }
        bool CasterAuraPut() const override { return true; }
        uint32 CastEveryMs() const override { return 3800; }
        uint32 CastReadMs() const override { return 3500; }

        std::vector<Step> Steps() const override
        {
            std::vector<Step> steps;
            steps.push_back(Wait(300));
            steps.push_back(Cast(kFireball, false));
            steps.push_back(Wait(300));
            steps.push_back(Cast(kFireball, false));
            steps.push_back(Wait(300));
            return steps;
        }

        std::vector<SpellPrint> Prints() const override
        {
            return {
                // 133: 26 fields, fnv 81dba6e7
                { 133, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 13 }, { "eff0.EffectBonusCoefficient", 1067332927 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 9 }, { "eff0.EffectRealPointsPerLevel", 1058642330 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 57761: 49 fields, fnv 704e7b99
                { 57761, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -1000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 17592186044417 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", -100000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 10 }, { "eff1.EffectSpellClassMask.Flags", 17592186044417 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 13843: 49 fields, fnv c66a1548
                { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 70752: Item - Mage T10 2P Bonus
                { 70752, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 288230376151711744 }, { "eff0.EffectTriggerSpell", 4294967295 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 70753: Pushing the Limit
                { 70753, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 65 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // the holders a staged mage carries that can proc, and what they cast
                // 79684: 26 fields, fnv 8068d7f8
                { 79684, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 79683 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 79683: 26 fields, fnv 0d0f7f9c
                { 79683, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 71761: 26 fields, fnv 6b2bec1a
                { 71761, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 71757 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 71757: 26 fields, fnv 73f2d232
                { 71757, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1468 }, { "eff0.EffectBonusCoefficient", 1073985094 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 273 }, { "eff0.EffectRealPointsPerLevel", 1110704128 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 70752's effect 0 trigger: -1 in the client's data, absent from the store
                { 0xFFFFFFFFu, { { "absent", 1 } } },
            };
        }

        /// At a step's act: at the first wait's, the bonus and the buff put on him by call with himself as their
        /// caster; at the second wait's, Pushing the Limit and the bonus taken off him by call and the buff put on him
        /// again; then whether he holds the bonus, the buff and Pushing the Limit. At each read: the buff and Pushing
        /// the Limit, and the Camel's health set back to its maximum.
        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
        {
            Seen& seen = st.seen[k];
            if (!atRead)
            {
                if (k == kPutStep)
                {
                    PutAura(p, kT10Bonus, p);
                    PutAura(p, kBrainFreeze, p);
                }
                else if (k == kAgainStep)
                {
                    p->Auras().RemoveAurasDueToSpell(kPushingTheLimit);
                    p->Auras().RemoveAurasDueToSpell(kT10Bonus);
                    PutAura(p, kBrainFreeze, p);
                }
                seen.reads["bonusAfterAct"] = p->Auras().HasAura(kT10Bonus) ? 1 : 0;
                seen.reads["buffAfterAct"] = p->Auras().HasAura(kBrainFreeze) ? 1 : 0;
                seen.reads["pushingAfterAct"] = p->Auras().HasAura(kPushingTheLimit) ? 1 : 0;
                m_rec.Note(std::string("right after the act: the T10 bonus on him ") +
                           (seen.reads["bonusAfterAct"] ? "yes" : "no") + ", Brain Freeze's buff " +
                           (seen.reads["buffAfterAct"] ? "yes" : "no") + ", Pushing the Limit " +
                           (seen.reads["pushingAfterAct"] ? "yes" : "no"));
                return;
            }
            seen.reads["buffAtRead"] = p->Auras().HasAura(kBrainFreeze) ? 1 : 0;
            seen.reads["pushingAtRead"] = p->Auras().HasAura(kPushingTheLimit) ? 1 : 0;
            target->SetHealth(target->GetMaxHealth());
        }

        std::string Own(St const& st) const override
        {
            const bool firstBonus = Kept(st, kFirstFireball, "bonusAfterAct") == 1;
            const bool firstUsed = Kept(st, kFirstFireball, "buffAfterAct") == 0;
            const bool firstPushing = Kept(st, kFirstFireball, "pushingAtRead") == 1;
            const bool secondBonus = Kept(st, kSecondFireball, "bonusAfterAct") == 1;
            const bool secondUsed = Kept(st, kSecondFireball, "buffAfterAct") == 0;
            const bool secondAct = Kept(st, kSecondFireball, "pushingAfterAct") == 1;
            const bool secondRead = Kept(st, kSecondFireball, "pushingAtRead") == 1;
            auto flag = [](bool v) { return std::string(v ? "1" : "0"); };
            const std::string value = "first=" + flag(firstBonus) + ":" + flag(firstUsed) + ":" + flag(firstPushing) +
                                      ",second=" + flag(secondBonus) + ":" + flag(secondUsed) + ":" +
                                      flag(secondAct) + ":" + flag(secondRead);
            const bool ok = firstBonus && firstUsed && firstPushing && !secondBonus && secondUsed && !secondAct &&
                            !secondRead;
            const std::string detail = "a Fireball the buff made instant used it up and gave Pushing the Limit to the "
                                       "mage holding the T10 bonus, and gave none once the bonus was off him)";
            return ok ? value + "(OK: " + detail : "BUG(" + value + ": " + detail;
        }

    private:
        static constexpr uint32 kFireball = 133;
        static constexpr uint32 kBrainFreeze = 57761;
        static constexpr uint32 kT10Bonus = 70752;
        static constexpr uint32 kPushingTheLimit = 70753;
        static constexpr uint32 kPrecision = 13843;
        static constexpr uint32 kPutStep = 0;
        static constexpr uint32 kFirstFireball = 1;
        static constexpr uint32 kAgainStep = 2;
        static constexpr uint32 kSecondFireball = 3;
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
    };

    void RegisterMageBrainFreezeScenarios(Runner& r)
    {
        r.Register(new MageFrostBrainFreeze());
        r.Register(new MageFrostBrainFreezeT10());
    }
}
