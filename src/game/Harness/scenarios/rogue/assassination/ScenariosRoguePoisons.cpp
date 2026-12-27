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

#include <string>
#include <vector>

/**
 * @file ScenariosRoguePoisons.cpp
 * @brief The scenarios of the weapon poisons: an avoided swing (2860), the abilities without direct damage (2861) and
 * the fifth dose of Deadly Poison (2862).
 */

namespace Harness
{
    namespace
    {
        /**
         * S2860 `rogue-avoided-swing`: Instant Poison on the main hand, its chance forced; one white swing each that
         * is missed, dodged, parried, blocked and landed, counting Instant's damage lines (8680). A dodged or parried
         * swing starts no enchantment.
         */
        class RogueAvoidedSwing : public RoguePartsScenario
        {
        public:
            RogueAvoidedSwing()
                : RoguePartsScenario("rogue-avoided-swing", 2860, "rogueAvoidedSwing", 5,
                                     "miss=0,dodge=0,parry=0,block=1,hit=1",
                                     "only a swing that lands, blocked or not, can apply the weapon's poison") {}

        protected:
            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(0, {
// 2818: 26 fields, fnv e625c1c4
{ 2818, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 8680: 26 fields, fnv 03a8504e
{ 8680, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 5 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 14117: 49 fields, fnv 0f8cfef3
{ 14117, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 18 }, { "eff0.EffectSpellClassMask.Flags", 65536 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 26 }, { "eff1.EffectSpellClassMask.Flags", 8192 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    });
            }

            std::string Act(uint32 k, Player& p, Creature& camel) override
            {
                static constexpr char const* kNames[] = { "miss", "dodge", "parry", "block", "hit" };
                static constexpr Combat::ForcedOutcome kOutcomes[] = {
                    Combat::ForcedOutcome::Miss, Combat::ForcedOutcome::Dodge, Combat::ForcedOutcome::Parry,
                    Combat::ForcedOutcome::Block, Combat::ForcedOutcome::Hit };
                PoisonWeapon(p, EQUIPMENT_SLOT_MAINHAND, kInstant);
                ForceProcs(p, kInstantHit, true);
                ArmPoison(p, Combat::ForcedOutcome::Hit);
                size_t const from = LogSize();
                Swing(p, camel, BASE_ATTACK, kOutcomes[k]);
                return Part(kNames[k], HitsSince(m_rec, from, kInstantHit));
            }
        };

        /**
         * S2861 `rogue-landed-poison`: Instant Poison on the main hand, its chance and hit forced; Cheap Shot and
         * Garrote from Stealth (Garrote from behind), Rupture, Kidney Shot and Expose Armor with 5 points, Gouge,
         * Kick, then a dodged Rupture, each counting Instant's damage lines.
         */
        class RogueLandedPoison : public RoguePartsScenario
        {
        public:
            RogueLandedPoison()
                : RoguePartsScenario("rogue-landed-poison", 2861, "rogueLandedPoison", 8,
                                     "cheap=1,garrote=1,rupture=1,kidney=1,expose=1,gouge=0,kick=0,dodged=0",
                                     "a landed builder or finisher can apply the main hand's poison; Gouge, Kick and "
                                     "an avoided ability cannot") {}

        protected:
            std::vector<uint32> KitSpells() const override
            {
                return { kStealth, 1833, 703, 1943, 408, 8647, 1776, 1766 };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(0, {
// 8680: 26 fields, fnv 03a8504e
{ 8680, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 5 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 408: 49 fields, fnv e61c2a97
{ 408, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 87 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 703: 72 fields, fnv b1d1359e
{ 703, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 80 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 1330 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 1330: 26 fields, fnv ee01506c
{ 1330, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 27 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 9 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1833: 49 fields, fnv f276c564
{ 1833, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 80 }, { "eff1.EffectBasePoints", 2 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 1943: 26 fields, fnv 512a350a
{ 1943, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.EffectPointsPerResource", 1073741824 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 8647: 26 fields, fnv 5c2a0581
{ 8647, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 101 }, { "eff0.EffectBasePoints", -12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1776: 72 fields, fnv 08798496
{ 1776, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 80 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 12 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMechanic", 14 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 1766: 26 fields, fnv 4daf6710
{ 1766, { { "eff0.present", 1 }, { "eff0.Effect", 68 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 26 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1784: 72 fields, fnv 675dbb43
{ 1784, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 30 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 16 }, { "eff1.EffectBasePoints", 40 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1084227584 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 129 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 14117: 49 fields, fnv 0f8cfef3
{ 14117, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 18 }, { "eff0.EffectSpellClassMask.Flags", 65536 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 26 }, { "eff1.EffectSpellClassMask.Flags", 8192 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 98877: 26 fields, fnv fcb99c41
{ 98877, { { "eff0.present", 1 }, { "eff0.Effect", 176 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    });
            }

            std::string Act(uint32 k, Player& p, Creature& camel) override
            {
                static constexpr char const* kNames[] = { "cheap", "garrote", "rupture", "kidney", "expose", "gouge",
                                                          "kick", "dodged" };
                static constexpr uint32 kSpells[] = { 1833, 703, 1943, 408, 8647, 1776, 1766, 1943 };
                uint32 const spell = kSpells[k];
                ClearCamel(camel);
                PoisonWeapon(p, EQUIPMENT_SLOT_MAINHAND, kInstant);
                if (spell == 1833 || spell == 703)
                {
                    EnterStealth(p);
                }
                if (spell == 703)
                {
                    PlaceBehind(p, camel, 3.0f);
                }
                else
                {
                    PlaceTarget(p, camel, 3.0f);
                }
                ReadyAgain(p, spell);
                SetCombo(p, camel, spell == 1943 || spell == 408 || spell == 8647 ? 5 : 0);
                ArmStrike(p, k == 7 ? Combat::ForcedOutcome::Dodge : Combat::ForcedOutcome::Hit);
                ArmPoison(p, Combat::ForcedOutcome::Hit);
                ForceProcs(p, kInstantHit, true);
                size_t const from = LogSize();
                SpellCastResult const result = Strike(p, camel, spell);
                uint32 const hits = HitsSince(m_rec, from, kInstantHit);
                p.Combat().AttackStop();
                LeaveStealth(p);
                m_rec.Note(std::string(kNames[k]) + " cast: " + RefusalName(int32(result)));
                // -1 for a refused cast, so that a part that expects no poison does not pass on a refusal
                return Part(kNames[k], result == SPELL_CAST_OK ? int64(hits) : -1);
            }
        };

        /**
         * S2862 `rogue-fifth-dose`: Deadly Poison on the main hand, swings landed and both poisons' chances and hits
         * forced. With Instant on the off hand, a swing on four doses and then one on five (Instant's damage lines);
         * on five doses with Deadly itself kept off (the Camel immune to periodic damage); with Deadly on both hands on
         * five doses (Deadly's aura updates); on five doses of a second rogue, he holding none.
         */
        class RogueFifthDose : public RoguePartsScenario
        {
        public:
            RogueFifthDose()
                : RoguePartsScenario("rogue-fifth-dose", 2862, "rogueFifthDose", 5,
                                     "fourth=0,fifth=1,missed=0,both=1,other=0",
                                     "a Deadly dose that lands on five of his own starts the other weapon's poison, "
                                     "unless that is Deadly") {}

        protected:
            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(0, {
// 2818: 26 fields, fnv e625c1c4
{ 2818, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 8680: 26 fields, fnv 03a8504e
{ 8680, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 5 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 14117: 49 fields, fnv 0f8cfef3
{ 14117, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 18 }, { "eff0.EffectSpellClassMask.Flags", 65536 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 26 }, { "eff1.EffectSpellClassMask.Flags", 8192 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    });
            }

            std::string Act(uint32 k, Player& p, Creature& camel) override
            {
                static constexpr char const* kNames[] = { "fourth", "fifth", "missed", "both", "other" };
                PoisonWeapon(p, EQUIPMENT_SLOT_MAINHAND, kDeadly);
                PoisonWeapon(p, EQUIPMENT_SLOT_OFFHAND, k == 3 ? kDeadly : kInstant);
                switch (k)
                {
                    case 0:
                        ClearCamel(camel);
                        Dose(p, camel, kFullStack - 1);
                        break;
                    case 1:
                        break;      // the fourth step's swing made the fifth dose
                    case 4:
                    {
                        camel.Auras().RemoveAurasDueToSpell(kDeadlyDose);
                        Player* mate = FriendCaster(CLASS_ROGUE);
                        if (!mate)
                        {
                            return Part(kNames[k], -1);
                        }
                        Dose(*mate, camel, kFullStack);
                        break;
                    }
                    default:
                        Dose(p, camel, kFullStack);
                        break;
                }
                if (k == 2)
                {
                    camel.Auras().ApplySpellImmune(0, IMMUNITY_STATE, SPELL_AURA_PERIODIC_DAMAGE, true);
                }
                ForceProcs(p, kDeadlyDose, true);
                ForceProcs(p, kInstantHit, true);
                ArmPoison(p, Combat::ForcedOutcome::Hit);
                ArmPoison(p, Combat::ForcedOutcome::Hit);
                size_t const from = LogSize();
                Swing(p, camel, BASE_ATTACK, Combat::ForcedOutcome::Hit);
                uint32 const seen = k == 3 ? AurasSince(m_rec, from, kDeadlyDose)
                                           : HitsSince(m_rec, from, kInstantHit);
                if (k == 2)
                {
                    camel.Auras().ApplySpellImmune(0, IMMUNITY_STATE, SPELL_AURA_PERIODIC_DAMAGE, false);
                }
                return Part(kNames[k], seen);
            }
        };
    }

    void RegisterRoguePoisonsScenarios(Runner& r)
    {
        r.Register(new RogueAvoidedSwing());
        r.Register(new RogueLandedPoison());
        r.Register(new RogueFifthDose());
    }
}
