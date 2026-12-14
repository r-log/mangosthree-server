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
#include "DBCStores.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarriorMortalStrike.cpp
 * @brief The scenario of Mortal Strike: its damage at two attack powers, its healing debuff, its rage and its category (1883).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of what the Arms staging puts on him (Mortal Strike 12294, Anger Management 12296, Two-Handed
        /// Weapon Specialization 12712, Strikes of Opportunity 76838), of War Academy rank 3 (84572, the talent that names the
        /// Arms tree), of Strike (88161, which shares Mortal Strike's category) and of the creature Wound Poison 39665 (a weaker
        /// healing debuff), as prints.py writes them from the client data; the base prints come from WarriorPrints.
        std::vector<SpellPrint> const& MortalStrikePrints()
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
// 88161: 26 fields, fnv 2a838a5b
{ 88161, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 9 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 6 }, { "eff0.EffectRealPointsPerLevel", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 39665: 26 fields, fnv 93bb97b1
{ 39665, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 118 }, { "eff0.EffectBasePoints", -20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1883 `warrior-mortal-strike`: a level 85 human warrior in Battle Stance with a two-hander and a Camel three yards
         * ahead, his rage full and the cooldown off, a plain hit forced. He casts Mortal Strike (12294) twice, kAddedAttackPower
         * more attack power added between the casts as an item's stat adds it:
         *  - the rage: the cast takes 20 rage (the data's 200 in tenths), read right after the cast;
         *  - the damage: both amounts are printed with the attack powers and the rise over the added power (the engine adds the
         *    spell's flat 423 and its 150 percent of the weapon where the server's order puts them: controller ruling 1, nothing
         *    changes; the amounts are printed, not judged);
         *  - the debuff: the Camel holds the spell's own healing aura (effect 0: aura 118, -25) for 10 s, his strongest negative
         *    healing modifier -25; with the creature Wound Poison 39665 (-20, the weaker) put on it by call too, still -25; with
         *    Mortal Strike's aura taken off, -20 alone (the engine takes the strongest healing-taken modifier, not their sum);
         *  - the category: Mortal Strike and Strike (88161) both hold category 971 in the data, and Mortal Strike's category
         *    recovery is 4500 ms.
         *
         * `mortalStrike`: `rage=<spent>,debuff=<strongest>/<the holder's length in ms>,weaker=<with both>/<the weaker alone>,
         * category=<12294's>/<88161's>/<recovery>,hits=<first>/<second>`. OK at `rage=200,debuff=-25/10000,weaker=-25/-20,
         * category=971/971/4500` and two hits above 0, the second above the first, on both trees.
         */
        class WarriorMortalStrike : public WarriorStrikeScenario
        {
        public:
            WarriorMortalStrike() : WarriorStrikeScenario("warrior-mortal-strike", 1883, "mortalStrike") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return ArmsTalents({ kWarAcademyRank3 }); }
            std::vector<uint32> KitSpells() const override { return { kMortalStrike }; }

            void AfterStage(Player& p) override
            {
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
                GiveTwoHander(p);
            }

            std::vector<Step> Steps() const override
            {
                Step first = Cast(kMortalStrike, false);
                first.clearCooldown = true;
                Step second = Cast(kMortalStrike, false);
                second.clearCooldown = true;
                return { Wait(500), first, second };
            }

            std::vector<SpellPrint> Prints() const override { return MortalStrikePrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (!atRead)
                {
                    if (k > 0)
                    {
                        // right after the cast: the rage it took
                        reads["rage"] = int64(p->GetPower(POWER_RAGE));
                        reads["ap"] = AttackPowerOf(*p);
                    }
                    return;
                }
                if (k == 0 || k == 1)
                {
                    if (k == 1)
                    {
                        reads["debuff"] = camel->GetMaxNegativeAuraModifier(SPELL_AURA_MOD_HEALING_PCT);
                        reads["debuffMs"] = HolderDuration(camel, kMortalStrike);
                        PutAura(camel, kWeakerDebuff, p);
                        reads["both"] = camel->GetMaxNegativeAuraModifier(SPELL_AURA_MOD_HEALING_PCT);
                        camel->RemoveAurasDueToSpell(kMortalStrike);
                        reads["alone"] = camel->GetMaxNegativeAuraModifier(SPELL_AURA_MOD_HEALING_PCT);
                        camel->RemoveAurasDueToSpell(kWeakerDebuff);
                        AddAttackPower(*p, kAddedAttackPower);
                        SpellEntry const* ms = sSpellStore.LookupEntry(kMortalStrike);
                        SpellEntry const* strike = sSpellStore.LookupEntry(kStrike);
                        reads["category"] = ms ? int64(ms->GetCategory()) : -1;
                        reads["strikeCategory"] = strike ? int64(strike->GetCategory()) : -1;
                        reads["recovery"] = ms ? int64(ms->GetCategoryRecoveryTime()) : -1;
                    }
                    SetRage(*p, 1000);
                    ForceCleanHit(*p);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(kSteps) + ")";
                }
                int64 const spent = 1000 - Kept(st, 1, "rage");
                int64 const first = st.seen[1].logRead ? int64(st.seen[1].amount) : 0;
                int64 const second = st.seen[2].logRead ? int64(st.seen[2].amount) : 0;
                auto read = [&st](char const* name) { return Kept(st, 1, name); };
                std::string const value =
                    "rage=" + std::to_string(spent) + ",debuff=" + std::to_string(read("debuff")) + "/" + std::to_string(read("debuffMs")) +
                    ",weaker=" + std::to_string(read("both")) + "/" + std::to_string(read("alone")) + ",category=" +
                    std::to_string(read("category")) + "/" + std::to_string(read("strikeCategory")) + "/" + std::to_string(read("recovery")) +
                    ",hits=" + (first > 0 ? "yes" : "no") + "/" + (second > first ? "yes" : "no");
                bool const ok = spent == 200 && read("debuff") == -25 && read("debuffMs") == 10000 && read("both") == -25 &&
                                read("alone") == -20 && read("category") == 971 && read("strikeCategory") == 971 &&
                                read("recovery") == 4500 && first > 0 && second > first;
                std::string const detail =
                    "Mortal Strike takes 20 rage, puts a 10 s healing debuff of -25 on the Camel that a weaker one does not add to, and "
                    "shares category 971 (4.5 s) with Strike; the hits were " + std::to_string(first) + " at attack power " +
                    std::to_string(Kept(st, 1, "ap")) + " and " + std::to_string(second) + " at " + std::to_string(Kept(st, 2, "ap"));
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kMortalStrike = 12294;
            static constexpr uint32 kStrike = 88161;
            static constexpr uint32 kWarAcademyRank3 = 84572;
            static constexpr uint32 kWeakerDebuff = 39665;
            static constexpr int32 kAddedAttackPower = 4000;
            static constexpr uint32 kSteps = 3;
        };
    }

    void RegisterWarriorMortalStrikeScenarios(Runner& r)
    {
        r.Register(new WarriorMortalStrike());
    }
}
