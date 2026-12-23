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

#include "Harness/scenarios/paladin/PaladinScenarioHelpers.h"
#include "entities/player/PlayerRegistry.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosAuraRounding.cpp
 * @brief The scenario of the amounts the client data scales by level (2005): an aura's scaled amount is the nearest
 * whole number, read from the holders of Devotion Aura at three levels, Retribution Aura at one, and four stat auras.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2005 puts on him or reads: Power Word: Fortitude (79105), Inner Fire
        /// (588), Fel Armor (28176) and Mage Armor (6117), as prints.py writes them from the client data; the base
        /// prints (the seals, the auras, Devotion 465 and Retribution Aura 7294 among them) come from PaladinPrints.
        std::vector<SpellPrint> const& AuraRoundingPrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
            {
// 79105: 26 fields, fnv 11c93ce8
{ 79105, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 29 }, { "eff0.EffectBasePoints", 43 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 588: 72 fields, fnv bd5fab5e
{ 588, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 101 }, { "eff0.EffectBasePoints", 60 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 135 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 13 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 126 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 28176: 72 fields, fnv 19479195
{ 28176, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 13 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 4295491592 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 332 }, { "eff2.EffectBasePoints", 6112 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags2", 2147483648 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 6117: 72 fields, fnv d9ab2b59
{ 6117, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 22 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 21 }, { "eff1.EffectAuraPeriod", 5000 }, { "eff1.EffectBasePoints", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 245 }, { "eff2.EffectBasePoints", -35 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 1 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
            });
            return prints;
        }

        /**
         * S2005 `aura-amount-rounding`: a level 85 human paladin with no talents, four friends of his group (paladins
         * at levels 85, 19, 9 and 58, each with that level's stats) and a Camel three yards ahead. Four steps 500 ms
         * apart:
         *  - step 0: he enters Devotion Aura (465) as a triggered self-cast, and Power Word: Fortitude (79105), Inner
         *    Fire (588), Fel Armor (28176) and Mage Armor (6117) are put on him by call (PutAura), he their caster; the
         *    amounts he holds are read: Fortitude's effect 0 (stamina), Inner Fire's effect 1 (spell power), Fel
         *    Armor's effect 0 (spell power) and Mage Armor's effect 0 (magic resistance);
         *  - step 1: the amount of the Devotion Aura holder on each of the friends at 85, 19 and 9 (its effect 0, the
         *    armor bonus), the aura taken off him and Retribution Aura (7294) entered in its place;
         *  - step 2: the amount of the Retribution Aura holder on the friend at 58 (its effect 0, the damage shield);
         *  - step 3: nothing (the read of step 2).
         * An aura reads its target's level (UnitCombat::CalculateSpellDamage: a positive aura effect takes the level of
         * the unit it lands on), so each friend's holder reads that level's amount: the scaled amount, in the client
         * data, of 465 is 9.2 times its row of the level scaling table, and 7294's 0.118 times its own.
         *
         * `rounding`: `dev85=<>,dev19=<>,dev9=<>,ret58=<>,fort=<>,innerFire=<>,felArmor=<>,mageArmor=<>`. OK at
         * `dev85=4076,dev19=120,dev9=64,ret58=35,fort=585,innerFire=532,felArmor=638,mageArmor=45`: the scaled amounts
         * 4075.6, 119.6, 64.4, 34.58, 584.76, 531.6, 637.92 and 44.99 rounded to the nearest whole number (the retail
         * 4.3.4 sniff, build 15595, 2012-05-28: Devotion Aura 4076 at level 85, Retribution Aura 35 at level 58, Power
         * Word: Fortitude 585, Inner Fire 532, Fel Armor 638, Mage Armor 45). The line of the tree before the fix reads
         * the integer parts, `dev85=4075,dev19=119,dev9=64,ret58=34,fort=584,innerFire=531,felArmor=637,mageArmor=44`
         * (BUG on every value but dev9, whose 64.4 rounds down).
         */
        class AuraAmountRounding : public PaladinProofScenario
        {
        public:
            AuraAmountRounding() : PaladinProofScenario("aura-amount-rounding", 2005, "auraRounding") {}

        protected:
            /// The four friends of his group, spawned by the stage: paladins at levels 85, 19, 9 and 58.
            void AfterStage(Player& /*p*/) override
            {
                for (size_t i = 0; i < kFriends; ++i)
                {
                    m_friend[i] = ObjectGuid();
                    if (Player* mate = FriendCaster(CLASS_PALADIN, kFriendLevels[i]))
                    {
                        m_friend[i] = mate->GetObjectGuid();
                    }
                }
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kStepMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return AuraRoundingPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (k == kEnterStep)
                {
                    reads["devotion"] = EnterAura(*p, kDevotionAura).held ? 1 : 0;
                    for (uint32 spell : { kFortitude, kInnerFire, kFelArmor, kMageArmor })
                    {
                        PutAura(p, spell, p);
                    }
                    reads["fort"] = AmountAt(*p, kFortitude, EFFECT_INDEX_0);
                    reads["innerFire"] = AmountAt(*p, kInnerFire, EFFECT_INDEX_1);
                    reads["innerFireDamage"] = AmountAt(*p, kInnerFire, EFFECT_INDEX_2);
                    reads["felArmor"] = AmountAt(*p, kFelArmor, EFFECT_INDEX_0);
                    reads["mageArmor"] = AmountAt(*p, kMageArmor, EFFECT_INDEX_0);
                    m_rec.Note("the amounts he holds: Fortitude " + std::to_string(reads["fort"]) + ", Inner Fire " +
                               std::to_string(reads["innerFire"]) + " (effect 2 " + std::to_string(reads["innerFireDamage"]) +
                               "), Fel Armor " + std::to_string(reads["felArmor"]) + ", Mage Armor " +
                               std::to_string(reads["mageArmor"]) + "; his own Devotion Aura " +
                               std::to_string(AmountAt(*p, kDevotionAura, EFFECT_INDEX_0)));
                }
                else if (k == kDevotionStep)
                {
                    static char const* const names[3] = { "dev85", "dev19", "dev9" };
                    std::string text;
                    for (size_t i = 0; i < 3; ++i)
                    {
                        Player* mate = sPlayerRegistry.Find(m_friend[i]);
                        reads[names[i]] = mate ? AmountAt(*mate, kDevotionAura, EFFECT_INDEX_0) : -1;
                        reads[std::string(names[i]) + "Level"] = mate ? int64(mate->getLevel()) : -1;
                        text += (text.empty() ? "" : ", ") + std::string("at level ") + std::to_string(reads[std::string(names[i]) + "Level"]) +
                                " " + std::to_string(reads[names[i]]);
                    }
                    m_rec.Note("Devotion Aura on the friends: " + text);
                    p->Auras().RemoveAurasDueToSpell(kDevotionAura);
                    reads["retribution"] = EnterAura(*p, kRetributionAura).held ? 1 : 0;
                }
                else if (k == kRetributionStep)
                {
                    Player* mate = sPlayerRegistry.Find(m_friend[3]);
                    reads["ret58"] = mate ? AmountAt(*mate, kRetributionAura, EFFECT_INDEX_0) : -1;
                    reads["ret58Level"] = mate ? int64(mate->getLevel()) : -1;
                    m_rec.Note("Retribution Aura on the friend at level " + std::to_string(reads["ret58Level"]) + ": " +
                               std::to_string(reads["ret58"]) + "; his group held " + U(PartyMembers(*p)) + " members");
                    GroupBreak(*p);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                bool const levels = Kept(st, kDevotionStep, "dev85Level") == 85 && Kept(st, kDevotionStep, "dev19Level") == 19 &&
                                    Kept(st, kDevotionStep, "dev9Level") == 9 && Kept(st, kRetributionStep, "ret58Level") == 58;
                bool const entered = Kept(st, kEnterStep, "devotion") == 1 && Kept(st, kDevotionStep, "retribution") == 1;
                int64 const dev85 = Kept(st, kDevotionStep, "dev85");
                int64 const dev19 = Kept(st, kDevotionStep, "dev19");
                int64 const dev9 = Kept(st, kDevotionStep, "dev9");
                int64 const ret58 = Kept(st, kRetributionStep, "ret58");
                int64 const fort = Kept(st, kEnterStep, "fort");
                int64 const innerFire = Kept(st, kEnterStep, "innerFire");
                int64 const felArmor = Kept(st, kEnterStep, "felArmor");
                int64 const mageArmor = Kept(st, kEnterStep, "mageArmor");
                // a friend that does not hold the aura, or one not at the level asked, is a staging failure
                bool const held = dev85 > 0 && dev19 > 0 && dev9 > 0 && ret58 > 0 && fort > 0 && innerFire > 0 && felArmor > 0 &&
                                  mageArmor > 0;
                if (!levels || !entered || !held)
                {
                    return "INVALID(a friend is not at the level asked, an aura was not entered, or a holder is not on the unit "
                           "that reads it: the notes name each amount)";
                }
                std::string const value = "dev85=" + std::to_string(dev85) + ",dev19=" + std::to_string(dev19) + ",dev9=" +
                                          std::to_string(dev9) + ",ret58=" + std::to_string(ret58) + ",fort=" + std::to_string(fort) +
                                          ",innerFire=" + std::to_string(innerFire) + ",felArmor=" + std::to_string(felArmor) +
                                          ",mageArmor=" + std::to_string(mageArmor);
                // the scaled amounts rounded to the nearest whole number: the client data's coefficients of 465 (9.2),
                // 7294 (0.118), 79105, 588, 28176 and 6117 times the level scaling rows; the sniff's amounts at 85, 58
                bool const ok = dev85 == 4076 && dev19 == 120 && dev9 == 64 && ret58 == 35 && fort == 585 && innerFire == 532 &&
                                felArmor == 638 && mageArmor == 45;
                std::string const detail =
                    "the scaled amounts 4075.6, 119.6, 64.4, 34.58, 584.76, 531.6, 637.92 and 44.99 are held as the nearest "
                    "whole number: " + std::string(Word(ok)) + "; Inner Fire's effect 2 holds " +
                    std::to_string(Kept(st, kEnterStep, "innerFireDamage")) + " as its effect 1 holds " + std::to_string(innerFire);
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The amount of the aura effect `index` of the holder of `spell` on `unit`; 0 when the unit holds none or
            /// the holder has no aura at that effect.
            static int64 AmountAt(Unit const& unit, uint32 spell, SpellEffectIndex index)
            {
                SpellAuraHolder const* holder = unit.Auras().GetSpellAuraHolder(spell);
                Aura const* aura = holder ? holder->GetAuraByEffectIndex(index) : NULL;
                return aura ? int64(aura->GetModifier()->m_amount) : 0;
            }

            static constexpr uint32 kFortitude = 79105;     ///< Power Word: Fortitude: effect 0, stamina
            static constexpr uint32 kInnerFire = 588;       ///< Inner Fire: effects 1 and 2, spell power
            static constexpr uint32 kFelArmor = 28176;      ///< Fel Armor: effect 0, spell power
            static constexpr uint32 kMageArmor = 6117;      ///< Mage Armor: effect 0, magic resistance
            static constexpr size_t kFriends = 4;
            static constexpr uint32 kFriendLevels[kFriends] = { 85, 19, 9, 58 };
            static constexpr uint32 kStepMs = 500;
            static constexpr uint32 kEnterStep = 0;
            static constexpr uint32 kDevotionStep = 1;
            static constexpr uint32 kRetributionStep = 2;
            static constexpr size_t kSteps = 4;

            ObjectGuid m_friend[kFriends];
        };
    }

    void RegisterAuraRoundingScenarios(Runner& r)
    {
        r.Register(new AuraAmountRounding());
    }
}
