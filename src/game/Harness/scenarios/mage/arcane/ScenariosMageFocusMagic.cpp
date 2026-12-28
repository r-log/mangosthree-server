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
#include "social/groups/Group.h"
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
 * @file ScenariosMageFocusMagic.cpp
 * @brief Scenarios mirroring `spells/classes/mage/arcane/FocusMagic.cpp`: MageArcaneUtility (1113).
 */

namespace Harness
{
    using namespace MageScenarios;

    /**
     * S1113 `mage-arcane-utility`: Slow, Focus Magic and Flame Orb's ticks on a staged Arcane mage. Staged with
     * Improved Counterspell (11255, rank 1 of 2, an Arcane talent that touches none of these spells), so the stage
     * learns the Arcane tree's spells; Slow (31589: 35 yards, one target of his at a time), Focus Magic (54646: +3%
     * spell crit on a friendly unit other than him; its proc on the unit's spell crit casts 54648, +3% spell crit for
     * 10 s, on him) and Flame Orb (82731) learned. Once staged his Offensive State is taken off and cast again at
     * kOffensiveStatePoints, so the end of each harmful cast of his that its proc accepts casts Arcane Missiles!
     * (79683), and Mana Adept is taken off; a second mage, B, is spawned kSecondOffset yards to his side and staged to
     * level 85 with Fireball (133). Camels A and B stand ten yards ahead, kTargetSpacing apart, and C kFarAhead yards
     * beyond A, past Slow's 35 yards and inside 40 as Spell::CheckRange counts them (the centres' distance less both
     * combat reaches and the melee offset, 4.33 yards here, against the range plus 1.25: C's 43.2 yards count 38.8);
     * each casts Hit Me (100446, +20% spell hit for whoever casts at it) on itself at its spawn, so the orb's hits
     * never miss. Before each cast at a Camel he takes Precision and the crit aura at -100. Steps, kEveryMs apart
     * unless named:
     *  1. Slow at A; he selects A, as a client does before it casts at it; 2. Slow at B; 3. Slow at C, refused;
     *  4. Glyph of Slow (63091: Slow's range +5 yards) cast by him at himself, triggered, as a glyph slot applies its
     *     spell; 5. Slow at C;
     *  6. a wait, kShortMs, at which he casts Focus Magic at himself through the cast handler's calls (refused);
     *  7. a wait, kShortMs, at which he casts Focus Magic at B the same way;
     *  8. a wait, kFireballMs, at which B takes Precision and the crit aura at NonCritAuraPoints() and casts Fireball at
     *     A through the cast handler's calls, so its hit cannot crit;
     *  9. a wait, kFireballMs, at which the scenario keeps whether he holds a 54648, then B's crit aura is taken off and
     *     put on at +100 and B casts Fireball at A the same way, so its hit crits;
     * 10. Flame Orb, kOrbMs to the end: right after the cast his 54648 is kept, its effect 0 and full duration, and
     *     whether B holds a 54648.
     * At each Slow's read the scenario keeps which Camels hold his Slow; right after step 7 acts whether B holds his
     * Focus Magic.
     *
     * `utility`: `slow=<A held at 1><AB at 2>,far=<3's result>/<C at 3><ABC at 5>,focus=self:<6's result>,on:<B holds
     * it>,plain:<133 damage logs in step 8's windows>/<the crits among them>:<54648 on him at step 9's act>,proc:<54648
     * on him>@<its amount>/<its duration>/B<54648 on B>,orb=<82739 damage logs of his in step 10's windows>/<the
     * SMSG_AURA_UPDATE packets there that put 79683 on him, one for each cast of it>`. OK at slow=101, far
     * OUT_OF_RANGE/0001, focus self:BAD_TARGETS,on:1,plain:1/0:0,proc:1@3/10000/B0 and orb n/n with n of at least
     * kMinOrbHits (the orb's ten-yard pulse reaches a Camel for part of its flight only).
     */
    class MageArcaneUtility : public MageArcaneProofScenario
    {
    public:
        MageArcaneUtility() : MageArcaneProofScenario("mage-arcane-utility", 1113, "utility") {}

