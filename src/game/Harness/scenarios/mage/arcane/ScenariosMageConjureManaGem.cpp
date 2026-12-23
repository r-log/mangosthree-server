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
 * @file ScenariosMageConjureManaGem.cpp
 * @brief Scenarios mirroring `spells/classes/mage/arcane/ConjureManaGem.cpp`: MageArcaneConjureManaGem (1485).
 */

namespace Harness
{
    using namespace MageScenarios;

    /**
     * S1485 `mage-arcane-conjure-mana-gem`: Conjure Mana Gem (759) on a staged Arcane mage of level 85. Its first
     * effect creates a Mana Gem (36799) in his bags; its second is a dummy whose base points name 54408, which restores
     * the charges of a Mana Gem he holds. The dummy casts 54408 at himself only when the gem he holds is short of
     * charges: with its charges full it ends there and casts nothing, and a second gem is not made, since a mage holds one
     * Mana Gem at a time (item limit category 4). Staged with Improved Counterspell (11255, rank 1 of 2, an Arcane
     * talent that touches none of these spells), so the stage learns the Arcane tree's spells; Conjure Mana Gem learned
     * through Player::learnSpell, as the stage learns its spells. Each cast is his triggered self-cast, its cooldown taken
     * off him by call first; the use of the gem is his client's (UseItemAsClient), which the server refuses at full mana.
     * Steps, kEveryMs apart:
     *  1. Conjure Mana Gem, which makes the gem;
     *  2. Conjure Mana Gem again, the gem's charges full: no second gem, and no 54408 goes off (the dummy returns;
     *     54408 would also refuse a full gem, so this step does not prove the dummy's guard: step 5 does);
     *  3. a wait: right after it, his mana set to half his maximum by call;
     *  4. the gem used (Replenish Mana, 5405), its cooldown taken off him by call first: one charge fewer;
     *  5. Conjure Mana Gem again: 54408 is cast at him and the gem's charges are full again, still one gem.
     * At each read the scenario keeps how many Mana Gems he holds, whether its charges are full, the charges it holds and
     * its charges when full.
     *
     * `conjure`: `made=<gems>@<charges>of<full>,again=<gems>@<charges>of<full>/<1 when 54408 was cast in step
     * 2>,used=<gems>@<charges>of<full>,recharged=<gems>@<charges>of<full>/<1 when 54408 was cast in step 5>`. OK at
     * one gem with its charges full at the reads of steps 1, 2 and 5 and one charge fewer at step 4's read, and 54408's
     * SMSG_SPELL_GO in step 5 and in neither of steps 1 and 2 (the charges counted as the item holds them, the full count
     * the gem's own).
     */
    class MageArcaneConjureManaGem : public MageArcaneProofScenario
    {
    public:
        MageArcaneConjureManaGem() : MageArcaneProofScenario("mage-arcane-conjure-mana-gem", 1485, "conjure") {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override { return { { 9166, 0 } }; }
        std::vector<uint32> Spells() const override { return { kConjureManaGem }; }
        uint32 CastEveryMs() const override { return kEveryMs; }
        uint32 CastReadMs() const override { return kReadMs; }

        std::vector<Step> Steps() const override
        {
            Step conjure = SelfAura(kConjureManaGem, kEveryMs);
            conjure.clearCooldown = true;
            Step gem = ItemUseStep(kManaGem, kReplenishMana, kEveryMs);
            gem.clearCooldown = true;
            return { conjure, conjure, Wait(kEveryMs), gem, conjure };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return ArcanePrints({
                // 759: 49 fields
                { 759, { { "eff0.present", 1 }, { "eff0.Effect", 24 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectItemType", 36799 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 54408 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 54408: 26 fields
                { 54408, { { "eff0.present", 1 }, { "eff0.Effect", 66 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectItemType", 36799 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 5405: 26 fields, fnv 3e48a6cf
                { 5405, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 389 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 21 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 11255: 26 fields, fnv cb63d629
                { 11255, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 18469 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 18469: 26 fields, fnv 3204750c
                { 18469, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 27 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
        }

        /// At step 3's act his mana is set to half his maximum, so the server takes the gem's use. At each read: the gems
        /// he holds, whether the gem's charges are full, and the charges of its use of 5405 as the item holds them and as
        /// its template gives them, kept in Seen::reads.
        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*target*/) override
        {
            if (!atRead)
            {
                if (k == kWaitStep)
                {
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA) / 2);
                    m_rec.Note("his mana set to half his maximum by call: " + U(p->GetPower(POWER_MANA)) + " of " +
                               U(p->GetMaxPower(POWER_MANA)));
                }
                return;
            }
            std::map<std::string, int64>& reads = st.seen[k].reads;
            Item* gem = p->GetInventoryMgr().GetItemByEntry(kManaGem);
            reads["gems"] = int64(p->GetInventoryMgr().GetItemCount(kManaGem));
            reads["full"] = gem ? (gem->HasMaxCharges() ? 1 : 0) : -1;
            reads["left"] = -1;
            reads["of"] = -1;
            for (int i = 0; gem && i < MAX_ITEM_PROTO_SPELLS; ++i)
            {
                if (gem->GetProto()->Spells[i].SpellId == kReplenishMana)
                {
                    const int64 held = gem->GetSpellCharges(uint8(i));
                    const int64 given = gem->GetProto()->Spells[i].SpellCharges;
                    reads["left"] = held < 0 ? -held : held;
                    reads["of"] = given < 0 ? -given : given;
                }
            }
            m_rec.Note("at the read: he holds " + Num(reads["gems"]) + " of " + U(kManaGem) + ", its charges " + Num(reads["left"]) +
                       " of " + Num(reads["of"]) + ", " + (reads["full"] == 1 ? "full" : reads["full"] == 0 ? "not full" : "no gem"));
        }

        std::string Own(St const& st) const override
        {
            if (st.steps.size() != kSteps)
            {
                return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
            }
            const std::string made = Gem(st, kMadeStep);
            const std::string again = Gem(st, kAgainStep) + "/" + (Triggered(st.seen[kAgainStep], kRecharge) ? "1" : "0");
            const std::string used = Gem(st, kUseStep);
            const std::string recharged = Gem(st, kRechargeStep) + "/" + (Triggered(st.seen[kRechargeStep], kRecharge) ? "1" : "0");
            const bool ok = Kept(st, kMadeStep, "gems") == 1 && Kept(st, kMadeStep, "full") == 1 &&
                            !Triggered(st.seen[kMadeStep], kRecharge) &&
                            Kept(st, kAgainStep, "gems") == 1 && Kept(st, kAgainStep, "full") == 1 &&
                            !Triggered(st.seen[kAgainStep], kRecharge) &&
                            Kept(st, kUseStep, "gems") == 1 && Kept(st, kUseStep, "full") == 0 &&
                            Kept(st, kUseStep, "of") > 0 && Kept(st, kUseStep, "left") == Kept(st, kUseStep, "of") - 1 &&
                            Kept(st, kRechargeStep, "gems") == 1 && Kept(st, kRechargeStep, "full") == 1 &&
                            Triggered(st.seen[kRechargeStep], kRecharge);
            return (ok ? "OK(" : "BUG(") + std::string("made=") + made + ",again=" + again + ",used=" + used + ",recharged=" +
                   recharged + "; the gems he holds, the charges of his " + U(kManaGem) + " as the item holds them and when full, " +
                   "and whether " + U(kRecharge) + "'s SMSG_SPELL_GO was seen, at the reads of steps 1, 2, 4 and 5)";
        }

    private:
        static constexpr uint32 kConjureManaGem = 759;
        static constexpr uint32 kRecharge = 54408;
        static constexpr uint32 kReplenishMana = 5405;
        static constexpr uint32 kManaGem = 36799;
        static constexpr uint32 kEveryMs = 2500;
        static constexpr uint32 kReadMs = 400;
        static constexpr uint32 kMadeStep = 0;
        static constexpr uint32 kAgainStep = 1;
        static constexpr uint32 kWaitStep = 2;
        static constexpr uint32 kUseStep = 3;
        static constexpr uint32 kRechargeStep = 4;
        static constexpr size_t kSteps = 5;

        /// `<gems>@<charges>of<full>` as step k's read kept it.
        static std::string Gem(St const& st, uint32 k)
        {
            return Num(Kept(st, k, "gems")) + "@" + Num(Kept(st, k, "left")) + "of" + Num(Kept(st, k, "of"));
        }
    };

    void RegisterMageConjureManaGemScenarios(Runner& r)
    {
        r.Register(new MageArcaneConjureManaGem());
    }
}
