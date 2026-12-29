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
#include "data/dbc/DBCStores.h"
#include "spells/SpellCooldownMgr.h"
#include "Utilities/WorldClock.h"

#include <ctime>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarriorThrowdown.cpp
 * @brief The scenario of Throwdown: the stun, the rage, the cooldown and the stance it asks for (1894).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of 1894: Throwdown (85388), Juggernaut (64976, taught with it: the talent Throwdown
        /// follows), and the Arms staging's Mortal Strike (12294), Anger Management (12296), Two-Handed Weapon
        /// Specialization (12712), Strikes of Opportunity (76838) and War Academy rank 3 (84572), as prints.py writes
        /// them from the client data; the base prints (the stances, Defensive State, Victorious State and Victorious)
        /// come from WarriorPrints.
        std::vector<SpellPrint> const& ThrowdownPrints()
        {
            static std::vector<SpellPrint> const prints = WarriorPrints(
            {
// 85388: 26 fields, fnv 8e0a4500
{ 85388, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 12 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 64976: 72 fields, fnv 977fe999
{ 64976, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 262 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 275 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 7 }, { "eff1.EffectSpellClassMask.Flags", 1 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 107 }, { "eff2.EffectBasePoints", -2000 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 11 }, { "eff2.EffectSpellClassMask.Flags", 1 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 12294: 72 fields, fnv eec36ce5
{ 12294, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 118 }, { "eff0.EffectBasePoints", -25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 121 }, { "eff1.EffectBasePoints", 94 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 80 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 12296: 49 fields, fnv 619c298e
{ 12296, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 85 }, { "eff0.EffectBasePoints", 17 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 213 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 12712: 26 fields, fnv c15687bd
{ 12712, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 76838: 49 fields, fnv d9a90c41
{ 76838, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1074580685 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 68988035072 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 220 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 84572: 26 fields, fnv a0631a91
{ 84572, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 35459285647360 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1894 `warrior-throwdown`: the Arms staging with Throwdown (85388, Arms talent 11167: taught by its rank
         * spell with Juggernaut, 64976, whose talent it follows), a two-hander and a Camel three yards ahead. In Battle
         * Stance with 50 rage he casts it with a plain hit forced: the Camel is stunned (aura 12, 5000 ms), 15 rage are
         * spent and the spell's cooldown stored is 45 s, counted from the stored entry's end and the clock read before
         * and after the cast (no wall-clock value is kept or printed). Then, in Defensive Stance with the Camel's stun
         * taken off, his cooldown and global cooldown taken off by call and 50 rage, he casts it again: the cast is
         * refused (the spell asks for Battle Stance).
         *
         * `throwdown`: `stun=<ms>,spent=<tenths of rage>,cooldown=<ms>,defensive=<refusal>`. OK at
         * `stun=5000,spent=150,cooldown=45000,defensive=<a refusal>` (a shapeshift error: only-shapeshift or
         * not-shapeshift) on both trees: nothing of the master's changes the spell.
         */
        class WarriorThrowdown : public WarriorStrikeScenario
        {
        public:
            WarriorThrowdown() : WarriorStrikeScenario("warrior-throwdown", 1894, "throwdown") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return ArmsTalents({ kWarAcademyRank3 }); }

            std::vector<uint32> KitSpells() const override { return { kThrowdown, kJuggernaut }; }

            void AfterStage(Player& p) override
            {
                m_weapon = GiveTwoHander(p) != NULL;
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
                m_rec.Note(std::string("his two-hander: ") + (m_weapon ? "equipped" : "not equipped"));
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(600));                 // k0
                steps.push_back(Wait(600));                 // k1: the cast in Battle Stance, in the step's own act: the stun
                steps.push_back(Wait(600));                 // k2: the cast in Defensive Stance, in the step's own act: refused
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return ThrowdownPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    if (k == 1)
                    {
                        reads["stun"] = HolderDuration(camel, kThrowdown);
                        m_rec.Note("the Camel's stun from Throwdown: " + HolderOf(camel, kThrowdown) + ", maximum duration " +
                                   std::to_string(reads["stun"]) + " ms");
                        // the second cast: Defensive Stance, the stun off the Camel, rage and a plain hit again
                        camel->Auras().RemoveAurasDueToSpell(kThrowdown);
                        bool const stance = EnterStance(*p, kDefensiveStance);
                        m_rec.Note(std::string("Defensive Stance ") + (stance ? "entered" : "not entered"));
                    }
                    return;
                }
                if (k == 2)
                {
                    // the second cast, in Defensive Stance: held in combat, 50 rage and a plain hit in the cast's own
                    // act, his cooldown taken off by call
                    Arm(*p, *camel);
                    p->Casting().RemoveSpellCooldown(kThrowdown, true);
                    // the global cooldown his first cast started 600 ms ago (1500 ms) taken off too: the cast check
                    // answers it (NOT_READY) before the stance
                    p->GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellStore.LookupEntry(kThrowdown));
                    reads["cast"] = int64(CastAsHandler(p, kThrowdown, camel, uint8(k + 1)));
                    m_rec.Note("his second cast of Throwdown (spell " + std::to_string(reads["cast"]) + ")");
                }
                else if (k == 1)
                {
                    // the first cast: held in combat, 50 rage, a plain hit and the clock read before it, all in the
                    // cast's own act (a cast regenerates first, and out of combat rage decays before its cost is
                    // taken), his cooldown taken off by call; then the rage it spent and the cooldown it stored
                    Arm(*p, *camel);
                    p->Casting().RemoveSpellCooldown(kThrowdown, true);
                    m_before = WorldClock::NowUnixMs();
                    reads["cast"] = int64(CastAsHandler(p, kThrowdown, camel, uint8(k + 1)));
                    int64 const after = WorldClock::NowUnixMs();
                    reads["spent"] = int64(kRageBefore) - int64(p->GetPower(POWER_RAGE));
                    auto const& stored = p->Casting().GetSpellCooldownMgr().GetSpellCooldownMap();
                    auto const entry = stored.find(kThrowdown);
                    int64 cooldown = -1;
                    if (entry != stored.end())
                    {
                        int64 const upTo = (entry->second.endMs - m_before) / 1000;
                        int64 const from = (entry->second.endMs - after) / 1000;
                        cooldown = (from <= kCooldownSeconds && kCooldownSeconds <= upTo) ? kCooldownSeconds * 1000 : upTo * 1000;
                    }
                    reads["cooldown"] = cooldown;
                    m_rec.Note("his cast of Throwdown: rage spent " + std::to_string(reads["spent"]) + ", stored cooldown " +
                               std::to_string(cooldown) + " ms");
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!m_weapon)
                {
                    return "INVALID(his two-hander did not hold in his main hand; the gear notes name what he holds)";
                }
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                int64 const stun = Kept(st, 1, "stun");
                int64 const spent = Kept(st, 1, "spent");
                int64 const cooldown = Kept(st, 1, "cooldown");
                int32 const refused = CastFailedResult(2, kThrowdown);
                std::string const value = "stun=" + std::to_string(stun) + ",spent=" + std::to_string(spent) + ",cooldown=" +
                                          std::to_string(cooldown) + ",defensive=" + RefusalName(refused);
                bool const ok = stun == 5000 && spent == 150 && cooldown == 45000 && IsShapeshiftError(refused);
                std::string const detail =
                    "Throwdown (85388) stuns the Camel for 5000 ms, spends 15 rage and stores a cooldown of 45 s, and is refused in "
                    "Defensive Stance (it asks for Battle Stance)";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// He and the Camel held in combat with each other (out of combat a decay tick could take rage before a
            /// cast), 50 rage and a plain hit armed for the next cast.
            static void Arm(Player& p, Creature& camel)
            {
                camel.Combat().AddThreat(&p, 100.0f);
                p.Combat().SetInCombatWith(&camel);
                camel.Combat().SetInCombatWith(&p);
                SetRage(p, kRageBefore);
                ForceCleanHit(p);
            }

            static constexpr uint32 kThrowdown = 85388;                 ///< aura 12 (stun) 5000 ms, 15 rage, 45 s, Battle Stance
            static constexpr uint32 kJuggernaut = 64976;                ///< the talent Throwdown follows (Arms talent 8208)
            static constexpr uint32 kWarAcademyRank3 = 84572;           ///< the Arms tab's first talent (10134), rank 3
            static constexpr uint32 kRageBefore = 500;                  ///< 50 rage, in tenths
            static constexpr int64 kCooldownSeconds = 45;
            static constexpr size_t kSteps = 3;

            bool m_weapon = false;
            int64 m_before = 0;
        };
    }

    void RegisterWarriorThrowdownScenarios(Runner& r)
    {
        r.Register(new WarriorThrowdown());
    }
}