        void Prepare() override
        {
            m_second = ObjectGuid();
            m_secondStaged = false;
            MageArcaneProofScenario::Prepare();
        }

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override { return { { 9166, 0 } }; }
        std::vector<uint32> Spells() const override { return { kSlow, kFocusMagic, kFlameOrb }; }
        uint32 CasterAura() const override { return kPrecision; }
        int32 NonCritAuraPoints() const override { return -100; }
        uint32 TargetCount() const override { return 2; }
        std::vector<std::pair<float, float> > ExtraTargets() const override { return { { kFarAhead, 0.0f } }; }
        uint32 TargetAura() const override { return kHitMe; }
        uint32 CastEveryMs() const override { return kEveryMs; }
        uint32 CastReadMs() const override { return kReadMs; }

        void AfterStage(Player& p) override
        {
            TakeOff(p, { kOffensiveState, kManaAdept });
            int32 points = kOffensiveStatePoints;
            p.CastCustomSpell(&p, kOffensiveState, &points, NULL, NULL, true);
            m_rec.Note("his " + U(kOffensiveState) + " cast again at " + U(uint32(kOffensiveStatePoints)) + ": " + HolderOf(&p, kOffensiveState));
            const float y = P0.y + kSecondOffset;
            Player* second = SpawnPlayer(P0.x, y, Ground(P0.x, y, P0.z) + PlayerLift(), PlayerFacing(), CLASS_MAGE);
            if (!second)
            {
                m_rec.Note("the second mage did not spawn");
                return;
            }
            m_second = second->GetObjectGuid();
            // Focus Magic goes to a member of his group only: one in memory, as the harness's friends share
            m_party.reset(new Group());
            p.SetGroup(m_party.get(), 0);
            second->SetGroup(m_party.get(), 0);
            StagePlan plan;
            plan.level = kLevel;
            plan.spells = { kFireball };
            m_secondStaged = StagePlayer(*second, plan);
            m_rec.Note(std::string("the second mage: level ") + U(second->getLevel()) + ", " + U(kFireball) +
                       (second->HasSpell(kFireball) ? " known" : " not known") + (m_secondStaged ? "; staged" : "; not staged"));
        }

