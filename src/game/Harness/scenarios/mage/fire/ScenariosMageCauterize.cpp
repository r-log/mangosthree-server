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

#include "Scenario.h"
#include "Harness.h"
#include "RecordedScenario.h"
#include "SpellRecorder.h"
#include "QuestFixture.h"
#include "SpellScenario.h"
#include "StagedCasterScenario.h"
#include "Creature.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "PlayerRegistry.h"
#include "ScriptMgr.h"
#include "spells/pipeline/Spell.h"
#include "spells/pipeline/SpellRules.h"
#include "spells/auras/SpellAuras.h"
#include "spells/data/SpellMgr.h"
#include "combat/HitInheritance.h"
#include "spells/SpellScriptHooks.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "combat/SpellBonus.h"
#include "data/GameConfig.h"
#include "DBCStores.h"
#include "Opcodes.h"
#include "Pet.h"
#include "UpdateData.h"
#include "HarnessAI.h"
#include "WorldSession.h"
#include "WorldPacket.h"
#include "Map.h"
#include "MapManager.h"
#include "MapPhase.h"
#include "maps/CellImpl.h"
#include "maps/GridNotifiers.h"
#include "maps/GridNotifiersImpl.h"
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
 * @file ScenariosMageCauterize.cpp
 * @brief Scenarios for Cauterize (86949). No mechanic file mirrors it: MageFireCauterize (969).
 */

