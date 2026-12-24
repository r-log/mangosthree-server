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
#include "spells/SpellCooldownMgr.h"

#include <ctime>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosDeathKnightDeathGrip.cpp
 * @brief The scenario of Glyph of Resilient Grip (2269): Death Grip's cooldown after a grip on a creature immune to the
 * pull, with a guard on the pull itself.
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
            });
            return prints;
        }

        /**
         * S2269 `deathknight-resilient-grip`: a level 85 human death knight with no talents and a Camel fifteen yards
         * ahead. Three Death Grips (49576), every hit roll forced:
         *  - (a) at the Camel made immune to grips (mechanic 6), without the glyph: the cooldown stays (a guard);
         *  - (b) the same with Glyph of Resilient Grip (59309);
         *  - (c) the immunity taken off, the glyph kept.
         *
         * `immune`: the cooldown after (b), `taunt`: whether the immune Camel is taunted (49560) after (b), `plain`:
         * the cooldown after (c), `pulled`: whether the Camel made the jump (49575) of (c). The immune grip fails as a
         * whole, so it taunts nothing. OK at `immune=ready,taunt=no,plain=cd,pulled=yes`; at the base (BUG)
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
                    if (k == 2)
                    {
                        reads["pulled"] = CastsSince(m_rec, m_from, *camel, kJump) > 0 ? 1 : 0;
                    }
                    return;
                }
                if (k < 2)
                {
                    camel->Auras().ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_GRIP, true);
                }
                else
                {
                    camel->Auras().ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_GRIP, false);
                }
                if (k == 1)
                {
                    PutAura(p, kGlyph, p);
                }
                reads["glyph"] = Holds(p, kGlyph);
                ReadyCast(*p, kDeathGrip);
                DropForced();
                for (uint32 n = 0; n < 2; ++n)
                {
                    Force(*p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                }
                m_from = m_rec.Packets().size();
                p->CastSpell(camel, kDeathGrip, false);
                reads["went"] = CastsSince(m_rec, m_from, *p, kDeathGrip);
                reads["cd"] = p->Casting().GetSpellCooldownMgr().HasSpellCooldown(kDeathGrip, time(NULL)) ? 1 : 0;
                reads["taunt"] = Holds(camel, kPull);
                m_rec.Note("Death Grip " + U(k) + ": cooldown " + (reads["cd"] ? "held" : "none") + ", taunt " +
                           Word(reads["taunt"] == 1));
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
                                          ",taunt=" + Word(Kept(st, 1, "taunt") == 1) +
                                          ",plain=" + (Kept(st, 2, "cd") ? "cd" : "ready") +
                                          ",pulled=" + Word(Kept(st, 2, "pulled") == 1);
                bool const ok = value == "immune=ready,taunt=no,plain=cd,pulled=yes";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "the glyph gives back a grip that fails on an immune target, and no other)";
            }

        private:
            static constexpr uint32 kDeathGrip = 49576;
            static constexpr uint32 kPull = 49560;
            static constexpr uint32 kJump = 49575;
            static constexpr uint32 kGlyph = 59309;
            static constexpr uint32 kActMs = 3000;
            static constexpr size_t kSteps = 3;

            size_t m_from = 0;
        };
    }

    void RegisterDeathKnightDeathGripScenarios(Runner& r)
    {
        r.Register(new DeathKnightResilientGrip());
    }
}
