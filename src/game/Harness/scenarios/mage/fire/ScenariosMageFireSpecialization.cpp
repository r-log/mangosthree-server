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
 * @file ScenariosMageFireSpecialization.cpp
 * @brief Scenarios for Fire Specialization (84668) with Fire Power. No mechanic file mirrors it: MageFireDamagePassives
 * (985).
 */

namespace Harness
{
    using namespace MageScenarios;


    /**
     * S985 `mage-fire-damage-passives`: the Fire passives that change a hit's damage, a cooldown and a debuff, on a
     * Fire mage staged with FireTalents() and then Critical Mass 3 (28 points); Fire Blast (2136) and Frostfire Bolt
     * (44614) learned. Fire Specialization and Fire Power 3 multiply every fire spell's done damage by 1.25 x 1.03 =
     * 1.2875 (aura 79 by school mask, so Frostfire Bolt's fire-and-frost school takes it too); a spell's spell power
     * share is int(1197 x its coefficient). Steps, every cast one that must not crit:
     *  1. Fire Blast: (955..1131 + int(1197 x 0.429) = 513) x 1.2875 = 1890..2116;
     *  2. Fire Blast again 4.1 s later: refused, its 8 s cooldown up (SMSG_CAST_FAILED with SPELL_FAILED_NOT_READY);
     *  3. Blast Wave: (851..1003 + 171) x 1.2875 = 1315..1511, and its slow's holder on the Camel right after the cast
     *     lasts 3000 ms;
     *  4. and 5. Frostfire Bolt twice, each (782..996 + 1169) x 1.2875 = 2511..2787; the holder at each read, with the
     *     amount of its slow (effect 0, -40 in the data), as the record finds them;
     *  6. Pyroblast: (1238..1572 + 1849) x 1.2875 = 3974..4404; its hit makes Critical Mass 3 cast 22959 on the Camel;
     *  7. the Camel's health set to 30% of its maximum, where 22959 and the spell crit chance it gives attackers are read
     *     on the Camel: 5;
     *  8. Fire Blast, its cooldown taken off him by call first, at the Camel under 35%: Molten Fury 2 adds 8%:
     *     (955..1131 + 513) x 1.2875 x 1.08 = 2041..2285.
     * The amounts may lie one point outside their band, for the float product of the percent auras. The stage read
     * notes Improved Fire Blast's two modifiers on Fire Blast: crit +8 from 0, range +10 from 30.
     *
     * `passives`: `fireBlast=<a>,notReady=<result>,blastWave=<a>/<duration>,frostfire=<h1>+<h2>/eff<mask>/stack<n>/<slow>,
     * pyroblast=<a>,critMass=<22959 or none>/<crit taken>,moltenFury=<a>`; OK when every amount lies in its band, step 2
     * was refused NOT_READY, the slow lasted 3000, 22959 is on the Camel after step 6 and gives 5, and the holder and slow
     * of Frostfire Bolt are stated as found; BUG with the value in the detail otherwise.
     */
    class MageFireDamagePassives : public MageFirePassiveScenario
    {
    public:
        MageFireDamagePassives() : MageFirePassiveScenario("mage-fire-damage-passives", 985, "passives") {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override
        {
            std::vector<std::pair<uint32, uint32> > talents = FireTalents();
            talents.push_back(std::make_pair(10541u, 2u));
            return talents;
        }
        std::vector<uint32> Spells() const override { return { kFireBlast, kFrostfireBolt }; }

        std::vector<Step> Steps() const override
        {
            Step notReady = Cast(kFireBlast, false);
            notReady.refusal = true;
            Step cleared = Cast(kFireBlast, false);
            cleared.clearCooldown = true;
            return { Cast(kFireBlast, false), notReady, Cast(kBlastWave, false), Cast(kFrostfireBolt, false), Cast(kFrostfireBolt, false),
                     Cast(kPyroblast, false), TargetHealth(kUnderHealthPct, kHealthEveryMs), cleared };
        }

        std::vector<ModifierRead> Modifiers() const override
        {
            return { { kFireBlast, SPELLMOD_CRITICAL_CHANCE, 0.0f }, { kFireBlast, SPELLMOD_RANGE, 30.0f } };
        }

        std::vector<SpellPrint> Prints() const override
        {
            std::vector<SpellPrint> own = {
                // 2136: 26 fields, fnv 30ec504c
                { 2136, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 23 }, { "eff0.EffectBonusCoefficient", 1054582243 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 9 }, { "eff0.EffectRealPointsPerLevel", 1058642330 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 11113: 49 fields, fnv ac35ef1b
                { 11113, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 153 }, { "eff0.EffectBonusCoefficient", 1041395352 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 33 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.EffectRealPointsPerLevel", 1065353216 }, { "eff0.ImplicitTarget_0", 16 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 33 }, { "eff1.EffectBasePoints", -70 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 11 }, { "eff1.EffectRadiusIndex_0", 14 }, { "eff1.ImplicitTarget_0", 16 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 44614: 72 fields, fnv 0aade896
                { 44614, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 628 }, { "eff1.EffectBonusCoefficient", 1064967340 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 103 }, { "eff1.EffectRealPointsPerLevel", 1081711002 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 3 }, { "eff2.EffectAuraPeriod", 3000 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectBonusCoefficient", 1005596799 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                // 11366: 49 fields, fnv 7ef90b4a
                { 11366, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 140 }, { "eff0.EffectBonusCoefficient", 1069925007 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 47 }, { "eff0.EffectRealPointsPerLevel", 1072902963 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 3 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectBasePoints", 14 }, { "eff1.EffectBonusCoefficient", 1043878380 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            };
            const std::vector<SpellPrint> criticalMass = CriticalMassPrints();
            own.insert(own.end(), criticalMass.begin(), criticalMass.end());
            return PassivePrints(own);
        }

        void ReadOwn(St& st, uint32 k, bool atRead, Player* /*p*/, Creature* target) override
        {
            Step const& step = st.steps[k];
            Seen& seen = st.seen[k];
            if (!atRead && step.spell == kBlastWave)
            {
                seen.reads["duration"] = HolderDuration(target, kBlastWave);
                m_rec.Note("11113 on the Camel right after the cast: " + HolderOf(target, kBlastWave) + ", maximum duration " +
                           std::to_string(seen.reads["duration"]));
            }
            else if (atRead && step.spell == kFrostfireBolt)
            {
                SpellAuraHolder* holder = target->Auras().GetSpellAuraHolder(kFrostfireBolt);
                uint32 mask = 0;
                for (uint32 e = 0; holder && e < MAX_EFFECT_INDEX; ++e)
                {
                    mask |= holder->GetAuraByEffectIndex(SpellEffectIndex(e)) ? 1u << e : 0u;
                }
                Aura* slow = holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
                seen.reads["mask"] = mask;
                seen.reads["stack"] = holder ? holder->GetStackAmount() : 0;
                seen.reads["slow"] = slow ? slow->GetModifier()->m_amount : 0;
                m_rec.Note("44614 on the Camel: " + HolderOf(target, kFrostfireBolt) + "; its effect 0 (the slow) " +
                           (slow ? std::to_string(slow->GetModifier()->m_amount) : std::string("absent")));
            }
            else if (!atRead && step.healthPct)
            {
                seen.reads["critMass"] = target->Auras().HasAura(kCriticalMassDebuff) ? 1 : 0;
                seen.reads["critTaken"] = target->Auras().GetTotalAuraModifier(SPELL_AURA_MOD_ATTACKER_SPELL_CRIT_CHANCE);
                m_rec.Note("22959 on the Camel: " + HolderOf(target, kCriticalMassDebuff) + "; the spell crit chance its attackers gain " +
                           std::to_string(seen.reads["critTaken"]));
            }
        }

        std::string Own(St const& st) const override
        {
            const int32 notReady = CastFailedResult(kNotReadyStep, kFireBlast);
            const int64 slowDuration = Kept(st, kBlastWaveStep, "duration");
            const int64 critMass = Kept(st, kHealthStep, "critMass");
            const int64 critTaken = Kept(st, kHealthStep, "critTaken");
            const int64 mask = Kept(st, kSecondBoltStep, "mask");
            const int64 stack = Kept(st, kSecondBoltStep, "stack");
            const int64 slow = Kept(st, kSecondBoltStep, "slow");

            char frostfire[96];
            snprintf(frostfire, sizeof(frostfire), "%s+%s/eff0x%llx/stack%lld/%lld", AmountText(st, kFirstBoltStep).c_str(),
                     AmountText(st, kSecondBoltStep).c_str(), (unsigned long long)(mask < 0 ? 0 : mask), (long long)stack, (long long)slow);
            const std::string value = "fireBlast=" + AmountText(st, kFireBlastStep) + ",notReady=" + CastResultName(notReady) +
                                      ",blastWave=" + AmountText(st, kBlastWaveStep) + "/" + std::to_string(slowDuration) +
                                      ",frostfire=" + frostfire + ",pyroblast=" + AmountText(st, kPyroblastStep) +
                                      ",critMass=" + (critMass == 1 ? U(kCriticalMassDebuff) : std::string("none")) + "/" +
                                      std::to_string(critTaken) + ",moltenFury=" + AmountText(st, kMoltenFuryStep);

            const bool ok = HitInBand(st, kFireBlastStep, 1890, 2116) && notReady == SPELL_FAILED_NOT_READY &&
                            !st.seen[kNotReadyStep].logRead && HitInBand(st, kBlastWaveStep, 1315, 1511) && slowDuration == 3000 &&
                            HitInBand(st, kFirstBoltStep, 2511, 2787) && HitInBand(st, kSecondBoltStep, 2511, 2787) &&
                            HitInBand(st, kPyroblastStep, 3974, 4404) && critMass == 1 && critTaken == 5 &&
                            HitInBand(st, kMoltenFuryStep, 2041, 2285);
            const std::string detail =
                "Fire Blast 1890..2116, Blast Wave 1315..1511 with its slow 3000 ms, Frostfire Bolt 2511..2787 (the holder after the second "
                "bolt and its slow as found: unglyphed in 4.3.4 the slow stays at one stack of -40), Pyroblast 3974..4404 with 22959 on "
                "the Camel after it (5% spell crit taken), Fire Blast under 35% 2041..2285; step 2's refusal " + CastResultName(notReady) + ")";
            return ok ? value + "(OK: " + detail : "BUG(" + value + ": " + detail;
        }

    private:
        static constexpr uint32 kFrostfireBolt = 44614;
        static constexpr uint32 kPyroblast = 11366;
        static constexpr uint32 kUnderHealthPct = 30;
        static constexpr uint32 kHealthEveryMs = 2000;
        static constexpr uint32 kFireBlastStep = 0;
        static constexpr uint32 kNotReadyStep = 1;
        static constexpr uint32 kBlastWaveStep = 2;
        static constexpr uint32 kFirstBoltStep = 3;
        static constexpr uint32 kSecondBoltStep = 4;
        static constexpr uint32 kPyroblastStep = 5;
        static constexpr uint32 kHealthStep = 6;
        static constexpr uint32 kMoltenFuryStep = 7;
    };

    void RegisterMageFireSpecializationScenarios(Runner& r)
    {
        r.Register(new MageFireDamagePassives());
    }
}
