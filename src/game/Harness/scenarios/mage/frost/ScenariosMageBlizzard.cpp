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
 * @file ScenariosMageBlizzard.cpp
 * @brief Scenarios mirroring `spells/classes/mage/frost/Blizzard.cpp`: MageFrostBlizzardHaste (1022).
 */

namespace Harness
{
    using namespace MageScenarios;

    /**
     * S1022 `mage-frost-blizzard-haste`: Blizzard (10) channelled under haste, with Ice Shards 2's chill, on a staged
     * Frost mage: Piercing Ice 1 (talent 11157), then Ice Shards 2 (12487) and Blizzard learned, kHasteRating spell
     * haste rating (24.9966% haste). Blizzard's haste takes both its period and its duration: its 1000 ms period and
     * its 8000 ms channel become 800 and 6400, eight ticks of 42208, each (508 + int(1197 x 0.162)) x 1.25 = 876 (Frost
     * Specialization's 1.25); Ice Shards 2 has each tick chill its target with 12485 (-40% movement speed). Steps:
     *  1. a wait at whose act he casts Blizzard at the Camel's point; at its read, the channel's holder on him: the
     *     period of its periodic effect and its full duration;
     *  2. a wait, at whose act the Camel's 12485 is read;
     *  3. a wait past the channel's end.
     *
     * `blizzard`: `ticks=<the 42208 hits at the Camel in the steps' windows, joined by +>,period=<p>,duration=<d>,
     * chilled=<12485's effect-0 amount on the Camel at step 2>`; OK at eight ticks of 876 (one point either side), none
     * a crit, `period=800`, `duration=6400` and `chilled=-40`.
     */
    class MageFrostBlizzardHaste : public MageFrostProofScenario
    {
    public:
        MageFrostBlizzardHaste() : MageFrostProofScenario("mage-frost-blizzard-haste", 1022, "blizzard") {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override { return { { 11157, 0 } }; }
        std::vector<uint32> Spells() const override { return { kBlizzard, kIceShards }; }
        int32 HasteRating() const override { return kHasteRating; }

        std::vector<Step> Steps() const override
        {
            Step blizzard = Wait(kChillReadMs);
            blizzard.spell = kBlizzard;
            return { blizzard, Wait(kChannelEndMs), Wait(kWaitMs) };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return ProofPrints({
                // 10: 49 fields, fnv 5c992065
                { 10, { { "eff0.present", 1 }, { "eff0.Effect", 27 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectBonusCoefficient", 1039382086 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.EffectRealPointsPerLevel", 1036831949 }, { "eff0.ImplicitTarget_0", 28 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 23 }, { "eff1.EffectAuraPeriod", 1000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 42208 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 42208: 26 fields, fnv 6c68b897
                { 42208, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 36 }, { "eff0.EffectBonusCoefficient", 1042670420 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.EffectRadiusIndex_1", 14 }, { "eff0.EffectRealPointsPerLevel", 1036831949 }, { "eff0.ImplicitTarget_0", 76 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 12485: 49 fields, fnv 3e9d5de6
                { 12485, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 118 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                // 12487: 49 fields, fnv 1f5c0d29
                { 12487, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 112 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 988 }, { "eff0.EffectSpellClassMask.Flags", 128 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 5 }, { "eff1.EffectSpellClassMask.Flags", 131072 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 11151: 26 fields, fnv 4b0a6fa0
                { 11151, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 17592186175520 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
        }

        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
        {
            std::map<std::string, int64>& reads = st.seen[k].reads;
            if (!atRead && k == kBlizzardStep)
            {
                ReadyToCast(p);
                CastAtPoint(p, kBlizzard, target->Where().X(), target->Where().Y(), target->Where().Z(), uint8(k + 1));
            }
            else if (atRead && k == kBlizzardStep)
            {
                int32 period = 0, timer = 0, duration = 0, maxDuration = 0;
                const bool channel = PeriodicOf(p, kBlizzard, period, timer, duration, maxDuration);
                reads["period"] = channel ? int64(period) : kAbsent;
                reads["duration"] = channel ? int64(maxDuration) : kAbsent;
                char buf[192];
                snprintf(buf, sizeof(buf),
                         "his %u: period %lld, duration %d of %lld; cast-speed field %.6f, cast-haste field %.6f",
                         kBlizzard, (long long)reads["period"], duration, (long long)reads["duration"],
                         p->GetFloatValue(UNIT_MOD_CAST_SPEED), p->GetFloatValue(UNIT_MOD_CAST_HASTE));
                m_rec.Note(buf);
            }
            else if (!atRead && k == kChillStep)
            {
                reads["chilled"] = EffectAmount(target, kChill, 0);
                m_rec.Note(U(kChill) + " on the Camel: " + HolderOf(target, kChill) + "; its effect 0 " +
                           Shown(reads["chilled"]));
            }
        }

        std::string Own(St const& st) const override
        {
            if (st.steps.size() != kSteps || st.seen.size() != kSteps)
            {
                return "BUG(the steps did not run)";
            }
            bool crit = false;
            const std::vector<uint32> ticks = DamageOf(st, kBlizzardDamage, 0, uint32(kSteps - 1), 0, crit);
            bool ticksOk = ticks.size() == kTicks && !crit;
            for (size_t i = 0; i < ticks.size(); ++i)
            {
                ticksOk = ticksOk && InBand(ticks[i], kTick, kTick);
            }
            const int64 period = Kept(st, kBlizzardStep, "period");
            const int64 duration = Kept(st, kBlizzardStep, "duration");
            const int64 chilled = Kept(st, kChillStep, "chilled");
            const std::string value = "ticks=" + Plus(ticks) + ",period=" + Shown(period) + ",duration=" +
                                      Shown(duration) + ",chilled=" + Shown(chilled);
            const bool ok = ticksOk && period == 800 && duration == 6400 && chilled == -40;
            const std::string detail = "wanted " + U(kTicks) + " ticks of " + U(kTick) + ", no crit, the period 800 "
                                       "and the channel 6400 ms under the haste, and Ice Shards 2's chill -40 on the "
                                       "Camel" + (crit ? std::string("; a tick crit") : std::string()) + ")";
            return ok ? value + "(OK: " + detail : "BUG(" + value + ": " + detail;
        }

    private:
        static constexpr uint32 kBlizzard = 10;
        static constexpr uint32 kBlizzardDamage = 42208;
        static constexpr uint32 kIceShards = 12487;
        static constexpr uint32 kChill = 12485;
        static constexpr int32 kHasteRating = 3201;
        static constexpr uint32 kTicks = 8;
        static constexpr uint32 kTick = 876;
        static constexpr uint32 kChillReadMs = 3000;
        static constexpr uint32 kChannelEndMs = 4700;
        static constexpr uint32 kWaitMs = 1000;
        static constexpr uint32 kBlizzardStep = 0;
        static constexpr uint32 kChillStep = 1;
        static constexpr size_t kSteps = 3;
    };

    void RegisterMageBlizzardScenarios(Runner& r)
    {
        r.Register(new MageFrostBlizzardHaste());
    }
}
