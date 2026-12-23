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
#include "entities/player/PlayerRegistry.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarriorShatteringThrow.cpp
 * @brief The scenario of Shattering Throw's removal of invulnerabilities (1847).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of Shattering Throw (64382) and its removal (64380), Divine Shield (642) and Ice Block
        /// (45438), as prints.py writes them from the client data; the base prints (the stances, Defensive State,
        /// Victorious State and Victorious) come from WarriorPrints.
        std::vector<SpellPrint> const& ShatteringThrowPrints()
        {
            static std::vector<SpellPrint> const prints = WarriorPrints(
            {
// 64382: 49 fields, fnv 8319818c
{ 64382, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 101 }, { "eff1.EffectBasePoints", -20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 64380: 26 fields, fnv b06383e4
{ 64380, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 642: 72 fields, fnv 4b59fac0
{ 642, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 39 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 39 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 126 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 45438: 72 fields, fnv b987a018
{ 45438, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 39 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 39 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 126 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
            });
            return prints;
        }

        /**
         * S1847 `warrior-shattering-throw`: a level 85 human warrior in Battle Stance with a Camel three yards ahead, a
         * hostile level 85 human paladin four yards ahead and three to one side, and a hostile level 85 human mage four
         * yards ahead and three to the other (their enemy by free-for-all PvP). Steps:
         *  0. a wait: Divine Shield (642) put on the paladin by call, he its caster;
         *  1. a wait whose act is Shattering Throw (64382) at the paladin, rage at its maximum; the step lasts 3.5 s, past
         *     the cast (1.5 s) and the flight of the weapon; the removal is the throw's own after-cast row and runs when the
         *     cast is over;
         *  2. a wait whose act reads the paladin's Divine Shield, puts Ice Block (45438) on the mage by call, he its caster,
         *     and casts the throw at him, its cooldown taken off first (a cooldown stored on the wall clock never runs out
         *     on the stepped clock); the step lasts 3.5 s;
         *  3. a wait whose act reads nothing and casts the throw at the Camel, its cooldown taken off first, a plain hit
         *     forced and rage at its maximum: the throw's own hit, which Divine Shield and Ice Block refuse; the step
         *     lasts 3.5 s;
         *  4. a wait whose act reads the mage's Ice Block, gone or held; it marks the end.
         *
         * The client's text of Shattering Throw reads "...reducing the armor on the target by 20% for 10 sec or removing any
         * invulnerabilities": the throw's after-cast row takes the target's auras of mechanic 29 (Divine Shield 642, Ice
         * Block 45438, Hand of Protection 1022) off, and casts 64380 as retail does. 64380 flies (client data speed 50) and
         * its delayed hit is refused by the engine's immunity recheck on a shielded target, so it is not what removes them.
         *
         * `shatteringThrow`: `shatteringThrow=held=<paladin's Divine Shield, mage's Ice Block, before>,after=<paladin's, mage's>,
         * cast=<the spell the handler cast at the paladin>/<at the mage>,hit=<the throw's damage log on the Camel>`. OK at
         * `held=1/1,after=0/0,cast=64382/64382` with a hit on the Camel: the shields stand until the throw lands and are gone
         * after it. The master's throw leaves both shields standing: BUG.
         */
        class WarriorShatteringThrow : public WarriorStrikeScenario
        {
        public:
            WarriorShatteringThrow() : WarriorStrikeScenario("warrior-shattering-throw", 1847, "shatteringThrow") {}

            void Prepare() override
            {
                m_paladin = ObjectGuid();
                m_mage = ObjectGuid();
                WarriorStrikeScenario::Prepare();
            }

        protected:
            std::vector<uint32> KitSpells() const override { return { kShatteringThrow }; }

            void AfterStage(Player& p) override
            {
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
                m_paladin = StageHostile(p, CLASS_PALADIN, kSideYards, "paladin");
                m_mage = StageHostile(p, CLASS_MAGE, -kSideYards, "mage");
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(600));
                steps.push_back(Wait(kThrowMs));
                steps.push_back(Wait(kThrowMs));
                steps.push_back(Wait(kThrowMs));
                steps.push_back(Wait(600));
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return ShatteringThrowPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                Player* paladin = sPlayerRegistry.Find(m_paladin);
                Player* mage = sPlayerRegistry.Find(m_mage);
                if (!paladin || !mage)
                {
                    m_rec.Note("a hostile player did not spawn");
                    return;
                }
                if (!atRead)
                {
                    if (k == 0)
                    {
                        PutAura(paladin, kDivineShield, paladin);
                        reads["held"] = Holds(paladin, kDivineShield);
                        m_rec.Note("Divine Shield put on the paladin by call, he its caster: " + HolderOf(paladin, kDivineShield));
                    }
                    else if (k == 1)
                    {
                        reads["cast"] = int64(Throw(*p, paladin, k));
                    }
                    else if (k == 2)
                    {
                        reads["paladin"] = Holds(paladin, kDivineShield);
                        m_rec.Note("the paladin's Divine Shield after the throw: " + std::string(reads["paladin"] ? "held" : "gone"));
                        PutAura(mage, kIceBlock, mage);
                        reads["held"] = Holds(mage, kIceBlock);
                        m_rec.Note("Ice Block put on the mage by call, he its caster: " + HolderOf(mage, kIceBlock));
                        reads["cast"] = int64(Throw(*p, mage, k));
                    }
                    else if (k == 3)
                    {
                        ForceCleanHit(*p);
                        reads["cast"] = int64(Throw(*p, camel, k));
                    }
                    else if (k == 4)
                    {
                        reads["mage"] = Holds(mage, kIceBlock);
                        m_rec.Note("the mage's Ice Block after the throw: " + std::string(reads["mage"] ? "held" : "gone"));
                    }
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(kSteps) + ")";
                }
                int64 const heldPaladin = Kept(st, 0, "held");
                int64 const heldMage = Kept(st, 2, "held");
                int64 const afterPaladin = Kept(st, 2, "paladin");
                int64 const afterMage = Kept(st, 4, "mage");
                int64 const castPaladin = Kept(st, 1, "cast");
                int64 const castMage = Kept(st, 2, "cast");
                std::vector<int64> const hits = AmountsIn(3, kShatteringThrow);
                int64 const hit = hits.empty() ? 0 : hits[0];
                std::string const value = "held=" + std::to_string(heldPaladin) + "/" + std::to_string(heldMage) + ",after=" +
                                          std::to_string(afterPaladin) + "/" + std::to_string(afterMage) + ",cast=" +
                                          std::to_string(castPaladin) + "/" + std::to_string(castMage) + ",hit=" +
                                          (hit > 0 ? "yes" : "none");
                bool const ok = heldPaladin == 1 && heldMage == 1 && afterPaladin == 0 && afterMage == 0 &&
                                castPaladin == int64(kShatteringThrow) && castMage == int64(kShatteringThrow) && hit > 0;
                std::string const detail =
                    "Shattering Throw (64382) removes the invulnerabilities of its target as the client's text reads: its after-cast "
                    "row takes off the auras of mechanic 29, Divine Shield (642) and Ice Block (45438); the master's throw leaves "
                    "both standing";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kShatteringThrow = 64382;
            static constexpr uint32 kDivineShield = 642;
            static constexpr uint32 kIceBlock = 45438;
            static constexpr float kAheadYards = 4.0f;
            static constexpr float kSideYards = 3.0f;
            static constexpr uint32 kThrowMs = 3500;
            static constexpr uint32 kSteps = 5;

            ObjectGuid m_paladin;                               ///< the hostile paladin
            ObjectGuid m_mage;                                  ///< the hostile mage

            /// His throw at `target` as the cast handler makes it, with rage at its maximum and the spell's cooldown taken
            /// off first; the spell id the handler cast.
            uint32 Throw(Player& p, Unit* target, uint32 k)
            {
                SetRage(p, 1000);
                p.Casting().RemoveSpellCooldown(kShatteringThrow, true);
                uint32 const cast = CastAsHandler(&p, kShatteringThrow, target, uint8(k + 1));
                m_rec.Note("his Shattering Throw at the " + std::string(target->GetTypeId() == TYPEID_PLAYER ? "hostile player" : "Camel") + ": cast " + U(cast));
                return cast;
            }

            /// A level 85 human player of class `classId` four yards ahead and `side` yards to the side, staged as the
            /// other players are, and his enemy: both in free-for-all PvP. The guid of the player; none when he did not spawn.
            ObjectGuid StageHostile(Player& p, uint8 classId, float side, char const* which)
            {
                float const x = P0.x + kAheadYards;
                float const y = P0.y + side;
                Player* hostile = SpawnPlayer(x, y, Ground(x, y, P0.z), 0.0f, classId);
                if (!hostile)
                {
                    m_rec.Note(std::string("the hostile ") + which + " did not spawn");
                    return ObjectGuid();
                }
                StagePlan plan;
                plan.level = 85;
                bool const staged = StagePlayer(*hostile, plan);
                p.SetFFAPvP(true);
                hostile->SetFFAPvP(true);
                m_rec.Note(std::string("the hostile ") + which + ": level " + U(hostile->getLevel()) + (staged ? ", staged" : ", not staged") +
                           "; his enemy: " + (p.IsHostileTo(hostile) ? "yes" : "no"));
                return hostile->GetObjectGuid();
            }
        };
    }

    void RegisterWarriorShatteringThrowScenarios(Runner& r)
    {
        r.Register(new WarriorShatteringThrow());
    }
}
