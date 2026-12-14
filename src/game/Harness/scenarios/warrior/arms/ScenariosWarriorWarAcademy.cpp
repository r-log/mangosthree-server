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

#include "scenarios/warrior/WarriorScenarioHelpers.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarriorWarAcademy.cpp
 * @brief The scenario of War Academy: Victory Rush's damage and the damage of Mortal Strike and Slam with and without
 * it (1881).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of what the Arms staging puts on him (Mortal Strike 12294, Anger Management 12296,
        /// Two-Handed
        /// Weapon Specialization 12712, Strikes of Opportunity 76838), of War Academy rank 3 (84572) and of Victory
        /// Rush (34428),
        /// as prints.py writes them from the client data; the base prints come from WarriorPrints.
        std::vector<SpellPrint> const& WarAcademyPrints()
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
// 34428: 49 fields, fnv 2217e91d
{ 34428, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 56 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 136 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 84570: 26 fields, fnv 6dace316
{ 84570, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 35459285647360 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 84571: 26 fields, fnv 2e20e452
{ 84571, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 35459285647360 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1464: 26 fields, fnv 2c6ccd5e
{ 1464, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 32 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 50782: 49 fields, fnv 0b46d066
{ 50782, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 250 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 110 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1064900231 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1881 `warrior-war-academy`: a level 85 human warrior in Battle Stance, War Academy rank 3 (84572: +15
         * percent on
         * the damage of Mortal Strike, Raging Blow, Devastate, Victory Rush and Slam, effect 0, a talent of tier 0)
         * staged by its
         * talent, and three Camels. He kills the first with a plain blow (Victorious, 32216, stands) and casts Victory
         * Rush (34428)
         * at the third, his health set to a tenth of its maximum and a plain hit forced; the rank is taken off him by
         * call; he
         * kills the second and casts Victory Rush at the third again. Victory Rush's damage is 56 percent of his attack
         * power,
         * so the two amounts differ by the talent alone. The talent's modifier on Mortal Strike (12294) and on the hit
         * Slam casts
         * (50782) is read by call (SpellModMgr::ApplySpellMod, SPELLMOD_DAMAGE, on 10000), with the rank and without
         * it: the
         * data's mask [0x2200000, 0x2040] holds Mortal Strike's and Slam's flags and not Victory Rush's, which is why a
         * row of
         * the class script raises Victory Rush's own value.
         *
         * `warAcademy`: `rush=<amount with the rank>/<without>,ratio=<thousandths>,strike=<mod on 10000
         * with>/<without>,
         * slam=<with>/<without>,rushMod=<the modifier's read on Victory Rush with the rank>`. OK at a ratio within 1
         * percent of
         * 1150, `strike=11500/10000,slam=11500/10000` and `rushMod=10000` (the data does not reach Victory Rush) on the
         * head.
         * Master reads ratio 1000 (BUG): Victory Rush is not raised; the strike and slam reads are the same on both
         * trees.
         */
        class WarriorWarAcademy : public WarriorStrikeScenario
        {
        public:
            WarriorWarAcademy() : WarriorStrikeScenario("warrior-war-academy", 1881, "warAcademy") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return ArmsTalents({ kWarAcademyRank3 }); }
            std::vector<uint32> KitSpells() const override { return { kVictoryRush }; }
            bool Heals() const override { return true; }

            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                // the second Camel and the third, to the side of the first
                return { std::make_pair(0.0f, 1.5f), std::make_pair(0.0f, -1.5f) };
            }

            void AfterStage(Player& p) override
            {
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(500));
                steps.push_back(Kill(1000));                    // the first Camel
                steps.push_back(RushStep());                    // with the rank
                Step kill = Kill(1000);
                kill.target = 1;                                // the second Camel
                steps.push_back(kill);
                steps.push_back(RushStep());                    // without it
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return WarAcademyPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps || !p)
                {
                    return;
                }
                Mark(st, k, atRead);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (!atRead)
                {
                    return;
                }
                if (k == kKill || k == kSecondKill)
                {
                    PrepareCast(*p);
                }
                else if (k == kWith || k == kWithout)
                {
                    reads["strike"] = ModOn(*p, kMortalStrike);
                    reads["slam"] = ModOn(*p, kSlamHit);
                    reads["rushMod"] = ModOn(*p, kVictoryRush);
                    reads["holds"] = Holds(p, kWarAcademyRank3);
                    if (k == kWith)
                    {
                        // the second pair is read without the rank
                        p->RemoveAurasDueToSpell(kWarAcademyRank3);
                        m_rec.Note("War Academy rank 3 taken off him by call: " + HolderOf(p, kWarAcademyRank3));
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
                int64 const with = st.seen[kWith].logRead ? int64(st.seen[kWith].amount) : 0;
                int64 const without = st.seen[kWithout].logRead ? int64(st.seen[kWithout].amount) : 0;
                double const ratio = without > 0 ? double(with) / double(without) : 0.0;
                std::string const value = "rush=" + std::to_string(with) + "/" + std::to_string(without) + ",ratio=" + Thousandths(ratio) +
                                          ",strike=" + std::to_string(Kept(st, kWith, "strike")) + "/" + std::to_string(Kept(st, kWithout, "strike")) +
                                          ",slam=" + std::to_string(Kept(st, kWith, "slam")) + "/" + std::to_string(Kept(st, kWithout, "slam")) +
                                          ",rushMod=" + std::to_string(Kept(st, kWith, "rushMod"));
                bool const ok = with > 0 && without > 0 && NearTo(ratio, 1.15, 1.0, 0.0) && Kept(st, kWith, "holds") == 1 &&
                                Kept(st, kWithout, "holds") == 0 && Kept(st, kWith, "strike") == 11500 && Kept(st, kWithout, "strike") == 10000 &&
                                Kept(st, kWith, "slam") == 11500 && Kept(st, kWithout, "slam") == 10000 && Kept(st, kWith, "rushMod") == 10000;
                std::string const detail =
                    "War Academy raises Victory Rush's damage by 15 percent (the class script's row: the talent's own mask does not reach "
                    "it) and Mortal Strike's and Slam's damage by the talent's modifier";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kVictoryRush = 34428;
            static constexpr uint32 kMortalStrike = 12294;
            static constexpr uint32 kSlamHit = 50782;
            static constexpr uint32 kWarAcademyRank3 = 84572;
            static constexpr uint32 kSteps = 5;
            static constexpr uint32 kKill = 1;
            static constexpr uint32 kWith = 2;
            static constexpr uint32 kSecondKill = 3;
            static constexpr uint32 kWithout = 4;

            /// A cast of Victory Rush at the third Camel, its cooldown taken off him first.
            static Step RushStep()
            {
                Step rush = Cast(kVictoryRush, false);
                rush.target = 2;
                rush.clearCooldown = true;
                return rush;
            }

            /// His health set to a tenth of its maximum and a plain hit forced for the cast the next step makes.
            void PrepareCast(Player& p)
            {
                p.SetHealth(std::max<uint32>(p.GetMaxHealth() / 10, 1));
                ForceCleanHit(p);
                m_rec.Note("his health set to " + U(p.GetHealth()) + " of " + U(p.GetMaxHealth()) + ", a plain hit forced");
            }

            /// What his spell modifiers of the damage give 10000 for `spell`, whole.
            static int64 ModOn(Player& p, uint32 spell)
            {
                int32 value = 10000;
                if (SpellModMgr* mods = p.GetSpellMods())
                {
                    mods->ApplySpellMod(spell, SPELLMOD_DAMAGE, value);
                }
                return value;
            }
        };
    }

    void RegisterWarriorWarAcademyScenarios(Runner& r)
    {
        r.Register(new WarriorWarAcademy());
    }
}
