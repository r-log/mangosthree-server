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

#include "Harness/scenarios/deathknight/DeathKnightScenarioHelpers.h"
#include "entities/motion/MotionMaster.h"
#include "spells/SpellCooldownMgr.h"

#include <ctime>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosDeathKnightDeathGrip.cpp
 * @brief The scenario of a Death Grip on a creature immune to the pull (2269): the taunt it still lands and the
 * cooldown Glyph of Resilient Grip gives back, with a guard on the pull itself.
 */

namespace Harness
{
    namespace
    {
        /// The fingerprints beyond the base prints, as prints.py writes them from the client data.
        std::vector<SpellPrint> const& DeathGripPrints()
        {
            static std::vector<SpellPrint> const prints = DeathKnightPrints(
            {
// 49576: 26 fields, fnv 486cb2c3
{ 49576, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 49560: 72 fields, fnv 32cc7726
{ 49560, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 49575 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 6 }, { "eff0.EffectRadiusIndex_1", 15 }, { "eff0.ImplicitTarget_0", 6 }, { "eff0.ImplicitTarget_1", 47 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 11 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 114 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 49575: 26 fields, fnv 3966ecbe
{ 49575, { { "eff0.present", 1 }, { "eff0.Effect", 42 }, { "eff0.EffectAmplitude", 1115422720 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_1", 150 }, { "eff0.ImplicitTarget_0", 87 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 59309: 26 fields, fnv 56503746
{ 59309, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 6 }, { "eff0.EffectSpellClassMask.Flags", 281474976710656 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 51399: 49 fields, fnv 50a41593
{ 51399, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 11 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 114 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S2269 `deathknight-resilient-grip`: a level 85 human death knight with no talents and a Camel fifteen yards
         * ahead. Three Death Grips (49576), every hit roll forced:
         *  - (a) at the Camel made immune to grips (mechanic 6), without the glyph: the cooldown stays;
         *  - (b) the same with Glyph of Resilient Grip (59309);
         *  - (c) the immunity taken off, the glyph kept.
         *
         * `immune`: the cooldown after (b), `taunt`: whether the immune Camel is taunted after both (a) and (b) (the
         * knight's 51399 on it), `plain`: the cooldown after (c), `pulled`: whether the Camel is in a jump right after
         * the grip of (c) (49575). OK at `immune=ready,taunt=yes,plain=cd,pulled=yes`; at the base (BUG)
         * `immune=cd,taunt=no,plain=cd,pulled=yes`.
         */
        class DeathKnightResilientGrip : public DeathKnightProofScenario
        {
        public:
            DeathKnightResilientGrip()
                : DeathKnightProofScenario("deathknight-resilient-grip", 2269, "deathknightResilientGrip") {}

        protected:
            std::vector<SpellPrint> Prints() const override { return DeathGripPrints(); }
            std::vector<uint32> KitSpells() const override { return { kDeathGrip }; }
            float TargetDistance() const override { return 15.0f; }

            std::vector<Step> Steps() const override { return { Wait(kActMs), Wait(kActMs), Wait(kActMs) }; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (!p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    return;
                }
                camel->Auras().ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_GRIP, k < 2);
                if (k == 1)
                {
                    PutAura(p, kGlyph, p);
                }
                reads["glyph"] = Holds(p, kGlyph);
                camel->Auras().RemoveAurasDueToSpell(kTaunt);
                ReadyCast(*p, kDeathGrip);
                DropForced();
                for (uint32 n = 0; n < 2; ++n)
                {
                    Force(*p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                }
                size_t const from = m_rec.Packets().size();
                p->CastSpell(camel, kDeathGrip, false);
                reads["went"] = CastsSince(m_rec, from, *p, kDeathGrip);
                reads["cd"] = p->Casting().GetSpellCooldownMgr().HasSpellCooldown(kDeathGrip, time(NULL)) ? 1 : 0;
                reads["taunt"] = camel->Auras().GetSpellAuraHolder(kTaunt, p->GetObjectGuid()) ? 1 : 0;
                // the jump is read as it starts: a taunted Camel walks up to him afterwards, pulled or not
                reads["pulled"] = camel->GetMotionMaster()->ActiveKind() == Motion::Kind::Effect ? 1 : 0;
                m_rec.Note("Death Grip " + U(k) + ": cooldown " + (reads["cd"] ? "held" : "none") + ", taunt " +
                           Word(reads["taunt"] == 1) + ", jumping " + Word(reads["pulled"] == 1));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run)";
                }
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    if (Kept(st, k, "went") != 1 || Kept(st, k, "glyph") != (k == 0 ? 0 : 1))
                    {
                        return "INVALID(the grip or the glyph of step " + U(k) + " did not hold)";
                    }
                }
                if (Kept(st, 0, "cd") != 1)
                {
                    return "INVALID(an immune grip without the glyph holds no cooldown)";
                }
                std::string const value = std::string("immune=") + (Kept(st, 1, "cd") ? "cd" : "ready") +
                                          ",taunt=" + Word(Kept(st, 0, "taunt") == 1 && Kept(st, 1, "taunt") == 1) +
                                          ",plain=" + (Kept(st, 2, "cd") ? "cd" : "ready") +
                                          ",pulled=" + Word(Kept(st, 2, "pulled") == 1);
                bool const ok = value == "immune=ready,taunt=yes,plain=cd,pulled=yes";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "a creature immune to the pull is taunted, and the glyph gives back that grip and no other)";
            }

        private:
            static constexpr uint32 kDeathGrip = 49576;
            static constexpr uint32 kTaunt = 51399;
            static constexpr uint32 kGlyph = 59309;
            static constexpr uint32 kActMs = 3000;
            static constexpr size_t kSteps = 3;
        };
    }

    void RegisterDeathKnightDeathGripScenarios(Runner& r)
    {
        r.Register(new DeathKnightResilientGrip());
    }
}
