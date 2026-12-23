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
#include <utility>
#include <vector>

/**
 * @file ScenariosWarriorPiercingHowl.cpp
 * @brief The scenario of Piercing Howl: its 10 yard reach and its 6 second slow on creatures, the reach with Glyph of
 * Piercing Howl, its rage, and the duration it has on a hostile player (1907).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of 1907: Mortal Strike (12294), Anger Management (12296), Two-Handed Weapon Specialization
        /// (12712), Strikes of Opportunity (76838) and War Academy rank 3 (84572) the Arms staging puts on him,
        /// Piercing Howl (12323) and Glyph of Piercing Howl (58372), as prints.py writes them from the client data; the
        /// base prints (the stances, Defensive State, Victorious State and Victorious) come from WarriorPrints.
        std::vector<SpellPrint> const& PiercingHowlPrints()
        {
            static std::vector<SpellPrint> const prints = WarriorPrints(
            {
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
// 12323: 26 fields, fnv 77354e88
{ 12323, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 58372: 26 fields, fnv 188fadc7
{ 58372, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 6 }, { "eff0.EffectSpellClassMask.Flags", 137438953472 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1907 `warrior-piercing-howl`: a level 85 human warrior in Battle Stance, staged as an Arms warrior (War
         * Academy rank 3 names the tree) with Piercing Howl (12323, taught by its spell), a Camel A eight yards ahead,
         * a Camel B fourteen yards ahead (six yards behind A on the same line) and a hostile level 85 human player (his
         * enemy by free-for-all PvP) three yards ahead and two to the side. He and the Camels are held in combat before
         * each cast (rage decays only out of combat, and a cast regenerates before its cost is taken), rage 50, the
         * cooldown taken off him, and his hit chance raised by 100 for the cast (a magic slow could resist):
         *  0. Piercing Howl as he is: the 10 yard howl reaches A and not B, and the player; A's slow, its duration, the
         *     rage the cast took and the duration on the player;
         *  1. Glyph of Piercing Howl (58372, +50 percent radius) put on him by call, he its caster, the slows taken
         *     off: the 15 yard howl reaches both Camels.
         *
         * Piercing Howl (12323): aura 33 (-50 percent speed) on every enemy within 10 yards of him (target type 22 with
         * 15), 6000 ms, 10 rage (its power cost 100). The glyph's modifier (aura 108, +50 on the radius operation, the
         * class mask of Piercing Howl) makes the reach 15 yards. The duration on a player is printed, not judged
         * (question 8 of the web answers: part B).
         *
         * `piercingHowl`: `a=<A's slow duration in ms>,b=<B's>,glyph=<A's>/<B's>,cost=<rage taken,
         * tenths>,player=<ms>`. OK at `a=6000,b=-1,glyph=6000/6000,cost=100,player=<ms>` on both trees: the spell, its
         * slow and its glyph are data (the cast runs through the engine's own area targeting and
         * the glyph's spell modifier).
         */
        class WarriorPiercingHowl : public WarriorStrikeScenario
        {
        public:
            WarriorPiercingHowl() : WarriorStrikeScenario("warrior-piercing-howl", 1907, "piercingHowl") {}

            void Prepare() override
            {
                m_hostile = ObjectGuid();
                WarriorStrikeScenario::Prepare();
            }

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return ArmsTalents({ kWarAcademyRank3 }); }

            std::vector<uint32> KitSpells() const override { return { kPiercingHowl }; }

            float TargetDistance() const override { return kNearYards; }

            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { std::make_pair(kFarYards - kNearYards, 0.0f) };
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(2200));                // k0: the howl as he is
                steps.push_back(Wait(2200));                // k1: the howl with the glyph
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return PiercingHowlPrints(); }

            void AfterStage(Player& p) override
            {
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
                m_hostile = StageHostile(p);
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel || st.targets.size() < 2)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                Creature* const second = Get(st.targets[1]);
                Player* const hostile = sPlayerRegistry.Find(m_hostile);
                camel->Combat().AddThreat(p, 100.0f);
                p->Combat().SetInCombatWith(camel);
                camel->Combat().SetInCombatWith(p);
                if (second)
                {
                    second->Combat().AddThreat(p, 100.0f);
                    p->Combat().SetInCombatWith(second);
                    second->Combat().SetInCombatWith(p);
                }
                DropForced();
                DropForcedProcs();
                if (k == 1)
                {
                    PutAura(p, kGlyph, p);
                    m_rec.Note("Glyph of Piercing Howl put on him by call, he its caster: " + HolderOf(p, kGlyph));
                }
                p->Casting().RemoveSpellCooldown(kPiercingHowl, true);
                SetRage(*p, 500);
                float const owned = p->Combat().m_modSpellHitChance;
                p->Combat().m_modSpellHitChance = owned + 100.0f;
                uint32 const before = p->GetPower(POWER_RAGE);
                reads["cast"] = int64(CastAsHandler(p, kPiercingHowl, camel, uint8(k + 1)));
                p->Combat().m_modSpellHitChance = owned;
                reads["cost"] = int64(before) - int64(p->GetPower(POWER_RAGE));
                reads["a"] = HolderDuration(camel, kPiercingHowl);
                reads["b"] = HolderDuration(second, kPiercingHowl);
                reads["player"] = HolderDuration(hostile, kPiercingHowl);
                m_rec.Note("his Piercing Howl: cast " + std::to_string(reads["cast"]) + ", rage taken " + std::to_string(reads["cost"]) +
                           "; A " + HolderOf(camel, kPiercingHowl) + "; B " + HolderOf(second, kPiercingHowl) + "; the hostile player " +
                           HolderOf(hostile, kPiercingHowl));
                // the next cast starts from clean units
                camel->Auras().RemoveAurasDueToSpell(kPiercingHowl);
                if (second)
                {
                    second->Auras().RemoveAurasDueToSpell(kPiercingHowl);
                }
                if (hostile)
                {
                    hostile->Auras().RemoveAurasDueToSpell(kPiercingHowl);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                int64 const a = Kept(st, 0, "a");
                int64 const b = Kept(st, 0, "b");
                int64 const glyphA = Kept(st, 1, "a");
                int64 const glyphB = Kept(st, 1, "b");
                int64 const cost = Kept(st, 0, "cost");
                int64 const player = Kept(st, 0, "player");
                std::string const value = "a=" + std::to_string(a) + ",b=" + std::to_string(b) + ",glyph=" + std::to_string(glyphA) + "/" +
                                          std::to_string(glyphB) + ",cost=" + std::to_string(cost) + ",player=" + std::to_string(player);
                bool const ok = Kept(st, 0, "cast") == int64(kPiercingHowl) && Kept(st, 1, "cast") == int64(kPiercingHowl) &&
                                a == 6000 && b == -1 && glyphA == 6000 && glyphB == 6000 && cost == 100 &&
                                Kept(st, 1, "cost") == 100;
                std::string const detail =
                    "Piercing Howl (12323) slows the Camel eight yards off for 6000 ms and not the one at fourteen (b=-1 reads no "
                    "holder), both with Glyph of Piercing Howl (58372, +50 percent radius), for 10 rage; the duration on a hostile "
                    "player is printed";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// aura 33 -50 percent, 10 yards, 6000 ms, 10 rage
            static constexpr uint32 kPiercingHowl = 12323;
            static constexpr uint32 kGlyph = 58372;                     ///< Glyph of Piercing Howl: +50 percent radius
            /// War Academy (10134), rank 3: names the Arms tree
            static constexpr uint32 kWarAcademyRank3 = 84572;
            static constexpr float kNearYards = 8.0f;
            static constexpr float kFarYards = 14.0f;
            static constexpr size_t kSteps = 2;

            ObjectGuid m_hostile;                                       ///< the hostile player

            /// A level 85 human player three yards ahead and two to the side, staged as the other players are, and his
            /// enemy: both in free-for-all PvP. The guid of the player; none when he did not spawn.
            ObjectGuid StageHostile(Player& p)
            {
                float const x = P0.x + 3.0f;
                float const y = P0.y + 2.0f;
                Player* hostile = SpawnPlayer(x, y, Ground(x, y, P0.z), 0.0f);
                if (!hostile)
                {
                    m_rec.Note("the hostile player did not spawn");
                    return ObjectGuid();
                }
                StagePlan plan;
                plan.level = 85;
                bool const staged = StagePlayer(*hostile, plan);
                p.SetFFAPvP(true);
                hostile->SetFFAPvP(true);
                m_rec.Note(std::string("the hostile player: level ") + U(hostile->getLevel()) + (staged ? ", staged" : ", not staged") +
                           "; his enemy: " + (p.IsHostileTo(hostile) ? "yes" : "no"));
                return hostile->GetObjectGuid();
            }
        };
    }

    void RegisterWarriorPiercingHowlScenarios(Runner& r)
    {
        r.Register(new WarriorPiercingHowl());
    }
}
