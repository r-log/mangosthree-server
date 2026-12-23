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
 * @file ScenariosMageCombustion.cpp
 * @brief Scenarios mirroring `spells/classes/mage/fire/Combustion.cpp`: MageFireCombustion (955),
 * MageFireCombustionAtTheCast (945), MageFireCombustionMasteryAtTheCast (949).
 */

namespace Harness
{
    /**
     * S955 `mage-fire-combustion`: Combustion (11129) on a staged Fire mage puts its DoT (83853) on the Camel with a
     * tick of the per-second damage of his DoTs there: here his Pyroblast's DoT (11366, every 3 s) and the Ignite
     * (12654, every 2 s) of the Pyroblast's crit. Staged: Burning Soul 3, Improved Fire Blast 2, Ignite 3, Fire Power 3,
     * Blazing Speed 2, Hot Streak and Improved Scorch 1 (the fifteen points the fourth tier asks; Impact is left out),
     * then Combustion, with kSpellPower spell power as 950 stages it. He learns no Mastery passive, so his mastery is 0
     * and Flashburn adds nothing, and stages no haste, so every period is the client data's. Before each cast he takes
     * Precision (13843, +6% spell hit), so no cast misses a level-85 Camel. Steps: Pyroblast, which must crit (its
     * 3.5 s cast and its flight land it about 3.9 s after the step, before the next), then Combustion kCastEveryMs
     * later, which must not crit (the crit aura on him at NonCritAuraPoints() from then on, so no tick after it crits),
     * read kLastStepMs on, past the DoT's 10 s.
     *
     * `combustion`: `ticks=<n>,each=<x>,ignite=<i>,pyro=<p>`: the 83853 ticks in every window, the first of them, and
     * the first 12654 and 11366 ticks. OK when the Pyroblast crit, Ignite and Pyroblast ticked, 83853 ticked its
     * duration over its period (10) times, every tick x = int(i x 1000 / 2000 + p x 1000 / 3000) with the periods the
     * client data's, and none a crit.
     */
    class MageFireCombustion : public MageProcScenario
    {
    public:
        MageFireCombustion() : MageProcScenario("mage-fire-combustion", 955, "combustion") {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override
        {
            return { { 10531, 2 }, { 10523, 1 }, { 10529, 2 }, { 11434, 2 }, { 10555, 1 }, { 10573, 0 }, { 10547, 0 }, { 10561, 0 } };
        }
        int32 SpellPower() const override { return kSpellPower; }

        std::vector<Step> Steps() const override
        {
            Step combustion = Cast(11129, false);
            combustion.everyMs = kLastStepMs;
            return { Cast(11366, true), combustion };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return {
                // 11366: 49 fields, fnv 7ef90b4a
                { 11366, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 140 }, { "eff0.EffectBonusCoefficient", 1069925007 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 47 }, { "eff0.EffectRealPointsPerLevel", 1072902963 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 3 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectBasePoints", 14 }, { "eff1.EffectBonusCoefficient", 1043878380 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 11129: 49 fields, fnv 9ccc32ac
                { 11129, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 17867076534295 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 23 }, { "eff1.EffectBonusCoefficient", 1054582243 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 9 }, { "eff1.EffectRealPointsPerLevel", 1058642330 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 83853: 26 fields, fnv 87a2a19f
                { 83853, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 12846: 26 fields, fnv 378f106d
                { 12846, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 12654: 49 fields, fnv ac3e5e56
                { 12654, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 44445: 49 fields, fnv effa745d
                { 44445, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 33 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 34359738368 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 48108: 26 fields, fnv 28b4e817
                { 48108, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 332 }, { "eff0.EffectBasePoints", 92315 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags2", 4096 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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
                // 13843: 49 fields, fnv c66a1548
                { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            };
        }

        uint32 Watched() const override { return kCombustionDot; }
        bool WatchedOnTarget() const override { return true; }
        bool ReadsPeriodic() const override { return true; }
        uint32 CasterAura() const override { return kPrecision; }
        uint32 CastEveryMs() const override { return kCastEveryMs; }
        int32 NonCritAuraPoints() const override { return -100; }

        std::string Own(St const& st) const override
        {
            // every periodic damage tick of the scenario's windows, by spell, in the order they came
            Trace::Roles const& roles = m_rec.Roles();
            std::map<uint32, std::vector<std::pair<uint32, bool> > > ticks;
            for (uint32 k = 0; k < st.steps.size(); ++k)
            {
                const char* suffixes[] = { "", "+tick", "-read", "-read+tick" };
                for (const char* suffix : suffixes)
                {
                    std::vector<Recorder::Seen const*> seen = m_rec.SeenIn("step" + U(k + 1) + suffix, SMSG_PERIODICAURALOG);
                    for (size_t i = 0; i < seen.size(); ++i)
                    {
                        if (seen[i]->payload.empty())
                        {
                            continue;
                        }
                        std::vector<std::string> fields = Trace::CombatLogFields(SMSG_PERIODICAURALOG, &seen[i]->payload[0],
                                                                                 seen[i]->payload.size(), roles);
                        for (size_t f = 0; f < fields.size(); ++f)
                        {
                            uint32 spell = 0, amount = 0, crit = 0, absorbed = 0, resisted = 0;
                            if (sscanf(fields[f].c_str(), "tick self.tick.%u=%u/%u/%u/%u", &spell, &amount, &crit, &absorbed, &resisted) == 5)
                            {
                                ticks[spell].push_back(std::make_pair(amount, crit != 0));
                            }
                        }
                    }
                }
            }

            // the periods and the tick count as the client's data gives them, the mage staging no haste
            const uint32 ignitePeriod = PeriodOf(kIgniteDot, EFFECT_INDEX_0);
            const uint32 pyroblastPeriod = PeriodOf(kPyroblast, EFFECT_INDEX_1);
            const uint32 combustionPeriod = PeriodOf(kCombustionDot, EFFECT_INDEX_0);
            const int32 combustionDuration = GetSpellDuration(sSpellStore.LookupEntry(kCombustionDot));
            const uint32 combustionTicks = combustionPeriod && combustionDuration > 0 ? uint32(combustionDuration) / combustionPeriod : 0;

            std::vector<std::pair<uint32, bool> > const& ignite = ticks[kIgniteDot];
            std::vector<std::pair<uint32, bool> > const& pyroblast = ticks[kPyroblast];
            std::vector<std::pair<uint32, bool> > const& combustion = ticks[kCombustionDot];
            const uint32 i = ignite.empty() ? 0 : ignite[0].first;
            const uint32 p = pyroblast.empty() ? 0 : pyroblast[0].first;
            const uint64 periods = uint64(ignitePeriod) * pyroblastPeriod;
            const uint32 expected = periods ? uint32((uint64(i) * 1000 * pyroblastPeriod + uint64(p) * 1000 * ignitePeriod) / periods) : 0;

            bool ok = st.steps.size() == 2 && st.seen[0].logRead && st.seen[0].crit && !ignite.empty() && !pyroblast.empty() &&
                      combustionTicks == 10 && combustion.size() == combustionTicks;
            std::string combustionText;
            for (size_t t = 0; t < combustion.size(); ++t)
            {
                ok = ok && combustion[t].first == expected && !combustion[t].second;
                combustionText += (t ? " " : "") + U(combustion[t].first) + (combustion[t].second ? "c" : "");
            }
            std::string igniteText;
            for (size_t t = 0; t < ignite.size(); ++t)
            {
                igniteText += (t ? " " : "") + U(ignite[t].first) + (ignite[t].second ? "c" : "");
            }
            std::string pyroblastText;
            for (size_t t = 0; t < pyroblast.size(); ++t)
            {
                pyroblastText += (t ? " " : "") + U(pyroblast[t].first) + (pyroblast[t].second ? "c" : "");
            }

            const std::string value = "ticks=" + U(combustion.size()) + ",each=" +
                                      (combustion.empty() ? std::string("none") : U(combustion[0].first)) + ",ignite=" + U(i) +
                                      ",pyro=" + U(p);
            Seen const& pyroblastStep = st.seen[0];
            Seen const& combustionStep = st.seen.size() > 1 ? st.seen[1] : st.seen[0];
            const std::string read = combustionStep.periodicRead
                                     ? "period " + std::to_string(combustionStep.period) + ", duration " +
                                       std::to_string(combustionStep.duration) + "/" + std::to_string(combustionStep.maxDuration)
                                     : std::string("no periodic effect");
            Player* mage = sPlayerRegistry.Find(st.player);
            const int32 spellPower = mage ? mage->Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_FIRE) : 0;
            char buf[768];
            snprintf(buf, sizeof(buf),
                     "Pyroblast %u%s; 12654 ticks [%s]; 11366 ticks [%s]; 83853 ticks [%s], %u wanted (%d ms over a period of %u), "
                     "each int(%u x 1000 / %u + %u x 1000 / %u) = %u; Combustion's direct hit %u%s; 83853 on the Camel at step 2's read: %s; "
                     "fire spell power %d",
                     pyroblastStep.amount, pyroblastStep.crit ? " crit" : "", igniteText.c_str(), pyroblastText.c_str(),
                     combustionText.c_str(), combustionTicks, combustionDuration, combustionPeriod, i, ignitePeriod, p, pyroblastPeriod,
                     expected, combustionStep.amount, combustionStep.crit ? " crit" : "", read.c_str(), spellPower);
            return ok ? value + "(OK: " + buf + ")" : "BUG(" + value + ": " + buf + ")";
        }

    private:
        static constexpr uint32 kPyroblast = 11366;
        static constexpr uint32 kIgniteDot = 12654;
        static constexpr uint32 kCombustionDot = 83853;
        static constexpr uint32 kPrecision = 13843;
        static constexpr int32 kSpellPower = 1000;
        static constexpr uint32 kCastEveryMs = 4300;
        static constexpr uint32 kLastStepMs = 12000;

        /// The period of `spell`'s effect `effIndex` in the client's data; 0 when the store has no such effect.
        static uint32 PeriodOf(uint32 spell, SpellEffectIndex effIndex)
        {
            SpellEntry const* entry = sSpellStore.LookupEntry(spell);
            SpellEffectEntry const* effect = entry ? entry->GetSpellEffect(effIndex) : NULL;
            return effect ? effect->EffectAuraPeriod : 0;
        }
    };

    /**
     * S945 `mage-fire-combustion-at-the-cast`: Combustion's DoT (83853) builds its Living Bomb and Pyroblast shares from
     * the mage's spell power and mastery at the cast, over the DoTs' own unhasted period, with Flashburn once in each
     * share and the target's damage-taken effects once in the tick. A Fire mage staged as 955 stages him, with Living
     * Bomb and the Mastery passive (86473) learned, kMasteryRating mastery rating, kHasteRating haste rating (20% cast
     * haste, so Pyroblast's and Living Bomb's DoTs tick every 2.5 s and 83853 every 0.83 s) and kSpellPower spell power.
     * The Camel holds Curse of the Elements (1490) from its spawn: +8% damage taken. Steps:
     *  1. Pyroblast, which must crit: its DoT and Ignite (12654) go on the Camel;
     *  2. Living Bomb (44457) on the Camel;
     *  3. Flame of the Seer (52281) cast on him at kSpellPowerGain: that much more spell power, after both DoTs went up;
     *  4. Combustion (11129), which must not crit: the Ignite, Pyroblast and Living Bomb ticks the Camel holds are read
     *     as it casts, and the two DoTs' tick as the caster's done damage of a DoT gives it now (SpellDamageBonusDone,
     *     on the amount before the caster's bonus the aura holds);
     *  5. Pyroblast and 6. Living Bomb again, not crit: the DoTs' amounts a fresh cast holds at the new spell power,
     *     which are the two tick values step 4 read.
     *
     * `atTheCast`: `tick=<the first 83853 tick>,ticks=<how many>,want=<the band>,sp=<spell power before>/<after>,
     * fresh=<Living Bomb>/<Pyroblast>`. With I the Ignite tick the aura holds, L and P the Living Bomb and Pyroblast
     * ticks at the new spell power and mastery, each as the aura of a fresh cast holds it, the tick before the Camel's
     * damage-taken effects is I / 2 + L / 3 + P / 3, one Flashburn in each term, and the band is that value, less the
     * three the integer steps may drop and plus one, each through SpellDamageBonusTaken on the Camel, which takes the
     * curse once. OK when the staged spell power rose by at least kSpellPowerGain less one, the fresh amounts are the
     * values step 4 read, every 83853 tick is the first, it is in the band and there are more than ten of them (haste
     * adds ticks and does not change a tick), and no tick crit. BUG with the values in the detail otherwise.
     */
    class MageFireCombustionAtTheCast : public MageProcScenario
    {
    public:
        MageFireCombustionAtTheCast() : MageProcScenario("mage-fire-combustion-at-the-cast", 945, "atTheCast") {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override
        {
            return { { 10531, 2 }, { 10523, 1 }, { 10529, 2 }, { 11434, 2 }, { 10555, 1 }, { 10573, 0 }, { 10547, 0 }, { 10561, 0 } };
        }
        std::vector<uint32> Spells() const override { return { kLivingBomb, kMasteryPassive }; }
        int32 SpellPower() const override { return kSpellPower; }
        int32 HasteRating() const override { return kHasteRating; }
        int32 MasteryRating() const override { return kMasteryRating; }
        uint32 CasterAura() const override { return kPrecision; }
        uint32 TargetAura() const override { return kCurse; }
        int32 NonCritAuraPoints() const override { return -100; }
        uint32 Watched() const override { return kCombustionDot; }
        bool WatchedOnTarget() const override { return true; }
        bool ReadsPeriodic() const override { return true; }

        std::vector<Step> Steps() const override
        {
            Step pyroblast = Cast(kPyroblast, true);
            pyroblast.everyMs = kBombAfterMs;
            Step combustion = Cast(kCombustion, false);
            combustion.everyMs = kRecastAfterMs;
            Step pyroblastAgain = Cast(kPyroblast, false);
            pyroblastAgain.everyMs = kBombAgainAfterMs;
            return { pyroblast, AuraCast(kLivingBomb, kPowerAfterMs), Wait(kCombustionAfterMs), combustion, pyroblastAgain,
                     AuraCast(kLivingBomb, kLastStepMs) };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return {
                // 11366: 49 fields, fnv 7ef90b4a
                { 11366, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 140 }, { "eff0.EffectBonusCoefficient", 1069925007 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 47 }, { "eff0.EffectRealPointsPerLevel", 1072902963 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 3 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectBasePoints", 14 }, { "eff1.EffectBonusCoefficient", 1043878380 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 11129: 49 fields, fnv 9ccc32ac
                { 11129, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 17867076534295 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 23 }, { "eff1.EffectBonusCoefficient", 1054582243 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 9 }, { "eff1.EffectRealPointsPerLevel", 1058642330 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 83853: 26 fields, fnv 87a2a19f
                { 83853, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 12846: 26 fields, fnv 378f106d
                { 12846, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 12654: 49 fields, fnv ac3e5e56
                { 12654, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 44445: 49 fields, fnv effa745d
                { 44445, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 33 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 34359738368 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 48108: 26 fields, fnv 28b4e817
                { 48108, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 332 }, { "eff0.EffectBasePoints", 92315 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags2", 4096 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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
                // 13843: 49 fields, fnv c66a1548
                { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 44457: 49 fields, fnv 87d07253
                { 44457, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 153 }, { "eff0.EffectBonusCoefficient", 1048844435 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 12582935 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 44461 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 44461: 26 fields, fnv f40ea43f
                { 44461, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 306 }, { "eff0.EffectBonusCoefficient", 1057216266 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.EffectSpellClassMask.Flags", 12582935 }, { "eff0.ImplicitTarget_0", 53 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 86473: 26 fields, fnv d7de8265
                { 86473, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 318 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 76595: 49 fields, fnv ab04106a
                { 76595, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBonusCoefficient", 1077097267 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 22 }, { "eff0.EffectSpellClassMask.Flags", 580542277877760 }, { "eff0.EffectSpellClassMask.Flags2", 1024 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 280 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 52281: 26 fields, fnv e7106a10
                { 52281, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 13 }, { "eff0.EffectBasePoints", 400 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 1490: 72 fields, fnv 4bc3085d
                { 1490, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 22 }, { "eff0.EffectBasePoints", -45 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 87 }, { "eff1.EffectBasePoints", 8 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 226 }, { "eff2.EffectAuraPeriod", 2000 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
            };
        }

        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
        {
            if (k == kPowerStep && !atRead)
            {
                const int32 before = p->Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_FIRE);
                int32 points = kSpellPowerGain;
                p->CastCustomSpell(p, kSpellPowerAura, &points, NULL, NULL, true);
                const int32 after = p->Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_FIRE);
                st.seen[k].reads["spBefore"] = before;
                st.seen[k].reads["spAfter"] = after;
                m_rec.Note("his " + U(kSpellPowerAura) + " cast on him at " + std::to_string(kSpellPowerGain) + "; fire spell power " +
                           std::to_string(before) + " -> " + std::to_string(after));
                return;
            }
            if (k == kCombustionStep && !atRead)
            {
                Aura const* ignite = target->Auras().GetAura(kIgniteDot, EFFECT_INDEX_0);
                Aura const* bomb = target->Auras().GetAura(kLivingBomb, EFFECT_INDEX_0);
                Aura const* pyroblast = target->Auras().GetAura(kPyroblast, EFFECT_INDEX_1);
                SpellEntry const* bombSpell = sSpellStore.LookupEntry(kLivingBomb);
                SpellEntry const* pyroblastSpell = sSpellStore.LookupEntry(kPyroblast);
                SpellEntry const* combustionSpell = sSpellStore.LookupEntry(kCombustionDot);
                if (!ignite || !bomb || !pyroblast || !bombSpell || !pyroblastSpell || !combustionSpell)
                {
                    m_rec.Note(std::string("a DoT is missing at the cast: Ignite ") + (ignite ? "held" : "absent") + ", Living Bomb " +
                               (bomb ? "held" : "absent") + ", Pyroblast " + (pyroblast ? "held" : "absent"));
                    return;
                }
                const uint32 bombDone = p->Combat().SpellDamageBonusDone(target, bombSpell, uint32(bomb->GetTickAmountBeforeDone()), DOT,
                                                                 bomb->GetStackAmount());
                const uint32 pyroblastDone = p->Combat().SpellDamageBonusDone(target, pyroblastSpell, uint32(pyroblast->GetTickAmountBeforeDone()), DOT,
                                                                     pyroblast->GetStackAmount());
                const uint32 igniteTick = uint32(ignite->GetModifier()->m_amount);
                const double sum = double(igniteTick) * 1000.0 / double(kIgnitePeriod) + double(bombDone) * 1000.0 / double(kShareDbcPeriod) +
                                   double(pyroblastDone) * 1000.0 / double(kShareDbcPeriod);
                const uint32 before = uint32(sum);
                const uint32 low = before > kRoundingLoss ? before - kRoundingLoss : 0;
                Seen& seen = st.seen[k];
                seen.reads["ignite"] = igniteTick;
                seen.reads["bomb"] = bombDone;
                seen.reads["pyroblast"] = pyroblastDone;
                seen.reads["bombBefore"] = bomb->GetTickAmountBeforeDone();
                seen.reads["pyroblastBefore"] = pyroblast->GetTickAmountBeforeDone();
                seen.reads["beforeTaken"] = before;
                seen.reads["wantLow"] = target->Combat().SpellDamageBonusTaken(p, combustionSpell, low, DOT, 1);
                seen.reads["wantHigh"] = target->Combat().SpellDamageBonusTaken(p, combustionSpell, before + 1, DOT, 1);
                m_rec.Note("at the cast: Ignite's tick " + U(igniteTick) + ", Living Bomb " + U(uint32(bomb->GetTickAmountBeforeDone())) + " -> " +
                           U(bombDone) + ", Pyroblast " + U(uint32(pyroblast->GetTickAmountBeforeDone())) + " -> " + U(pyroblastDone) +
                           "; before the Camel's damage-taken effects " + U(before) + ", taken " + U(uint32(seen.reads["wantLow"])) + ".." +
                           U(uint32(seen.reads["wantHigh"])));
                return;
            }
            if (atRead && (k == kPyroblastAgainStep || k == kBombAgainStep))
            {
                Aura const* fresh = k == kBombAgainStep ? target->Auras().GetAura(kLivingBomb, EFFECT_INDEX_0) : target->Auras().GetAura(kPyroblast, EFFECT_INDEX_1);
                st.seen[k].reads["fresh"] = fresh ? fresh->GetModifier()->m_amount : kNone;
                m_rec.Note(std::string("the fresh ") + (k == kBombAgainStep ? "Living Bomb" : "Pyroblast") + " DoT holds " +
                           (fresh ? std::to_string(fresh->GetModifier()->m_amount) : std::string("nothing")));
            }
        }

        std::string Own(St const& st) const override
        {
            std::vector<std::pair<uint32, bool> > ticks;
            Trace::Roles const& roles = m_rec.Roles();
            for (uint32 k = 0; k < st.steps.size(); ++k)
            {
                const char* suffixes[] = { "", "+tick", "-read", "-read+tick" };
                for (const char* suffix : suffixes)
                {
                    std::vector<Recorder::Seen const*> seen = m_rec.SeenIn("step" + U(k + 1) + suffix, SMSG_PERIODICAURALOG);
                    for (size_t i = 0; i < seen.size(); ++i)
                    {
                        if (seen[i]->payload.empty())
                        {
                            continue;
                        }
                        std::vector<std::string> fields = Trace::CombatLogFields(SMSG_PERIODICAURALOG, &seen[i]->payload[0],
                                                                                 seen[i]->payload.size(), roles);
                        for (size_t f = 0; f < fields.size(); ++f)
                        {
                            uint32 spell = 0, amount = 0, crit = 0, absorbed = 0, resisted = 0;
                            if (sscanf(fields[f].c_str(), "tick self.tick.%u=%u/%u/%u/%u", &spell, &amount, &crit, &absorbed, &resisted) == 5 &&
                                spell == kCombustionDot)
                            {
                                ticks.push_back(std::make_pair(amount, crit != 0));
                            }
                        }
                    }
                }
            }

            const int64 spBefore = Kept(st, kPowerStep, "spBefore");
            const int64 spAfter = Kept(st, kPowerStep, "spAfter");
            const int64 low = Kept(st, kCombustionStep, "wantLow");
            const int64 high = Kept(st, kCombustionStep, "wantHigh");
            const int64 bomb = Kept(st, kCombustionStep, "bomb");
            const int64 pyroblast = Kept(st, kCombustionStep, "pyroblast");
            const int64 freshBomb = Kept(st, kBombAgainStep, "fresh");
            const int64 freshPyroblast = Kept(st, kPyroblastAgainStep, "fresh");
            const uint32 first = ticks.empty() ? 0 : ticks[0].first;

            bool ok = st.steps.size() == 6 && st.seen[kPyroblastStep].logRead && st.seen[kPyroblastStep].crit && spBefore >= 0 &&
                      spAfter - spBefore >= kSpellPowerGain - 1 && low >= 0 && high >= low && ticks.size() > 10 &&
                      int64(first) >= low && int64(first) <= high && freshBomb == bomb && freshPyroblast == pyroblast;
            std::string tickText;
            for (size_t t = 0; t < ticks.size(); ++t)
            {
                ok = ok && ticks[t].first == first && !ticks[t].second;
                tickText += (t ? " " : "") + U(ticks[t].first) + (ticks[t].second ? "c" : "");
            }

            Seen const& combustionStep = st.seen.size() > kCombustionStep ? st.seen[kCombustionStep] : st.seen[0];
            const std::string period = combustionStep.periodicRead
                                       ? "period " + std::to_string(combustionStep.period) + ", duration " + std::to_string(combustionStep.duration) +
                                         "/" + std::to_string(combustionStep.maxDuration)
                                       : std::string("no periodic effect");
            const std::string value = "tick=" + (ticks.empty() ? std::string("none") : U(first)) + ",ticks=" + U(ticks.size()) + ",want=" +
                                      std::to_string(low) + ".." + std::to_string(high) + ",sp=" + std::to_string(spBefore) + "/" +
                                      std::to_string(spAfter) + ",fresh=" + std::to_string(freshBomb) + "/" + std::to_string(freshPyroblast);
            char buf[1280];
            snprintf(buf, sizeof(buf),
                     "83853 ticks [%s]; Ignite's tick %lld, Living Bomb at the new spell power %lld (its amount before the caster's bonus %lld), "
                     "Pyroblast %lld (%lld): %lld / 2 + %lld / 3 + %lld / 3 = %lld before the Camel's damage-taken effects, taken %lld..%lld; "
                     "the fresh casts' DoTs hold %lld and %lld, wanted %lld and %lld; 83853 at the read of step 4: %s; Pyroblast %s",
                     tickText.c_str(), (long long)Kept(st, kCombustionStep, "ignite"), (long long)bomb,
                     (long long)Kept(st, kCombustionStep, "bombBefore"), (long long)pyroblast,
                     (long long)Kept(st, kCombustionStep, "pyroblastBefore"), (long long)Kept(st, kCombustionStep, "ignite"), (long long)bomb,
                     (long long)pyroblast, (long long)Kept(st, kCombustionStep, "beforeTaken"), (long long)low, (long long)high,
                     (long long)freshBomb, (long long)freshPyroblast, (long long)bomb, (long long)pyroblast, period.c_str(),
                     st.seen[kPyroblastStep].logRead ? (st.seen[kPyroblastStep].crit ? "crit" : "no crit") : "unread");
            return value + (ok ? "(OK: " : "(BUG: ") + buf + ")";
        }

    private:
        static constexpr uint32 kPyroblast = 11366;
        static constexpr uint32 kCombustion = 11129;
        static constexpr uint32 kCombustionDot = 83853;
        static constexpr uint32 kIgniteDot = 12654;
        static constexpr uint32 kLivingBomb = 44457;
        static constexpr uint32 kMasteryPassive = 86473;
        static constexpr uint32 kSpellPowerAura = 52281;
        static constexpr uint32 kCurse = 1490;
        static constexpr uint32 kPrecision = 13843;
        static constexpr int32 kSpellPower = 1000;
        static constexpr int32 kSpellPowerGain = 1500;
        static constexpr int32 kHasteRating = 2561;
        static constexpr int32 kMasteryRating = 1000;
        static constexpr uint32 kIgnitePeriod = 2000;
        static constexpr uint32 kShareDbcPeriod = 3000;
        static constexpr uint32 kRoundingLoss = 3;
        static constexpr uint32 kBombAfterMs = 3700;
        static constexpr uint32 kPowerAfterMs = 1000;
        static constexpr uint32 kCombustionAfterMs = 1000;
        static constexpr uint32 kRecastAfterMs = 3700;
        static constexpr uint32 kBombAgainAfterMs = 4000;
        static constexpr uint32 kLastStepMs = 4500;
        static constexpr uint32 kPyroblastStep = 0;
        static constexpr uint32 kPowerStep = 2;
        static constexpr uint32 kCombustionStep = 3;
        static constexpr uint32 kPyroblastAgainStep = 4;
        static constexpr uint32 kBombAgainStep = 5;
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

    /**
     * S949 `mage-fire-combustion-mastery-at-the-cast`: Combustion's DoT (83853) takes its Ignite and Glyph of Frostfire
     * parts at the mastery the mage has when he casts it, not at the mastery he had when the Ignite and the Frostfire
     * Bolt landed. A Fire mage staged as 945 stages him, with the Mastery passive (86473) and Glyph of Frostfire
     * (591, its aura 61205) and kMasteryRating mastery rating, kSpellPower spell power and no haste, on a bare Camel.
     * Steps:
     *  1-3. Frostfire Bolt (44614), three times, not crit: the glyph's DoT on the Camel at three stacks;
     *  4. Pyroblast (11366), which must crit: its DoT and Ignite (12654) go on the Camel;
     *  5. nothing, but kMasteryGain more mastery rating is added to him by call as an item's rating adds it, after both
     *     hits landed;
     *  6. Combustion (11129), which must not crit: the Ignite, Pyroblast and Frostfire DoTs the Camel holds are read
     *     as it casts;
     *  7. nothing, to read the 83853 ticks.
     *
     * `masteryAtTheCast`: `tick=<the first 83853 tick>,ticks=<how many>,want=<the band>,flashburn=<before>/<after>,
     * moves=<Ignite>/<glyph>`. With F the Flashburn on 83853 at the cast, I the Ignite tick before its mastery (the
     * amount the aura holds before the done step) and G the glyph tick before its mastery, over the aura's period g,
     * and P the Pyroblast tick as its caster's done damage of a DoT gives it now over 3000 ms, the sum a second is
     * I / 2 + P / 3 / F + G / g (Ignite and the glyph at the cast's mastery once, Pyroblast's built at it and divided
     * by it), and the tick is that sum taken through 83853's done damage (SpellDamageBonusDone, which gives F once) and
     * the Camel's damage-taken effects, within one. `moves` are the seconds' damage the Ignite and the glyph parts move
     * between the two masteries: I x (F - F0) / 2 and G x (F - F0) / g, so a part left at the mastery of its hit shows.
     * F0 is the Flashburn at the hits. OK when mastery rose, I x F0 and G x F0 are each the tick its aura stores within
     * one (so I and G hold no mastery), both moves are at least kMinMove, every 83853 tick is the first and in the
     * band, there are at least nine of them and none crit. BUG with the values in the detail otherwise.
     */
    class MageFireCombustionMasteryAtTheCast : public MageProcScenario
    {
    public:
        MageFireCombustionMasteryAtTheCast()
            : MageProcScenario("mage-fire-combustion-mastery-at-the-cast", 949, "masteryAtTheCast") {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override
        {
            return { { 10531, 2 }, { 10523, 1 }, { 10529, 2 }, { 11434, 2 }, { 10555, 1 }, { 10573, 0 }, { 10547, 0 }, { 10561, 0 } };
        }
        std::vector<uint32> Spells() const override { return { kFrostfireBolt, kMasteryPassive }; }
        std::vector<uint32> Glyphs() const override { return { kGlyphOfFrostfireSlot }; }
        int32 SpellPower() const override { return kSpellPower; }
        int32 MasteryRating() const override { return kMasteryRating; }
        uint32 CasterAura() const override { return kPrecision; }
        int32 NonCritAuraPoints() const override { return -100; }
        uint32 Watched() const override { return kCombustionDot; }
        bool WatchedOnTarget() const override { return true; }
        bool ReadsPeriodic() const override { return true; }
        uint32 CastReadMs() const override { return kBoltReadMs; }

        std::vector<Step> Steps() const override
        {
            Step bolt = Cast(kFrostfireBolt, false);
            bolt.everyMs = kBoltEveryMs;
            Step pyroblast = Cast(kPyroblast, true);
            pyroblast.everyMs = kPyroblastEveryMs;
            Step combustion = Cast(kCombustion, false);
            combustion.everyMs = kCombustionEveryMs;
            return { bolt, bolt, bolt, pyroblast, Wait(kGainWaitMs), combustion, Wait(kLastStepMs) };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return {
                // 44614: 72 fields, fnv 0aade896
                { 44614, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 628 }, { "eff1.EffectBonusCoefficient", 1064967340 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 103 }, { "eff1.EffectRealPointsPerLevel", 1081711002 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 3 }, { "eff2.EffectAuraPeriod", 3000 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectBonusCoefficient", 1005596799 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                // 61205: 72 fields, fnv a41173db
                { 61205, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 17592186044416 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 3000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectSpellClassMask.Flags", 17592186044416 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 4 }, { "eff2.EffectBasePoints", 3 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 11366: 49 fields, fnv 7ef90b4a
                { 11366, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 140 }, { "eff0.EffectBonusCoefficient", 1069925007 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 47 }, { "eff0.EffectRealPointsPerLevel", 1072902963 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 3 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectBasePoints", 14 }, { "eff1.EffectBonusCoefficient", 1043878380 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 11129: 49 fields, fnv 9ccc32ac
                { 11129, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 17867076534295 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 23 }, { "eff1.EffectBonusCoefficient", 1054582243 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 9 }, { "eff1.EffectRealPointsPerLevel", 1058642330 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 83853: 26 fields, fnv 87a2a19f
                { 83853, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 12846: 26 fields, fnv 378f106d
                { 12846, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 12654: 49 fields, fnv ac3e5e56
                { 12654, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 44445: 49 fields, fnv effa745d
                { 44445, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 33 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 34359738368 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 48108: 26 fields, fnv 28b4e817
                { 48108, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 332 }, { "eff0.EffectBasePoints", 92315 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags2", 4096 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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
                // 13843: 49 fields, fnv c66a1548
                { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 44457: 49 fields, fnv 87d07253
                { 44457, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 153 }, { "eff0.EffectBonusCoefficient", 1048844435 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 12582935 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 44461 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 44461: 26 fields, fnv f40ea43f
                { 44461, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 306 }, { "eff0.EffectBonusCoefficient", 1057216266 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.EffectSpellClassMask.Flags", 12582935 }, { "eff0.ImplicitTarget_0", 53 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 86473: 26 fields, fnv d7de8265
                { 86473, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 318 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 76595: 49 fields, fnv ab04106a
                { 76595, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBonusCoefficient", 1077097267 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 22 }, { "eff0.EffectSpellClassMask.Flags", 580542277877760 }, { "eff0.EffectSpellClassMask.Flags2", 1024 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 280 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            };
        }

        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
        {
            SpellEntry const* combustionSpell = sSpellStore.LookupEntry(kCombustionDot);
            if (!combustionSpell)
            {
                return;
            }
            if (k == kGainStep && !atRead)
            {
                const uint32 unit = 100000;
                const uint32 before = p->Combat().SpellDamageBonusDone(target, combustionSpell, unit, DOT, 1);
                p->ApplyRatingMod(CR_MASTERY, kMasteryGain, true);
                const uint32 after = p->Combat().SpellDamageBonusDone(target, combustionSpell, unit, DOT, 1);
                st.seen[k].reads["flashburnBefore"] = before;
                st.seen[k].reads["flashburnAfter"] = after;
                m_rec.Note("his mastery rating raised by " + std::to_string(kMasteryGain) + ": mastery " +
                           std::to_string(p->GetFloatValue(PLAYER_MASTERY)) + ", Flashburn " + U(before) + " -> " + U(after) + " per " + U(unit));
                return;
            }
            if (k == kCombustionStep && !atRead)
            {
                Aura const* ignite = target->Auras().GetAura(kIgniteDot, EFFECT_INDEX_0);
                Aura const* pyroblast = target->Auras().GetAura(kPyroblast, EFFECT_INDEX_1);
                Aura const* glyph = target->Auras().GetAura(kFrostfireBolt, EFFECT_INDEX_2);
                SpellEntry const* pyroblastSpell = sSpellStore.LookupEntry(kPyroblast);
                if (!ignite || !pyroblast || !glyph || !pyroblastSpell || glyph->GetModifier()->periodictime == 0)
                {
                    m_rec.Note(std::string("a DoT is missing at the cast: Ignite ") + (ignite ? "held" : "absent") + ", Pyroblast " +
                               (pyroblast ? "held" : "absent") + ", Frostfire Bolt " + (glyph ? "held" : "absent"));
                    return;
                }
                const double flashburn = double(p->Combat().SpellDamageBonusDone(target, combustionSpell, 100000, DOT, 1)) / 100000.0;
                const double before = double(Kept(st, kGainStep, "flashburnBefore")) / 100000.0;
                const double igniteBase = double(ignite->GetTickAmountBeforeDone());
                const double glyphBase = double(glyph->GetTickAmountBeforeDone());
                const double glyphPeriod = double(glyph->GetModifier()->periodictime);
                const double pyroblastDone = double(p->Combat().SpellDamageBonusDone(target, pyroblastSpell, uint32(pyroblast->GetTickAmountBeforeDone()),
                                                                          DOT, pyroblast->GetStackAmount()));
                const double sum = igniteBase * 1000.0 / double(kIgnitePeriod) + pyroblastDone * 1000.0 / double(kShareDbcPeriod) / flashburn +
                                   glyphBase * 1000.0 / glyphPeriod;
                const uint32 done = p->Combat().SpellDamageBonusDone(target, combustionSpell, uint32(sum), DOT, 1);
                Seen& seen = st.seen[k];
                seen.reads["ignite"] = int64(igniteBase);
                seen.reads["igniteStored"] = ignite->GetModifier()->m_amount;
                seen.reads["glyph"] = int64(glyphBase);
                seen.reads["glyphPeriod"] = int64(glyphPeriod);
                seen.reads["glyphStored"] = glyph->GetModifier()->m_amount;
                seen.reads["pyroblast"] = int64(pyroblastDone);
                seen.reads["stacks"] = glyph->GetStackAmount();
                seen.reads["moveIgnite"] = int64(igniteBase * (flashburn - before) * 1000.0 / double(kIgnitePeriod));
                seen.reads["moveGlyph"] = int64(glyphBase * (flashburn - before) * 1000.0 / glyphPeriod);
                seen.reads["wantLow"] = target->Combat().SpellDamageBonusTaken(p, combustionSpell, done > 0 ? done - 1 : 0, DOT, 1);
                seen.reads["wantHigh"] = target->Combat().SpellDamageBonusTaken(p, combustionSpell, done + 1, DOT, 1);
                m_rec.Note("at the cast: Flashburn " + std::to_string(flashburn) + " (" + std::to_string(before) + " at the hits), Ignite " +
                           U(uint32(igniteBase)) + " (stored " + U(uint32(ignite->GetModifier()->m_amount)) + "), Pyroblast " + U(uint32(pyroblastDone)) +
                           ", Frostfire " + U(uint32(glyphBase)) + " over " + U(uint32(glyphPeriod)) + " (stored " + U(uint32(glyph->GetModifier()->m_amount)) +
                           ", " + U(glyph->GetStackAmount()) + " stacks); sum a second " + std::to_string(sum) + ", through Combustion " + U(done));
            }
        }

        std::string Own(St const& st) const override
        {
            std::vector<std::pair<uint32, bool> > ticks;
            Trace::Roles const& roles = m_rec.Roles();
            for (uint32 k = 0; k < st.steps.size(); ++k)
            {
                const char* suffixes[] = { "", "+tick", "-read", "-read+tick" };
                for (const char* suffix : suffixes)
                {
                    std::vector<Recorder::Seen const*> seen = m_rec.SeenIn("step" + U(k + 1) + suffix, SMSG_PERIODICAURALOG);
                    for (size_t i = 0; i < seen.size(); ++i)
                    {
                        if (seen[i]->payload.empty())
                        {
                            continue;
                        }
                        std::vector<std::string> fields = Trace::CombatLogFields(SMSG_PERIODICAURALOG, &seen[i]->payload[0],
                                                                                 seen[i]->payload.size(), roles);
                        for (size_t f = 0; f < fields.size(); ++f)
                        {
                            uint32 spell = 0, amount = 0, crit = 0, absorbed = 0, resisted = 0;
                            if (sscanf(fields[f].c_str(), "tick self.tick.%u=%u/%u/%u/%u", &spell, &amount, &crit, &absorbed, &resisted) == 5 &&
                                spell == kCombustionDot)
                            {
                                ticks.push_back(std::make_pair(amount, crit != 0));
                            }
                        }
                    }
                }
            }

            const int64 low = Kept(st, kCombustionStep, "wantLow");
            const int64 high = Kept(st, kCombustionStep, "wantHigh");
            const int64 before = Kept(st, kGainStep, "flashburnBefore");
            const int64 after = Kept(st, kGainStep, "flashburnAfter");
            const int64 moveIgnite = Kept(st, kCombustionStep, "moveIgnite");
            const int64 moveGlyph = Kept(st, kCombustionStep, "moveGlyph");
            const uint32 first = ticks.empty() ? 0 : ticks[0].first;

            // each part's tick before its mastery, times the Flashburn at its hit, is the tick its aura stores
            const double hitFlashburn = double(before) / 100000.0;
            const int64 igniteBase = Kept(st, kCombustionStep, "ignite");
            const int64 igniteStored = Kept(st, kCombustionStep, "igniteStored");
            const int64 glyphBase = Kept(st, kCombustionStep, "glyph");
            const int64 glyphStored = Kept(st, kCombustionStep, "glyphStored");
            const int64 igniteAtHit = int64(double(igniteBase) * hitFlashburn);
            const int64 glyphAtHit = int64(double(glyphBase) * hitFlashburn);
            const bool baseIsStoredAtHit = igniteBase > 0 && glyphBase > 0 && igniteAtHit - igniteStored <= 1 &&
                                           igniteStored - igniteAtHit <= 1 && glyphAtHit - glyphStored <= 1 &&
                                           glyphStored - glyphAtHit <= 1;

            bool ok = st.steps.size() == 7 && before > 0 && after > before && low >= 0 && high >= low && ticks.size() >= 9 &&
                      baseIsStoredAtHit && moveIgnite >= kMinMove && moveGlyph >= kMinMove && int64(first) >= low &&
                      int64(first) <= high;
            std::string tickText;
            for (size_t t = 0; t < ticks.size(); ++t)
            {
                ok = ok && ticks[t].first == first && !ticks[t].second;
                tickText += (t ? " " : "") + U(ticks[t].first) + (ticks[t].second ? "c" : "");
            }

            const std::string value = "tick=" + (ticks.empty() ? std::string("none") : U(first)) + ",ticks=" + U(ticks.size()) + ",want=" +
                                      std::to_string(low) + ".." + std::to_string(high) + ",flashburn=" + std::to_string(before) + "/" +
                                      std::to_string(after) + ",moves=" + std::to_string(moveIgnite) + "/" + std::to_string(moveGlyph);
            char buf[1024];
            snprintf(buf, sizeof(buf),
                     "83853 ticks [%s]; Ignite before its mastery %lld (stored %lld), Pyroblast at the cast %lld, Frostfire %lld over %lld "
                     "(stored %lld, %lld stacks); at the hits' Flashburn the Ignite part is %lld and the glyph part %lld; "
                     "the tick wanted is %lld..%lld; moving the masteries moves the Ignite part %lld and the glyph part %lld a second",
                     tickText.c_str(), (long long)igniteBase, (long long)igniteStored, (long long)Kept(st, kCombustionStep, "pyroblast"),
                     (long long)glyphBase, (long long)Kept(st, kCombustionStep, "glyphPeriod"), (long long)glyphStored,
                     (long long)Kept(st, kCombustionStep, "stacks"), (long long)igniteAtHit, (long long)glyphAtHit, (long long)low,
                     (long long)high, (long long)moveIgnite, (long long)moveGlyph);
            return value + (ok ? "(OK: " : "(BUG: ") + buf + ")";
        }

    private:
        static constexpr uint32 kPyroblast = 11366;
        static constexpr uint32 kCombustion = 11129;
        static constexpr uint32 kCombustionDot = 83853;
        static constexpr uint32 kIgniteDot = 12654;
        static constexpr uint32 kFrostfireBolt = 44614;
        static constexpr uint32 kGlyphOfFrostfireSlot = 591;
        static constexpr uint32 kMasteryPassive = 86473;
        static constexpr uint32 kPrecision = 13843;
        static constexpr int32 kSpellPower = 1000;
        static constexpr int32 kMasteryRating = 1000;
        static constexpr int32 kMasteryGain = 3000;
        static constexpr int64 kMinMove = 3;
        static constexpr uint32 kIgnitePeriod = 2000;
        static constexpr uint32 kShareDbcPeriod = 3000;
        static constexpr uint32 kBoltEveryMs = 3300;
        static constexpr uint32 kBoltReadMs = 3100;
        static constexpr uint32 kPyroblastEveryMs = 4300;
        static constexpr uint32 kGainWaitMs = 1000;
        static constexpr uint32 kCombustionEveryMs = 1000;
        static constexpr uint32 kLastStepMs = 11500;
        static constexpr uint32 kGainStep = 4;
        static constexpr uint32 kCombustionStep = 5;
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

    void RegisterMageCombustionScenarios(Runner& r)
    {
        r.Register(new MageFireCombustion());
        r.Register(new MageFireCombustionAtTheCast());
        r.Register(new MageFireCombustionMasteryAtTheCast());
    }
}
