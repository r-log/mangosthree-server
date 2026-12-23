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
#include "entities/player/inventory/InventoryMgr.h"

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
 * @file ScenariosMageConjureRefreshment.cpp
 * @brief Scenarios mirroring `spells/classes/mage/arcane/ConjureRefreshment.cpp`: MageArcaneConjureRefreshment (1486).
 */

namespace Harness
{
    using namespace MageScenarios;

    /**
     * S1486 `mage-arcane-conjure-refreshment`: Conjure Refreshment (42955) on a staged Arcane mage of level 85. Its one
     * effect is a dummy at himself: the unit target's level picks the conjured food (the Conjured Mana Cake, 65499, from
     * level 85) and the effect makes 20 of it in his bags. Staged with Improved Counterspell (11255, rank 1 of 2, an
     * Arcane talent that touches none of these spells), so the stage learns the Arcane tree's spells; Conjure Refreshment
     * learned through Player::learnSpell, as the stage learns its spells. One step: Conjure Refreshment cast by him at
     * himself, triggered, read kReadMs after it. At the read the scenario keeps how many Conjured Mana Cakes he holds.
     *
     * `refreshment`: `food=<the Conjured Mana Cakes he holds at the read>`. OK at food=20.
     */
    class MageArcaneConjureRefreshment : public MageArcaneProofScenario
    {
    public:
        MageArcaneConjureRefreshment() : MageArcaneProofScenario("mage-arcane-conjure-refreshment", 1486, "refreshment") {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override { return { { 9166, 0 } }; }
        std::vector<uint32> Spells() const override { return { kConjureRefreshment }; }
        uint32 CastReadMs() const override { return kReadMs; }

        std::vector<Step> Steps() const override
        {
            return { SelfAura(kConjureRefreshment, kEveryMs) };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return ArcanePrints({
                // 42955: 26 fields
                { 42955, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 11255: 26 fields, fnv cb63d629
                { 11255, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 18469 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 18469: 26 fields, fnv 3204750c
                { 18469, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 27 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
        }

        /// At the read: the Conjured Mana Cakes (65499) he holds, kept in Seen::reads.
        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*target*/) override
        {
            if (!atRead)
            {
                return;
            }
            std::map<std::string, int64>& reads = st.seen[k].reads;
            reads["food"] = int64(p->GetInventoryMgr().GetItemCount(kConjuredManaCake));
            m_rec.Note("at the read: he holds " + Num(reads["food"]) + " of " + U(kConjuredManaCake));
        }

        std::string Own(St const& st) const override
        {
            if (st.steps.size() != kSteps)
            {
                return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
            }
            const int64 food = Kept(st, 0, "food");
            const bool ok = food == kStack;
            return (ok ? "OK(" : "BUG(") + std::string("food=") + Num(food) + "; the " + U(kConjuredManaCake) +
                   " he holds " + U(kReadMs) + " ms after the cast, " + U(uint32(kStack)) + " wanted, the stack the dummy sets)";
        }

    private:
        static constexpr uint32 kConjureRefreshment = 42955;
        static constexpr uint32 kConjuredManaCake = 65499;
        static constexpr int64 kStack = 20;
        static constexpr uint32 kEveryMs = 2500;
        static constexpr uint32 kReadMs = 400;
        static constexpr size_t kSteps = 1;
    };

    void RegisterMageConjureRefreshmentScenarios(Runner& r)
    {
        r.Register(new MageArcaneConjureRefreshment());
    }
}
