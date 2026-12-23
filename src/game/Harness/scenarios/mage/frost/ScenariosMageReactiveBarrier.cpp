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
 * @file ScenariosMageReactiveBarrier.cpp
 * @brief Scenarios mirroring `spells/classes/mage/frost/ReactiveBarrier.cpp`: MageFrostReactiveBarrier (1016),
 * MageFrostReactiveBarrierEdges (1473).
 */

namespace Harness
{
    /**
     * S1016 `mage-frost-reactive-barrier`: Reactive Barrier (86304, rank 2 of 2, its proc at 100%) on a staged Frost
     * mage: Piercing Ice 1, then Ice Barrier (11426) and the talent's second rank learned as spells, and kSpellPower
     * spell power, so the barrier step 2 casts takes the swings of steps 3 and 5 whole. A hit he takes that leaves him
     * alive and below half his maximum health, his health before it less its damage after his absorbs, a hit an absorb
     * takes whole while he is below half included, casts on him the free Ice Barrier buff (86347) and then Ice Barrier,
     * triggered: no mana, its cooldown and its category's started, the buff spent. No crossing of half his health is
     * asked for. Once staged he holds Hit Me (100446) as the GM aura command puts it, so every swing of the Camel at
     * him lands, and his mana is set to its maximum. Steps, each a swing of the Camel at him with his health set first
     * to the step's share of his maximum unless named:
     *  1. at full health; 2. at 50.5%;
     *  3. at 40%: step 2's barrier takes the swing whole while its cooldown runs;
     *  4. a wait, at which Ice Barrier's cooldown is taken off him by call (the stepped clock never runs it out);
     *  5. at 40%: the barrier takes the swing whole, its cooldown ready;
     *  6. his barrier cancelled as the client's right-click does; 7. a wait, at which the cooldown is taken off again;
     *  8. at 40%, with no barrier on him;
     *  9. a wait, at which the cooldown is taken off again, his health is set to 40% and the Camel casts Fire Blast
     *     (2136: instant, no travel) at him, triggered: the barrier step 8 cast takes the spell's hit whole.
     * Right after each step acts the scenario keeps his health, whether he holds Ice Barrier and the buff, whether Ice
     * Barrier is on cooldown for him and whether his mana is at its maximum.
     *
     * `reactive`: `casts=<per step, + when an SMSG_SPELL_GO of 11426 came in its windows> buff=<per step, + when an
     * SMSG_AURA_UPDATE put 86347 on him in its windows> barrier=<per step, + when he held 11426 right after it>
     * cooldown=<per step, + when 11426 was on cooldown for him right after it> fell=<per swing, the health it took>`.
     * OK at casts=-+--+--++ buff=-+--+--++ barrier=-++++--++ cooldown=-++-++-++, with 86347 on him right after no step,
     * his mana at its maximum right after every step, the swings of steps 1, 2 and 8 taking health and those of steps 3
     * and 5 none, Fire Blast at step 9 taking none, and his health below half right after steps 2, 3, 5, 8 and 9 and at
     * half or above right after step 1.
     */
    class MageFrostReactiveBarrier : public MageProcScenario
    {
    public:
        MageFrostReactiveBarrier() : MageProcScenario("mage-frost-reactive-barrier", 1016, "reactive") {}

    protected:
        /// For the scenario that stages him as 1016 does (1473).
        MageFrostReactiveBarrier(char const* name, int order, char const* ownCategory)
            : MageProcScenario(name, order, ownCategory) {}

        std::vector<std::pair<uint32, uint32> > Talents() const override { return { { kPiercingIceTalent, 0 } }; }
        std::vector<uint32> Spells() const override { return { kIceBarrier, kReactiveBarrierTwo }; }
        int32 SpellPower() const override { return kSpellPower; }
        uint32 Watched() const override { return kIceBarrier; }

        void AfterStage(Player& p) override
        {
            PutAura(&p, kHitMe);
            p.SetPower(POWER_MANA, p.GetMaxPower(POWER_MANA));
        }

