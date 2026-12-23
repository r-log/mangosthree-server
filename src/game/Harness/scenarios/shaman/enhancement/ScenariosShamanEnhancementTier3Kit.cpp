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

#include "Harness/scenarios/shaman/ShamanScenarioHelpers.h"
#include "data/world/ObjectMgr.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanEnhancementTier3Kit.cpp
 * @brief The Enhancement tier-3 kit (1749): Frozen Power, Shamanistic Rage, Unleashed Rage, Maelstrom Weapon and the Enhanced
 * Elements mastery as he holds them, each judged against the client's numbers by the logs of his casts and swings, the auras he
 * holds and the engine's own reckoning.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of what the tier-3 kit puts on him, casts and triggers, as prints.py writes them from the client data: the
        /// talents put on by call (Frozen Power rank 2 63374 with the root 63685 it casts, Earthen Power rank 2 51524 with the totem
        /// aura 59566, Maelstrom Weapon rank 3 51530 with its buff 53817, Unleashed Rage rank 2 30808), Shamanistic Rage (30823),
        /// Feral Spirit (51533, learnt, not cast), Hammer of Justice (853, the stun put on him), Lightning Bolt (403), Earth Shock (8042),
        /// Frostbrand Weapon (8033) with its attack (8034), Lightning Shield (324) with its orb (26364), Healing Surge (8004), Searing
        /// Totem (3599) with its bolt (3606) and Primal Strike (73899).
        std::vector<SpellPrint> const& TierThreeKitPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 63374: 49 fields, fnv 0a6026b2
                { 63374, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 23 }, { "eff0.EffectSpellClassMask.Flags", 16777216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 17179869184 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 51524: 26 fields, fnv c34c7034
                { 51524, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 51530: 26 fields, fnv 35b1ccea
                { 51530, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 53817 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 53817: 72 fields, fnv 31e2b547
                { 53817, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 140737488355779 }, { "eff0.EffectSpellClassMask.Flags2", 1114112 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 272 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 140737488355779 }, { "eff1.EffectSpellClassMask.Flags2", 1114112 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", -20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 14 }, { "eff2.EffectSpellClassMask.Flags", 140737488355779 }, { "eff2.EffectSpellClassMask.Flags2", 1114112 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 30823: 72 fields, fnv f7ea45cb
                { 30823, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", -8581731062739250145 }, { "eff0.EffectSpellClassMask.Flags2", 16909732 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 87 }, { "eff1.EffectBasePoints", -30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 38 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 1 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 30808: 72 fields, fnv 81a2ea8a
                { 30808, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 240 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 65 }, { "eff1.EffectAura", 166 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 12 }, { "eff1.EffectRadiusIndex_1", 12 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 65 }, { "eff2.EffectAura", 167 }, { "eff2.EffectBasePoints", 10 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRadiusIndex_0", 12 }, { "eff2.EffectRadiusIndex_1", 12 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 853: 26 fields, fnv 67da24d9
                { 853, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 403: 26 fields, fnv f4bb39fb
                { 403, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectBonusCoefficient", 1060554932 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.EffectRealPointsPerLevel", 1053609165 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 8042: 49 fields, fnv f993f465
                { 8042, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 342 }, { "eff0.EffectBasePoints", -20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 8 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 16 }, { "eff1.EffectBonusCoefficient", 1053139403 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 3 }, { "eff1.EffectRealPointsPerLevel", 1056964608 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 8033: 26 fields, fnv 8b4a4af2
                { 8033, { { "eff0.present", 1 }, { "eff0.Effect", 54 }, { "eff0.EffectBasePoints", 1800 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 8034: 72 fields, fnv 501b7afb
                { 8034, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 42 }, { "eff1.EffectBonusCoefficient", 1036831949 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1074161254 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 271 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMechanic", 11 }, { "eff2.EffectSpellClassMask.Flags", 71136444419 }, { "eff2.EffectSpellClassMask.Flags2", 4 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                // 324: 26 fields, fnv 93c3c97a
                { 324, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 13 }, { "eff0.EffectBonusCoefficient", 1049146425 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 26364 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 26364: 26 fields, fnv f29e2e12
                { 26364, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 13 }, { "eff0.EffectBonusCoefficient", 1049146425 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 8004: 26 fields, fnv a93c29ef
                { 8004, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 161 }, { "eff0.EffectBonusCoefficient", 1056394183 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 25 }, { "eff0.EffectRealPointsPerLevel", 1071225242 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 3599: 26 fields, fnv 16f6ada6
                { 3599, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2523 }, { "eff0.EffectMiscValue_1", 63 }, { "eff0.ImplicitTarget_0", 44 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 3606: 26 fields, fnv 12de2463
                { 3606, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectBonusCoefficient", 1043005964 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 73899: 26 fields, fnv 2194ba6e
                { 73899, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 51533: 26 fields, fnv 1d213283
                { 51533, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 29264 }, { "eff0.EffectMiscValue_1", 1161 }, { "eff0.EffectRadiusIndex_0", 7 }, { "eff0.ImplicitTarget_0", 47 }, { "eff0.ImplicitTarget_1", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 63685: 26 fields, fnv 73c31df7
                { 63685, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 26 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 7 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 59566: 26 fields, fnv 031f89cb
                { 59566, { { "eff0.present", 1 }, { "eff0.Effect", 108 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 30 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 13843: 49 fields, fnv c66a1548
                { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 86478: 26 fields, fnv d7de8265
                { 86478, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 318 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /// What the engine's taken-damage path makes of 1000 of `spell`'s damage on `victim`, `caster` striking.
        int64 TakenProbe(Unit& victim, Unit& caster, uint32 spell)
        {
            SpellEntry const* info = sSpellStore.LookupEntry(spell);
            return info ? int64(victim.Combat().SpellDamageBonusTaken(&caster, info, 1000, SPELL_DIRECT_DAMAGE)) : -1;
        }

        /**
         * S1749 `shaman-enhancement-tier3-kit`: the Enhancement stage (a level 85 dwarf shaman at 3000 spell power with Focused Strikes
         * rank 1, which makes Enhancement his primary tree and teaches the mastery 77223, 60103, 30814, 86629 and 51522; the crit
         * aura at -100; a hit and an expertise rating that keep his melee from missing; his mastery rating 0 and the Mastery passive
         * 86478 not taught), a friend of his group 5 yards from him and a Camel 3 yards ahead. The tier-3 talents are put on by call
         * with him as their caster, as the Elemental tier-3 kit does (Player::LearnTalent asks five points a tier of the tree: fifteen
         * for Frozen Power's tier, twenty for Earthen Power, Shamanistic Rage and Unleashed Rage, twenty-five for Maelstrom Weapon and
         * thirty for Feral Spirit, and the stage spends one point): Frozen Power rank 2 (63374), Earthen Power rank 2 (51524) and
         * Maelstrom Weapon rank 3 (51530) as auras, Shamanistic Rage (30823), Feral Spirit (51533), Primal Strike and his other spells
         * as spells learnt; Unleashed Rage rank 2 (30808) is put on in its key. The steps, each acting at its start with his mana full:
         *  stage; Frostbrand Weapon on his main hand; swings at the Camel until it holds Frostbrand's attack; Lightning Bolt; Earth Shock;
         *  a Primal Strike at full cost; Shamanistic Rage; its read and a Primal Strike; the rage cast again with a stun on him; its read;
         *  Unleashed Rage put on and read; swings until Maelstrom Weapon holds five stacks; an instant Lightning Bolt; Maelstrom's buff put
         *  on once and a Healing Surge at the friend; its read; the Mastery passive learnt, a Lightning Bolt; Searing Totem and its bolts.
         *
         * Five keys (`enhancementTier3Kit=<ok|off>,keys=<n>/5,off=<the keys that failed joined by +, or ->`; OK when all hold):
         *  frozenPower: the Camel holds Frostbrand's attack (8034) with 10 on its third effect (63374: +10 on EFFECT3 of its mask,
         *    MOD_DAMAGE_FROM_CASTER) for 8000 ms, the engine's taken-damage path makes 1000 of Lightning Bolt and of Earth Shock 1100, and
         *    a bolt and a shock lie in the band the engine gives (the done damage) raised by 10 percent;
         *  rage: Shamanistic Rage (30823) holds -100 on the cost of the spells of its mask and -30 on the damage taken of every school: a
         *    Primal Strike costs its 8 percent of his base mana before it and nothing under it, the engine's taken-damage path makes 1000 of
         *    Lightning Bolt and of Primal Strike 700 (a Blow of the harness never reads aura 87), and the cast is made again with Hammer of
         *    Justice on him and is not refused (the spell is usable while stunned). The brief's Lightning Shield has no cost in the client's
         *    data (324 holds none: Shamanistic Rage's cost mask, the third mask word 0x10205a4, names Primal Strike, Lava Lash and Unleash
         *    Elements), so Primal Strike stands for it. Primal Wisdom (51522, a stage holder) is taken off him around the Primal Strike casts
         *    whose cost is read as the fall of his mana in the act: a strike's hit gives 5 percent of his base mana back inside the same act;
         *  unleashedRage: his expertise field rises by 8 when rank 2 (30808: +8 expertise) is put on him, and the friend holds its raid
         *    auras at 20 percent of attack power and 10 percent of ranged attack power;
         *  maelstrom: swings of his reach five stacks of Maelstrom Weapon (53817) in at most sixty, its holder lasts 30 000 ms, a Lightning
         *    Bolt under it costs nothing and has no casting time, goes off at once and spends the buff, and one stack put on him once is
         *    spent by a Healing Surge (53817's masks name both);
         *  mastery: with the Mastery passive learnt his mastery reads 8 points and Enhanced Elements (77223) 20 (2.5 a point), a Lightning
         *    Bolt and a bolt of Searing Totem lie in the band they had without it raised by 20 percent.
         */
        class ShamanEnhancementTierThreeKit : public EnhancementProofScenario
        {
        public:
            ShamanEnhancementTierThreeKit() : EnhancementProofScenario("shaman-enhancement-tier3-kit", 1749, "enhancementTier3Kit") {}

        protected:
            std::vector<uint32> Spells() const override
            {
                return { kLightningBolt, kEarthShock, kFrostbrandWeapon, kLightningShield, kShamanisticRage, kHealingSurge, kSearingTotemSpell,
                         kPrimalStrike, kFeralSpirit };
            }

            std::vector<uint32> SpellsLearnedLater() const override { return { kMasteryPassive }; }

            bool TakesDamage() const override { return true; }
            bool Heals() const override { return true; }
            float TargetDistance() const override { return 3.0f; }

            /// The stage's crit aura and ratings, the friend, and the three talents put on by call (Unleashed Rage waits for its key).
            void AfterStage(Player& p) override
            {
                EnhancementProofScenario::AfterStage(p);
                m_staged = StageFriend(p, kFriendYards);
                PutAura(&p, kFrozenPowerRankTwo, &p);
                PutAura(&p, kEarthenPowerRankTwo, &p);
                PutAura(&p, kMaelstromRankThree, &p);
                m_rec.Note("the friend " + std::string(m_staged ? "staged" : "NOT staged") + "; Frozen Power rank 2, Earthen Power rank 2 and Maelstrom Weapon rank 3 put on him by call: " +
                           U(uint32(Holds(&p, kFrozenPowerRankTwo) + Holds(&p, kEarthenPowerRankTwo) + Holds(&p, kMaelstromRankThree))) + " of 3 held");
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = EnhancementPrintsFor({});
                prints.insert(prints.end(), TierThreeKitPrints().begin(), TierThreeKitPrints().end());
                return prints;
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(MsOf(k)));
                }
                return steps;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    reads["read"] = 1;
                    if (k == kEnd)
                    {
                        EndTotems(p);
                        LeaveTheGroup(p);
                    }
                    return;
                }
                reads["ran"] = 1;
                camel->SetHealth(camel->GetMaxHealth());
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                switch (k)
                {
                    case kStage:
                        StageAct(*p, *camel, reads);
                        break;
                    case kImbue:
                    {
                        Item* main = MainHandWeapon(*p);
                        reads["cast"] = main && Imbue(*p, main, kFrostbrandWeapon) ? 1 : 0;
                        reads["enchant"] = TemporaryEnchantOf(main);
                        m_rec.Note("Frostbrand Weapon on his main hand: enchantment " + std::to_string(reads["enchant"]));
                        break;
                    }
                    case kBrand:
                        BrandAct(*p, *camel, reads);
                        break;
                    case kBolt:
                        BoltAct(*p, *camel, k, reads);
                        break;
                    case kShock:
                        ShockAct(*p, *camel, k, reads);
                        break;
                    case kPlain:
                        camel->Auras().RemoveAurasDueToSpell(kFrostbrandAttack);
                        camel->Auras().RemoveAurasDueToSpell(kFreeze);
                        StrikeAct(*p, *camel, k, reads);
                        break;
                    case kRageCast:
                        p->Casting().RemoveSpellCooldown(kShamanisticRage, true);
                        reads["cast"] = int64(CastAsHandler(p, kShamanisticRage, p, uint8(k + 1)));
                        m_rec.Note("Shamanistic Rage cast at himself: cast " + std::to_string(reads["cast"]));
                        break;
                    case kRageRead:
                        RageRead(*p, *camel, k, reads);
                        break;
                    case kStun:
                        p->Auras().RemoveAurasDueToSpell(kShamanisticRage);
                        p->Casting().RemoveSpellCooldown(kShamanisticRage, true);
                        PutAura(p, kHammerOfJustice, camel);
                        reads["stunned"] = p->Auras().HasAuraType(SPELL_AURA_MOD_STUN) ? 1 : 0;
                        reads["cast"] = int64(CastAsHandler(p, kShamanisticRage, p, uint8(k + 1)));
                        m_rec.Note("Hammer of Justice put on him (stunned " + std::string(reads["stunned"] ? "yes" : "no") + "), Shamanistic Rage cast again: cast " + std::to_string(reads["cast"]));
                        break;
                    case kStunRead:
                        reads["rage"] = Holds(p, kShamanisticRage);
                        reads["stunned"] = p->Auras().HasAuraType(SPELL_AURA_MOD_STUN) ? 1 : 0;
                        m_rec.Note("Shamanistic Rage " + std::string(reads["rage"] ? "held" : "not held") + ", stunned " + (reads["stunned"] ? "still" : "no longer"));
                        p->Auras().RemoveAurasDueToSpell(kHammerOfJustice);
                        p->Auras().RemoveAurasDueToSpell(kShamanisticRage);
                        break;
                    case kUnleashPut:
                        reads["before"] = int64(p->GetUInt32Value(PLAYER_EXPERTISE));
                        reads["friendBefore"] = Holds(Friend(), kUnleashedRageRankTwo);
                        PutAura(p, kUnleashedRageRankTwo, p);
                        reads["held"] = Holds(p, kUnleashedRageRankTwo);
                        m_rec.Note("his expertise " + std::to_string(reads["before"]) + ", Unleashed Rage rank 2 put on him: " + (reads["held"] ? "held" : "not held"));
                        break;
                    case kUnleashRead:
                        reads["after"] = int64(p->GetUInt32Value(PLAYER_EXPERTISE));
                        reads["ap"] = AmountOf(Friend(), kUnleashedRageRankTwo, EFFECT_INDEX_1);
                        reads["ranged"] = AmountOf(Friend(), kUnleashedRageRankTwo, EFFECT_INDEX_2);
                        reads["amount"] = AmountOf(p, kUnleashedRageRankTwo, EFFECT_INDEX_0);
                        m_rec.Note("his expertise " + std::to_string(reads["after"]) + " (amount " + std::to_string(reads["amount"]) + "); the friend's attack power aura " + std::to_string(reads["ap"]) +
                                   " percent, ranged " + std::to_string(reads["ranged"]));
                        break;
                    case kSwings:
                        SwingsAct(*p, *camel, reads);
                        break;
                    case kMaelBolt:
                        MaelBoltAct(*p, *camel, k, reads);
                        break;
                    case kMaelHeal:
                        MaelHealAct(*p, k, reads);
                        break;
                    case kMaelRead:
                        reads["held"] = Holds(p, kMaelstromBuff);
                        PutAura(p, kMaelstromRankThree, p);
                        m_rec.Note(std::string("Maelstrom Weapon rank 3 put back on him: ") + (Holds(p, kMaelstromRankThree) ? "held" : "not held"));
                        reads["healed"] = int64(HealsOn(kMaelHeal, kHealingSurge, Friend() ? Friend()->GetObjectGuid() : ObjectGuid()).size());
                        m_rec.Note("Maelstrom Weapon's buff " + std::string(reads["held"] ? "still held" : "gone") + " after the Healing Surge, which healed " + std::to_string(reads["healed"]) + " time(s)");
                        break;
                    case kMasteryBolt:
                        MasteryBoltAct(*p, *camel, k, reads);
                        break;
                    case kMasterySear:
                        MasterySearAct(*p, *camel, reads);
                        break;
                    default:
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps) || Kept(st, kStage, "ok") != 1)
                {
                    return "BUG(staging: the steps did not all run, or the three talents, the tree's spells, the friend, the Camel or his combat were not staged as wanted)";
                }
                std::vector<std::pair<std::string, bool> > keys;
                std::string detail;
                keys.push_back(std::make_pair("frozenPower", FrozenPowerKey(st, detail)));
                keys.push_back(std::make_pair("rage", RageKey(st, detail)));
                keys.push_back(std::make_pair("unleashedRage", UnleashedRageKey(st, detail)));
                keys.push_back(std::make_pair("maelstrom", MaelstromKey(st, detail)));
                keys.push_back(std::make_pair("mastery", MasteryKey(st, detail)));
                return KitLine("enhancementTier3Kit", keys, detail);
            }

        private:
            static constexpr uint32 kFrozenPowerRankTwo = 63374;
            static constexpr uint32 kEarthenPowerRankTwo = 51524;
            static constexpr uint32 kMaelstromRankThree = 51530;
            static constexpr uint32 kMaelstromBuff = 53817;
            static constexpr uint32 kUnleashedRageRankTwo = 30808;
            static constexpr uint32 kShamanisticRage = 30823;
            static constexpr uint32 kFeralSpirit = 51533;
            static constexpr uint32 kHammerOfJustice = 853;
            static constexpr uint32 kLightningBolt = 403;
            static constexpr uint32 kEarthShock = 8042;
            static constexpr uint32 kFrostbrandWeapon = 8033;
            static constexpr uint32 kFrostbrandAttack = 8034;
            static constexpr uint32 kFreeze = 63685;
            static constexpr uint32 kHealingSurge = 8004;
            static constexpr uint32 kSearingTotemSpell = 3599;
            static constexpr uint32 kSearingBolt = 3606;
            static constexpr uint32 kPrimalWisdomPassive = 51522;
            static constexpr uint32 kMasteryPassive = 86478;
            static constexpr uint32 kEnhancedElements = 77223;
            static constexpr float kFriendYards = 5.0f;
            static constexpr uint32 kMaxSwings = 60;

            /// The steps, in order.
            enum : uint32
            {
                kStage = 0,
                kImbue,
                kBrand,
                kBolt,
                kShock,
                kPlain,
                kRageCast,
                kRageRead,
                kStun,
                kStunRead,
                kUnleashPut,
                kUnleashRead,
                kSwings,
                kMaelBolt,
                kMaelHeal,
                kMaelRead,
                kMasteryBolt,
                kMasterySear,
                kEnd,
                kSteps
            };

            /// How long each step lasts: the time its act needs, a bolt's 2.5 s cast and flight, the totem's bolts.
            static uint32 MsOf(uint32 k)
            {
                switch (k)
                {
                    case kStage:
                    case kImbue:
                    case kUnleashRead:
                    case kMaelRead:
                    case kEnd:
                        return 1500;
                    case kBrand:
                        return 2000;
                    case kSwings:
                    case kMaelBolt:
                        return 3000;
                    case kBolt:
                    case kMasteryBolt:
                        return 3600;
                    case kMasterySear:
                        return 7000;
                    default:
                        return 2500;
                }
            }

            bool m_staged = false;

            static int64 Knows(Player const& p, uint32 spell) { return p.HasSpell(spell) ? 1 : 0; }

            static int64 TotalOf(HitLog const& hit)
            {
                return int64(hit.damage) + int64(hit.absorbed) + int64(hit.resisted);
            }

            /// What the stage holds.
            void StageAct(Player& p, Creature& camel, std::map<std::string, int64>& reads)
            {
                Item* main = MainHandWeapon(p);
                PutPrecision(p);
                p.Combat().DealDamage(&camel, 1, NULL, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, NULL, false);
                camel.SetHealth(camel.GetMaxHealth());
                reads["weapon"] = main ? 1 : 0;
                reads["combat"] = p.IsInCombat() ? 1 : 0;
                reads["talents"] = Holds(&p, kFrozenPowerRankTwo) + Holds(&p, kEarthenPowerRankTwo) + Holds(&p, kMaelstromRankThree);
                reads["spells"] = Knows(p, kShamanisticRage) + Knows(p, kFeralSpirit) + Knows(p, kPrimalStrike) + Knows(p, kEnhancedElements);
                reads["unleashedOff"] = Holds(&p, kUnleashedRageRankTwo) ? 0 : 1;
                reads["masteryOff"] = Knows(p, kMasteryPassive) ? 0 : 1;
                reads["mastery"] = int64(std::lround(p.GetFloatValue(PLAYER_MASTERY) * 1000.0f));
                reads["frozen0"] = AmountOf(&p, kFrozenPowerRankTwo, EFFECT_INDEX_0);
                reads["yards"] = int64(std::lround(p.Where().DistanceTo(camel.Where()) * 100.0f));
                Player* friendPlayer = Friend();
                reads["grouped"] = friendPlayer && friendPlayer->GetGroup() == p.GetGroup() ? 1 : 0;
                reads["ok"] = reads["weapon"] == 1 && reads["combat"] == 1 && reads["talents"] == 3 && reads["spells"] == 4 && reads["unleashedOff"] == 1 && reads["masteryOff"] == 1 &&
                              reads["grouped"] == 1 && reads["yards"] >= 250 && reads["yards"] <= 350 && m_staged ? 1 : 0;
                m_rec.Note("his talents held " + std::to_string(reads["talents"]) + " of 3, his tree and tier-3 spells " + std::to_string(reads["spells"]) + " of 4, his mastery " +
                           std::to_string(reads["mastery"]) + " thousandths of a point (the Mastery passive " + (reads["masteryOff"] ? "not taught" : "TAUGHT") + "), the Camel " +
                           std::to_string(reads["yards"]) + " hundredths of a yard away, the friend " + (reads["grouped"] ? "in" : "NOT in") + " his group, he is " +
                           (reads["combat"] ? "in" : "not in") + " combat");
            }

            /// Swings at the Camel until it holds Frostbrand's attack from him (a proc: up to sixty), its aura read.
            void BrandAct(Player& p, Creature& camel, std::map<std::string, int64>& reads)
            {
                camel.Auras().RemoveAurasDueToSpell(kFrostbrandAttack);
                uint32 swings = 0;
                while (swings < kMaxSwings && !camel.Auras().GetSpellAuraHolder(kFrostbrandAttack, p.GetObjectGuid()))
                {
                    camel.SetHealth(camel.GetMaxHealth());
                    p.Combat().AttackerStateUpdate(&camel);
                    ++swings;
                }
                SpellAuraHolder* holder = camel.Auras().GetSpellAuraHolder(kFrostbrandAttack, p.GetObjectGuid());
                reads["swings"] = int64(swings);
                reads["held"] = holder ? 1 : 0;
                reads["amount"] = AmountOf(&camel, kFrostbrandAttack, EFFECT_INDEX_2);
                reads["duration"] = holder ? int64(holder->GetAuraMaxDuration()) : -1;
                reads["takenBolt"] = TakenProbe(camel, p, kLightningBolt);
                reads["takenEarth"] = TakenProbe(camel, p, kEarthShock);
                reads["frozenAmount"] = AmountOf(&p, kFrozenPowerRankTwo, EFFECT_INDEX_0);
                m_rec.Note(U(uint32(swings)) + " swing(s) of his: the Camel " + (reads["held"] ? "holds" : "does not hold") + " 8034 with " + std::to_string(reads["amount"]) + " on its third effect for " +
                           std::to_string(reads["duration"]) + " ms; the engine's taken-damage path makes 1000 of Lightning Bolt " + std::to_string(reads["takenBolt"]) + " and of Earth Shock " +
                           std::to_string(reads["takenEarth"]));
            }

            /// The done-damage band of a cast of `spell`'s effect `eff` kept, raised by `percent`, and the cast made as the cast handler makes it.
            void BandAndCast(Player& p, Creature& camel, uint32 k, uint32 spell, SpellEffectIndex eff, int64 percent, std::map<std::string, int64>& reads)
            {
                PutPrecision(p);
                p.Casting().RemoveSpellCooldown(spell, true);
                DamageBand const band = DamageBandOf(p, camel, spell, eff, SPELL_DIRECT_DAMAGE);
                reads["lo"] = band.known ? band.low : 0;
                reads["hi"] = band.known ? band.high : 0;
                reads["clo"] = band.known ? band.low * (100 + percent) / 100 : 0;
                reads["chi"] = band.known ? band.high * (100 + percent) / 100 : 0;
                reads["cast"] = int64(CastAsHandler(&p, spell, &camel, uint8(k + 1)));
                m_rec.Note(U(spell) + " cast at the Camel: cast " + std::to_string(reads["cast"]) + "; the engine's band " + std::to_string(reads["lo"]) + " to " + std::to_string(reads["hi"]) +
                           " (scaled base " + std::to_string(band.points) + ", spread " + std::to_string(band.spread) + "), raised by " + std::to_string(percent) + " percent " +
                           std::to_string(reads["clo"]) + " to " + std::to_string(reads["chi"]));
            }

            void BoltAct(Player& p, Creature& camel, uint32 k, std::map<std::string, int64>& reads)
            {
                BandAndCast(p, camel, k, kLightningBolt, EFFECT_INDEX_0, AmountOf(&camel, kFrostbrandAttack, EFFECT_INDEX_2), reads);
            }

            void ShockAct(Player& p, Creature& camel, uint32 k, std::map<std::string, int64>& reads)
            {
                BandAndCast(p, camel, k, kEarthShock, EFFECT_INDEX_1, AmountOf(&camel, kFrostbrandAttack, EFFECT_INDEX_2), reads);
            }

            /// A Primal Strike at the Camel: the cost both ways, his mana before and after in the act (nothing regenerates between).
            void StrikeAct(Player& p, Creature& camel, uint32 k, std::map<std::string, int64>& reads)
            {
                PutPrecision(p);
                ClearStrikeCooldowns(p);
                reads["costEngine"] = CostEngineOf(p, kPrimalStrike);
                reads["costRule"] = CostRuleOf(p, kPrimalStrike);
                // Primal Wisdom (51522) is off him for the cast: a strike's hit gives 5 percent of his base mana back (63375, 40 percent a hit)
                // inside the same act and would shrink the fall of mana the cost is read from; it is put back after, as the stage holds it.
                reads["wisdom"] = Holds(&p, kPrimalWisdomPassive);
                p.Auras().RemoveAurasDueToSpell(kPrimalWisdomPassive);
                int64 const before = int64(p.GetPower(POWER_MANA));
                reads["cast"] = int64(CastAsHandler(&p, kPrimalStrike, &camel, uint8(k + 1)));
                reads["spent"] = before - int64(p.GetPower(POWER_MANA));
                PutAura(&p, kPrimalWisdomPassive, &p);
                m_rec.Note(std::string("Primal Wisdom (") + (reads["wisdom"] ? "held" : "not held") + ") taken off him for the cast and put back: " + (Holds(&p, kPrimalWisdomPassive) ? "held" : "not held"));
                m_rec.Note("Primal Strike cast: cast " + std::to_string(reads["cast"]) + ", the cost " + std::to_string(reads["costEngine"]) + " by the engine, " + std::to_string(reads["costRule"]) +
                           " by the client's rule, the mana it took " + std::to_string(reads["spent"]));
            }

            /// What Shamanistic Rage holds and does, then a Primal Strike under it.
            void RageRead(Player& p, Creature& camel, uint32 k, std::map<std::string, int64>& reads)
            {
                reads["held"] = Holds(&p, kShamanisticRage);
                reads["cost"] = AmountOf(&p, kShamanisticRage, EFFECT_INDEX_0);
                reads["taken"] = AmountOf(&p, kShamanisticRage, EFFECT_INDEX_1);
                reads["takenBolt"] = TakenProbe(p, camel, kLightningBolt);
                reads["takenStrike"] = TakenProbe(p, camel, kPrimalStrike);
                m_rec.Note("Shamanistic Rage " + std::string(reads["held"] ? "held" : "not held") + " with " + std::to_string(reads["cost"]) + " on the cost and " + std::to_string(reads["taken"]) +
                           " on the damage taken; the engine's taken-damage path makes 1000 of Lightning Bolt " + std::to_string(reads["takenBolt"]) + " and of Primal Strike " +
                           std::to_string(reads["takenStrike"]));
                StrikeAct(p, camel, k, reads);
            }

            /// Swings at the Camel until Maelstrom Weapon holds five stacks (up to sixty), the holder read.
            void SwingsAct(Player& p, Creature& camel, std::map<std::string, int64>& reads)
            {
                p.Auras().RemoveAurasDueToSpell(kMaelstromBuff);
                uint32 swings = 0;
                while (swings < kMaxSwings)
                {
                    SpellAuraHolder* holder = p.Auras().GetSpellAuraHolder(kMaelstromBuff);
                    if (holder && holder->GetStackAmount() >= 5)
                    {
                        break;
                    }
                    camel.SetHealth(camel.GetMaxHealth());
                    p.Combat().AttackerStateUpdate(&camel);
                    ++swings;
                }
                SpellAuraHolder* holder = p.Auras().GetSpellAuraHolder(kMaelstromBuff);
                reads["swings"] = int64(swings);
                reads["stacks"] = holder ? int64(holder->GetStackAmount()) : 0;
                reads["duration"] = holder ? int64(holder->GetAuraMaxDuration()) : -1;
                m_rec.Note(U(uint32(swings)) + " swing(s) of his: Maelstrom Weapon holds " + std::to_string(reads["stacks"]) + " stack(s) for " + std::to_string(reads["duration"]) + " ms");
            }

            /// A Lightning Bolt at the Camel under the five stacks: its casting time and cost, then the cast, the mana in the act.
            void MaelBoltAct(Player& p, Creature& camel, uint32 k, std::map<std::string, int64>& reads)
            {
                // Maelstrom Weapon (51530) is off him from here to the read after the Healing Surge: his auto-attack swings in the waits and a swing's
                // proc would put a fresh stack on before the reads of "the buff is gone". It is put back in the read step.
                p.Auras().RemoveAurasDueToSpell(kMaelstromRankThree);
                m_rec.Note(std::string("Maelstrom Weapon rank 3 taken off him until the read after the Healing Surge: ") + (Holds(&p, kMaelstromRankThree) ? "still held" : "off"));
                PutPrecision(p);
                p.Casting().RemoveSpellCooldown(kLightningBolt, true);
                reads["time"] = CastTimeOf(p, kLightningBolt);
                reads["costEngine"] = CostEngineOf(p, kLightningBolt);
                reads["costRule"] = CostRuleOf(p, kLightningBolt);
                int64 const before = int64(p.GetPower(POWER_MANA));
                reads["cast"] = int64(CastAsHandler(&p, kLightningBolt, &camel, uint8(k + 1)));
                reads["spent"] = before - int64(p.GetPower(POWER_MANA));
                m_rec.Note("Lightning Bolt under the five stacks: casting time " + std::to_string(reads["time"]) + " ms, cost " + std::to_string(reads["costEngine"]) + " (the plain rule " +
                           std::to_string(reads["costRule"]) + "), cast " + std::to_string(reads["cast"]) + ", the mana it took " + std::to_string(reads["spent"]));
            }

            /// The buff after the bolt, then one stack put on him once and a Healing Surge at the friend (at half health).
            void MaelHealAct(Player& p, uint32 k, std::map<std::string, int64>& reads)
            {
                reads["goneAfterBolt"] = Holds(&p, kMaelstromBuff) ? 0 : 1;
                PutAura(&p, kMaelstromBuff, &p);
                reads["put"] = Holds(&p, kMaelstromBuff);
                Player* friendPlayer = Friend();
                if (!friendPlayer)
                {
                    return;
                }
                friendPlayer->SetHealth(friendPlayer->GetMaxHealth() / 2);
                p.Casting().RemoveSpellCooldown(kHealingSurge, true);
                reads["cast"] = int64(CastAsHandler(&p, kHealingSurge, friendPlayer, uint8(k + 1)));
                m_rec.Note("the buff " + std::string(reads["goneAfterBolt"] ? "gone" : "still held") + " after the bolt; one stack put on him (" + (reads["put"] ? "held" : "not held") +
                           "), Healing Surge cast at the friend: cast " + std::to_string(reads["cast"]));
            }

            /// The bands of a Lightning Bolt and of Searing Bolt without the mastery kept, the Mastery passive learnt, the bands with it kept,
            /// then Lightning Bolt cast at the Camel.
            void MasteryBoltAct(Player& p, Creature& camel, uint32 k, std::map<std::string, int64>& reads)
            {
                camel.Auras().RemoveAurasDueToSpell(kFrostbrandAttack);
                DamageBand const plain = DamageBandOf(p, camel, kLightningBolt, EFFECT_INDEX_0, SPELL_DIRECT_DAMAGE);
                DamageBand const plainSearing = DamageBandOf(p, camel, kSearingBolt, EFFECT_INDEX_0, SPELL_DIRECT_DAMAGE);
                reads["plainLo"] = plain.known ? plain.low : 0;
                reads["plainHi"] = plain.known ? plain.high : 0;
                reads["searLo"] = plainSearing.known ? plainSearing.low : 0;
                reads["searHi"] = plainSearing.known ? plainSearing.high : 0;
                reads["before"] = int64(std::lround(p.GetFloatValue(PLAYER_MASTERY) * 1000.0f));
                p.learnSpell(kMasteryPassive, false);
                p.UpdateMasteryAuras();
                reads["mastery"] = int64(std::lround(p.GetFloatValue(PLAYER_MASTERY) * 1000.0f));
                reads["amount"] = AmountOf(&p, kEnhancedElements, EFFECT_INDEX_0);
                DamageBand const engine = DamageBandOf(p, camel, kLightningBolt, EFFECT_INDEX_0, SPELL_DIRECT_DAMAGE);
                DamageBand const engineSearing = DamageBandOf(p, camel, kSearingBolt, EFFECT_INDEX_0, SPELL_DIRECT_DAMAGE);
                reads["lo"] = engine.known ? engine.low : 0;
                reads["hi"] = engine.known ? engine.high : 0;
                reads["searEngineLo"] = engineSearing.known ? engineSearing.low : 0;
                reads["searEngineHi"] = engineSearing.known ? engineSearing.high : 0;
                PutPrecision(p);
                p.Casting().RemoveSpellCooldown(kLightningBolt, true);
                reads["cast"] = int64(CastAsHandler(&p, kLightningBolt, &camel, uint8(k + 1)));
                m_rec.Note("his mastery " + std::to_string(reads["before"]) + " then " + std::to_string(reads["mastery"]) + " thousandths of a point after the passive, Enhanced Elements " +
                           std::to_string(reads["amount"]) + "; Lightning Bolt's band " + std::to_string(reads["plainLo"]) + " to " + std::to_string(reads["plainHi"]) + " then " +
                           std::to_string(reads["lo"]) + " to " + std::to_string(reads["hi"]) + ", Searing Bolt's " + std::to_string(reads["searLo"]) + " to " + std::to_string(reads["searHi"]) +
                           " then " + std::to_string(reads["searEngineLo"]) + " to " + std::to_string(reads["searEngineHi"]) + "; the bolt cast: " + std::to_string(reads["cast"]));
            }

            /// Searing Totem dropped and the Camel struck, so that he is in combat: the totem bolts once its owner is.
            void MasterySearAct(Player& p, Creature& camel, std::map<std::string, int64>& reads)
            {
                PutPrecision(p);
                p.Casting().RemoveSpellCooldown(kSearingTotemSpell, true);
                DropTotem(p, kSearingTotemSpell);
                Totem* totem = FirstTotem(p);
                reads["totem"] = totem && totem->GetEntry() == kSearingTotem ? 1 : 0;
                p.Combat().DealDamage(&camel, 1, NULL, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, NULL, false);
                reads["combat"] = p.IsInCombat() ? 1 : 0;
                m_rec.Note(std::string("Searing Totem dropped (") + (reads["totem"] ? "standing" : "not standing") + "), the Camel struck, he is " + (reads["combat"] ? "in" : "not in") + " combat");
            }

            bool FrozenPowerKey(St const& st, std::string& detail) const
            {
                int64 const amount = Kept(st, kBrand, "amount");
                bool const aura = Kept(st, kBrand, "held") == 1 && amount == 10 && Kept(st, kBrand, "duration") == 8000 && Kept(st, kStage, "frozen0") == 10;
                bool const taken = std::llabs(Kept(st, kBrand, "takenBolt") - 1100) <= 1 && std::llabs(Kept(st, kBrand, "takenEarth") - 1100) <= 1;
                std::vector<HitLog> const bolt = HitLogsOf(kBolt, kLightningBolt);
                std::vector<HitLog> const shock = HitLogsOf(kShock, kEarthShock);
                int64 const blo = Kept(st, kBolt, "clo");
                int64 const bhi = Kept(st, kBolt, "chi");
                int64 const slo = Kept(st, kShock, "clo");
                int64 const shi = Kept(st, kShock, "chi");
                bool const boltBand = !bolt.empty() && !bolt[0].crit && blo > 0 && WithinBand(TotalOf(bolt[0]), blo, bhi) && Kept(st, kBolt, "cast") == int64(kLightningBolt);
                bool const shockBand = !shock.empty() && !shock[0].crit && slo > 0 && WithinBand(TotalOf(shock[0]), slo, shi) && Kept(st, kShock, "cast") == int64(kEarthShock);
                detail += std::string(detail.empty() ? "" : "; ") + "frozenPower: the Camel " + (Kept(st, kBrand, "held") ? "holds" : "does not hold") + " 8034 with " + std::to_string(amount) + " (wanted 10) for " +
                          std::to_string(Kept(st, kBrand, "duration")) + " ms after " + std::to_string(Kept(st, kBrand, "swings")) + " swing(s), the taken-damage path makes 1000 of the bolt " +
                          std::to_string(Kept(st, kBrand, "takenBolt")) + " and of the shock " + std::to_string(Kept(st, kBrand, "takenEarth")) + " (wanted 1100), the bolt " +
                          (bolt.empty() ? std::string("did not land") : std::to_string(TotalOf(bolt[0]))) + " against " + std::to_string(blo) + " to " + std::to_string(bhi) + ", the shock " +
                          (shock.empty() ? std::string("did not land") : std::to_string(TotalOf(shock[0]))) + " against " + std::to_string(slo) + " to " + std::to_string(shi);
                return aura && taken && boltBand && shockBand;
            }

            bool RageKey(St const& st, std::string& detail) const
            {
                int64 const plainCost = Kept(st, kPlain, "spent");
                int64 const rule = Kept(st, kPlain, "costRule");
                bool const plain = Kept(st, kPlain, "cast") == int64(kPrimalStrike) && rule > 0 && std::llabs(Kept(st, kPlain, "costEngine") - rule) <= 1 && std::llabs(plainCost - rule) <= 1;
                bool const aura = Kept(st, kRageRead, "held") == 1 && Kept(st, kRageRead, "cost") == -100 && Kept(st, kRageRead, "taken") == -30;
                bool const taken = std::llabs(Kept(st, kRageRead, "takenBolt") - 700) <= 1 && std::llabs(Kept(st, kRageRead, "takenStrike") - 700) <= 1;
                bool const nothing = Kept(st, kRageRead, "costEngine") == 0 && Kept(st, kRageRead, "spent") == 0 && Kept(st, kRageRead, "cast") == int64(kPrimalStrike);
                bool const stun = Kept(st, kStun, "stunned") == 1 && Kept(st, kStun, "cast") == int64(kShamanisticRage) && CastFailedResult(kStun, kShamanisticRage) == -1 &&
                                  Kept(st, kStunRead, "rage") == 1;
                detail += std::string(detail.empty() ? "" : "; ") + "rage: Primal Strike cost " + std::to_string(plainCost) + " before it (the rule " + std::to_string(rule) + "), " +
                          std::to_string(Kept(st, kRageRead, "spent")) + " under it (the engine's " + std::to_string(Kept(st, kRageRead, "costEngine")) + "), the aura " + std::to_string(Kept(st, kRageRead, "cost")) + "/" +
                          std::to_string(Kept(st, kRageRead, "taken")) + ", the taken-damage path makes 1000 of the bolt " + std::to_string(Kept(st, kRageRead, "takenBolt")) + " and of the strike " +
                          std::to_string(Kept(st, kRageRead, "takenStrike")) + " (wanted 700), the cast with Hammer of Justice on him " + (stun ? "was not refused and holds" : "was refused or does not hold");
                return plain && aura && taken && nothing && stun;
            }

            bool UnleashedRageKey(St const& st, std::string& detail) const
            {
                int64 const before = Kept(st, kUnleashPut, "before");
                int64 const after = Kept(st, kUnleashRead, "after");
                bool const expertise = Kept(st, kUnleashPut, "held") == 1 && Kept(st, kUnleashRead, "amount") == 8 && after - before == 8;
                bool const friendAuras = Kept(st, kUnleashPut, "friendBefore") == 0 && Kept(st, kUnleashRead, "ap") == 20 && Kept(st, kUnleashRead, "ranged") == 10;
                detail += std::string(detail.empty() ? "" : "; ") + "unleashedRage: his expertise " + std::to_string(before) + " then " + std::to_string(after) + " (wanted +8), the friend's attack power aura " +
                          std::to_string(Kept(st, kUnleashRead, "ap")) + " and ranged " + std::to_string(Kept(st, kUnleashRead, "ranged")) + " (wanted 20 and 10)";
                return expertise && friendAuras;
            }

            bool MaelstromKey(St const& st, std::string& detail) const
            {
                bool const stacks = Kept(st, kSwings, "stacks") == 5 && Kept(st, kSwings, "duration") == 30000;
                bool const bolt = Kept(st, kMaelBolt, "time") == 0 && Kept(st, kMaelBolt, "costEngine") == 0 && Kept(st, kMaelBolt, "costRule") > 0 && Kept(st, kMaelBolt, "spent") == 0 &&
                                  Kept(st, kMaelBolt, "cast") == int64(kLightningBolt) && CastFailedResult(kMaelBolt, kLightningBolt) == -1 && CastPathOf(kMaelBolt).go == kLightningBolt &&
                                  !HitLogsOf(kMaelBolt, kLightningBolt).empty() && Kept(st, kMaelHeal, "goneAfterBolt") == 1;
                bool const heal = Kept(st, kMaelHeal, "put") == 1 && Kept(st, kMaelHeal, "cast") == int64(kHealingSurge) && Kept(st, kMaelRead, "held") == 0 && Kept(st, kMaelRead, "healed") >= 1 &&
                                  CastFailedResult(kMaelHeal, kHealingSurge) == -1;
                detail += std::string(detail.empty() ? "" : "; ") + "maelstrom: " + std::to_string(Kept(st, kSwings, "stacks")) + " stack(s) after " + std::to_string(Kept(st, kSwings, "swings")) + " swing(s), the holder " +
                          std::to_string(Kept(st, kSwings, "duration")) + " ms; the bolt's casting time " + std::to_string(Kept(st, kMaelBolt, "time")) + " ms, cost " + std::to_string(Kept(st, kMaelBolt, "costEngine")) +
                          " (the plain rule " + std::to_string(Kept(st, kMaelBolt, "costRule")) + "), the mana it took " + std::to_string(Kept(st, kMaelBolt, "spent")) + ", the buff after it " +
                          (Kept(st, kMaelHeal, "goneAfterBolt") ? "gone" : "held") + "; after the Healing Surge " + (Kept(st, kMaelRead, "held") ? "held" : "gone") + " (it healed " +
                          std::to_string(Kept(st, kMaelRead, "healed")) + " time(s))";
                return stacks && bolt && heal;
            }

            bool MasteryKey(St const& st, std::string& detail) const
            {
                bool const points = std::llabs(Kept(st, kMasteryBolt, "mastery") - 8000) <= 50 && Kept(st, kMasteryBolt, "before") == 0 && Kept(st, kMasteryBolt, "amount") == 20 && Kept(st, kStage, "mastery") == 0;
                int64 const plo = Kept(st, kMasteryBolt, "plainLo") * 120 / 100;
                int64 const phi = Kept(st, kMasteryBolt, "plainHi") * 120 / 100;
                int64 const lo = Kept(st, kMasteryBolt, "lo");
                int64 const hi = Kept(st, kMasteryBolt, "hi");
                bool const agree = plo > 0 && std::llabs(plo - lo) <= 3 + plo / 300 && std::llabs(phi - hi) <= 3 + phi / 300;
                std::vector<HitLog> const bolt = HitLogsOf(kMasteryBolt, kLightningBolt);
                bool const boltBand = !bolt.empty() && !bolt[0].crit && WithinBand(TotalOf(bolt[0]), plo, phi);
                int64 const slo = Kept(st, kMasteryBolt, "searLo") * 120 / 100;
                int64 const shi = Kept(st, kMasteryBolt, "searHi") * 120 / 100;
                std::vector<DamageLog> const bolts = DamageLogsOf(kMasterySear, kSearingBolt);
                uint32 landed = 0;
                bool searBand = slo > 0 && std::llabs(slo - Kept(st, kMasteryBolt, "searEngineLo")) <= 3 + slo / 300 && std::llabs(shi - Kept(st, kMasteryBolt, "searEngineHi")) <= 3 + shi / 300;
                std::string amounts;
                for (size_t i = 0; i < bolts.size(); ++i)
                {
                    if (bolts[i].target != st.target.GetRawValue())
                    {
                        continue;
                    }
                    ++landed;
                    int64 const amount = int64(bolts[i].damage) + int64(bolts[i].absorbed) + int64(bolts[i].resisted);
                    // a spell crit adds half the damage
                    searBand = bolts[i].crit ? searBand && WithinBand(amount, slo + slo / 2, shi + shi / 2) : searBand && WithinBand(amount, slo, shi);
                    amounts += std::string(amounts.empty() ? "" : "+") + std::to_string(amount) + (bolts[i].crit ? "c" : "");
                }
                detail += std::string(detail.empty() ? "" : "; ") + "mastery: " + std::to_string(Kept(st, kMasteryBolt, "mastery")) + " thousandths of a point with the passive (wanted 8000), Enhanced Elements " +
                          std::to_string(Kept(st, kMasteryBolt, "amount")) + " (wanted 20), the bolt " + (bolt.empty() ? std::string("did not land") : std::to_string(TotalOf(bolt[0]))) + " against " +
                          std::to_string(plo) + " to " + std::to_string(phi) + " (the engine's " + std::to_string(lo) + " to " + std::to_string(hi) + "), " + U(landed) + " Searing bolt(s) (" +
                          (amounts.empty() ? std::string("none") : amounts) + ") against " + std::to_string(slo) + " to " + std::to_string(shi) + ", the totem " +
                          (Kept(st, kMasterySear, "totem") ? "standing" : "not standing");
                return points && agree && boltBand && landed >= 1 && searBand && Kept(st, kMasterySear, "totem") == 1;
            }
        };
    }

    void RegisterShamanEnhancementTier3KitScenarios(Runner& r)
    {
        r.Register(new ShamanEnhancementTierThreeKit());
    }
}
