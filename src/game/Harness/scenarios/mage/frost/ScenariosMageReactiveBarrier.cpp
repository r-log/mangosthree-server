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
 * @file ScenariosMageReactiveBarrier.cpp
 * @brief Scenarios mirroring `spells/classes/mage/frost/ReactiveBarrier.cpp`: MageFrostReactiveBarrier (1016).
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
                p->RemoveSpellCooldown(kIceBarrier, true);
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
            Aura const* barrier = p->GetAura(kIceBarrier, EFFECT_INDEX_0);
            reads["health"] = p->GetHealth();
            reads["belowHalf"] = uint64(p->GetHealth()) * 2 < uint64(p->GetMaxHealth()) ? 1 : 0;
            reads["barrier"] = barrier ? 1 : 0;
            reads["buff"] = p->HasAura(kReactiveBuff) ? 1 : 0;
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

    private:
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

    void RegisterMageReactiveBarrierScenarios(Runner& r)
    {
        r.Register(new MageFrostReactiveBarrier());
    }
}