namespace Harness
{
    /**
     * S969 `mage-fire-cauterize`: a killing blow on a staged Fire mage with Cauterize (86949, rank 2 of 2). Staged:
     * Burning Soul 3, Improved Fire Blast 2, Fire Power 3 and Blazing Speed 2 (the ten points the third tier asks;
     * Blazing Speed's hits taken never come), then Cauterize 2. Its aura holds the chance in effect 0 (100) and the
     * health percent in effect 1 (40): a blow that would kill him leaves him at 40% of his maximum health, healed up to
     * it through the heal effect of the follow-up spell 87023, which also burns him for 12% of his maximum health every
     * 1.5 s for 6 s (a periodic damage percent aura that takes no damage mods), and puts 87023 on cooldown on him for
     * 60 s, the lockout between two saves. Steps: his health set to 1 and the Camel's blow of kBlow fire damage; his
     * health set to its maximum 3.5 s later, after the burn's second tick and before its third, so he outlives all
     * four.
     *
     * `cauterize`: `before=<his health before the blow> after=<his health right after it> burn=<the 87023 ticks in the
     * steps' windows, as <count>x<amount> when they are equal> lockout=<on when 87023 was on cooldown on him at the
     * second read>`; OK when they are 1, 40% of his maximum health, four ticks of 12% of it and on, and the first read
     * found the 87023 holder on him with period kBurnPeriod and maximum duration kBurnDuration.
     */
    class MageFireCauterize : public MageProcScenario
    {
    public:
        MageFireCauterize() : MageProcScenario("mage-fire-cauterize", 969, "cauterize") {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override
        {
            return { { 10531, 2 }, { 10523, 1 }, { 11434, 2 }, { 10555, 1 }, { 11433, 1 } };
        }
        bool TakesDamage() const override { return true; }
        bool Heals() const override { return true; }
        uint32 SwingHealth() const override { return 1; }

        std::vector<Step> Steps() const override
        {
            return { Blow(kBlow, SPELL_SCHOOL_MASK_FIRE, kBlowEveryMs), FullHealth(kFullHealthEveryMs) };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return {
                // 86949: 49 fields, fnv 7082c5a5
                { 86949, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 40 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 87023: 72 fields, fnv 7c2b9732
                { 87023, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 89 }, { "eff0.EffectAuraPeriod", 1500 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 4 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 31642: 26 fields, fnv bac9b262
                { 31642, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 4194325 }, { "eff0.EffectTriggerSpell", 18350 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                { 18350, { { "absent", 1 } } },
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

        uint32 Watched() const override { return kBurn; }
        bool ReadsPeriodic() const override { return true; }

        std::string Own(St const& st) const override
        {
            Trace::Roles const& roles = m_rec.Roles();
            std::vector<uint32> ticks;
            std::string heals;
            const std::string heal = "heal self.heal." + U(kBurn) + "=";
            for (uint32 k = 0; k < st.steps.size(); ++k)
            {
                const char* suffixes[] = { "", "+tick", "-read", "-read+tick" };
                for (const char* suffix : suffixes)
                {
                    const std::string window = "step" + U(k + 1) + suffix;
                    std::vector<Recorder::Seen const*> logs = m_rec.SeenIn(window, SMSG_PERIODICAURALOG);
                    for (size_t i = 0; i < logs.size(); ++i)
                    {
                        if (logs[i]->payload.empty())
                        {
                            continue;
                        }
                        std::vector<std::string> fields = Trace::CombatLogFields(SMSG_PERIODICAURALOG, &logs[i]->payload[0],
                                                                                 logs[i]->payload.size(), roles);
                        for (size_t f = 0; f < fields.size(); ++f)
                        {
                            uint32 amount = 0;
                            if (sscanf(fields[f].c_str(), "tick self.tick.87023=%u/", &amount) == 1)
                            {
                                ticks.push_back(amount);
                            }
                        }
                    }
                    std::vector<Recorder::Seen const*> healLogs = m_rec.SeenIn(window, SMSG_SPELLHEALLOG);
                    for (size_t i = 0; i < healLogs.size(); ++i)
                    {
                        if (healLogs[i]->payload.empty())
                        {
                            continue;
                        }
                        std::vector<std::string> fields = Trace::CombatLogFields(SMSG_SPELLHEALLOG, &healLogs[i]->payload[0],
                                                                                 healLogs[i]->payload.size(), roles);
                        for (size_t f = 0; f < fields.size(); ++f)
                        {
                            if (fields[f].find(heal) != std::string::npos)
                            {
                                heals += (heals.empty() ? "" : "; ") + fields[f];
                            }
                        }
                    }
                }
            }

            uint32 maxHealth = 0;
            if (Player* p = sPlayerRegistry.Find(st.player))
            {
                maxHealth = p->GetMaxHealth();
            }
            const uint32 floorHealth = uint32(uint64(maxHealth) * kFloorPercent / 100);
            const uint32 burnTick = uint32(uint64(maxHealth) * kBurnPercent / 100);

            Seen const& blow = st.seen[0];
            Seen const& full = st.seen[1];
            bool equal = !ticks.empty();
            std::string tickList;
            for (size_t i = 0; i < ticks.size(); ++i)
            {
                equal = equal && ticks[i] == ticks[0];
                tickList += (i ? "/" : "") + U(ticks[i]);
            }
            const std::string burn = ticks.empty() ? std::string("0") : equal ? U(ticks.size()) + "x" + U(ticks[0]) : tickList;
            const std::string value = "before=" + U(blow.healthBefore) + " after=" + U(blow.healthAfter) + " burn=" + burn +
                                      " lockout=" + (full.watchedOnCooldown ? "on" : "off");
            const bool ok = st.steps.size() == 2 && blow.read && full.read && blow.healthBefore == 1 && blow.healthAfter == floorHealth &&
                            blow.periodicRead && blow.period == kBurnPeriod && blow.maxDuration == kBurnDuration &&
                            ticks.size() == kBurnTicks && equal && ticks[0] == burnTick && full.watchedOnCooldown;
            const std::string holder = blow.periodicRead ? "period " + std::to_string(blow.period) + ", duration " +
                                                               std::to_string(blow.duration) + "/" + std::to_string(blow.maxDuration)
                                                         : std::string("none");
            const std::string detail = "his maximum health " + U(maxHealth) + ": the floor " + U(kFloorPercent) + "% is " + U(floorHealth) +
                                       ", a burn tick " + U(kBurnPercent) + "% is " + U(burnTick) + "; the 87023 holder on him at the first read: " +
                                       holder + "; the heal logs of 87023: " + (heals.empty() ? std::string("none") : heals) +
                                       "; 87023 on cooldown at the first read " + (blow.watchedOnCooldown ? "yes" : "no") + ")";
            return ok ? "OK(" + value + "; " + detail : "BUG(" + value + "; " + detail;
        }

    private:
        static constexpr uint32 kBurn = 87023;
        static constexpr uint32 kBlow = 1000000;
        static constexpr uint32 kBlowEveryMs = 3500;
        static constexpr uint32 kFullHealthEveryMs = 5000;
        static constexpr uint32 kFloorPercent = 40;
        static constexpr uint32 kBurnPercent = 12;
        static constexpr int32 kBurnPeriod = 1500;
        static constexpr int32 kBurnDuration = 6000;
        static constexpr size_t kBurnTicks = 4;
    };

    void RegisterMageCauterizeScenarios(Runner& r)
    {
        r.Register(new MageFireCauterize());
    }
}
