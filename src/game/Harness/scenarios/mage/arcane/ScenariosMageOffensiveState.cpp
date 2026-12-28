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
 * @file ScenariosMageOffensiveState.cpp
 * @brief Scenarios mirroring `spells/classes/mage/arcane/OffensiveState.cpp`: MageOffensiveStateDamageless (942),
 * MageOffensiveStateCastEnd (1118).
 */

namespace Harness
{
    using namespace MageScenarios;

    /**
     * S942 `mage-offensive-state-damageless`: Offensive State (79684) and Impact (12357) on a staged Fire mage, at the
     * casts and hits of spells that deal no damage. Staged as 968 stages it (Burning Soul 3, Improved Fire Blast 2,
     * Ignite 3 and Impact 2: no Hot Streak, so nothing refuses Arcane Missiles!); Slow (31589), Polymorph (118) and
     * Living Bomb (44457) learned. Once staged, his Offensive State is taken off and put back at kOffensiveStatePoints,
     * so the end of each harmful cast of his, which the proc accepts, casts Arcane Missiles! (79683) on him; Impact
     * keeps its own 10% at a hit. Before each cast he takes Precision (13843, +6% spell hit), so no cast misses a
     * level-85 Camel but the one meant to. Steps: Slow twice and Polymorph twice at the Camel, each a hit; a wait, at
     * whose start the Camel casts Wily Wits (75533) on itself, an aura that makes the next spell cast at it miss; a
     * Slow, which misses; then kBombCasts Living Bombs, kEveryMs apart, so each lands on the bomb before it and no bomb
     * runs out. A cast is read kReadMs after it. The Camel takes him as its victim at the first step and is rooted
     * until the wait's read, where its Polymorph is taken off and it is let go: it turns on him and does not run
     * home and evade the next cast, and no wander move of its own is in the record.
     *
     * `damageless`: `am=<the steps among the four hits at whose read Arcane Missiles! (79683) stood on him>,miss=<the
     * same for the Slow that missed>,veto=<the steps among the five Slow and Polymorph steps at whose read the Impact
     * buff (64343) stood on him>,bomb=<the same over the Living Bomb steps>`; both buffs are taken off him at each
     * read, so each step's count is its own. OK at four, one, none and one or more, and the last Slow listed as
     * missed. The end of each cast of a spell with no damage effect rolls Arcane Missiles!, the Slow that misses
     * included, and its hit never rolls Impact, nor does the miss; Living Bomb's cast rolls both. The rolls of a step
     * are seeded, so the counts are the same each run. The count of Impact buffs can read 0 even when Impact does not
     * refuse these spells (each roll is 10% a hit), so the unit test
     * MageScripts_ImpactRollsOnlyFromSpellsThatDealDamage proves the refusal.
     */
    class MageOffensiveStateDamageless : public MageProcScenario
    {
    public:
        MageOffensiveStateDamageless() : MageProcScenario("mage-offensive-state-damageless", 942, "damageless") {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override
        {
            return { { 10531, 2 }, { 10523, 1 }, { 10529, 2 }, { 10537, 1 } };
        }
        std::vector<uint32> Spells() const override { return { kSlow, kPolymorph, kLivingBomb }; }
        uint32 CasterAura() const override { return kPrecision; }
        uint32 CastReadMs() const override { return kReadMs; }

        void AfterStage(Player& p) override
        {
            p.Auras().RemoveAurasDueToSpell(kOffensiveState);
            int32 points = kOffensiveStatePoints;
            p.CastCustomSpell(&p, kOffensiveState, &points, NULL, NULL, true);
            Aura const* offensiveState = p.Auras().GetAura(kOffensiveState, EFFECT_INDEX_0);
            m_rec.Note("his " + U(kOffensiveState) + " taken off and cast again at " + U(uint32(kOffensiveStatePoints)) + ": " +
                       (offensiveState ? "its effect 0 holds " + std::to_string(offensiveState->GetModifier()->m_amount)
                                       : std::string("not on him")));
        }

        std::vector<Step> Steps() const override
        {
            Step missed = AuraCast(kSlow, kEveryMs);
            missed.refusal = true;
            std::vector<Step> steps = { AuraCast(kSlow, kEveryMs), AuraCast(kSlow, kEveryMs), AuraCast(kPolymorph, kEveryMs),
                                        AuraCast(kPolymorph, kEveryMs), Wait(kWaitMs), missed };
            for (uint32 i = 0; i < kBombCasts; ++i)
            {
                steps.push_back(AuraCast(kLivingBomb, kEveryMs));
            }
            return steps;
        }

        std::vector<SpellPrint> Prints() const override
        {
            return {
                // 31589: 72 fields, fnv b6a65259
                { 31589, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -60 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.EffectSpellClassMask.Flags", 14684919 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 218 }, { "eff1.EffectBasePoints", -60 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 12589815 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 216 }, { "eff2.EffectBasePoints", -30 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags", 4194437 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                // 118: 49 fields, fnv ffbe2272
                { 118, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 56 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 16372 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 75533: 26 fields, fnv 5234ff32
                { 75533, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 186 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 44457: 49 fields, fnv 87d07253
                { 44457, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 153 }, { "eff0.EffectBonusCoefficient", 1048844435 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 12582935 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 44461 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 12355: 49 fields, fnv 58da00a3
                { 12355, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 12 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 32 }, { "eff1.ImplicitTarget_0", 53 }, { "eff1.ImplicitTarget_1", 16 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 12357: 26 fields, fnv c557c869
                { 12357, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 64343 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 64343: 26 fields, fnv d38ef595
                { 64343, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 12355 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 84254: 26 fields, fnv 68c83b92
                { 84254, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 70 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 9 }, { "eff0.EffectSpellClassMask.Flags", 26389977761973 }, { "eff0.EffectSpellClassMask.Flags2", 192 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 11080: 49 fields, fnv ce553bfe
                { 11080, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 5 }, { "eff1.EffectSpellClassMask.Flags", 2 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 12846: 26 fields, fnv 378f106d
                { 12846, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 12654: 49 fields, fnv ac3e5e56
                { 12654, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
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
            };
        }

        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
        {
            if (atRead)
            {
                st.seen[k].reads["am"] = p->Auras().HasAura(kArcaneMissilesBuff) ? 1 : 0;
                st.seen[k].reads["impact"] = p->Auras().HasAura(kImpactBuff) ? 1 : 0;
                p->Auras().RemoveAurasDueToSpell(kArcaneMissilesBuff);
                p->Auras().RemoveAurasDueToSpell(kImpactBuff);
                if (k == kMissStep && target)
                {
                    target->Auras().RemoveAurasDueToSpell(kWilyWits);
                }
                if (k == kWaitStep && target)
                {
                    target->Auras().RemoveAurasDueToSpell(kPolymorph);
                    target->SetRoot(false);
                }
                return;
            }
            if (k == 0 && target)
            {
                // rooted until the wait's read, so that the confused Camel does not wander: where its moves land in the
                // record is not fixed
                target->SetRoot(true);
                // the Camel takes him as its victim: with none, a Camel that loses a control would run home and evade
                // the next cast (Unit::SetConfused, Creature::IsInEvadeMode)
                const bool attacking = target->Combat().Attack(p, false);
                m_rec.Note(std::string("the Camel takes him as its victim: ") + (attacking ? "it does" : "refused"));
            }
            if (k != kWaitStep || !target)
            {
                return;
            }
            target->CastSpell(target, kWilyWits, true);
            m_rec.Note("the Camel cast " + U(kWilyWits) + " on itself");
        }

        std::string Own(St const& st) const override
        {
            if (st.steps.size() != kSteps)
            {
                return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
            }
            uint32 am = 0, veto = 0, bomb = 0;
            for (uint32 k = 0; k < kSteps; ++k)
            {
                if (k == kWaitStep)
                {
                    continue;
                }
                if (k < kHitSteps)
                {
                    am += Read(st.seen[k], "am");
                }
                if (k < kFirstBombStep)
                {
                    veto += Read(st.seen[k], "impact");
                }
                else
                {
                    bomb += Read(st.seen[k], "impact");
                }
            }
            const Seen& missedSlow = st.seen[kMissStep];
            const uint32 miss = Read(missedSlow, "am");
            const std::string value = "am=" + U(am) + ",miss=" + U(miss) + ",veto=" + U(veto) + ",bomb=" + U(bomb);
            const bool ok = am == kHitSteps && miss == 1 && veto == 0 && bomb >= 1 && missedSlow.missed;
            const std::string detail = std::string("the last Slow ") + (missedSlow.missed ? "missed" : "hit") +
                                       "; each count is the steps at whose read the buff stood on him, taken off at each read";
            return (ok ? "OK(" : "BUG(") + value + "; " + detail + ")";
        }

    private:
        static constexpr uint32 kSlow = 31589;
        static constexpr uint32 kPolymorph = 118;
        static constexpr uint32 kLivingBomb = 44457;
        static constexpr uint32 kPrecision = 13843;
        static constexpr uint32 kOffensiveState = 79684;
        static constexpr uint32 kArcaneMissilesBuff = 79683;
        static constexpr uint32 kImpactBuff = 64343;
        static constexpr uint32 kWilyWits = 75533;
        static constexpr int32 kOffensiveStatePoints = 100;
        static constexpr uint32 kReadMs = 2500;
        static constexpr uint32 kEveryMs = 3000;
        static constexpr uint32 kWaitMs = 3000;
        static constexpr uint32 kBombCasts = 12;
        static constexpr uint32 kHitSteps = 4;
        static constexpr uint32 kWaitStep = 4;
        static constexpr uint32 kMissStep = 5;
        static constexpr uint32 kFirstBombStep = 6;
        static constexpr size_t kSteps = kFirstBombStep + kBombCasts;

        static uint32 Read(Seen const& seen, char const* key)
        {
            std::map<std::string, int64>::const_iterator found = seen.reads.find(key);
            return found != seen.reads.end() && found->second ? 1u : 0u;
        }
    };

    /**
     * S1118 `mage-offensive-state-cast-end`: Offensive State (79684) on a staged Frost mage (MageFrostProofScenario):
     * Piercing Ice 1 (a Frost talent, so the stage teaches the Frost tree's spells), then Counterspell (2139), Cone of
     * Cold (120), Ice Barrier (11426), Shattered Barrier 2 (54787) and Ice Shards 2 (12487) learned; no Brain Freeze
     * and no Hot Streak, so nothing stops Arcane Missiles! (79683). Once staged, his Offensive State is taken off and
     * cast again at kOffensiveStatePoints, so every event its row takes and its script lets through casts Arcane
     * Missiles! on him. Camel 1 stands kOutsideYards in front of him and Camel 2 kCamelGap yards to its side, both
     * outside the ten yards of Shattered Barrier's freeze (83073). A cast step is read kCastReadMs after it acts.
     * Steps:
     *  1. a wait at whose act the scenario makes kCalls procs of Frostbolt (116) on him by call, as Spell::cast makes
     *     one as a cast ends (UnitAuras::ProcDamageAndSpell at Camel 1 with the harmful-spell flag and PROC_EX_CAST_END),
     *     each with Arcane Missiles! taken off him first, and keeps the calls that left him holding it;
     *  2. the same with PROC_EX_NORMAL_HIT, the hit kind of a hit that lands;
     *  3. a wait at whose act the scenario makes kChillCalls cast-end procs, as in step 1, of each of Frost Armor's
     *     Chilled (7321), Blizzard's Chilled at Ice Shards' second rank (12485), Piercing Chill's chill (83154) and
     *     Ring of Frost's freeze (82691) at Camel 1, and of Shattered Barrier's freeze at himself, as its cast names
     *     him, and keeps each spell's count apart;
     *  4-13. ten Counterspells at Camel 1, which casts nothing, each with its cooldown taken off him by call first;
     *  14-33. ten times Ice Barrier at himself, its cooldown taken off him by call first, then the Camel's blow of
     *     kBlow frost damage at him, which uses the barrier up, so Shattered Barrier casts its freeze around him;
     *  34. a wait at whose act both Camels are moved (Unit::NearTeleportTo) kConeYards in front of him, kCamelGap
     *     yards apart, inside Cone of Cold's twelve yards;
     *  35-44. ten Cones of Cold at Camel 1, kConeEveryMs apart, each with its cooldown taken off him by call first.
     * At every read from step 4 on he is read for Arcane Missiles! and it is taken off him, so each step shows only
     * what it gave. Right after each blow acts the scenario keeps the Camels that hold his 83073, and at each cone's
     * read the Camels that hold his slow (120).
     *
     * `offensiveState`: `castEnd=<the cast-end calls that left him holding 79683>/<kCalls>,hit=<the same for the hit
     * calls>/<kCalls>,chilled=<7321>:<12485>:<83154>:<82691>/<kChillCalls>,barrier=<83073's calls>/<kChillCalls>,
     * counterspell=<the Counterspell steps with a 79683 put>/10,break=<the blow steps with one>/10,coc=<the most 79683
     * puts in one cone step>`. A put is an SMSG_AURA_UPDATE sent to him that puts 79683 in a slot that did not show
     * it already: Arcane Missiles! has no spell visual, so its triggered cast sends no SMSG_SPELL_GO, and a second cast
     * of it while he holds it clears the slot before it puts the aura again. OK when castEnd is kCalls of kCalls, hit
     * 0, chilled 0:0:0:0, barrier kChillCalls of kChillCalls, counterspell and break 10 of 10 and coc 1, with an
     * SMSG_SPELL_GO of 83073 in each blow's windows, no Camel holding his 83073 after a blow and both Camels slowed by
     * each cone: Offensive State rolls once as each harmful cast of his ends, a Counterspell at a Camel that casts
     * nothing and a freeze that reaches no unit included, never at a hit, and never for the chills and freezes his
     * auras cast.
     */
    class MageOffensiveStateCastEnd : public MageFrostProofScenario
    {
    public:
        MageOffensiveStateCastEnd()
            : MageFrostProofScenario("mage-offensive-state-cast-end", 1118, "offensiveState") {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override { return { { 11157, 0 } }; }
        std::vector<uint32> Spells() const override
        {
            return { kCounterspell, kConeOfCold, kIceBarrier, kShatteredBarrierTwo, kIceShardsTwo };
        }
        float TargetDistance() const override { return kOutsideYards; }
        std::vector<std::pair<float, float> > ExtraTargets() const override { return { { 0.0f, kCamelGap } }; }
        uint32 CastEveryMs() const override { return kStepMs; }
        uint32 CastReadMs() const override { return kCastReadMs; }

        void AfterStage(Player& p) override
        {
            p.Auras().RemoveAurasDueToSpell(kOffensiveState);
            int32 points = kOffensiveStatePoints;
            p.CastCustomSpell(&p, kOffensiveState, &points, NULL, NULL, true);
            Aura const* offensiveState = p.Auras().GetAura(kOffensiveState, EFFECT_INDEX_0);
            m_rec.Note("his " + U(kOffensiveState) + " taken off and cast again at " +
                       U(uint32(kOffensiveStatePoints)) + ": " +
                       (offensiveState ? "its effect 0 holds " + std::to_string(offensiveState->GetModifier()->m_amount)
                                       : std::string("not on him")));
        }

        std::vector<Step> Steps() const override
        {
            std::vector<Step> steps = { Wait(kWaitMs), Wait(kWaitMs), Wait(kWaitMs) };
            for (uint32 i = 0; i < kCasts; ++i)
            {
                Step counter = AuraCastAt(kCounterspell, kCamelOne, kStepMs);
                counter.clearCooldown = true;
                steps.push_back(counter);
            }
            for (uint32 i = 0; i < kCasts; ++i)
            {
                Step barrier = SelfAura(kIceBarrier, kStepMs);
                barrier.clearCooldown = true;
                steps.push_back(barrier);
                steps.push_back(Blow(kBlow, SPELL_SCHOOL_MASK_FROST, kStepMs));
            }
            steps.push_back(Wait(kWaitMs));
            for (uint32 i = 0; i < kCasts; ++i)
            {
                Step cone = Cast(kConeOfCold, false);
                cone.target = kCamelOne;
                cone.clearCooldown = true;
                cone.everyMs = kConeEveryMs;
                steps.push_back(cone);
            }
            return steps;
        }

        std::vector<SpellPrint> Prints() const override
        {
            return ProofPrints({
                // 116: 72 fields, fnv e7ba11a7
                { 116, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 17 }, { "eff1.EffectBonusCoefficient", 1064396915 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 3 }, { "eff1.EffectRealPointsPerLevel", 1056964608 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 118 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                // 120: 72 fields, fnv 491702bc
                { 120, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -60 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.EffectRadiusIndex_0", 32 }, { "eff0.ImplicitTarget_0", 104 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 97 }, { "eff1.EffectBonusCoefficient", 1046160081 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 11 }, { "eff1.EffectRadiusIndex_0", 32 }, { "eff1.EffectRealPointsPerLevel", 1061997773 }, { "eff1.ImplicitTarget_0", 104 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 118 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.EffectRadiusIndex_0", 32 }, { "eff2.ImplicitTarget_0", 104 }, { "eff2.EffectIndex", 2 } } },
                // 2139: 26 fields, fnv ea673d74
                { 2139, { { "eff0.present", 1 }, { "eff0.Effect", 68 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 11151: 26 fields, fnv 4b0a6fa0
                { 11151, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 17592186175520 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 11426: 26 fields, fnv 89b76b89
                { 11426, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 438 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1077097267 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 54787: 26 fields, fnv 07d15130
                { 54787, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 83073: 26 fields, fnv f15f9a73
                { 83073, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 26 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 7 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 12487: 49 fields, fnv 1f5c0d29
                { 12487, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 112 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 988 }, { "eff0.EffectSpellClassMask.Flags", 128 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 5 }, { "eff1.EffectSpellClassMask.Flags", 131072 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 7321: 72 fields, fnv 80d7371c
                { 7321, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 342 }, { "eff1.EffectBasePoints", -20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 8 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 118 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                // 12485: 49 fields, fnv 3e9d5de6
                { 12485, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 118 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                // 83154: 49 fields, fnv 8662bd20
                { 83154, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.ImplicitTarget_0", 53 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 118 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.EffectRadiusIndex_1", 13 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.ImplicitTarget_1", 16 }, { "eff2.EffectIndex", 2 } } },
                // 82691: 26 fields, fnv f045cca8
                { 82691, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 13 }, { "eff0.EffectRadiusIndex_1", 9 }, { "eff0.ImplicitTarget_0", 87 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
        }

        /// Steps 1 to 3's acts: the procs by call. Each blow's act: the Camels holding his 83073. Step 34's act: the
        /// Camels moved. Each cone's read: the Camels holding his slow. Every read from step 4 on: Arcane Missiles!
        /// read and taken off him.
        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
        {
            std::map<std::string, int64>& reads = st.seen[k].reads;
            if (!atRead && (k == kCastEndStep || k == kHitStep))
            {
                const uint32 procEx = k == kCastEndStep ? uint32(PROC_EX_CAST_END) : uint32(PROC_EX_NORMAL_HIT);
                reads["buff"] = BuffsByCall(p, target, kFrostbolt, procEx, kCalls);
                m_rec.Note(std::string(k == kCastEndStep ? "cast-end" : "hit") + " procs of " + U(kFrostbolt) +
                           " by call, " + U(kCalls) + ": " + Shown(reads["buff"]) + " left him holding " +
                           U(kArcaneMissilesBuff));
            }
            else if (!atRead && k == kChillStep)
            {
                std::string text;
                for (uint32 spell : { kFrostArmorChill, kBlizzardChill, kPiercingChill, kRingFreeze, kBarrierFreeze })
                {
                    Unit* victim = spell == kBarrierFreeze ? static_cast<Unit*>(p) : static_cast<Unit*>(target);
                    reads[U(spell)] = BuffsByCall(p, victim, spell, PROC_EX_CAST_END, kChillCalls);
                    text += (text.empty() ? "" : "; ") + U(spell) + ": " + Shown(reads[U(spell)]);
                }
                m_rec.Note("cast-end procs by call, " + U(kChillCalls) + " of each, that left him holding " +
                           U(kArcaneMissilesBuff) + ": " + text);
            }
            else if (!atRead && IsBlowStep(k))
            {
                int64 rooted = 0;
                std::string text;
                for (uint32 camel = 0; camel < st.targets.size(); ++camel)
                {
                    Creature* unit = Get(st.targets[camel]);
                    const bool held = unit && unit->Auras().GetSpellAuraHolder(kBarrierFreeze, st.player);
                    rooted += held ? 1 : 0;
                    const std::string yards =
                        unit ? std::to_string(int(unit->Where().DistanceTo(p->Where()))) : std::string("?");
                    text += (camel ? "; " : "") + std::string("Camel ") + U(camel + 1) + " at " + yards + " yd " +
                            (held ? "holds it" : "not");
                }
                reads["rooted"] = rooted;
                m_rec.Note("his " + U(kIceBarrier) + ": " + HolderOf(p, kIceBarrier) + "; his " + U(kBarrierFreeze) +
                           " on each Camel: " + text);
            }
            else if (!atRead && k == kApproachStep)
            {
                std::string text;
                for (uint32 camel = 0; camel < st.targets.size(); ++camel)
                {
                    Creature* unit = Get(st.targets[camel]);
                    if (!unit)
                    {
                        continue;
                    }
                    const float x = p->Where().X() + kConeYards;
                    const float y = p->Where().Y() + (camel ? kCamelGap : -kCamelGap) / 2.0f;
                    unit->NearTeleportTo(x, y, Ground(x, y, P0.z), unit->Where().Facing());
                    char buf[96];
                    snprintf(buf, sizeof(buf), "Camel %u moved to %.2f yards from him", camel + 1,
                             unit->Where().DistanceTo(p->Where()));
                    text += (text.empty() ? "" : "; ") + std::string(buf);
                }
                m_rec.Note(text);
            }
            if (!atRead || k < kFirstCounterStep)
            {
                return;
            }
            if (k >= kFirstConeStep)
            {
                int64 slowed = 0;
                std::string text;
                for (uint32 camel = 0; camel < st.targets.size(); ++camel)
                {
                    Creature* unit = Get(st.targets[camel]);
                    const bool held = unit && unit->Auras().GetSpellAuraHolder(kConeOfCold, st.player);
                    slowed += held ? 1 : 0;
                    text += (camel ? "; " : "") + std::string("Camel ") + U(camel + 1) + (held ? " holds it" : " not");
                }
                reads["slowed"] = slowed;
                m_rec.Note("his " + U(kConeOfCold) + " on each Camel: " + text);
            }
            const bool held = p->Auras().HasAura(kArcaneMissilesBuff);
            p->Auras().RemoveAurasDueToSpell(kArcaneMissilesBuff);
            m_rec.Note("at the read: his " + U(kArcaneMissilesBuff) + (held ? " taken off" : " was not on him"));
        }

        std::string Own(St const& st) const override
        {
            if (st.steps.size() != kSteps || st.seen.size() != kSteps)
            {
                return "BUG(the steps did not run)";
            }
            const int64 castEnd = Kept(st, kCastEndStep, "buff");
            const int64 hit = Kept(st, kHitStep, "buff");
            std::string chilled;
            bool chillsNone = true;
            for (uint32 spell : { kFrostArmorChill, kBlizzardChill, kPiercingChill, kRingFreeze })
            {
                const int64 count = Kept(st, kChillStep, U(spell));
                chilled += (chilled.empty() ? "" : ":") + Shown(count);
                chillsNone = chillsNone && count == 0;
            }
            const int64 barrier = Kept(st, kChillStep, U(kBarrierFreeze));
            const std::vector<uint32> puts = AuraPuts(st, kArcaneMissilesBuff);
            uint32 counterspell = 0, breaks = 0, freezes = 0, rooted = 0, rootReads = 0;
            uint32 cone = 0, conePuts = 0, bothSlowed = 0;
            for (uint32 i = 0; i < kCasts; ++i)
            {
                counterspell += puts[kFirstCounterStep + i] ? 1 : 0;
                const uint32 blow = kFirstBarrierStep + 2 * i + 1;
                breaks += puts[blow] ? 1 : 0;
                freezes += Triggered(st.seen[blow], kBarrierFreeze) ? 1 : 0;
                const int64 held = Kept(st, blow, "rooted");
                rooted += held > 0 ? uint32(held) : 0;
                rootReads += held >= 0 ? 1 : 0;
                const uint32 coneStep = kFirstConeStep + i;
                cone = std::max<uint32>(cone, puts[coneStep]);
                conePuts += puts[coneStep];
                bothSlowed += Kept(st, coneStep, "slowed") == int64(kCamels) ? 1 : 0;
            }
            const std::string value = "castEnd=" + Shown(castEnd) + "/" + U(kCalls) + ",hit=" + Shown(hit) + "/" +
                                      U(kCalls) + ",chilled=" + chilled + "/" + U(kChillCalls) + ",barrier=" +
                                      Shown(barrier) + "/" + U(kChillCalls) + ",counterspell=" + U(counterspell) +
                                      "/" + U(kCasts) + ",break=" + U(breaks) + "/" + U(kCasts) + ",coc=" + U(cone);
            const bool ok = castEnd == int64(kCalls) && hit == 0 && chillsNone && barrier == int64(kChillCalls) &&
                            counterspell == kCasts && breaks == kCasts && cone == 1 && freezes == kCasts &&
                            rooted == 0 && rootReads == kCasts && bothSlowed == kCasts;
            const std::string detail = "wanted 79683 from every cast-end call and from no hit call, from no cast end "
                                       "of the four chills and freezes and from every one of Shattered Barrier's "
                                       "freeze, from each Counterspell and each broken barrier, and once from each "
                                       "Cone of Cold; " + U(kBarrierFreeze) + " went in " + U(freezes) + " of the " +
                                       "blows' windows and held " + U(rooted) + " Camels; the cones put " +
                                       U(conePuts) + " in all and slowed both Camels " + U(bothSlowed) + " times)";
            return ok ? value + "(OK: " + detail : "BUG(" + value + ": " + detail;
        }

    private:
        static constexpr uint32 kFrostbolt = 116;
        static constexpr uint32 kCounterspell = 2139;
        static constexpr uint32 kConeOfCold = 120;
        static constexpr uint32 kIceBarrier = 11426;
        static constexpr uint32 kShatteredBarrierTwo = 54787;
        static constexpr uint32 kIceShardsTwo = 12487;
        static constexpr uint32 kOffensiveState = 79684;
        static constexpr uint32 kArcaneMissilesBuff = 79683;
        static constexpr uint32 kFrostArmorChill = 7321;
        static constexpr uint32 kBlizzardChill = 12485;
        static constexpr uint32 kPiercingChill = 83154;
        static constexpr uint32 kRingFreeze = 82691;
        static constexpr uint32 kBarrierFreeze = 83073;
        static constexpr int32 kOffensiveStatePoints = 100;
        static constexpr uint32 kCalls = 200;
        static constexpr uint32 kChillCalls = 50;
        static constexpr uint32 kCasts = 10;
        static constexpr uint32 kBlow = 25000;
        static constexpr uint32 kCamels = 2;
        static constexpr float kOutsideYards = 16.0f;
        static constexpr float kConeYards = 8.0f;
        static constexpr float kCamelGap = 3.0f;
        static constexpr uint32 kStepMs = 1000;
        static constexpr uint32 kConeEveryMs = 2000;
        static constexpr uint32 kCastReadMs = 400;
        static constexpr uint32 kWaitMs = 500;
        static constexpr uint32 kCamelOne = 0;
        static constexpr uint32 kCastEndStep = 0;
        static constexpr uint32 kHitStep = 1;
        static constexpr uint32 kChillStep = 2;
        static constexpr uint32 kFirstCounterStep = 3;
        static constexpr uint32 kFirstBarrierStep = kFirstCounterStep + kCasts;
        static constexpr uint32 kApproachStep = kFirstBarrierStep + 2 * kCasts;
        static constexpr uint32 kFirstConeStep = kApproachStep + 1;
        static constexpr size_t kSteps = kFirstConeStep + kCasts;

        /// Whether step k is one of the blows that break his barrier.
        static bool IsBlowStep(uint32 k)
        {
            return k >= kFirstBarrierStep && k < kApproachStep && (k - kFirstBarrierStep) % 2 == 1;
        }

        /// Of `calls` procs of `spellId` with the hit kind `procEx` on him by call at `victim`, each made with Arcane
        /// Missiles! taken off him first, the ones that left him holding it; it is taken off at the end. kNone when
        /// the spell store lacks the spell.
        static int64 BuffsByCall(Player* p, Unit* victim, uint32 spellId, uint32 procEx, uint32 calls)
        {
            SpellEntry const* spell = sSpellStore.LookupEntry(spellId);
            if (!spell)
            {
                return kNone;
            }
            int64 held = 0;
            for (uint32 call = 0; call < calls; ++call)
            {
                p->Auras().RemoveAurasDueToSpell(kArcaneMissilesBuff);
                p->Auras().ProcDamageAndSpell(victim, PROC_FLAG_SUCCESSFUL_NEGATIVE_SPELL_HIT, PROC_FLAG_NONE, procEx, 0,
                                      BASE_ATTACK, spell);
                held += p->Auras().HasAura(kArcaneMissilesBuff) ? 1 : 0;
            }
            p->Auras().RemoveAurasDueToSpell(kArcaneMissilesBuff);
            return held;
        }

        /// By step, how many SMSG_AURA_UPDATE packets sent to him put `spellId` in a slot that did not show it
        /// already: each put is sent twice, and a second cast of the aura clears the slot before it puts it again.
        std::vector<uint32> AuraPuts(St const& st, uint32 spellId) const
        {
            Trace::Roles const& roles = m_rec.Roles();
            std::map<uint32, uint32> shown;         // slot -> the spell the last update put there, 0 for none
            std::vector<uint32> puts(st.steps.size(), 0);
            for (uint32 k = 0; k < st.steps.size(); ++k)
            {
                for (std::string const& window : StepWindows(k))
                {
                    std::vector<Recorder::Seen const*> updates = m_rec.SeenIn(window, SMSG_AURA_UPDATE);
                    for (size_t i = 0; i < updates.size(); ++i)
                    {
                        Recorder::Seen const& update = *updates[i];
                        std::string text;
                        uint32 slot = 0, spell = 0;
                        if (update.payload.empty() ||
                            !Trace::DecodeAuraUpdate(&update.payload[0], update.payload.size(), roles, text) ||
                            sscanf(text.c_str(), "target=self slot=%u spell=%u", &slot, &spell) != 2)
                        {
                            continue;
                        }
                        if (spell == spellId && shown[slot] != spellId)
                        {
                            ++puts[k];
                        }
                        shown[slot] = spell;
                    }
                }
            }
            return puts;
        }
    };

    void RegisterMageOffensiveStateScenarios(Runner& r)
    {
        r.Register(new MageOffensiveStateDamageless());
        r.Register(new MageOffensiveStateCastEnd());
    }
}
