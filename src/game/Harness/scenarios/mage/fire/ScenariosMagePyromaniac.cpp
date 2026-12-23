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
 * @file ScenariosMagePyromaniac.cpp
 * @brief Scenarios mirroring `spells/classes/mage/fire/Pyromaniac.cpp`: MageFirePyromaniac (972).
 */

namespace Harness
{
    /**
     * S972 `mage-fire-pyromaniac`: Pyromaniac (34295, rank 2 of 2, talent 10559) on a staged Fire mage: "Increases spell
     * haste by $s1% if 3 or more targets are taking Fire damage over time from your spells." Staged as 967 stages its
     * tree: Master of Elements 2, Burning Soul 3, Improved Fire Blast 2, Fire Power 3, Blazing Speed 2, Hot Streak
     * (which keeps Offensive State from casting Arcane Missiles!), Improved Scorch 2, Combustion, Molten Shields,
     * Improved Hot Streak 2, Firestarter, Improved Flamestrike 2, Dragon's Breath and Molten Fury 2 (the 25 points the
     * sixth tier asks), then Pyromaniac 2; Living Bomb (44457) learned, and no haste rating, so a bomb lasts its 12 s.
     * Three Camels stand kTargetSpacing apart, beyond the explosion's 10 yards from one another. Before the first cast he
     * takes Precision (13843, +6% spell hit), so no cast can miss a level-85 Camel. Steps: a Living Bomb at Camels 1, 2
     * and 3, 2 s apart, each read kReadMs after its cast; then, 10 s after the third, when Camel 1's bomb has run out
     * and Camel 2's runs out, the Camel's swing at him, read kSwingReadMs after: one bomb burns then.
     *
     * `pyromaniac`: Pyromaniac's haste (83582) on him at each read, `none` or `83582:<its amount>`; OK when it reads
     * `none,none,83582:<34295's effect 0 value>,none`, and at the third read his cast-speed and cast-haste fields are
     * the staged ones over one plus that value in percent, and at the fourth read the staged ones again.
     */
    class MageFirePyromaniac : public MageProcScenario
    {
    public:
        MageFirePyromaniac() : MageProcScenario("mage-fire-pyromaniac", 972, "pyromaniac") {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override
        {
            return { { 10545, 1 }, { 10531, 2 }, { 10523, 1 }, { 11434, 2 }, { 10555, 1 }, { 10573, 0 }, { 10547, 1 }, { 10561, 0 },
                     { 10543, 0 }, { 12121, 1 }, { 11431, 0 }, { 10734, 1 }, { 10571, 0 }, { 10563, 1 }, { kPyromaniacTalent, 1 } };
        }
        std::vector<uint32> Spells() const override { return { kLivingBomb }; }
        bool TakesDamage() const override { return true; }
        uint32 TargetCount() const override { return 3; }
        uint32 CastReadMs() const override { return kReadMs; }
        uint32 CasterAura() const override { return kPrecision; }

        std::vector<Step> Steps() const override
        {
            return { AuraCastAt(kLivingBomb, 0, 2000), AuraCastAt(kLivingBomb, 1, 2000), AuraCastAt(kLivingBomb, 2, 10000), Swing() };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return {
                // 44457: 49 fields, fnv 87d07253
                { 44457, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 153 }, { "eff0.EffectBonusCoefficient", 1048844435 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 12582935 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 44461 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 44461: 26 fields, fnv f40ea43f
                { 44461, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 306 }, { "eff0.EffectBonusCoefficient", 1057216266 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.EffectSpellClassMask.Flags", 12582935 }, { "eff0.ImplicitTarget_0", 53 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 13843: 49 fields, fnv c66a1548
                { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 34295: 26 fields, fnv fb66c962
                { 34295, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 83582: 26 fields, fnv fc014937
                { 83582, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 65 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 29075: 26 fields, fnv d8954794
                { 29075, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 29077: 26 fields, fnv a4e31d4d
                { 29077, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 31642: 26 fields, fnv bac9b262
                { 31642, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 4194325 }, { "eff0.EffectTriggerSpell", 18350 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                { 18350, { { "absent", 1 } } },
                // 44445: 49 fields, fnv effa745d
                { 44445, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 33 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 34359738368 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 44448: 49 fields, fnv 2ada6a76
                { 44448, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 34359738368 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 48108: 26 fields, fnv 28b4e817
                { 48108, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 332 }, { "eff0.EffectBasePoints", 92315 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags2", 4096 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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

        uint32 Watched() const override { return kHaste; }

        std::string Own(St const& st) const override
        {
            SpellEntry const* rank = sSpellStore.LookupEntry(kPyromaniacRank2);
            const int32 haste = rank ? rank->CalculateSimpleValue(EFFECT_INDEX_0) : 0;
            const std::string hasted = U(kHaste) + ":" + std::to_string(haste);
            const std::string wanted[] = { "none", "none", hasted, "none" };
            bool ok = haste > 0 && st.seen.size() == sizeof(wanted) / sizeof(wanted[0]);

            std::string value, text;
            char buf[256];
            for (uint32 k = 0; k < st.seen.size(); ++k)
            {
                Seen const& seen = st.seen[k];
                const std::string at = !seen.read ? std::string("unread")
                                       : seen.holder == "none" ? std::string("none")
                                       : U(kHaste) + ":" + std::to_string(seen.watchedAmount);
                value += (k ? "," : "") + at;
                ok = ok && k < sizeof(wanted) / sizeof(wanted[0]) && at == wanted[k];
                snprintf(buf, sizeof(buf), "; read %u: %u on him %s, cast-speed field %.6f, cast-haste field %.6f", k + 1, kHaste,
                         seen.holder.c_str(), seen.castSpeed, seen.castHaste);
                text += buf;
            }

            // his fields under the haste: each staged one times 100 / (100 + the haste), as Unit::ApplyCastTimePercentMod
            // applies a positive percent
            const float speedHasted = st.stagedCastSpeed * 100.0f / (100.0f + float(haste));
            const float hasteHasted = st.stagedCastHaste * 100.0f / (100.0f + float(haste));
            if (ok)
            {
                Seen const& lit = st.seen[kLitRead];
                Seen const& out = st.seen[kOutRead];
                ok = std::fabs(lit.castSpeed - speedHasted) < kFieldTolerance && std::fabs(lit.castHaste - hasteHasted) < kFieldTolerance &&
                     std::fabs(out.castSpeed - st.stagedCastSpeed) < kFieldTolerance &&
                     std::fabs(out.castHaste - st.stagedCastHaste) < kFieldTolerance;
            }
            snprintf(buf, sizeof(buf),
                     "%u's effect 0 value %d; staged with cast-speed field %.6f and cast-haste field %.6f, under the haste %.6f and %.6f",
                     kPyromaniacRank2, haste, st.stagedCastSpeed, st.stagedCastHaste, speedHasted, hasteHasted);
            return value + (ok ? "(OK: " : "(BUG: ") + buf + text + ")";
        }

    private:
        static constexpr uint32 kLivingBomb = 44457;
        static constexpr uint32 kPrecision = 13843;
        static constexpr uint32 kHaste = 83582;
        static constexpr uint32 kPyromaniacRank2 = 34295;
        static constexpr uint32 kPyromaniacTalent = 10559;
        static constexpr uint32 kReadMs = 1000;
        static constexpr uint32 kLitRead = 2;
        static constexpr uint32 kOutRead = 3;
        static constexpr float kFieldTolerance = 0.00001f;
    };

    void RegisterMagePyromaniacScenarios(Runner& r)
    {
        r.Register(new MageFirePyromaniac());
    }
}
