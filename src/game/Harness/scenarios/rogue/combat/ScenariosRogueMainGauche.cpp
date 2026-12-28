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

#include "Harness/scenarios/rogue/RoguePartsScenario.h"

#include "entities/player/Player.h"

#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosRogueMainGauche.cpp
 * @brief The scenarios of Main Gauche (2994), Combat Potency (2995) and Blade Twisting (2996).
 */

namespace Harness
{
    namespace
    {
        constexpr uint32 kMainGauche = 76806;
        constexpr uint32 kStrike = 86392;
        constexpr uint32 kMasteryPassive = 86476;           ///< the rogue's Mastery: aura 318, 8 points
        constexpr int32 kMasteryRating = 8000;              ///< over 50 points: the mastery's chance is above 100
        constexpr uint32 kSinisterStrike = 1752;
        constexpr uint32 kRevealingStrike = 84617;
        constexpr uint32 kEviscerate = 2098;
        constexpr uint32 kRupture = 1943;
        constexpr uint32 kGouge = 1776;
        constexpr uint32 kShiv = 5938;
        constexpr uint32 kSpreeHit = 57841;
        constexpr uint32 kSpreeOffHit = 57842;
        constexpr uint32 kPotency = 35551;
        constexpr uint32 kPotencyEnergy = 35546;

        /**
         * S2994 `rogue-main-gauche`: with a mastery whose chance is above 100, Main Gauche's strikes (86392's damage
         * lines) after each of: (main) a white main-hand swing; (off) a white off-hand swing; (strike) Sinister
         * Strike; (reveal) Revealing Strike; (evis) Eviscerate; (rupture) Rupture; (gouge) Gouge; (shiv) Shiv;
         * (dodged) a dodged Sinister Strike; (spree) Killing Spree's main-hand hit cast by hand, its off-hand one with
         * it.
         */
        class RogueMainGauche : public RoguePartsScenario
        {
        public:
            RogueMainGauche()
                : RoguePartsScenario("rogue-main-gauche", 2994, "rogueMainGauche", 10,
                                     "main=1,off=0,strike=1,reveal=1,evis=1,rupture=1,gouge=0,shiv=0,dodged=0,spree=1",
                                     "the mastery's strike comes from the main hand's swings and abilities, not from "
                                     "the off hand, Gouge, Shiv or an avoided strike") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kCombat, { kRevealingStrike });
            }

            int32 MasteryRating() const override { return kMasteryRating; }