        std::vector<Step> Steps() const override
        {
            Step farRefused = AuraCastAt(kSlow, kCamelC, 0);
            farRefused.refusal = true;
            return { AuraCastAt(kSlow, kCamelA, 0), AuraCastAt(kSlow, kCamelB, 0), farRefused, SelfAura(kGlyphOfSlow, kEveryMs),
                     AuraCastAt(kSlow, kCamelC, 0), Wait(kShortMs), Wait(kShortMs), Wait(kFireballMs), Wait(kFireballMs),
                     AuraCast(kFlameOrb, kOrbMs) };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return ArcanePrints({
                // 11255: 26 fields, fnv cb63d629
                { 11255, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 18469 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 18469: 26 fields, fnv 3204750c
                { 18469, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 27 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 31589: 72 fields, fnv b6a65259
                { 31589, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -60 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.EffectSpellClassMask.Flags", 14684919 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 218 }, { "eff1.EffectBasePoints", -60 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 12589815 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 216 }, { "eff2.EffectBasePoints", -30 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags", 4194437 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                // 63091: 26 fields, fnv f6345f4e
                { 63091, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.EffectSpellClassMask.Flags2", 256 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 54646: 49 fields, fnv 76938464
                { 54646, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 57 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 42 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 54648 }, { "eff1.ImplicitTarget_0", 57 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 54648: 26 fields, fnv 1cbd0593
                { 54648, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 133: 26 fields, fnv 81dba6e7
                { 133, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 13 }, { "eff0.EffectBonusCoefficient", 1067332927 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 9 }, { "eff0.EffectRealPointsPerLevel", 1058642330 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 82731: 26 fields, fnv 53501c97
                { 82731, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 84765: 26 fields, fnv 83712bbf
                { 84765, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 44214 }, { "eff0.EffectMiscValue_1", 3019 }, { "eff0.EffectRadiusIndex_0", 36 }, { "eff0.ImplicitTarget_0", 47 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 82690: 49 fields, fnv 738c6c61
                { 82690, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 23 }, { "eff0.EffectAuraPeriod", 500 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 82734 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 104 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 82734: 26 fields, fnv af0731ee
                { 82734, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 1000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.ImplicitTarget_0", 18 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 82736: 26 fields, fnv 63cfd739
                { 82736, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -90 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 82739: 26 fields, fnv 47d44820
                { 82739, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 174 }, { "eff0.EffectBonusCoefficient", 1040791372 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 22 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 100446: 72 fields, fnv d831e1e8
                { 100446, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 49 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 184 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 186 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
            });
        }

        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
        {
            std::map<std::string, int64>& reads = st.seen[k].reads;
            Step const& step = st.steps[k];
            if (atRead && k + 1 == st.steps.size())
            {
                // the group ends before the players are taken out of the world
                if (Player* second = sPlayerRegistry.Find(m_second))
                {
                    second->SetGroup(NULL);
                }
                p->SetGroup(NULL);
                m_party.reset();
            }
            if (atRead)
            {
                if (step.spell == kSlow && IsCast(step))
                {
                    std::string text;
                    for (uint32 camel = 0; camel < st.targets.size(); ++camel)
                    {
                        Creature* unit = Get(st.targets[camel]);
                        const bool held = unit && unit->Auras().GetSpellAuraHolder(kSlow, p->GetObjectGuid());
                        reads["slow" + U(camel)] = held ? 1 : 0;
                        text += (camel ? ", " : "") + std::string("Camel ") + U(camel + 1) + (held ? " holds it" : " none");
                    }
                    m_rec.Note("his " + U(kSlow) + ": " + text);
                }
                return;
            }
            switch (k)
            {
                case kSelectStep:
                    p->SetSelectionGuid(target->GetObjectGuid());
                    m_rec.Note("he selects Camel A, as a client does before it casts at it");
                    break;
                case kFocusSelfStep:
                    m_rec.Note("he casts " + U(kFocusMagic) + " at himself through the cast handler's calls");
                    CastAsHandler(p, kFocusMagic, p, uint8(k + 1));
                    break;
                case kFocusStep:
                {
                    Player* second = m_secondStaged ? sPlayerRegistry.Find(m_second) : NULL;
                    if (!second)
                    {
                        m_rec.Note("the second mage is not there");
                        break;
                    }
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    CastAsHandler(p, kFocusMagic, second, uint8(k + 1));
                    reads["focus"] = second->Auras().GetSpellAuraHolder(kFocusMagic, p->GetObjectGuid()) ? 1 : 0;
                    m_rec.Note("B's " + U(kFocusMagic) + ": " + HolderOf(second, kFocusMagic));
                    break;
                }
                case kPlainCastStep:
                {
                    Player* second = m_secondStaged ? sPlayerRegistry.Find(m_second) : NULL;
                    Creature* camelA = Get(st.targets[kCamelA]);
                    if (!second || !camelA)
                    {
                        m_rec.Note("the second mage or Camel A is not there; B's Fireball is not cast");
                        break;
                    }
                    second->CastSpell(second, kPrecision, true);
                    int32 points = NonCritAuraPoints();
                    second->CastCustomSpell(second, kCritAura, &points, NULL, NULL, true);
                    second->SetPower(POWER_MANA, second->GetMaxPower(POWER_MANA));
                    m_rec.Note("B casts " + U(kFireball) + " at Camel A under the crit aura at " + Num(points));
                    reads["castPlain"] = CastAsHandler(second, kFireball, camelA, uint8(k + 1));
                    break;
                }
                case kSecondCastStep:
                {
                    reads["plainProc"] = p->Auras().HasAura(kFocusProc) ? 1 : 0;
                    m_rec.Note("his " + U(kFocusProc) + " after B's hit that does not crit: " + HolderOf(p, kFocusProc));
                    Player* second = m_secondStaged ? sPlayerRegistry.Find(m_second) : NULL;
                    Creature* camelA = Get(st.targets[kCamelA]);
                    if (!second || !camelA)
                    {
                        m_rec.Note("the second mage or Camel A is not there; B's Fireball is not cast");
                        break;
                    }
                    second->CastSpell(second, kPrecision, true);
                    second->Auras().RemoveAurasDueToSpell(kCritAura);
                    int32 points = kCritAuraPoints;
                    second->CastCustomSpell(second, kCritAura, &points, NULL, NULL, true);
                    second->SetPower(POWER_MANA, second->GetMaxPower(POWER_MANA));
                    m_rec.Note("B casts " + U(kFireball) + " at Camel A under the crit aura at +" + U(uint32(kCritAuraPoints)));
                    reads["castB"] = CastAsHandler(second, kFireball, camelA, uint8(k + 1));
                    break;
                }
                case kOrbStep:
                {
                    Aura const* proc = p->Auras().GetAura(kFocusProc, EFFECT_INDEX_0);
                    reads["proc"] = proc ? 1 : 0;
                    reads["procAmount"] = proc ? proc->GetModifier()->m_amount : 0;
                    reads["procDuration"] = HolderDuration(p, kFocusProc);
                    m_rec.Note("his " + U(kFocusProc) + ": " + HolderOf(p, kFocusProc) + ", full duration " + Num(reads["procDuration"]));
                    Player* second = m_secondStaged ? sPlayerRegistry.Find(m_second) : NULL;
                    reads["procOnB"] = !second ? kNone : second->Auras().HasAura(kFocusProc) ? 1 : 0;
                    m_rec.Note("B's " + U(kFocusProc) + ": " + (second ? HolderOf(second, kFocusProc) : std::string("B is not there")));
                    break;
                }
                default:
                    break;
            }
        }

        std::string Own(St const& st) const override
        {
            if (st.steps.size() != kSteps)
            {
                return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
            }
            const std::string slow = Num(Kept(st, kSlowA, "slow0")) + Num(Kept(st, kSlowB, "slow0")) + Num(Kept(st, kSlowB, "slow1"));
            const std::string distant = ResultName(CastFailedResult(kSlowFarRefused, kSlow)) + "/" + Num(Kept(st, kSlowFarRefused, "slow2")) +
                                        Num(Kept(st, kSlowFar, "slow0")) + Num(Kept(st, kSlowFar, "slow1")) + Num(Kept(st, kSlowFar, "slow2"));
            uint32 plainCrits = 0;
            const uint32 plainHits = FireballHits(kPlainCastStep, plainCrits);
            const std::string focus = "self:" + ResultName(CastFailedResult(kFocusSelfStep, kFocusMagic)) + ",on:" +
                                      Num(Kept(st, kFocusStep, "focus")) + ",plain:" + U(plainHits) + "/" + U(plainCrits) + ":" +
                                      Num(Kept(st, kSecondCastStep, "plainProc")) + ",proc:" + Num(Kept(st, kOrbStep, "proc")) + "@" +
                                      Num(Kept(st, kOrbStep, "procAmount")) + "/" + Num(Kept(st, kOrbStep, "procDuration")) +
                                      "/B" + Num(Kept(st, kOrbStep, "procOnB"));
            const uint32 hits = uint32(HitAmounts(kOrbStep, kOrbHit).size());
            const uint32 procs = MissilesGains(kOrbStep);

            const std::string value = "slow=" + slow + ",far=" + distant + ",focus=" + focus + ",orb=" + U(hits) + "/" + U(procs);
            const bool ok = slow == "101" && distant == "OUT_OF_RANGE/0001" && focus == "self:BAD_TARGETS,on:1,plain:1/0:0,proc:1@3/10000/B0" &&
                            hits >= kMinOrbHits && procs == hits;
            return (ok ? "OK(" : "BUG(") + value + "; slow: his Slow on A at step 1's read, on A and B at step 2's; far: the refusal " +
                   "at C, his Slow on C then, on A, B and C after the glyph; plain: B's Fireball hits and crits, then his 54648; orb: " +
                   "the orb's hits against the Arcane Missiles! they cast)";
        }

    private:
        static constexpr uint32 kSlow = 31589;
        static constexpr uint32 kGlyphOfSlow = 63091;
        static constexpr uint32 kFocusMagic = 54646;
        static constexpr uint32 kFocusProc = 54648;
        static constexpr uint32 kFireball = 133;
        static constexpr uint32 kFlameOrb = 82731;
        static constexpr uint32 kOrbHit = 82739;
        static constexpr uint32 kMissilesBuff = 79683;
        static constexpr uint32 kHitMe = 100446;
        static constexpr int32 kOffensiveStatePoints = 100;
        static constexpr uint32 kLevel = 85;
        static constexpr float kSecondOffset = 4.0f;
        static constexpr float kFarAhead = 32.5f;
        static constexpr uint32 kEveryMs = 2400;
        static constexpr uint32 kReadMs = 2200;
        static constexpr uint32 kShortMs = 600;
        static constexpr uint32 kFireballMs = 4500;
        static constexpr uint32 kOrbMs = 17000;
        static constexpr uint32 kMinOrbHits = 5;
        static constexpr uint32 kCamelA = 0;
        static constexpr uint32 kCamelB = 1;
        static constexpr uint32 kCamelC = 2;
        static constexpr uint32 kSelectStep = 0;
        static constexpr uint32 kSlowA = 0;
        static constexpr uint32 kSlowB = 1;
        static constexpr uint32 kSlowFarRefused = 2;
        static constexpr uint32 kSlowFar = 4;
        static constexpr uint32 kFocusSelfStep = 5;
        static constexpr uint32 kFocusStep = 6;
        static constexpr uint32 kPlainCastStep = 7;
        static constexpr uint32 kSecondCastStep = 8;
        static constexpr uint32 kOrbStep = 9;
        static constexpr size_t kSteps = 10;

        std::unique_ptr<Group> m_party;             ///< his group with the second mage
        ObjectGuid m_second;
        bool m_secondStaged = false;

        /// The damage logs of Fireball (B's alone: he casts none) in step k's windows; `crits` counts the crits among them.
        uint32 FireballHits(uint32 k, uint32& crits) const
        {
            Trace::Roles const& roles = m_rec.Roles();
            const std::string hit = ".hit." + U(kFireball) + "=";
            uint32 hits = 0;
            crits = 0;
            for (std::string const& window : StepWindows(k))
            {
                for (Recorder::Seen const* seen : m_rec.SeenIn(window, SMSG_SPELLNONMELEEDAMAGELOG))
                {
                    if (seen->payload.empty())
                    {
                        continue;
                    }
                    for (std::string const& field : Trace::CombatLogFields(SMSG_SPELLNONMELEEDAMAGELOG, &seen->payload[0],
                                                                           seen->payload.size(), roles))
                    {
                        const size_t at = field.find(hit);
                        uint32 amount = 0, crit = 0;
                        if (at != std::string::npos && sscanf(field.c_str() + at + hit.size(), "%u/%u", &amount, &crit) == 2)
                        {
                            ++hits;
                            crits += crit ? 1 : 0;
                        }
                    }
                }
            }
            return hits;
        }

        /// The SMSG_AURA_UPDATE packets sent to him in step k's windows that put Arcane Missiles! on him, one for each
        /// cast of it (a triggered spell with no visual, which sends no SMSG_SPELL_GO).
        uint32 MissilesGains(uint32 k) const
        {
            Trace::Roles const& roles = m_rec.Roles();
            uint32 gains = 0;
            for (std::string const& window : StepWindows(k))
            {
                for (Recorder::Seen const* seen : m_rec.SeenIn(window, SMSG_AURA_UPDATE))
                {
                    std::string text;
                    uint32 slot = 0, spell = 0;
                    if (!seen->payload.empty() &&
                        Trace::DecodeAuraUpdate(&seen->payload[0], seen->payload.size(), roles, text) &&
                        sscanf(text.c_str(), "target=self slot=%u spell=%u", &slot, &spell) == 2 &&
                        spell == kMissilesBuff)
                    {
                        ++gains;
                    }
                }
            }
            return gains;
        }
    };

    void RegisterMageFocusMagicScenarios(Runner& r)
    {
        r.Register(new MageArcaneUtility());
    }
}
