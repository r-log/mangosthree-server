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

#include "Harness/scenarios/warrior/WarriorScenarioHelpers.h"

#include "movement/JumpArc.h"
#include "WorldPacket.h"
#include "session/WorldSession.h"
#include "session/handlers/spells/SpellHandlers.h"
#include "session/packets/spells/CastTargetsPacket.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarriorHeroicLeap.cpp
 * @brief The scenario of a warrior's Heroic Leap (1818): the speed of the leap and the height of its arc.
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of Heroic Leap (6544), the damage it triggers on landing (52174) and 79636, as prints.py writes
        /// them from the client data.
        std::vector<SpellPrint> const& HeroicLeapPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
// 6544: 72 fields, fnv 25747d12
{ 6544, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 47319 }, { "eff0.EffectMiscValue_1", 1881 }, { "eff0.ImplicitTarget_0", 87 }, { "eff1.present", 1 }, { "eff1.Effect", 42 }, { "eff1.EffectAmplitude", 1082130432 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 25 }, { "eff1.EffectMiscValue_1", 100 }, { "eff1.ImplicitTarget_0", 87 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 32 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 52174 }, { "eff2.ImplicitTarget_0", 87 }, { "eff2.EffectIndex", 2 } } },
// 52174: 26 fields, fnv 88a73a1b
{ 52174, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.ImplicitTarget_0", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 79636: 26 fields, fnv cbe461e1
{ 79636, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1818 `warrior-heroic-leap`: a level 85 human warrior in Battle Stance, taught Heroic Leap (6544), the Camel
         * kCamelYards yards in front of him, out of the way. One step, a wait whose act is his Heroic Leap at the point
         * kLeapYards yards in front of him, sent as the 4.3.4 client sends a cast at a point (a CMSG_CAST_SPELL with the
         * targets of TARGET_FLAG_DEST_LOCATION: the point) to the cast handler itself. A second wait follows the first, a
         * short one: its move is read in the first, its hit 52174 (SMSG_SPELL_GO, `hit=after`) in the second.
         *
         * `heroicLeap`: `speed=<yards a second>,arc=<yards>`, the first SMSG_MONSTER_MOVE of his in the step's windows: the
         * speed its ground distance from its start to its last point over its MoveTime, rounded; the arc the bow of its
         * parabola about its chord, its vertical acceleration times the squared duration over 8, to a tenth of a yard, `-`
         * for a move with no parabola. Retail (the retail 4.3.4 sniff, build 15595, 2012-05-28): 19 of 19 Heroic Leaps at
         * 49.6 to 49.8 yards a second on the ground distance, and on every one the bow is 2.50 yards, the spell's own floor
         * (effect 1, miscvalue 25), whatever the leap's length (15 to 33 yards) or its slope (24 yards down to 4 yards up):
         * the gravity is 20 over the squared MoveTime. The height above the launch point is then the bow's, shifted by the
         * slope (Movement::JumpArc::ApexOfAmplitude), and is told in the detail, not judged. OK at `speed=50,arc=2.5` (the
         * speed within a yard of 50, the arc within a third of a yard of 2.5). The head before this fix (its first judge read the apex, 6.2) reads `speed=50,arc=4.1` on this one
         * (BUG: the clearance of 2.5 yards above the higher end, solved into a bow of 4.1 yards on a 3.7 yard climb) and the
         * master reads `speed=35,arc=4.1` (BUG): the leap flies at Spell.dbc's own 35, on the old jump's own heights.
         */
        class WarriorHeroicLeap : public WarriorMoveScenario
        {
        public:
            WarriorHeroicLeap() : WarriorMoveScenario("warrior-heroic-leap", 1818, "heroicLeap") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kHeroicLeap }; }
            float TargetDistance() const override { return kCamelYards; }

            void AfterStage(Player& p) override
            {
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
            }

            std::vector<Step> Steps() const override { return { Wait(kJumpMs), Wait(kStepMs) }; }

            std::vector<SpellPrint> Prints() const override { return WarriorPrints(HeroicLeapPrints()); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps || !p)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || k != 0)
                {
                    return;
                }
                float const x = p->Where().X() + kLeapYards;
                float const y = p->Where().Y();
                Load(x, y);
                float const z = Ground(x, y, p->Where().Z());
                PlanExploration(st, x, y, z);
                st.seen[k].reads["cast"] = CastAtPoint(p, kHeroicLeap, x, y, z, uint8(k + 1)) ? 1 : 0;
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the step did not run, or " + U(st.steps.size()) + " steps came of " + U(kSteps) + ")";
                }
                MoveRead const move = MoveIn(0, st.player);
                float const apex = move.trajectory ? Movement::JumpArc::ApexOfAmplitude(move.rise, move.dz) : 0.0f;
                std::string const value = "speed=" + WholeText(move.read, move.groundSpeed) + ",arc=" +
                                          TenthsText(move.read && move.trajectory, move.rise);
                std::vector<uint32> const& later = st.seen[1].triggered;
                bool const hitLater = std::count(later.begin(), later.end(), kHeroicLeapHit) == 1;
                bool const ok = Kept(st, 0, "cast") == 1 && CastFailedResult(0, kHeroicLeap) < 0 && move.read && move.trajectory &&
                                Within(move.groundSpeed, kRetailSpeed, kSpeedSlack) && Within(move.rise, kRetailArc, kArcSlack);
                std::string const detail =
                    "Heroic Leap flies at 50 yards a second on its ground distance (within a yard) with the 2.5 yard bow of its own floor "
                    "about its chord, as every retail leap does whatever its length or slope (within a third of a yard); the move read " +
                    TenthsText(move.read, move.groundSpeed) + " yards a second over " + TenthsText(move.read, move.ground) +
                    " yards of ground in " + U(move.durationMs) + " ms, a climb of " + TenthsText(move.read, move.dz) +
                    " yards, so its height above the launch point is " + TenthsText(move.read && move.trajectory, apex) + " yards";
                // the leap is in the first, short step and its hit in the second: the move starts at the cast, the hit
                // falls as the missile arrives
                return value + ",hit=" + (hitLater ? "after" : "BUG(not after the leap's start)") +
                       (ok && hitLater ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kHeroicLeap = 6544;
            static constexpr float kCamelYards = 40.0f;
            static constexpr float kLeapYards = 30.0f;
            static constexpr uint32 kHeroicLeapHit = 52174;
            static constexpr uint32 kJumpMs = 300;      ///< shorter than the missile's flight over kLeapYards
            static constexpr uint32 kStepMs = 2200;
            static constexpr uint32 kSteps = 2;
            static constexpr float kRetailSpeed = 50.0f;
            static constexpr float kSpeedSlack = 1.0f;
            static constexpr float kRetailArc = 2.5f;
            static constexpr float kArcSlack = 0.34f;

            /// His cast of `spell` at the point (x, y, z) as the 4.3.4 client sends it (Spell_C.cpp, the CMSG_CAST_SPELL branch
            /// of the cast packet's writer, then SpellPutCastTargets in SpellCast.cpp): the cast count (uint8), the spell id
            /// (uint32), the glyph index (uint32, 0), the cast flags (uint8, 0), then the targets as WriteCastTargets writes
            /// them, here TARGET_FLAG_DEST_LOCATION with no transport and the point. The packet goes to the cast handler itself
            /// (SpellHandlers::HandleCastSpell), which reads it in that order and runs its own checks before it starts the
            /// spell. Returns the spell id sent.
            uint32 CastAtPoint(Player* p, uint32 spell, float x, float y, float z, uint8 castCount)
            {
                SpellCastTargets targets;
                targets.setDestination(x, y, z);
                WorldPacket packet(CMSG_CAST_SPELL, 1 + 4 + 4 + 1 + 4 + 1 + 4 * 3);
                packet << uint8(castCount);
                packet << uint32(spell);
                packet << uint32(0);
                packet << uint8(0);
                WriteCastTargets(packet, targets);
                float const dx = x - p->Where().X();
                float const dy = y - p->Where().Y();
                char text[256];
                snprintf(text, sizeof(text), "the client's cast packet: cast count %u, spell %u, glyph index 0, cast flags 0, the point "
                         "(%.1f, %.1f, %.1f), %.1f yd from him; handed to the cast handler", uint32(castCount), spell, x, y, z,
                         std::sqrt(dx * dx + dy * dy));
                m_rec.Note(text);
                SpellHandlers::HandleCastSpell(*SessionOf(*p), packet);
                return spell;
            }
        };
    }

    void RegisterWarriorHeroicLeapScenarios(Runner& r)
    {
        r.Register(new WarriorHeroicLeap());
    }
}
