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
 * @file ScenariosMageCauterize.cpp
 * @brief Scenarios for Cauterize (86949). No mechanic file mirrors it: MageFireCauterize (969),
 * MageFireCauterizeHealingTaken (1471).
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

    /**
     * S1471 `mage-fire-cauterize-healing-taken`: Cauterize's heal under a healing debuff, staged as 969 stages him.
     * The claim (fire-mage/pr10-review.md:120-123): "Under a -25% healing debuff, a save from 1 health ends near 30%,
     * not 40%"; and (:149) "the death itself is left to the live round". Cauterize (86949) casts the follow-up 87023
     * with a heal that is the floor (40% of his maximum health) less his health (DeathPrevention.cpp:59-62) through
     * Unit::CastCustomSpell (UnitCombatDamage.cpp), and the heal effect goes through SpellHealingBonusTaken
     * (SpellEffectHealPower.cpp:386-387), so a debuff of the healing taken cuts it; 87023 goes on cooldown for 60 s
     * (DamageTables.cpp:57). Mortal Strike (12294: effect 0 MOD_HEALING_PCT -25) is put on him by call, the Camel its
     * caster, for 30000 ms, and the crit aura at -100, so the heal cannot crit. Steps:
     *  1. a wait, at whose act 12294 and the crit aura are put on him;
     *  2. 969's Blow at 1 health: the save;
     *  3. 969's FullHealth 3.5 s later (from 30% the burn's second tick leaves 6%), so he outlives the burn;
     *  4. a wait, at whose act 12294 is taken off him, kBurnOverMs after;
     *  5. the Blow again, with 87023 on cooldown: no save, he dies; the base resurrects him at its read
     *     (StagedCasterScenario.h:1350-1354).
     * He dies at step 5 on purpose, so the scenario declares `Dies()`: the death criteria that fires ("Total deaths",
     * Achievement_Criteria.dbc row 111) is the plan's, not a leak (RecordedScenario.cpp:154-158).
     * The scenario keeps his health right after the blows of steps 2 and 5 (969's `after`, kept at the act) and counts
     * the SMSG_SPELL_GO of 87023 in step 5's windows.
     *
     * `cauterizeTaken`: `after=<his health after step 2>/<the floor>,second=<his health after step 5>/<87023
     * SPELL_GO in step 5's windows>`, health in points, the floor `GetMaxHealth() x 40 / 100`. OK at `after` equal to
     * 1 + int((floor - 1) x 75 / 100), within 1, and `second=0/0`. A pin: the text says 40%, and what retail does under a
     * healing debuff is unknown. Without Cauterize's heal path the record reads `after=0/<floor>`.
     * On master, without the Mage stack's Cauterize, nothing saves him and the record reads `after=0/<floor>,second=0/0`
     * (read from the code, not run).
     */
    class MageFireCauterizeHealingTaken : public MageProcScenario
    {
    public:
        MageFireCauterizeHealingTaken() : MageProcScenario("mage-fire-cauterize-healing-taken", 1471, "cauterizeTaken") {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override
        {
            return { { 10531, 2 }, { 10523, 1 }, { 11434, 2 }, { 10555, 1 }, { 11433, 1 } };
        }
        bool TakesDamage() const override { return true; }
        bool Dies() const override { return true; }
        bool Heals() const override { return true; }
        uint32 SwingHealth() const override { return 1; }

        std::vector<Step> Steps() const override
        {
            return { Wait(kShortMs), Blow(kBlow, SPELL_SCHOOL_MASK_FIRE, kBlowEveryMs), FullHealth(kFullHealthEveryMs),
                     Wait(kShortMs), Blow(kBlow, SPELL_SCHOOL_MASK_FIRE, kBlowEveryMs) };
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
// 23434: 26 fields, fnv 6bb46cc2
{ 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12294: 72 fields, fnv eec36ce5
{ 12294, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 118 }, { "eff0.EffectBasePoints", -25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 121 }, { "eff1.EffectBasePoints", 94 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 80 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
            };
        }

        void ReadOwn(St& /*st*/, uint32 k, bool atRead, Player* p, Creature* target) override
        {
            if (atRead)
            {
                return;
            }
            if (k == kDebuffStep)
            {
                PutReadyAura(p, kMortalStrike, kDebuffMs, target);
                int32 points = -100;
                p->CastCustomSpell(p, kCritAura, &points, NULL, NULL, true);
                m_rec.Note("his " + U(kMortalStrike) + " put on him by call with the Camel as its caster: " +
                           HolderOf(p, kMortalStrike) + "; the crit aura at -100: " + HolderOf(p, kCritAura));
            }
            else if (k == kClearStep)
            {
                p->Auras().RemoveAurasDueToSpell(kMortalStrike);
                m_rec.Note("his " + U(kMortalStrike) + " taken off: " + HolderOf(p, kMortalStrike));
            }
        }

        std::string Own(St const& st) const override
        {
            if (st.steps.size() != kSteps || st.seen.size() != kSteps)
            {
                return "BUG(the steps did not run)";
            }
            uint32 maxHealth = 0;
            if (Player* p = sPlayerRegistry.Find(st.player))
            {
                maxHealth = p->GetMaxHealth();
            }
            const uint32 floorHealth = uint32(uint64(maxHealth) * kFloorPercent / 100);
            const uint32 wanted = 1 + uint32(uint64(floorHealth - 1) * kTakenShare / 100);
            Seen const& first = st.seen[kFirstBlowStep];
            Seen const& second = st.seen[kSecondBlowStep];
            uint32 gos = 0;
            for (uint32 spell : second.triggered)
            {
                gos += spell == kBurn ? 1 : 0;
            }
            const std::string value = "after=" + U(first.healthAfter) + "/" + U(floorHealth) + ",second=" +
                                      U(second.healthAfter) + "/" + U(gos);
            const bool closeEnough = first.healthAfter + 1 >= wanted && first.healthAfter <= wanted + 1;
            const bool ok = first.read && second.read && first.healthBefore == 1 && closeEnough && second.healthAfter == 0 &&
                            gos == 0;
            const std::string detail = "his maximum health " + U(maxHealth) + ": the floor " + U(kFloorPercent) +
                                       "% is " + U(floorHealth) + ", the heal of " + U(floorHealth - 1) + " under " +
                                       "-25% healing taken leaves 1 + " + U(kTakenShare) + "% of it, " + U(wanted) +
                                       " within 1; the second blow with 87023 on cooldown left him " +
                                       U(second.healthAfter) + " and cast 87023 " + U(gos) + " time(s))";
            return ok ? value + "(OK: " + detail : "BUG(" + value + ": " + detail;
        }

    private:
        static constexpr uint32 kMortalStrike = 12294;
        static constexpr uint32 kBurn = 87023;
        static constexpr uint32 kBlow = 1000000;
        static constexpr int32 kDebuffMs = 30000;
        static constexpr uint32 kShortMs = 1000;
        static constexpr uint32 kBlowEveryMs = 3500;
        static constexpr uint32 kFullHealthEveryMs = 5000;
        static constexpr uint32 kFloorPercent = 40;
        static constexpr uint32 kTakenShare = 75;
        static constexpr uint32 kDebuffStep = 0;
        static constexpr uint32 kFirstBlowStep = 1;
        static constexpr uint32 kClearStep = 3;
        static constexpr uint32 kSecondBlowStep = 4;
        static constexpr size_t kSteps = 5;
    };

    void RegisterMageCauterizeScenarios(Runner& r)
    {
        r.Register(new MageFireCauterize());
        r.Register(new MageFireCauterizeHealingTaken());
    }
}