        std::vector<Step> Steps() const override
        {
            return { SwingAt(kFull, kSwingEveryMs), SwingAt(kJustAboveHalf, kSwingEveryMs),
                     SwingAt(kBelowHalf, kSwingEveryMs), Wait(kShortMs), SwingAt(kBelowHalf, kSwingEveryMs),
                     SelfRemoval(kIceBarrier, kShortMs), Wait(kShortMs), SwingAt(kBelowHalf, kSwingEveryMs),
                     Wait(kShortMs) };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return {
                // 11151: 26 fields, fnv 4b0a6fa0
                { 11151, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 17592186175520 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 11426: 26 fields, fnv 89b76b89
                { 11426, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 438 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1077097267 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 86304: 26 fields, fnv 5320a8a4
                { 86304, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 18350 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                { 18350, { { "absent", 1 } } },
                // 86347: 26 fields, fnv a36e535f
                { 86347, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 4294967296 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 100446: 72 fields, fnv d831e1e8
                { 100446, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 49 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 184 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 186 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 76613: 49 fields, fnv a5f94991
                { 76613, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1075838976 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 911 }, { "eff0.EffectSpellClassMask.Flags", 4943714068337271 }, { "eff0.EffectSpellClassMask.Flags2", 32 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 250 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 79684: 26 fields, fnv 8068d7f8
                { 79684, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 79683 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 79683: 26 fields, fnv 0d0f7f9c
                { 79683, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 71761: 26 fields, fnv 6b2bec1a
                { 71761, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 71757 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 71757: 26 fields, fnv 73f2d232
                { 71757, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1468 }, { "eff0.EffectBonusCoefficient", 1073985094 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 273 }, { "eff0.EffectRealPointsPerLevel", 1110704128 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 2136: 26 fields, fnv 30ec504c
                { 2136, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 23 }, { "eff0.EffectBonusCoefficient", 1054582243 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 9 }, { "eff0.EffectRealPointsPerLevel", 1058642330 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
        }

        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
        {
            if (atRead)
            {
                return;
            }
            std::map<std::string, int64>& reads = st.seen[k].reads;
            if (k == kFirstClearStep || k == kSecondClearStep || k == kSpellStep)
            {
                p->Casting().RemoveSpellCooldown(kIceBarrier, true);
                m_rec.Note("his cooldown of " + U(kIceBarrier) + " taken off by call");
            }
            if (k == kSpellStep)
            {
                p->SetHealth(p->GetMaxHealth() * kBelowHalf / 1000);
                reads["healthSet"] = p->GetHealth();
                m_rec.Note("his health set to " + U(p->GetHealth()) + "; the Camel casts " + U(kFireBlast) +
                           " at him, triggered");
                target->CastSpell(p, kFireBlast, true);
            }
            Aura const* barrier = p->Auras().GetAura(kIceBarrier, EFFECT_INDEX_0);
            reads["health"] = p->GetHealth();
            reads["belowHalf"] = uint64(p->GetHealth()) * 2 < uint64(p->GetMaxHealth()) ? 1 : 0;
            reads["barrier"] = barrier ? 1 : 0;
            reads["buff"] = p->Auras().HasAura(kReactiveBuff) ? 1 : 0;
            reads["cooldown"] = p->HasSpellCooldown(kIceBarrier) ? 1 : 0;
            reads["fullMana"] = p->GetPower(POWER_MANA) == p->GetMaxPower(POWER_MANA) ? 1 : 0;
            m_rec.Note("right after the step: his health " + U(p->GetHealth()) + " of " + U(p->GetMaxHealth()) +
                       ", mana " + U(p->GetPower(POWER_MANA)) + " of " + U(p->GetMaxPower(POWER_MANA)) + "; " +
                       U(kIceBarrier) + " " + HolderOf(p, kIceBarrier) +
                       (barrier ? ", amount " + std::to_string(barrier->GetModifier()->m_amount) : std::string()) +
                       (reads["cooldown"] ? ", on cooldown" : ", ready") + "; " + U(kReactiveBuff) + " " +
                       HolderOf(p, kReactiveBuff));
        }

        std::string Own(St const& st) const override
        {
            if (st.steps.size() != kSteps)
            {
                return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
            }
            std::string casts, buff, barrier, cooldown, fell;
            bool buffKept = false, fullMana = true;
            for (uint32 k = 0; k < kSteps; ++k)
            {
                casts += Triggered(st.seen[k], kIceBarrier) ? "+" : "-";
                buff += BuffPut(k) ? "+" : "-";
                barrier += Kept(st, k, "barrier") == 1 ? "+" : "-";
                cooldown += Kept(st, k, "cooldown") == 1 ? "+" : "-";
                buffKept = buffKept || Kept(st, k, "buff") != 0;
                fullMana = fullMana && Kept(st, k, "fullMana") == 1;
                if (st.steps[k].swing)
                {
                    fell += (fell.empty() ? "" : ",") + std::to_string(Fell(st, k));
                }
            }
            const bool spellTookNone = Kept(st, kSpellStep, "healthSet") > 0 &&
                                       Kept(st, kSpellStep, "health") == Kept(st, kSpellStep, "healthSet");
            const bool falls = Fell(st, kFullStep) > 0 && Fell(st, kCrossStep) > 0 && Fell(st, kBareStep) > 0 &&
                               Fell(st, kCoolingStep) == 0 && Fell(st, kAbsorbedStep) == 0 && spellTookNone;
            const bool halves = Kept(st, kFullStep, "belowHalf") == 0 && Kept(st, kCrossStep, "belowHalf") == 1 &&
                                Kept(st, kCoolingStep, "belowHalf") == 1 && Kept(st, kAbsorbedStep, "belowHalf") == 1 &&
                                Kept(st, kBareStep, "belowHalf") == 1 && Kept(st, kSpellStep, "belowHalf") == 1;
            const bool ok = casts == "-+--+--++" && buff == "-+--+--++" && barrier == "-++++--++" &&
                            cooldown == "-++-++-++" && !buffKept && fullMana && falls && halves;
            const std::string value = "casts=" + casts + " buff=" + buff + " barrier=" + barrier + " cooldown=" +
                                      cooldown + " fell=" + fell;
            const std::string detail = std::string("86347 ") +
                                       (buffKept ? "left on him after a step" : "on him after no step") +
                                       "; his mana " +
                                       (fullMana ? "at its maximum after every step" : "short after a step") +
                                       "; his health " +
                                       (halves ? "below half where wanted" : "not below half where wanted") +
                                       "; Fire Blast at step 9 " +
                                       (spellTookNone ? "took none of his health" : "took some of his health");
            return (ok ? "OK(" : "BUG(") + value + "; " + detail + ")";
        }

    protected:
        static constexpr uint32 kPiercingIceTalent = 11157;
        static constexpr uint32 kIceBarrier = 11426;
        static constexpr uint32 kReactiveBarrierTwo = 86304;
        static constexpr uint32 kReactiveBuff = 86347;
        static constexpr uint32 kHitMe = 100446;
        static constexpr uint32 kFireBlast = 2136;
        static constexpr int32 kSpellPower = 20000;
        static constexpr uint32 kFull = 1000;
        static constexpr uint32 kJustAboveHalf = 505;
        static constexpr uint32 kBelowHalf = 400;
        static constexpr uint32 kSwingEveryMs = 1000;
        static constexpr uint32 kShortMs = 1000;
        static constexpr uint32 kFullStep = 0;
        static constexpr uint32 kCrossStep = 1;
        static constexpr uint32 kCoolingStep = 2;
        static constexpr uint32 kFirstClearStep = 3;
        static constexpr uint32 kAbsorbedStep = 4;
        static constexpr uint32 kSecondClearStep = 6;
        static constexpr uint32 kBareStep = 7;
        static constexpr uint32 kSpellStep = 8;
        static constexpr size_t kSteps = 9;

        /// A read ReadOwn kept for step k; -2 when it kept none of that name.
        static int64 Kept(St const& st, uint32 k, std::string const& name)
        {
            std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
            return i == st.seen[k].reads.end() ? -2 : i->second;
        }

        /// The health step k's swing took: his health before it less his health right after it; -1 when unread.
        static int64 Fell(St const& st, uint32 k)
        {
            const int64 after = Kept(st, k, "health");
            return after < 0 ? -1 : int64(st.seen[k].healthBefore) - after;
        }

        /// Whether an SMSG_AURA_UPDATE in step k's windows put 86347 on him.
        bool BuffPut(uint32 k) const
        {
            Trace::Roles const& roles = m_rec.Roles();
            for (std::string const& window : StepWindows(k))
            {
                std::vector<Recorder::Seen const*> seen = m_rec.SeenIn(window, SMSG_AURA_UPDATE);
                for (size_t i = 0; i < seen.size(); ++i)
                {
                    std::string text;
                    uint32 slot = 0, spell = 0;
                    if (!seen[i]->payload.empty() &&
                        Trace::DecodeAuraUpdate(&seen[i]->payload[0], seen[i]->payload.size(), roles, text) &&
                        sscanf(text.c_str(), "target=self slot=%u spell=%u", &slot, &spell) == 2 &&
                        spell == kReactiveBuff)
                    {
                        return true;
                    }
                }
            }
            return false;
        }
    };

    /**
     * S1473 `mage-frost-reactive-barrier-edges`: Reactive Barrier's two edges, staged as 1016 stages him (Hit Me on him
     * in AfterStage, so every swing of the Camel lands) with Frostbolt (116) learned too and Precision on him before
     * his cast, so it does not miss, and the crit aura at -100. The claims (frost-mage/bundle3-report.md:143-144):
     * "Reactive Barrier ... on a killing blow (maintainer's call, no 4.3 source)" and "Hit below 50% while casting a
     * Frostbolt: Ice Barrier still fires". Steps:
     *  1. Frostbolt at the Camel, which the Camel's swing strikes kSwingAtMs in, his health set to 15000 first (his
     *     SwingHealth, below half his maximum of 37735, which half is 18867; the Camel's swing is 550..950 and a
     *     landed one, crit included, leaves him alive; StagedCasterScenario.h:1329): the buff 86347 and then Ice Barrier
     *     (11426) are cast on him mid-cast and his Frostbolt still lands;
     *  2. a wait, at whose act Ice Barrier's cooldown is taken off him by call and his barrier is taken off;
     *  3. a wait, at whose act the cooldown is taken off again, his health is set to 1 and the Camel casts Fire Blast
     *     (2136) at him, triggered (1016's step 9): the hit kills him, no barrier is cast; `alive` is read right after,
     *     then he is resurrected (Player::ResurrectPlayer(1.0f)).
     * At step 1 the scenario keeps the SMSG_SPELL_GO of 11426 in its windows, whether an SMSG_AURA_UPDATE put 86347 on
     * him, whether his 116 was logged as a hit and the cast time of its SMSG_SPELL_START; at step 3, `alive` and the
     * SMSG_SPELL_GO of 11426 in its windows.
     *
     * `reactiveEdges`: `casting=<11426 SPELL_GO>/<86347 put: 1 or 0>/<116 hit logged: 1 or 0>/<116's cast time in
     * ms>,killing=<alive after the blow: 1 or 0>/<11426 SPELL_GO>`. OK at `casting=1/1/1/2000,killing=0/0`: the
     * 2000 ms is Frostbolt's own, the hit takes his health from 15000 to below it, and the killing blow, which leaves
     * no health to be left below half, casts nothing. Both are pins: ReactiveBarrier.cpp:72-84 has no casting rule
     * (a hit while casting is a hit), :89-95 refuses a hit with `damage >= health`, the maintainer's call.
     * He dies at step 3 on purpose, so the scenario declares `Dies()`: the death criteria that fires ("Total deaths",
     * Achievement_Criteria.dbc row 111) is the plan's, not a leak (RecordedScenario.cpp:154-158).
     * On master, without the Mage stack's Reactive Barrier, the record reads `casting=0/0/1/2000,killing=0/0` (from the
     * code, not run).
     */
    class MageFrostReactiveBarrierEdges : public MageFrostReactiveBarrier
    {
    public:
        MageFrostReactiveBarrierEdges()
            : MageFrostReactiveBarrier("mage-frost-reactive-barrier-edges", 1473, "reactiveEdges") {}

    protected:
        std::vector<uint32> Spells() const override { return { kIceBarrier, kReactiveBarrierTwo, kBolt }; }
        uint32 CasterAura() const override { return kPrecisionAura; }
        int32 NonCritAuraPoints() const override { return -100; }
        uint32 SwingHealth() const override { return kStruckHealth; }
        bool Dies() const override { return true; }

        std::vector<Step> Steps() const override
        {
            return { CastStruckAt(kBolt, kSwingAtMs), Wait(kWaitMs), Wait(kWaitMs) };
        }

        std::vector<SpellPrint> Prints() const override
        {
            std::vector<SpellPrint> prints = MageFrostReactiveBarrier::Prints();
            const std::vector<SpellPrint> own = {
// 116: 72 fields, fnv e7ba11a7
{ 116, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 17 }, { "eff1.EffectBonusCoefficient", 1064396915 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 3 }, { "eff1.EffectRealPointsPerLevel", 1056964608 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 118 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 13843: 49 fields, fnv c66a1548
{ 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 23434: 26 fields, fnv 6bb46cc2
{ 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
            prints.insert(prints.end(), own.begin(), own.end());
            return prints;
        }

        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
        {
            if (atRead)
            {
                return;
            }
            std::map<std::string, int64>& reads = st.seen[k].reads;
            if (k == kClearStep)
            {
                p->Casting().RemoveSpellCooldown(kIceBarrier, true);
                p->Auras().RemoveAurasDueToSpell(kIceBarrier);
                p->Auras().RemoveAurasDueToSpell(kReactiveBuff);
                m_rec.Note("his cooldown of " + U(kIceBarrier) + " taken off by call and his barrier off: " +
                           HolderOf(p, kIceBarrier) + "; " + U(kReactiveBuff) + " " + HolderOf(p, kReactiveBuff));
            }
            else if (k == kKillStep)
            {
                p->Casting().RemoveSpellCooldown(kIceBarrier, true);
                p->SetHealth(1);
                m_rec.Note("his cooldown of " + U(kIceBarrier) + " taken off by call, his health set to 1; the Camel "
                           "casts " + U(kFireBlast) + " at him, triggered");
                target->CastSpell(p, kFireBlast, true);
                reads["alive"] = p->IsAlive() ? 1 : 0;
                m_rec.Note(std::string("right after the blow he is ") + (reads["alive"] ? "alive" : "dead") + "; " +
                           U(kIceBarrier) + " " + HolderOf(p, kIceBarrier) + "; resurrected at full health");
                p->ResurrectPlayer(1.0f);
            }
        }

        std::string Own(St const& st) const override
        {
            if (st.steps.size() != kSteps || st.seen.size() != kSteps)
            {
                return "BUG(the steps did not run)";
            }
            Seen const& struck = st.seen[kBoltStep];
            const CastPath path = CastPathOf(kBoltStep);
            const uint32 casts = Count(struck.triggered, kIceBarrier);
            const uint32 buff = BuffPut(kBoltStep) ? 1 : 0;
            const uint32 hit = struck.logRead ? 1 : 0;
            const uint32 castTime = path.start == kBolt ? path.castTime : 0;
            const int64 alive = Kept(st, kKillStep, "alive");
            const uint32 killCasts = Count(st.seen[kKillStep].triggered, kIceBarrier);
            uint32 maxHealth = 0;
            if (Player* p = sPlayerRegistry.Find(st.player))
            {
                maxHealth = p->GetMaxHealth();
            }
            const bool belowHalf = uint64(struck.swingHealthAfter) * 2 < maxHealth;
            const std::string value = "casting=" + U(casts) + "/" + U(buff) + "/" + U(hit) + "/" + U(castTime) +
                                      ",killing=" + std::to_string(alive) + "/" + U(killCasts);
            const bool ok = casts == 1 && buff == 1 && hit == 1 && castTime == 2000 && alive == 0 && killCasts == 0 &&
                            belowHalf;
            const std::string detail = "wanted the Frostbolt that began at 2000 ms, struck by the Camel's swing (his "
                                       "health " + U(struck.swingHealthBefore) + "->" + U(struck.swingHealthAfter) +
                                       ", below half of his " + U(maxHealth) + " " + (belowHalf ? "yes" : "no") + "), to cast 86347 and Ice "
                                       "Barrier once and still land, and the Fire Blast at 1 health to kill him and "
                                       "cast no Ice Barrier)";
            return ok ? value + "(OK: " + detail : "BUG(" + value + ": " + detail;
        }

    private:
        static constexpr uint32 kBolt = 116;
        static constexpr uint32 kPrecisionAura = 13843;
        static constexpr uint32 kStruckHealth = 15000;
        static constexpr uint32 kSwingAtMs = 500;
        static constexpr uint32 kWaitMs = 1000;
        static constexpr uint32 kBoltStep = 0;
        static constexpr uint32 kClearStep = 1;
        static constexpr uint32 kKillStep = 2;
        static constexpr size_t kSteps = 3;

        /// How many of `spells` are `spellId`.
        static uint32 Count(std::vector<uint32> const& spells, uint32 spellId)
        {
            return uint32(std::count(spells.begin(), spells.end(), spellId));
        }
    };

    void RegisterMageReactiveBarrierScenarios(Runner& r)
    {
        r.Register(new MageFrostReactiveBarrier());
        r.Register(new MageFrostReactiveBarrierEdges());
    }
}
