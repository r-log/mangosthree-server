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
 * @file ScenariosMageInvocation.cpp
 * @brief Scenarios mirroring `spells/classes/mage/arcane/Invocation.cpp`: MageArcaneInterrupts (1104).
 */

namespace Harness
{
    /**
     * S1104 `mage-arcane-interrupts`: Invocation (84723, rank 2 of 2) and Improved Counterspell (12598, rank 2 of 2) on
     * a staged Arcane mage. Invocation: a hit of his Counterspell (2139) that interrupts a spell its target is casting
     * gives him Invocation's buff (87098) at the rank's 10%, 13% with Glyph of Arcane Blast (62210), whose class mask
     * names the buff; a Counterspell at a target that casts nothing gives none, and no other spell gives it. Improved
     * Counterspell: every Counterspell hit silences its target for 4 s (55021), whether it was casting or not. Staged
     * with Improved Counterspell 2, an Arcane talent, so the stage learns the Arcane tree's spells; Counterspell,
     * Fireball (133) and Invocation 2 learned through Player::learnSpell, as the stage learns its spells (Invocation's
     * talent stands on the second row, which asks for points this stage does not spend). Once staged, his Offensive
     * State (79684) and Mana Adept (76547) are taken off. Three Camels stand ten yards ahead: A (the first), B and C.
     * Before each cast he takes Precision (13843, +6% spell hit), so nothing misses, and the crit aura at -100. A
     * Camel's cast is Spark (32110: 2 s, Nature, no cost, interrupted by an interrupt effect, prevented by a
     * silence) at him, by call. Each Counterspell first takes its cooldown off him by call. Steps, kEveryMs apart
     * unless named:
     *  1. Camel A casts Spark at him, kLeadMs before the next step;
     *  2. Counterspell at A, while A casts;
     *  3. Counterspell at B, which casts nothing;
     *  4. Fireball at B, kFireballMs before the next step;
     *  5. a wait at B, kLeadMs before the next step, after the Fireball's hit;
     *  6. Glyph of Arcane Blast cast at himself, triggered, as GlyphMgr::ApplyGlyph casts it;
     *  7. Camel C casts Spark at him, kLeadMs before the next step;
     *  8. Counterspell at C, while C casts.
     * Right after each step acts the scenario keeps whether the step's Camel casts Spark, the amount of his 87098
     * (effect 0; 0 for none) and the full duration of his 55021 on the step's Camel (-1 for none). At the read of every
     * cast step his 87098 is taken off him by call, so each step reads only the buff it gave.
     *
     * `interrupts`: `casting=<lead><stopped>/<87098>/<55021>,idle=<87098>/<55021>,fireball=<87098>,
     * glyph=<lead><stopped>/<87098>/<55021>`. `<lead>` is 1 when the Camel casts Spark right after the step
     * before the Counterspell acts; `<stopped>` 1 when it casts nothing right after the Counterspell and no
     * SMSG_SPELL_GO of Spark came in the two steps' windows; the others are kept right after the Counterspell
     * acts, `fireball` right after step 5 acts. OK when casting is 11/10/4000, idle 0/4000, fireball 0 and glyph
     * 11/13/4000.
     */
    class MageArcaneInterrupts : public MageProcScenario
    {
    public:
        MageArcaneInterrupts() : MageProcScenario("mage-arcane-interrupts", 1104, "interrupts") {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override { return { { 9166, 1 } }; }
        std::vector<uint32> Spells() const override { return { kCounterspell, kFireball, kInvocation }; }
        uint32 CasterAura() const override { return kPrecision; }
        int32 NonCritAuraPoints() const override { return -100; }
        bool TakesDamage() const override { return true; }
        uint32 TargetCount() const override { return 3; }
        uint32 CastEveryMs() const override { return kEveryMs; }
        uint32 CastReadMs() const override { return kReadMs; }

        void AfterStage(Player& p) override
        {
            for (uint32 spell : { kOffensiveState, kManaAdept })
            {
                const bool held = p.Auras().HasAura(spell);
                p.Auras().RemoveAurasDueToSpell(spell);
                m_rec.Note("his " + U(spell) + (held ? " taken off" : " was not on him"));
            }
            m_rec.Note("his " + U(kInvocation) + (p.Auras().HasAura(kInvocation) ? " on him" : " not on him") + "; his " +
                       U(kImprovedCounterspell) + (p.Auras().HasAura(kImprovedCounterspell) ? " on him" : " not on him"));
        }

        std::vector<Step> Steps() const override
        {
            Step fireball = Aimed(Cast(kFireball, false), kCamelB);
            fireball.everyMs = kFireballMs;
            return { Lead(kCamelA), Counter(kCamelA), Counter(kCamelB), fireball, Aimed(Wait(kLeadMs), kCamelB),
                     SelfAura(kGlyph), Lead(kCamelC), Counter(kCamelC) };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return {
                // 2139: 26 fields, fnv ea673d74
                { 2139, { { "eff0.present", 1 }, { "eff0.Effect", 68 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 12598: 26 fields, fnv f61abcfc
                { 12598, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 55021 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 55021: 26 fields, fnv 3204750c
                { 55021, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 27 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 84723: 26 fields, fnv a1242402
                { 84723, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 231 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 87098 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 87098: 26 fields, fnv 1e749b42
                { 87098, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.EffectSpellClassMask.Flags", 536870912 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 133: 26 fields, fnv 81dba6e7
                { 133, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 13 }, { "eff0.EffectBonusCoefficient", 1067332927 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 9 }, { "eff0.EffectRealPointsPerLevel", 1058642330 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 32110: 26 fields, fnv 56b50723
                { 32110, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 62210: 26 fields, fnv 34f4f9d7
                { 62210, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.EffectSpellClassMask.Flags2", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 79683: 26 fields, fnv 0d0f7f9c
                { 79683, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 79808: 26 fields, fnv 0d0f7f9c
                { 79808, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 79684: 26 fields, fnv 8068d7f8
                { 79684, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 79683 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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

        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
        {
            if (atRead)
            {
                if (IsCast(st.steps[k]))
                {
                    const bool held = p->Auras().HasAura(kInvocationBuff);
                    p->Auras().RemoveAurasDueToSpell(kInvocationBuff);
                    m_rec.Note("at the read: his " + U(kInvocationBuff) + (held ? " taken off" : " was not on him"));
                }
                return;
            }
            if (k == kLeadA || k == kLeadC)
            {
                target->CastSpell(p, kSpark, false);
                m_rec.Note("the Camel casts " + U(kSpark) + " at him");
            }
            std::map<std::string, int64>& reads = st.seen[k].reads;
            Spell const* cast = target->Casting().GetCurrentSpell(CURRENT_GENERIC_SPELL);
            Aura const* buff = p->Auras().GetAura(kInvocationBuff, EFFECT_INDEX_0);
            SpellAuraHolder const* silence = target->Auras().GetSpellAuraHolder(kSilence, p->GetObjectGuid());
            reads["casting"] = cast && cast->m_spellInfo->ID == kSpark ? 1 : 0;
            reads["buff"] = buff ? int64(buff->GetModifier()->m_amount) : 0;
            reads["silence"] = silence ? int64(silence->GetAuraMaxDuration()) : -1;
            const std::string castText = reads["casting"] ? "casts " + U(kSpark) : std::string("casts nothing");
            const std::string silenceText = silence ? "for " + std::to_string(reads["silence"]) + " ms"
                                                    : std::string("none");
            m_rec.Note("right after the step acts: the Camel " + castText + "; his " + U(kInvocationBuff) + " at " +
                       std::to_string(reads["buff"]) + "; his " + U(kSilence) + " on the Camel " + silenceText);
        }

        std::string Own(St const& st) const override
        {
            if (st.steps.size() != kSteps)
            {
                return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
            }
            const std::string casting = Num(Kept(st, kLeadA, "casting")) + Stopped(st, kLeadA, kCounterA) + "/" +
                                        Num(Kept(st, kCounterA, "buff")) + "/" + Num(Kept(st, kCounterA, "silence"));
            const std::string idle = Num(Kept(st, kCounterB, "buff")) + "/" + Num(Kept(st, kCounterB, "silence"));
            const std::string fireball = Num(Kept(st, kFireballRead, "buff"));
            const std::string glyph = Num(Kept(st, kLeadC, "casting")) + Stopped(st, kLeadC, kCounterC) + "/" +
                                      Num(Kept(st, kCounterC, "buff")) + "/" + Num(Kept(st, kCounterC, "silence"));
            const bool ok = casting == "11/10/4000" && idle == "0/4000" && fireball == "0" && glyph == "11/13/4000";
            return (ok ? "OK(" : "BUG(") + std::string("casting=") + casting + ",idle=" + idle + ",fireball=" +
                   fireball + ",glyph=" + glyph + "; casting and glyph: the Camel casting before the Counterspell, " +
                   "its cast stopped, then his 87098 and the Camel's 55021 right after the Counterspell; idle: the " +
                   "same at a Camel that casts nothing; fireball: his 87098 after the Fireball's hit)";
        }

    private:
        static constexpr uint32 kCounterspell = 2139;
        static constexpr uint32 kImprovedCounterspell = 12598;
        static constexpr uint32 kSilence = 55021;
        static constexpr uint32 kInvocation = 84723;
        static constexpr uint32 kInvocationBuff = 87098;
        static constexpr uint32 kFireball = 133;
        static constexpr uint32 kSpark = 32110;
        static constexpr uint32 kGlyph = 62210;
        static constexpr uint32 kOffensiveState = 79684;
        static constexpr uint32 kManaAdept = 76547;
        static constexpr uint32 kPrecision = 13843;
        static constexpr uint32 kEveryMs = 2400;
        static constexpr uint32 kReadMs = 2200;
        static constexpr uint32 kLeadMs = 600;
        static constexpr uint32 kFireballMs = 3600;
        static constexpr uint32 kCamelA = 0;
        static constexpr uint32 kCamelB = 1;
        static constexpr uint32 kCamelC = 2;
        static constexpr uint32 kLeadA = 0;
        static constexpr uint32 kCounterA = 1;
        static constexpr uint32 kCounterB = 2;
        static constexpr uint32 kFireballRead = 4;
        static constexpr uint32 kLeadC = 6;
        static constexpr uint32 kCounterC = 7;
        static constexpr size_t kSteps = 8;

        /// `step` aimed at the Camel of index `camel`.
        static Step Aimed(Step step, uint32 camel)
        {
            step.target = camel;
            return step;
        }

        /// A wait at the Camel of index `camel`, whose cast of Spark the scenario starts right after it acts.
        static Step Lead(uint32 camel)
        {
            return Aimed(Wait(kLeadMs), camel);
        }

        /// His Counterspell at the Camel of index `camel`, its cooldown taken off him by call first.
        static Step Counter(uint32 camel)
        {
            Step step = Aimed(AuraCast(kCounterspell, 0), camel);
            step.clearCooldown = true;
            return step;
        }

        static std::string Num(int64 v)
        {
            return std::to_string(v);
        }

        /// A read ReadOwn kept for step k; -1 when it kept none of that name.
        static int64 Kept(St const& st, uint32 k, char const* name)
        {
            std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
            return i == st.seen[k].reads.end() ? -1 : i->second;
        }

        /// "1" when the Camel of the Counterspell step `counter` casts nothing right after it and no SMSG_SPELL_GO of
        /// Spark came in the windows of the step `lead` that started the cast or of the Counterspell's; else "0".
        static std::string Stopped(St const& st, uint32 lead, uint32 counter)
        {
            const bool stopped = Kept(st, counter, "casting") == 0 && !Triggered(st.seen[lead], kSpark) &&
                                 !Triggered(st.seen[counter], kSpark);
            return stopped ? "1" : "0";
        }
    };

    void RegisterMageInvocationScenarios(Runner& r)
    {
        r.Register(new MageArcaneInterrupts());
    }
}