            std::vector<uint32> KitSpells() const override
            {
                return { kMasteryPassive, kSinisterStrike, kEviscerate, kRupture, kGouge, kShiv, kSpreeHit };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(kCombat, {
// 76806: 49 fields, fnv 79f87870
{ 76806, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1073741824 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10737 }, { "eff0.EffectSpellClassMask.Flags", 1125918966286 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 200 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 86392: 49 fields, fnv 470e84f8
{ 86392, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 86476: 26 fields, fnv d7de8265
{ 86476, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 318 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 13741: 49 fields, fnv c1240e95
{ 13741, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 1000 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 8 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 14 }, { "eff1.EffectSpellClassMask.Flags", 8 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 1752: 72 fields, fnv b838c5ed
{ 1752, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 80 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 42 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1060907254 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 84617: 72 fields, fnv 8de6eb02
{ 84617, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 81 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1063054737 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 80 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 4 }, { "eff2.EffectBasePoints", 35 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 2098: 26 fields, fnv 5d7c86de
{ 2098, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 5 }, { "eff0.EffectPointsPerResource", 1084227584 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1943: 26 fields, fnv 512a350a
{ 1943, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.EffectPointsPerResource", 1073741824 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1776: 72 fields, fnv 08798496
{ 1776, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 80 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 12 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMechanic", 14 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 5938: 26 fields, fnv a5458ac9
{ 5938, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5940: 72 fields, fnv 38d63e9a
{ 5940, { { "eff0.present", 1 }, { "eff0.Effect", 80 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 121 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 38 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 9 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 57841: 49 fields, fnv 21f44a43
{ 57841, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 57842 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 57842: 26 fields, fnv 29a32518
{ 57842, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    });
            }

            std::string Act(uint32 k, Player& p, Creature& camel) override
            {
                static char const* const names[] =
                {
                    "main", "off", "strike", "reveal", "evis", "rupture", "gouge", "shiv", "dodged", "spree"
                };
                Clear(p, camel);
                size_t const from = LogSize();
                if (k < 2)
                {
                    ArmStrike(p, Combat::ForcedOutcome::Hit);       // for the strike the swing may start
                    Swing(p, camel, k == 0 ? BASE_ATTACK : OFF_ATTACK, Combat::ForcedOutcome::Hit);
                }
                else if (k == 9)
                {
                    // the hit, the off hand's and the strike
                    ArmStrikes(p, Combat::ForcedOutcome::Hit, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                    p.CastSpell(&camel, kSpreeHit, true);
                }
                else
                {
                    uint32 const spells[] = { kSinisterStrike, kRevealingStrike, kEviscerate, kRupture, kGouge, kShiv,
                                              kSinisterStrike };
                    uint32 const spell = spells[k - 2];
                    ReadyAgain(p, spell);
                    if (spell == kEviscerate || spell == kRupture)
                    {
                        SetCombo(p, camel, 5);
                    }
                    ArmStrikes(p, k == 8 ? Combat::ForcedOutcome::Dodge : Combat::ForcedOutcome::Hit,
                               Combat::ForcedOutcome::Hit);
                    SpellCastResult const result = Strike(p, camel, spell);
                    m_rec.Note(std::string(names[k]) + " cast: " + RefusalName(int32(result)));
                    if (result != SPELL_CAST_OK)
                    {
                        p.Combat().AttackStop();
                        return std::string(names[k]) + "=refused";
                    }
                }
                p.Combat().AttackStop();
                return Part(names[k], HitsSince(m_rec, from, kStrike));
            }

        private:
            void Clear(Player& p, Creature& camel)
            {
                ClearCamel(camel);
                camel.Auras().RemoveAurasDueToSpell(kRevealingStrike);
                NoPoison(p);
                PlaceTarget(p, camel, 3.0f);
            }
        };

        /**
         * S2995 `rogue-combat-potency`: rank 3 forced to land, the energy lines of 35546 after: (off) a white off-hand
         * swing; (main) a white main-hand swing with the mastery off him; (gauche) a white main-hand swing that starts
         * Main Gauche's strike; (spree) Killing Spree's off-hand hit cast by hand. (poison) Instant Poison on the main
         * hand and one strike cast by hand: its damage lines.
         *
         * OK `off=1,main=0,gauche=1,spree=1,poison=1`.
         */
        class RogueCombatPotency : public RoguePartsScenario
        {
        public:
            RogueCombatPotency()
                : RoguePartsScenario("rogue-combat-potency", 2995, "rogueCombatPotency", 5,
                                     "off=1,main=0,gauche=1,spree=1,poison=1",
                                     "Combat Potency comes from off-hand swings and strikes and Main Gauche's strike, "
                                     "and that strike puts the main hand's poison on") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kCombat, { kPotency });
            }

            int32 MasteryRating() const override { return kMasteryRating; }

            std::vector<uint32> KitSpells() const override { return { kMasteryPassive, kSpreeOffHit }; }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(kCombat, {
// 76806: 49 fields, fnv 79f87870
{ 76806, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1073741824 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10737 }, { "eff0.EffectSpellClassMask.Flags", 1125918966286 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 200 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 86392: 49 fields, fnv 470e84f8
{ 86392, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 86476: 26 fields, fnv d7de8265
{ 86476, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 318 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 13741: 49 fields, fnv c1240e95
{ 13741, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 1000 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 8 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 14 }, { "eff1.EffectSpellClassMask.Flags", 8 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 35551: 26 fields, fnv 616e1b72
{ 35551, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 35546 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 35546: 26 fields, fnv 0b436ae7
{ 35546, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 57842: 26 fields, fnv 29a32518
{ 57842, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 8680: 26 fields, fnv 03a8504e
{ 8680, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 5 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    });
            }

            std::string Act(uint32 k, Player& p, Creature& camel) override
            {
                ClearCamel(camel);
                NoPoison(p);
                PlaceTarget(p, camel, 3.0f);
                SetEnergy(p, 30);
                ForceProcs(p, kPotency, true);
                size_t const from = LogSize();
                switch (k)
                {
                    case 0:
                        DropForced();
                        Swing(p, camel, OFF_ATTACK, Combat::ForcedOutcome::Hit);
                        break;
                    case 1:
                        p.Auras().RemoveAurasDueToSpell(kMainGauche);
                        DropForced();
                        Swing(p, camel, BASE_ATTACK, Combat::ForcedOutcome::Hit);
                        p.CastSpell(&p, kMainGauche, true);
                        p.UpdateMasteryAuras();
                        break;
                    case 2:
                        ArmStrike(p, Combat::ForcedOutcome::Hit);
                        Swing(p, camel, BASE_ATTACK, Combat::ForcedOutcome::Hit);
                        break;
                    case 3:
                        ArmStrike(p, Combat::ForcedOutcome::Hit);
                        p.CastSpell(&camel, kSpreeOffHit, true);
                        break;
                    default:
                        PoisonWeapon(p, EQUIPMENT_SLOT_MAINHAND, kInstant);
                        ArmStrike(p, Combat::ForcedOutcome::Hit);
                        ArmPoison(p, Combat::ForcedOutcome::Hit);
                        ForceProc(p, kInstantHit, true);
                        p.CastSpell(&camel, kStrike, true);
                        break;
                }
                p.Combat().AttackStop();
                static char const* const names[] = { "off", "main", "gauche", "spree", "poison" };
                if (k == 4)
                {
                    NoPoison(p);
                    return Part(names[k], HitsSince(m_rec, from, kInstantHit));
                }
                return Part(names[k], int64(EnergizesSince(m_rec, from, p, kPotencyEnergy).size()));
            }
        };

        /**
         * S2996 `rogue-blade-twisting`: rank 2 forced to land, whether the daze (51585) is on the Camel after: (evis)
         * Eviscerate; (reveal) Revealing Strike; (white) a white swing; (kidney) Kidney Shot, which deals no damage;
         * (dodged) a dodged Eviscerate. (stun) a warrior's Charge Stun on the Camel and a daze by a white swing:
         * whether the stun is still on. The daze from abilities needs the world row of 31124 gone.
         */
        class RogueBladeTwisting : public RoguePartsScenario
        {
        public:
            RogueBladeTwisting()
                : RoguePartsScenario("rogue-blade-twisting", 2996, "rogueBladeTwisting", 6,
                                     "evis=yes,reveal=yes,white=yes,kidney=no,dodged=no,stun=yes",
                                     "Blade Twisting dazes from every damaging melee attack and leaves another "
                                     "class's stun") {}

        protected:
            static constexpr uint32 kBladeTwisting = 31126;
            static constexpr uint32 kDaze = 51585;
            static constexpr uint32 kKidneyShot = 408;
            static constexpr uint32 kChargeStun = 7922;

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kCombat, { kBladeTwisting, kRevealingStrike });
            }

            std::vector<uint32> KitSpells() const override { return { kEviscerate, kKidneyShot }; }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(kCombat, {
// 31126: 26 fields, fnv 21d0b62d
{ 31126, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 51585 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 51585: 26 fields, fnv 19564556
{ 51585, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -70 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 13741: 49 fields, fnv c1240e95
{ 13741, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 1000 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 8 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 14 }, { "eff1.EffectSpellClassMask.Flags", 8 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 84617: 72 fields, fnv 8de6eb02
{ 84617, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 81 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1063054737 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 80 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 4 }, { "eff2.EffectBasePoints", 35 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 2098: 26 fields, fnv 5d7c86de
{ 2098, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 5 }, { "eff0.EffectPointsPerResource", 1084227584 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 408: 49 fields, fnv e61c2a97
{ 408, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 87 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 7922: 26 fields, fnv 4fd159da
{ 7922, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectChainTargets", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    });
            }

            std::string Act(uint32 k, Player& p, Creature& camel) override
            {
                static char const* const names[] = { "evis", "reveal", "white", "kidney", "dodged", "stun" };
                Clear(camel);
                NoPoison(p);
                PlaceTarget(p, camel, 3.0f);
                ForceProcs(p, kBladeTwisting, true);
                Player* warrior = NULL;
                if (k == 5)
                {
                    warrior = FriendCaster(CLASS_WARRIOR);
                    if (!warrior)
                    {
                        return std::string(names[k]) + "=no warrior";
                    }
                    PutAura(&camel, kChargeStun, warrior);
                    bool const before = Holds(&camel, kChargeStun) != 0;
                    m_rec.Note(std::string("stun on the Camel before the daze: ") + Word(before));
                }
                if (k == 2 || k == 5)
                {
                    DropForced();
                    Swing(p, camel, BASE_ATTACK, Combat::ForcedOutcome::Hit);
                }
                else
                {
                    uint32 const spell = k == 1 ? kRevealingStrike : k == 3 ? kKidneyShot : kEviscerate;
                    ReadyAgain(p, spell);
                    SetCombo(p, camel, 5);
                    ArmStrike(p, k == 4 ? Combat::ForcedOutcome::Dodge : Combat::ForcedOutcome::Hit);
                    SpellCastResult const result = Strike(p, camel, spell);
                    m_rec.Note(std::string(names[k]) + " cast: " + RefusalName(int32(result)));
                    if (result != SPELL_CAST_OK)
                    {
                        p.Combat().AttackStop();
                        return std::string(names[k]) + "=refused";
                    }
                }
                p.Combat().AttackStop();
                if (k == 5)
                {
                    m_rec.Note(std::string("daze on the Camel: ") + Word(Holds(&camel, kDaze) != 0));
                    bool const stunned = Holds(&camel, kChargeStun) != 0;
                    Clear(camel);
                    GroupBreak(p);
                    return std::string(names[k]) + "=" + Word(stunned);
                }
                return std::string(names[k]) + "=" + Word(Holds(&camel, kDaze) != 0);
            }

        private:
            static void Clear(Creature& camel)
            {
                ClearCamel(camel);
                for (uint32 spell : { kDaze, kRevealingStrike, kChargeStun })
                {
                    camel.Auras().RemoveAurasDueToSpell(spell);
                }
            }
        };
    }

    void RegisterRogueMainGaucheScenarios(Runner& r)
    {
        r.Register(new RogueMainGauche());
        r.Register(new RogueCombatPotency());
        r.Register(new RogueBladeTwisting());
    }
}
