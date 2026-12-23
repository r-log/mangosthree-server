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
 * @file ScenariosMageMageWard.cpp
 * @brief Scenarios mirroring `spells/classes/mage/arcane/MageWard.cpp`: MageFireMageWardBreak (982).
 */

namespace Harness
{
    using namespace MageScenarios;

    /**
     * S982 `mage-fire-mage-ward-break`: Molten Shields (11094) on a staged Fire mage, staged as 981 with Molten Shields
     * as the sixteenth point: "your Blazing Speed also removes any movement slowing effects when triggered and is also
     * triggered any time Mage Ward dissipates from absorbing damage". Steps:
     *  1. his Frostfire Bolt at himself, whose slow he then holds;
     *  2. Blazing Speed at himself: with Molten Shields its snare dispel holds 100, so the slow goes;
     *  3. Mage Ward (543) at himself, kWardEveryMs before the next step, so step 2's Blazing Speed has run out by then;
     *  4. the Camel's blow of kBlow fire damage at him: the ward absorbs its whole amount and is removed as broken, and
     *     the rest reaches him;
     *  5. Mage Ward at himself again, its cooldown taken off by call first, left to run out its 30 s;
     *  6. his health set to its maximum kExpireEveryMs after step 5, once the ward has run out, for a read.
     *
     * `ward`: `dispel=<gone when Frostfire Bolt is off him at step 2's read, else kept>,ward=<broken when step 3's ward
     * is off him at the blow's read and his health fell by the blow less that ward's amount, else held>,speed=<up when
     * the blow's windows sent Blazing Speed and it is on him at the blow's read, else none>,expire=<silent when no
     * Blazing Speed went in the windows of steps 5 and 6, step 5's ward was on him right after its cast, and neither
     * a ward nor Blazing Speed is on him at step 6's read, else cast>`; OK at gone, broken, up and silent, with
     * Frostfire Bolt on him at step 1's read.
     */
    class MageFireMageWardBreak : public MageMoltenShieldsScenario
    {
    public:
        MageFireMageWardBreak() : MageMoltenShieldsScenario("mage-fire-mage-ward-break", 982, "ward") {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override
        {
            std::vector<std::pair<uint32, uint32> > talents = FireTalents();
            talents.push_back(std::make_pair(kMoltenShieldsTalent, 0u));
            return talents;
        }

        std::vector<Step> Steps() const override
        {
            Step secondWard = SelfAura(kMageWard, kExpireEveryMs);
            secondWard.clearCooldown = true;
            return { SelfAura(kFrostfireBolt), SelfAura(kBlazingSpeed), SelfAura(kMageWard, kWardEveryMs),
                     Blow(kBlow, SPELL_SCHOOL_MASK_FIRE, kBlowEveryMs), secondWard, FullHealth(kLastEveryMs) };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return SharedPrints({
                // 543: 49 fields, fnv 94d386bd
                { 543, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 165 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 84 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAmplitude", 1065353216 }, { "eff1.EffectAura", 74 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 4 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
        }

        uint32 Watched() const override { return kBlazingSpeed; }

        std::string Own(St const& st) const override
        {
            if (st.steps.size() != kSteps)
            {
                return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
            }
            Seen const& blow = st.seen[kBlowStep];
            const int64 wardAmount = ReadAt(st, kWardStep, "ward");
            const int64 fell = int64(blow.healthBefore) - int64(blow.healthAfter);
            const bool slowed = ReadAt(st, kSlowStep, "slow") == 1;
            const bool gone = ReadAt(st, kDispelStep, "slow") == 0;
            const bool broken = wardAmount > 0 && blow.read && ReadAt(st, kBlowStep, "ward") == -1 &&
                                fell == int64(kBlow) - wardAmount;
            const bool up = Triggered(blow, kBlazingSpeed) && ReadAt(st, kBlowStep, "speed") == 1;
            const bool silent = !Triggered(st.seen[kExpireStep], kBlazingSpeed) &&
                                !Triggered(st.seen[kLastStep], kBlazingSpeed) && ReadAt(st, kExpireStep, "wardAtCast") > 0 &&
                                ReadAt(st, kLastStep, "ward") == -1 && ReadAt(st, kLastStep, "speed") == 0;
            const std::string value = std::string("dispel=") + (gone ? "gone" : "kept") + ",ward=" +
                                      (broken ? "broken" : "held") + ",speed=" + (up ? "up" : "none") + ",expire=" +
                                      (silent ? "silent" : "cast");
            const std::string detail = U(kFrostfireBolt) + " on him at step 1's read " + (slowed ? "yes" : "no") +
                                       "; the ward's amount at step 3's read " + std::to_string(wardAmount) +
                                       ", his health around the blow of " + U(kBlow) + " " + U(blow.healthBefore) + "->" +
                                       U(blow.healthAfter) + " (fell " + std::to_string(fell) + "); " + U(kBlazingSpeed) +
                                       " on him at the blow's read: " + blow.holder + "; the ward right after step 5's cast " +
                                       std::to_string(ReadAt(st, kExpireStep, "wardAtCast")) + ", at step 6's read " +
                                       std::to_string(ReadAt(st, kLastStep, "ward")) + ", and " + U(kBlazingSpeed) +
                                       " at step 6's read " + st.seen[kLastStep].holder;
            return value + (slowed && gone && broken && up && silent ? "(OK: " : "(BUG: ") + detail + ")";
        }

    private:
        static constexpr uint32 kMoltenShieldsTalent = 10543;
        static constexpr uint32 kBlow = 4000;
        static constexpr uint32 kWardEveryMs = 6000;
        static constexpr uint32 kBlowEveryMs = 4100;
        static constexpr uint32 kExpireEveryMs = 31000;
        static constexpr uint32 kLastEveryMs = 1000;
        static constexpr size_t kSteps = 6;
        static constexpr uint32 kSlowStep = 0;
        static constexpr uint32 kDispelStep = 1;
        static constexpr uint32 kWardStep = 2;
        static constexpr uint32 kBlowStep = 3;
        static constexpr uint32 kExpireStep = 4;
        static constexpr uint32 kLastStep = 5;
    };

    void RegisterMageMageWardScenarios(Runner& r)
    {
        r.Register(new MageFireMageWardBreak());
    }
}
