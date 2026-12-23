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
 * @file ScenariosMageMoltenFury.cpp
 * @brief Scenarios for Molten Fury (86880). No mechanic file mirrors it: MageFireMoltenFuryTick (983),
 * MageFireCombustionMoltenFury (978).
 */

namespace Harness
{
    /**
     * S983 `mage-fire-molten-fury-tick`: Molten Fury rank 3 (86880, class script 12368, +12 against a target under 35%
     * health) on a staged Fire mage with kSpellPower spell power, 1197 with his intellect's, and no mastery. Staged:
     * Burning Soul 3, Improved Fire Blast 2 and Master of Elements 2; Fire Power 3 and Blazing Speed 2; Blast Wave,
     * Improved Scorch 2 and Cauterize 2; Molten Shields, Combustion and Firestarter (the 20 points the fifth tier
     * asks), then Molten Fury 3; Fire Blast (2136) learned. Burning Soul names the Fire tree, which teaches Fire
     * Specialization (+25% fire damage) and Pyroblast; with Fire Power 3 every fire hit and tick is multiplied by
     * 1.25 x 1.03 = 1.2875. Before each cast he takes Precision (13843), so no cast misses, and the crit aura at -100,
     * so neither cast nor tick crits. Steps:
     *  1. Pyroblast (11366) at the Camel at full health: it lands about 3.9 s after the cast starts, and its DoT ticks
     *     every 3000 ms for 12 s, (164 + int(1197 x 0.18)) x 1.2875 = 487 a tick;
     *  2. kHealthAfterMs after the cast, between the first tick and the second, the Camel's health set to kUnderPct
     *     percent of its maximum; its next update sets its under-35% state;
     *  3. kTicksEveryMs later, after the DoT's last tick, Fire Blast at the Camel under 35%.
     * Molten Fury is read at each tick of a periodic damage effect and at a direct hit: the first tick, dealt above
     * 35%, is the plain tick; the three after the health step are int(plain x 1.12); Fire Blast's hit is (955..1131 +
     * int(1197 x 0.429)) x 1.2875 x 1.12 = 2116..2370.
     *
     * `moltenFury`: `ticks=<the 11366 ticks in the steps' windows, in order>,direct=<Fire Blast's hit>`; OK when there
     * are four ticks, the first is kPlainTick, the three after it are each the first times (100 + the amount of 86880's
     * aura on him) / 100 within one point, the Camel was not under 35% at the first read and was at the second, and the
     * hit lies in the band of Fire Blast's base, his fire spell power's share and the two multipliers, one point either
     * side allowed for the float product of the multipliers.
     */
    class MageFireMoltenFuryTick : public MageProcScenario
    {
    public:
        MageFireMoltenFuryTick() : MageProcScenario("mage-fire-molten-fury-tick", 983, "moltenFury") {}

    protected:
        MageFireMoltenFuryTick(char const* name, int order, char const* ownCategory) : MageProcScenario(name, order, ownCategory) {}

        std::vector<std::pair<uint32, uint32> > Talents() const override
        {
            return { { 10531, 2 }, { 10523, 1 }, { 10545, 1 }, { 11434, 2 }, { 10555, 1 }, { 10551, 0 }, { 10547, 1 }, { 11433, 1 },
                     { 10543, 0 }, { 10561, 0 }, { 11431, 0 }, { 10563, 2 } };
        }
        std::vector<uint32> Spells() const override { return { kFireBlast }; }
        int32 SpellPower() const override { return kSpellPower; }
        uint32 CasterAura() const override { return kPrecision; }
        int32 NonCritAuraPoints() const override { return -100; }
        uint32 Watched() const override { return kPyroblast; }
        bool WatchedOnTarget() const override { return true; }
        bool ReadsPeriodic() const override { return true; }

        std::vector<Step> Steps() const override
        {
            Step pyroblast = Cast(kPyroblast, false);
            pyroblast.everyMs = kHealthAfterMs;
            return { pyroblast, TargetHealth(kUnderPct, kTicksEveryMs), Cast(kFireBlast, false) };
        }

        /// At each read: whether the Camel's under-35% state (AURA_STATE_HEALTHLESS_35_PERCENT) is set, kept as
        /// `under35`.
        void ReadOwn(St& st, uint32 k, bool atRead, Player* /*p*/, Creature* target) override
        {
            if (!atRead)
            {
                return;
            }
            const bool under = target->Auras().HasAuraState(AURA_STATE_HEALTHLESS_35_PERCENT);
            st.seen[k].reads["under35"] = under ? 1 : 0;
            m_rec.Note("the Camel's health " + U(target->GetHealth()) + " of " + U(target->GetMaxHealth()) +
                       (under ? ", under 35%" : ", not under 35%"));
        }

