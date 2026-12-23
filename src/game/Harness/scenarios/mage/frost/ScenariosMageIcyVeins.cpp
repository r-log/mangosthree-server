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
 * @file ScenariosMageIcyVeins.cpp
 * @brief Scenarios for Icy Veins (12472). No mechanic file mirrors it: MageFrostIcyVeins (1023).
 */

namespace Harness
{
    using namespace MageScenarios;

    /**
     * S1023 `mage-frost-icy-veins`: Icy Veins (12472) and Glyph of Icy Veins (323, its aura 56374) against a snare, on
     * a staged Frost mage: Piercing Ice 1 (talent 11157), then Icy Veins and Frostbolt (116) learned. Icy Veins raises
     * his cast speed by 20% and keeps damage from pushing his casts back (a pushback modifier of +100%); with the glyph
     * its cast takes every movement slow off him. Steps:
     *  1. Frostbolt, which the Camel's swing strikes kSwingAtMs in: its cast time 2000 and a 500 ms pushback;
     *  2. a wait at whose act Hamstring (1715, aura 33: movement speed -50%) is put on him with the Camel as its
     *     caster, as PutReadyAura puts it;
     *  3. Icy Veins;
     *  4. Frostbolt again, struck the same way: 2000 / 1.2 = 1666 ms and no pushback.
     * Right after steps 2 and 3 act the scenario keeps his run speed and whether he holds Hamstring and Icy Veins. The
     * cast times are the ones SMSG_SPELL_START told the client, the pushbacks the SMSG_SPELL_DELAYED packets about him.
     * Glyph of Icy Veins on the cast slows of creatures and players is 1011's. Hit Me (100446) is put on him at the
     * stage, so the Camel's swing is never a miss or his dodge.
     *
     * `icyVeins`: `control=<step 1's cast time>/<its pushbacks>,snare=<his run speed after step 2>><after step 3, in
     * hundredths>/<Hamstring after step 3: held or gone>,veins=<Icy Veins after step 3: held or gone>,cast=<step 4's
     * cast time>/<its pushbacks>`; OK at `control=2000/500,snare=50>100/gone,veins=held,cast=1666/none`.
     */
    class MageFrostIcyVeins : public MageFrostProofScenario
    {
    public:
        MageFrostIcyVeins() : MageFrostProofScenario("mage-frost-icy-veins", 1023, "icyVeins") {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override { return { { 11157, 0 } }; }
        std::vector<uint32> Spells() const override { return { kIcyVeins, kFrostbolt }; }
        std::vector<uint32> Glyphs() const override { return { kGlyphOfIcyVeinsSlot }; }

        /// Hit Me (100446: +20% attacker melee hit, -10% dodge, no duration) on him, so the Camel's swing is never a
        /// miss or a dodge (the cast pushback is only judged when the swing lands).
        void AfterStage(Player& p) override
        {
            PutAura(&p, kHitMe, &p);
            m_rec.Note("his " + U(kHitMe) + (p.Auras().HasAura(kHitMe) ? " put on him" : " NOT put on him"));
        }

        std::vector<Step> Steps() const override
        {
            Step snare = Wait(kWaitMs);
            snare.spell = kHamstring;
            return { CastStruckAt(kFrostbolt, kSwingAtMs), snare, AuraCast(kIcyVeins, 0),
                     CastStruckAt(kFrostbolt, kSwingAtMs) };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return ProofPrints({
                // 116: 72 fields, fnv e7ba11a7
                { 116, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 17 }, { "eff1.EffectBonusCoefficient", 1064396915 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 3 }, { "eff1.EffectRealPointsPerLevel", 1056964608 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 118 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                // 12472: 49 fields, fnv 36653c44
                { 12472, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 65 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 9 }, { "eff1.EffectSpellClassMask.Flags", 2270493210052789 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 56374: 26 fields, fnv 93ec9d0f
                { 56374, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 8796093022208 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 1715: 26 fields, fnv 5ca4e43e
                { 1715, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 11151: 26 fields, fnv 4b0a6fa0
                { 11151, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 17592186175520 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 100446: 72 fields, fnv d831e1e8
                { 100446, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 49 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 184 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 186 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
            });
        }

        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
        {
            if (atRead || (k != kSnareStep && k != kIcyVeinsStep))
            {
                return;
            }
            std::map<std::string, int64>& reads = st.seen[k].reads;
            if (k == kSnareStep)
            {
                PutReadyAura(p, kHamstring, kAuraMs, target);
            }
            reads["run"] = int64(std::lround(p->GetSpeedRate(MOVE_RUN) * 100.0f));
            reads["hamstring"] = p->Auras().HasAura(kHamstring) ? 1 : 0;
            reads["veins"] = p->Auras().HasAura(kIcyVeins) ? 1 : 0;
            char buf[192];
            snprintf(buf, sizeof(buf), "his run speed rate %.2f; %u %s, %u %s; cast-speed field %.6f",
                     p->GetSpeedRate(MOVE_RUN), kHamstring, reads["hamstring"] ? "held" : "gone", kIcyVeins,
                     reads["veins"] ? "held" : "gone", p->GetFloatValue(UNIT_MOD_CAST_SPEED));
            m_rec.Note(buf);
        }

        std::string Own(St const& st) const override
        {
            if (st.steps.size() != kSteps || st.seen.size() != kSteps)
            {
                return "BUG(the steps did not run)";
            }
            const std::string control = CastText(kControlStep);
            const std::string veinsCast = CastText(kVeinsCastStep);
            const int64 before = Kept(st, kSnareStep, "run");
            const int64 after = Kept(st, kIcyVeinsStep, "run");
            const int64 hamstring = Kept(st, kIcyVeinsStep, "hamstring");
            const int64 veins = Kept(st, kIcyVeinsStep, "veins");
            Seen const& struck = st.seen[kControlStep];
            const std::string value = "control=" + control + ",snare=" + Shown(before) + ">" + Shown(after) + "/" +
                                      (hamstring == 1 ? "held" : hamstring == 0 ? "gone" : "none") + ",veins=" +
                                      (veins == 1 ? "held" : veins == 0 ? "gone" : "none") + ",cast=" + veinsCast;
            const bool ok = control == "2000/500" && before == 50 && after == 100 && hamstring == 0 && veins == 1 &&
                            veinsCast == "1666/none";
            Seen const& veinsStruck = st.seen[kVeinsCastStep];
            const std::string detail = "wanted the plain Frostbolt 2000 ms pushed back 500, Hamstring's 50 then his "
                                       "full run speed and Hamstring gone after Icy Veins, Icy Veins held, and the "
                                       "Frostbolt under it 1666 ms and not pushed back; the first swing took his "
                                       "health " + U(struck.swingHealthBefore) + "->" + U(struck.swingHealthAfter) +
                                       ", the second " + U(veinsStruck.swingHealthBefore) + "->" +
                                       U(veinsStruck.swingHealthAfter) + ")";
            return ok ? value + "(OK: " + detail : "BUG(" + value + ": " + detail;
        }

    private:
        static constexpr uint32 kIcyVeins = 12472;
        static constexpr uint32 kFrostbolt = 116;
        static constexpr uint32 kHamstring = 1715;
        static constexpr uint32 kHitMe = 100446;
        static constexpr uint32 kGlyphOfIcyVeinsSlot = 323;
        static constexpr int32 kAuraMs = 60000;
        static constexpr uint32 kSwingAtMs = 500;
        static constexpr uint32 kWaitMs = 1000;
        static constexpr uint32 kControlStep = 0;
        static constexpr uint32 kSnareStep = 1;
        static constexpr uint32 kIcyVeinsStep = 2;
        static constexpr uint32 kVeinsCastStep = 3;
        static constexpr size_t kSteps = 4;

        /// Step k's cast as `<the cast time SMSG_SPELL_START told>/<its pushbacks joined by +, or none>`.
        std::string CastText(uint32 k) const
        {
            const CastPath path = CastPathOf(k);
            return (path.start == kFrostbolt ? U(path.castTime) : std::string("none")) + "/" + Plus(CastDelays(k));
        }
    };

    void RegisterMageIcyVeinsScenarios(Runner& r)
    {
        r.Register(new MageFrostIcyVeins());
    }
}