        /// What ReadOwn kept of step k: 1 when the Camel was under 35% at its read, 0 when not, -1 when unread.
        static int64 Under35(St const& st, uint32 k)
        {
            if (k >= st.seen.size())
            {
                return -1;
            }
            std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find("under35");
            return i == st.seen[k].reads.end() ? -1 : i->second;
        }

        static char const* Under35Text(int64 under)
        {
            return under == 1 ? "yes" : under == 0 ? "no" : "unread";
        }

        std::vector<SpellPrint> Prints() const override
        {
            return {
                // 11366: 49 fields, fnv 7ef90b4a
                { 11366, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 140 }, { "eff0.EffectBonusCoefficient", 1069925007 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 47 }, { "eff0.EffectRealPointsPerLevel", 1072902963 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 3 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectBasePoints", 14 }, { "eff1.EffectBonusCoefficient", 1043878380 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 2136: 26 fields, fnv 30ec504c
                { 2136, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 23 }, { "eff0.EffectBonusCoefficient", 1054582243 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 9 }, { "eff0.EffectRealPointsPerLevel", 1058642330 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 29075: 26 fields, fnv d8954794
                { 29075, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 29077: 26 fields, fnv a4e31d4d
                { 29077, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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
                // 13843: 49 fields, fnv c66a1548
                { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 23434: 26 fields, fnv 6bb46cc2
                { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
        }

        std::string Own(St const& st) const override
        {
            std::vector<uint32> ticks;
            for (uint32 k = 0; k < st.steps.size(); ++k)
            {
                const std::vector<uint32> stepTicks = TickAmounts(k, kPyroblast);
                ticks.insert(ticks.end(), stepTicks.begin(), stepTicks.end());
            }

            int32 amount = 0;
            int32 spellPower = 0;
            if (Player* p = sPlayerRegistry.Find(st.player))
            {
                if (Aura const* moltenFury = p->Auras().GetAura(kMoltenFury3, EFFECT_INDEX_0))
                {
                    amount = moltenFury->GetModifier()->m_amount;
                }
                spellPower = p->Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_FIRE);
            }
            SpellEntry const* fireBlast = sSpellStore.LookupEntry(kFireBlast);
            SpellEffectEntry const* fireBlastHit = fireBlast ? fireBlast->GetSpellEffect(EFFECT_INDEX_0) : NULL;
            const float coefficient = fireBlastHit ? fireBlastHit->EffectBonusCoefficient : 0.0f;
            const int32 share = int32(spellPower * coefficient);
            const float lowHealth = (100.0f + amount) / 100.0f;
            const uint32 low = uint32(float(kFireBlastLow + share) * kDoneMultiplier * lowHealth);
            const uint32 high = uint32(float(kFireBlastHigh + share) * kDoneMultiplier * lowHealth);
            const uint32 plainLow = uint32(float(kFireBlastLow + share) * kDoneMultiplier);
            const uint32 plainHigh = uint32(float(kFireBlastHigh + share) * kDoneMultiplier);

            Seen const& pyroblast = st.seen[0];
            Seen const& health = st.seen[1];
            Seen const& direct = st.seen[2];
            const uint32 first = ticks.empty() ? 0 : ticks[0];
            const uint32 raised = uint32(first * lowHealth);
            const int64 underAtFirst = Under35(st, 0);
            const int64 underAtHealth = Under35(st, 1);
            bool ok = st.steps.size() == 3 && amount > 0 && ticks.size() == kTicks && first == kPlainTick && underAtFirst == 0 &&
                      underAtHealth == 1 && direct.logRead && !direct.crit && InBand(direct.amount, low, high);
            std::string tickText;
            for (size_t i = 0; i < ticks.size(); ++i)
            {
                tickText += (i ? "," : "") + U(ticks[i]);
                if (i > 0)
                {
                    ok = ok && InBand(ticks[i], raised, raised);
                }
            }

            const std::string value = "ticks=" + (tickText.empty() ? std::string("none") : tickText) + ",direct=" +
                                      (direct.logRead ? U(direct.amount) : std::string("none"));
            const std::string directText = direct.logRead ? U(direct.amount) + (direct.crit ? " crit" : "") : std::string("none");
            const std::string pyroblastText = pyroblast.logRead ? U(pyroblast.amount) + (pyroblast.crit ? " crit" : "") : std::string("none");
            char buf[768];
            snprintf(buf, sizeof(buf),
                     "%u ticks of 11366 (%u wanted), the first %u above 35%% (the plain tick %u wanted); each tick after the health "
                     "step int(%u x %.2f) = %u wanted, one point either side; the Camel under 35%% at the first read %s, at the "
                     "second %s (its health %u -> %u); 86880's amount on him %d; fire spell power %d, Fire Blast's share int(%d x "
                     "%.3f) = %d; Fire Blast's hit %s, the band (%d..%d + %d) x %.4f x %.2f = %u..%u (without Molten Fury %u..%u); "
                     "Pyroblast's hit %s",
                     uint32(ticks.size()), uint32(kTicks), first, kPlainTick, first, lowHealth, raised,
                     Under35Text(underAtFirst), Under35Text(underAtHealth), health.healthBefore,
                     health.healthAfter, amount, spellPower, spellPower, coefficient, share, directText.c_str(), kFireBlastLow,
                     kFireBlastHigh, share, kDoneMultiplier, lowHealth, low, high, plainLow, plainHigh, pyroblastText.c_str());
            return value + (ok ? "(OK: " : "(BUG: ") + buf + ")";
        }

    private:
        static constexpr uint32 kPyroblast = 11366;
        static constexpr uint32 kFireBlast = 2136;
        static constexpr uint32 kMoltenFury3 = 86880;
        static constexpr uint32 kPrecision = 13843;
        static constexpr int32 kSpellPower = 1000;
        static constexpr uint32 kHealthAfterMs = 7800;
        static constexpr uint32 kTicksEveryMs = 9000;
        static constexpr uint32 kUnderPct = 30;
        static constexpr size_t kTicks = 4;
        static constexpr uint32 kPlainTick = 487;
        static constexpr int32 kFireBlastLow = 955;
        static constexpr int32 kFireBlastHigh = 1131;
        static constexpr float kDoneMultiplier = 1.25f * 1.03f;
    };

    /**
     * S978 `mage-fire-combustion-molten-fury`: 983's staging (Molten Fury rank 3, +12 against a target under 35%
     * health, Combustion, Fire Specialization and Fire Power 3, no mastery, no crit), and Combustion's DoT (83853) as
     * it carries the Molten Fury of the Pyroblast DoT it combines. Steps:
     *  1. Pyroblast (11366) at the Camel at full health: its DoT holds a tick of p = 487;
     *  2. kCombustionAfterMs later, Combustion at the Camel above 35%: its DoT ticks int(p x 1000 / 3000) = 162;
     *  3. the Camel's health set to kUnderPct percent of its maximum;
     *  4. Combustion again, its cooldown taken off him by call first, with the Camel under 35%: the DoT, which replaces
     *     step 2's, ticks int(p x 1000 / 3000 x 1.12) = 181 for its whole duration. One plain 162 tick of the replaced
     *     DoT lands after step 3, with the Camel under 35%: 83853 takes no Molten Fury of its own, so the 12% comes
     *     only from the share of the Pyroblast DoT.
     *
     * `combustionMoltenFury`: `above=<tick>x<count>,below=<tick>x<count>`: the first and the count of the 83853 ticks
     * dealt before step 4 and from it on. OK when the Pyroblast DoT's tick is the plain kPlainTick, the Camel was not
     * under 35% at step 2's read and was at step 4's, every tick before step 4 is the plain share, at least
     * kMinAbove of them, and every tick from step 4 on is the share times (100 + the amount of 86880's aura on him)
     * / 100, exactly kBelowTicks + 1 of them (Combustion's duration over its period, and one more when the DoT
     * replaces a running one).
     */
    class MageFireCombustionMoltenFury : public MageFireMoltenFuryTick
    {
    public:
        MageFireCombustionMoltenFury() : MageFireMoltenFuryTick("mage-fire-combustion-molten-fury", 978, "combustionMoltenFury") {}

    protected:
        uint32 Watched() const override { return kCombustionDot; }

        std::vector<Step> Steps() const override
        {
            Step pyroblast = Cast(kPyroblast, false);
            pyroblast.everyMs = kCombustionAfterMs;
            Step above = Cast(kCombustion, false);
            above.everyMs = kHealthAfterMs;
            Step below = Cast(kCombustion, false);
            below.clearCooldown = true;
            below.everyMs = kLastStepMs;
            return { pyroblast, above, TargetHealth(kUnderPct, kRecastAfterMs), below };
        }

        std::vector<SpellPrint> Prints() const override
        {
            std::vector<SpellPrint> prints = MageFireMoltenFuryTick::Prints();
            const std::vector<SpellPrint> own = {
                // 11129: 49 fields, fnv 9ccc32ac
                { 11129, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 17867076534295 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 23 }, { "eff1.EffectBonusCoefficient", 1054582243 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 9 }, { "eff1.EffectRealPointsPerLevel", 1058642330 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 83853: 26 fields, fnv 87a2a19f
                { 83853, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
            prints.insert(prints.end(), own.begin(), own.end());
            return prints;
        }

        std::string Own(St const& st) const override
        {
            std::vector<uint32> plain;
            for (uint32 k = 0; k < st.steps.size(); ++k)
            {
                const std::vector<uint32> stepTicks = TickAmounts(k, kPyroblast);
                plain.insert(plain.end(), stepTicks.begin(), stepTicks.end());
            }
            std::vector<uint32> above;
            std::vector<uint32> below;
            for (uint32 k = 0; k < st.steps.size(); ++k)
            {
                const std::vector<uint32> stepTicks = TickAmounts(k, kCombustionDot);
                std::vector<uint32>& into = k < kBelowStep ? above : below;
                into.insert(into.end(), stepTicks.begin(), stepTicks.end());
            }

            int32 amount = 0;
            if (Player* p = sPlayerRegistry.Find(st.player))
            {
                if (Aura const* moltenFury = p->Auras().GetAura(kMoltenFury3, EFFECT_INDEX_0))
                {
                    amount = moltenFury->GetModifier()->m_amount;
                }
            }
            const uint32 first = plain.empty() ? 0 : plain[0];
            const float lowHealth = (100.0f + amount) / 100.0f;
            const uint32 wantAbove = uint32(double(first) * 1000.0 / double(kPyroblastPeriod));
            const uint32 wantBelow = uint32(double(first) * 1000.0 / double(kPyroblastPeriod) * double(lowHealth));
            const int64 underAbove = Under35(st, 1);
            const int64 underBelow = Under35(st, kBelowStep);

            bool ok = st.steps.size() == 4 && amount > 0 && first == kPlainTick && underAbove == 0 && underBelow == 1 &&
                      above.size() >= kMinAbove && below.size() == kBelowTicks + 1;
            for (size_t i = 0; i < above.size(); ++i)
            {
                ok = ok && above[i] == wantAbove;
            }
            for (size_t i = 0; i < below.size(); ++i)
            {
                ok = ok && below[i] == wantBelow;
            }

            const std::string value = "above=" + (above.empty() ? std::string("none") : U(above[0])) + "x" + U(above.size()) +
                                      ",below=" + (below.empty() ? std::string("none") : U(below[0])) + "x" + U(below.size());
            char buf[512];
            snprintf(buf, sizeof(buf),
                     "the Pyroblast DoT's tick %u (the plain tick %u wanted); 83853 ticks before step 4 %u, each int(%u x 1000 / %u) = %u "
                     "wanted (at least %u); from step 4 %u, exactly %u wanted, each int(%u x 1000 / %u x %.2f) = %u; the Camel under 35%% at "
                     "step 2's read %s, at step 4's %s; 86880's amount on him %d",
                     first, kPlainTick, uint32(above.size()), first, kPyroblastPeriod, wantAbove, uint32(kMinAbove), uint32(below.size()),
                     uint32(kBelowTicks + 1), first, kPyroblastPeriod, lowHealth, wantBelow, Under35Text(underAbove), Under35Text(underBelow),
                     amount);
            return value + (ok ? "(OK: " : "(BUG: ") + buf + ")";
        }

    private:
        static constexpr uint32 kPyroblast = 11366;
        static constexpr uint32 kCombustion = 11129;
        static constexpr uint32 kCombustionDot = 83853;
        static constexpr uint32 kMoltenFury3 = 86880;
        static constexpr uint32 kPyroblastPeriod = 3000;
        static constexpr uint32 kCombustionAfterMs = 4300;
        static constexpr uint32 kHealthAfterMs = 4000;
        static constexpr uint32 kRecastAfterMs = 1000;
        static constexpr uint32 kLastStepMs = 12000;
        static constexpr uint32 kUnderPct = 30;
        static constexpr uint32 kBelowStep = 3;
        static constexpr uint32 kPlainTick = 487;
        static constexpr size_t kMinAbove = 3;
        static constexpr size_t kBelowTicks = 10;
    };

    void RegisterMageMoltenFuryScenarios(Runner& r)
    {
        r.Register(new MageFireMoltenFuryTick());
        r.Register(new MageFireCombustionMoltenFury());
    }
}
