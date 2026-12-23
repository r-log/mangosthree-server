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
#include "Opcodes.h"
#include "data/world/ObjectMgr.h"
#include "spells/pipeline/Spell.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <iterator>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanElementalTier3Kit.cpp
 * @brief The Elemental tier-3 kit (1747): Elemental Oath, Lava Flows, Elemental Mastery with its glyph, Earthquake and the overload
 * mastery, each judged against the client's numbers by the logs of his casts, the modifiers he holds and the engine's own reckoning.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of what the tier-3 kit casts, holds and triggers, as prints.py writes them from the client data: Elemental
        /// Oath rank 2 (51470), Lava Flows rank 3 (51482), Elemental Mastery (16166) with its buff (64701) and its glyph (55452),
        /// Earthquake (61882) with the spells it casts (77478, 77505), the Elemental tree's first-talent spells (the mastery 77222,
        /// Elemental Fury 60188, Shamanism 62099), Precision (13843) and the three spells he casts (Lightning Bolt 403, Lava Burst
        /// 51505, Flame Shock 8050).
        std::vector<SpellPrint> const& TierThreeKitPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 51470: 49 fields, fnv e1358f5d
                { 51470, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 290 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.EffectSpellClassMask.Flags", 70368744177664 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 2099200 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 51482: 72 fields, fnv b70845c0
                { 51482, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 90 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.EffectSpellClassMask.Flags", 268435456 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 24 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 15 }, { "eff1.EffectSpellClassMask.Flags", 17592186044416 }, { "eff1.EffectSpellClassMask.Flags2", 4194304 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", 60 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 22 }, { "eff2.EffectSpellClassMask.Flags", 268435456 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 16166: 49 fields, fnv c11aae5e
                { 16166, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 52778975100931 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 17592186044419 }, { "eff1.EffectTriggerSpell", 64701 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 64701: 72 fields, fnv 604a9b35
                { 64701, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 65 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 24 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 79 }, { "eff1.EffectBasePoints", 15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 28 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 87 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 55452: 49 fields, fnv c0a99fe4
                { 55452, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 23 }, { "eff0.EffectSpellClassMask.Flags", 32 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 16384 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 61882: 49 fields, fnv 421f01b1
                { 61882, { { "eff0.present", 1 }, { "eff0.Effect", 27 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 674 }, { "eff0.EffectBonusCoefficient", 1039382086 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 151 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.EffectRadiusIndex_1", 14 }, { "eff0.EffectRealPointsPerLevel", 1036831949 }, { "eff0.ImplicitTarget_0", 87 }, { "eff0.ImplicitTarget_1", 28 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 226 }, { "eff1.EffectAuraPeriod", 1000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 77478: 49 fields, fnv 778732ca
                { 77478, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 36 }, { "eff0.EffectBonusCoefficient", 1038174126 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 14 }, { "eff0.EffectRealPointsPerLevel", 1036831949 }, { "eff0.ImplicitTarget_0", 87 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 1 }, { "eff1.Effect", 77 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_1", 14 }, { "eff1.ImplicitTarget_0", 87 }, { "eff1.ImplicitTarget_1", 16 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 77505: 26 fields, fnv 951f5690
                { 77505, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 77222: 49 fields, fnv ee333e33
                { 77222, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1073741824 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 18 }, { "eff0.EffectSpellClassMask.Flags2", 32768 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 200 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 60188: 49 fields, fnv 480072b3
                { 60188, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 15 }, { "eff0.EffectSpellClassMask.Flags", 1178679974560771 }, { "eff0.EffectSpellClassMask.Flags2", 2654208 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -3000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 11 }, { "eff1.EffectSpellClassMask.Flags", 2 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 62099: 72 fields, fnv 6ebbb652
                { 62099, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 24 }, { "eff0.EffectSpellClassMask.Flags", 17592186044419 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 27 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 24 }, { "eff1.EffectSpellClassMask.Flags2", 32768 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 107 }, { "eff2.EffectBasePoints", -500 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 10 }, { "eff2.EffectSpellClassMask.Flags", 17592186044419 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 13843: 49 fields, fnv c66a1548
                { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 403: 26 fields, fnv f4bb39fb
                { 403, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectBonusCoefficient", 1060554932 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.EffectRealPointsPerLevel", 1053609165 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 51505: 26 fields, fnv a7771e5a
                { 51505, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1011 }, { "eff0.EffectBonusCoefficient", 1059112092 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 279 }, { "eff0.EffectRealPointsPerLevel", 1084647014 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 8050: 49 fields, fnv 82ea7a2a
                { 8050, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 21 }, { "eff0.EffectBonusCoefficient", 1046160081 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1061997773 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 3 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectBasePoints", 7 }, { "eff1.EffectBonusCoefficient", 1036831949 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 86478: 26 fields, fnv d7de8265
                { 86478, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 318 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /// What a spell's damage rule is, from the client's data (see the talent kit 1746): its school, the coefficient points a talent
        /// adds, the added modifier percents, the damage-done percent, the effect and the kind of amount.
        struct Rule
        {
            SpellSchoolMask school;
            int32 coefficientPlus;
            int32 percentAdd;
            int32 donePercent;
            SpellEffectIndex effect;
            DamageEffectType type;
        };

        /// The two ends of the amount the client's rule gives a spell, computed from the client's numbers alone (no
        /// modifier he holds is read); a tick's scaled base is the nearest whole number (CW16), a hit's its integer
        /// part.
        struct ClientBand
        {
            bool known = false;
            int64 low = 0;
            int64 high = 0;
        };

        ClientBand ClientBandOf(Player& p, uint32 spell, Rule const& rule)
        {
            ClientBand band;
            SpellEntry const* info = sSpellStore.LookupEntry(spell);
            SpellScalingEntry const* scaling = info ? info->GetSpellScaling() : NULL;
            SpellEffectEntry const* effect = info ? info->GetSpellEffect(rule.effect) : NULL;
            if (!scaling || !effect || !scaling->IsScalableEffect(rule.effect))
            {
                return band;
            }
            uint32 const level = p.getLevel();
            uint32 const row = int32(scaling->Class) == -1 ? uint32(MAX_CLASSES - 1) : scaling->Class - 1;
            GtSpellScalingEntry const* gt = sGtSpellScalingStore.LookupEntry(row * GT_MAX_LEVEL + level - 1);
            if (!gt)
            {
                return band;
            }
            float const scale = ScaleAtLevel(gt->value, int32(scaling->CastTimeMin), int32(scaling->CastTimeMax), int32(scaling->CastTimeMaxLevel),
                                             scaling->NerfFactor, int32(scaling->NerfMaxLevel), int32(level));
            ScaledEnds const ends = rule.type == DOT ? ScaledAuraEndsOf(scaling->Coefficient[rule.effect], scaling->Variance[rule.effect], scale)
                                                     : ScaledEndsOf(scaling->Coefficient[rule.effect], scaling->Variance[rule.effect], scale);
            float coefficient = effect->EffectBonusCoefficient * 100.0f + float(rule.coefficientPlus);
            coefficient /= 100.0f;
            int32 const power = p.Combat().SpellBaseDamageBonusDone(rule.school);
            int32 const share = int32(float(power) * coefficient);
            float const done = (100.0f + float(rule.donePercent)) / 100.0f;
            float const added = (100.0f + float(rule.percentAdd)) / 100.0f;
            band.low = int64((float(ends.low + share) * done) * added);
            band.high = int64((float(ends.high + share) * done) * added);
            band.known = true;
            return band;
        }

        /// The value `base` becomes under the modifiers he holds of the operation `op` for `spell`.
        int64 ModOf(Player& p, uint32 spell, SpellModOp op, float base)
        {
            float value = base;
            if (SpellModMgr* mods = p.GetSpellMods())
            {
                mods->ApplySpellMod(spell, op, value);
            }
            return int64(std::lround(value));
        }

        /// What the engine's taken-damage path makes of 1000 of `spell`'s damage on him, the Camel the caster.
        int64 TakenProbe(Player& p, Unit& attacker, uint32 spell)
        {
            SpellEntry const* info = sSpellStore.LookupEntry(spell);
            return info ? int64(p.Combat().SpellDamageBonusTaken(&attacker, info, 1000, SPELL_DIRECT_DAMAGE)) : -1;
        }

        /// What the engine's crit rule makes of 10000 of `spell`'s damage: the damage plus its crit bonus.
        int64 CritProbe(Player& p, Unit& target, uint32 spell)
        {
            SpellEntry const* info = sSpellStore.LookupEntry(spell);
            return info ? int64(p.Combat().SpellCriticalDamageBonus(info, 10000, &target)) : -1;
        }

        /**
         * S1747 `shaman-elemental-tier3-kit`: the Elemental stage (a level 85 dwarf shaman at 3000 spell power with Acuity rank 1, which
         * makes Elemental his primary tree and teaches the mastery 77222, Thunderstorm, Elemental Fury 60188 and Shamanism 62099, the
         * crit aura at -100 and the Glyph of Elemental Mastery 55452 on him), a friend, a level 85 mage 20 yards from him in his group,
         * and a Camel 10 yards ahead; his mastery rating is 0 and the Mastery passive is not taught (the overload's chance is 0). The
         * tier-3 talents are put on by call with him as their caster (Player::LearnTalent asks five points a tier of the tree: sixteen
         * for the third tier and thirty for Earthquake's, which this stage does not spend, and a taught passive of a cast time lands a
         * second holder seconds later): Elemental Oath rank 2 (51470) and Lava Flows rank 3 (51482) as auras, Elemental Mastery
         * (16166) and Earthquake (61882) as spells learnt by call. Eleven steps, each acting at its start:
         *  0. the stage read, the engine's crit rule on 10000 of Lava Burst's damage (Fury alone: 20000);
         *  1. the friend's and his Fire spell crit read, Oath put on him;
         *  2. both crits read again; Lava Flows put on him; his crit made certain; Lava Burst;
         *  3. the crit made none; Flame Shock (the tick band read); 4. the ticks read, Lava Flows and Flame Shock taken off, Elemental
         *     Mastery cast (triggered, as 1691 casts it);
         *  5. Elemental Mastery's charge, buff and the damage it takes read; Lightning Bolt (instant: the charge goes into it);
         *  6. the charge read gone; Lightning Bolt again (under the buff's haste); 7. the second bolt read;
         *  8. Earthquake at the Camel's feet; 9. its cost read, Earthquake cast again, refused; 10. the end.
         *
         * Five keys (`elementalTier3Kit=<ok|off>,keys=<n>/5,off=<the keys that failed joined by +, or ->`; OK when all hold):
         *  oath: the friend's and his own Fire spell crit rise by 5.0 when Oath rank 2 (51470: 5, raid area aura) stands, the friend
         *    holding its aura;
         *  lavaFlows: Lava Burst on a certain crit is 2.12 times its band (Fury's 100 and Lava Flows' 24 add on the crit bonus: the
         *    crit bonus of half the damage becomes 2.24 times itself) and the engine's crit rule gives 21200 of 10000; Flame Shock's
         *    ticks lie in the band the client gives with +60 on the damage over time; the Lava Burst takes no Flame Shock to crit;
         *  mastery: Elemental Mastery (16166) leaves one charge and its buff (64701: haste 20, damage +15, and -20 taken with the
         *    glyph: the engine's taken-damage path makes 1000 of Fire and of Nature damage 800), the first bolt is instant and spends
         *    the charge, the second is cast in 2000 / 1.20 = 1667 ms, and both lie in the band with +15 (a Blow of the harness never
         *    reads the -20: DealDamageMods and CalculateDamageAbsorbAndResist leave aura 87 to UnitCombat::SpellDamageBonusTaken);
         *  earthquake: its cost is 60 percent of his base mana and its cooldown (10 s) refuses a second cast as NOT_READY (1661 is the
         *    record of its ten shakes);
         *  copies: the mastery 77222 stands with 2 on the chance of each point of mastery (the effect's coefficient) and 200 on
         *    its second effect (1686 is the record of the copies: not judged again).
         */
        class ShamanElementalTierThreeKit : public ElementalProofScenario
        {
        public:
            ShamanElementalTierThreeKit() : ElementalProofScenario("shaman-elemental-tier3-kit", 1747, "elementalTier3Kit") {}

        protected:
            std::vector<uint32> Glyphs() const override { return { kGlyphOfElementalMastery }; }

            std::vector<uint32> Spells() const override
            {
                return { kLightningBolt, kLavaBurstSpell, kFlameShock, kEarthquakeSpell, kElementalMastery };
            }

            /// The friend of his group, 20 yards from him.
            void AfterStage(Player& p) override
            {
                ElementalProofScenario::AfterStage(p);
                bool const staged = StageFriend(p, kFriendYards);
                m_rec.Note(std::string("the friend, a level ") + U(kFriendLevel) + " mage, " + (staged ? "spawned" : "was not spawned") + " in his group, " +
                           std::to_string(int(kFriendYards)) + " yards away");
            }

            /// The Mastery passive, which the end step teaches him (the copies key).
            std::vector<uint32> SpellsLearnedLater() const override { return { kMasteryPassiveSpell }; }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = PrintsFor({});
                prints.insert(prints.end(), TierThreeKitPrints().begin(), TierThreeKitPrints().end());
                return prints;
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (size_t k = 0; k < std::size(kStepMs); ++k)
                {
                    steps.push_back(Wait(kStepMs[k]));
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
                    if (k == kEndStep)
                    {
                        LeaveTheGroup(p);
                    }
                    return;
                }
                reads["ran"] = 1;
                if (k > kStageStep)
                {
                    // the mana the cast before took, read before it is made full again
                    reads["deficit"] = int64(p->GetMaxPower(POWER_MANA)) - int64(p->GetPower(POWER_MANA));
                    reads["tickRead"] = RegenTickOf(*p);
                }
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                camel->SetHealth(camel->GetMaxHealth());
                switch (k)
                {
                    case kStageStep:
                        ReadTheStage(*p, *camel, reads);
                        break;
                    case kOathStep:
                        reads["friendBefore"] = FireCrit(Friend());
                        reads["ownBefore"] = FireCrit(p);
                        PutAura(p, kOathRankTwo, p);
                        m_rec.Note("Oath rank 2 put on him with him as its caster: " + HolderOf(p, kOathRankTwo));
                        break;
                    case kBurstStep:
                        BurstAct(*p, *camel, k, reads);
                        break;
                    case kFlameStep:
                        FlameAct(*p, *camel, k, reads);
                        break;
                    case kCloseStep:
                        CloseAct(st, *p, *camel, reads);
                        break;
                    case kBoltOneStep:
                        BoltOneAct(*p, *camel, k, reads);
                        break;
                    case kBoltTwoStep:
                        BoltTwoAct(*p, *camel, k, reads);
                        break;
                    case kReadStep:
                        reads["buffAfter"] = Holds(p, kMasteryBuff);
                        reads["castSpeedAfter"] = int64(std::lround(p->GetFloatValue(UNIT_MOD_CAST_SPEED) * 1000000.0f));
                        break;
                    case kQuakeStep:
                        QuakeAct(*p, *camel, k, reads);
                        break;
                    case kRecastStep:
                        RecastAct(*p, *camel, k, reads);
                        break;
                    case kEndStep:
                        // nothing is cast after this act, so no copy can fire: the mastery staged as 1686 stages it
                        StageElementalMastery(*p, kMasteryRatingStaged);
                        reads["amount"] = AmountOf(p, kOverloadMastery, EFFECT_INDEX_0);
                        reads["points"] = int64(std::lround(p->GetFloatValue(PLAYER_MASTERY) * 100.0f));
                        m_rec.Note("the overload (" + U(kOverloadMastery) + ") and the Mastery passive (" + U(kMasteryPassiveSpell) + ") learned, " + U(uint32(kMasteryRatingStaged)) +
                                   " mastery rating added: his mastery " + std::to_string(reads["points"]) + " hundredths of a point, the overload's amount " + std::to_string(reads["amount"]));
                        break;
                    default:
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps) || Kept(st, kStageStep, "ok") != 1)
                {
                    return "BUG(staging: the steps did not all run, or his spell power, base mana, the friend, the glyph, the tree's spells or the crit aura were not staged as wanted)";
                }
                std::vector<std::pair<std::string, bool> > keys;
                std::string detail;
                keys.push_back(std::make_pair("oath", OathKey(st, detail)));
                keys.push_back(std::make_pair("lavaFlows", LavaFlowsKey(st, detail)));
                keys.push_back(std::make_pair("mastery", MasteryKey(st, detail)));
                keys.push_back(std::make_pair("earthquake", EarthquakeKey(st, detail)));
                keys.push_back(std::make_pair("copies", CopiesKey(st, detail)));
                return KitLine("elementalTier3Kit", keys, detail);
            }

        private:
            static constexpr uint32 kGlyphOfElementalMastery = 230;
            static constexpr uint32 kGlyphAura = 55452;
            static constexpr uint32 kOathRankTwo = 51470;
            static constexpr uint32 kLavaFlowsRankThree = 51482;
            static constexpr uint32 kElementalMastery = 16166;
            static constexpr uint32 kMasteryBuff = 64701;
            static constexpr uint32 kFury = 60188;
            static constexpr uint32 kShamanism = 62099;
            static constexpr uint32 kFlameShock = 8050;
            static constexpr uint32 kThunderstorm = 51490;
            static constexpr float kFriendYards = 20.0f;
            static constexpr uint32 kStageStep = 0;
            static constexpr uint32 kOathStep = 1;
            static constexpr uint32 kBurstStep = 2;
            static constexpr uint32 kFlameStep = 3;
            static constexpr uint32 kCloseStep = 4;
            static constexpr uint32 kBoltOneStep = 5;
            static constexpr uint32 kBoltTwoStep = 6;
            static constexpr uint32 kReadStep = 7;
            static constexpr uint32 kQuakeStep = 8;
            static constexpr uint32 kRecastStep = 9;
            static constexpr uint32 kEndStep = 10;
            static constexpr uint32 kSteps = 11;
            /// How long each step lasts: Lava Burst's 1500 ms and its flight; Flame Shock's two ticks (3000 ms apart from its cast) in its own
            /// step; Lightning Bolt's 2000 / 1.2 ms and its flight; Earthquake's 2500 / 1.2 ms.
            static constexpr uint32 kStepMs[kSteps] = { 1500, 2500, 3900, 7500, 1500, 3000, 4000, 1500, 3500, 1500, 1000 };

            /// The client's damage rules of what he casts (see Rule): Shamanism's 36 on the coefficient of Lightning Bolt and Lava Burst, Elemental
            /// Mastery's buff 15 on the done damage, Lava Flows' 60 on Flame Shock's damage over time.
            static constexpr Rule kBurstRule = { SPELL_SCHOOL_MASK_FIRE, 36, 0, 0, EFFECT_INDEX_0, SPELL_DIRECT_DAMAGE };
            static constexpr Rule kTickRule = { SPELL_SCHOOL_MASK_FIRE, 0, 60, 0, EFFECT_INDEX_1, DOT };
            static constexpr Rule kBoltRule = { SPELL_SCHOOL_MASK_NATURE, 36, 0, 15, EFFECT_INDEX_0, SPELL_DIRECT_DAMAGE };

            /// His or the friend's Fire spell crit in thousandths of a percent; -1 for no unit.
            static int64 FireCrit(Player const* unit)
            {
                return unit ? int64(std::lround(unit->GetFloatValue(PLAYER_SPELL_CRIT_PERCENTAGE1 + SPELL_SCHOOL_FIRE) * 1000.0f)) : -1;
            }

            /// Whether two band ends agree within the room a float truncation leaves: 3 points and a third of a percent.
            static bool Agree(int64 a, int64 b)
            {
                return a > 0 && b > 0 && std::llabs(a - b) <= 3 + a / 300;
            }

            /// What the stage holds and what the client's numbers read as through the engine.
            void ReadTheStage(Player& p, Creature& camel, std::map<std::string, int64>& reads)
            {
                reads["nature"] = int64(p.Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_NATURE));
                reads["fire"] = int64(p.Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_FIRE));
                reads["baseMana"] = int64(p.GetCreateMana());
                reads["crit"] = Holds(&p, kCritAura);
                reads["glyph"] = Holds(&p, kGlyphAura);
                reads["friend"] = Friend() ? 1 : 0;
                reads["tree"] = Holds(&p, kFury) + Holds(&p, kShamanism) + Holds(&p, kOverloadMastery) + (p.HasSpell(kThunderstorm) ? 1 : 0);
                reads["spells"] = (p.HasSpell(kElementalMastery) ? 1 : 0) + (p.HasSpell(kEarthquakeSpell) ? 1 : 0);
                reads["oathOff"] = Holds(&p, kOathRankTwo) ? 0 : 1;
                reads["ok"] = reads["nature"] >= kSpellPower * 9 / 10 && reads["fire"] >= kSpellPower * 9 / 10 && reads["baseMana"] > 0 && reads["crit"] == 1 && reads["glyph"] == 1 &&
                              reads["friend"] == 1 && reads["tree"] == 4 && reads["spells"] == 2 && reads["oathOff"] == 1 ? 1 : 0;
                reads["critProbeBefore"] = CritProbe(p, camel, kLavaBurstSpell);
                reads["critModBefore"] = ModOf(p, kLavaBurstSpell, SPELLMOD_CRIT_DAMAGE_BONUS, 100.0f);
                reads["fury0"] = AmountOf(&p, kFury, EFFECT_INDEX_0);
                reads["bonusBurst"] = ModOf(p, kLavaBurstSpell, SPELLMOD_SPELL_BONUS_DAMAGE, 100.0f);
                reads["overload1"] = AmountOf(&p, kOverloadMastery, EFFECT_INDEX_1);
                                m_rec.Note("his spell power nature " + std::to_string(reads["nature"]) + ", fire " + std::to_string(reads["fire"]) + "; base mana " + std::to_string(reads["baseMana"]) +
                           "; the glyph " + (reads["glyph"] ? "held" : "not held") + ", the friend " + (reads["friend"] ? "staged" : "not staged") + ", the tree's four spells " +
                           std::to_string(reads["tree"]) + ", Elemental Mastery and Earthquake known " + std::to_string(reads["spells"]) + "; the engine's crit rule gives " +
                           std::to_string(reads["critProbeBefore"]) + " of 10000 of Lava Burst, the crit bonus modifier reads " + std::to_string(reads["critModBefore"]) + " of 100");
            }

            /// Both crits read, Lava Flows put on him, his crit made certain, the probes of the crit rule, and Lava Burst cast.
            void BurstAct(Player& p, Creature& camel, uint32 k, std::map<std::string, int64>& reads)
            {
                reads["friendAfter"] = FireCrit(Friend());
                reads["ownAfter"] = FireCrit(&p);
                Player* mate = Friend();
                reads["friendAura"] = mate && mate->Auras().HasAura(kOathRankTwo) ? 1 : 0;
                reads["friendAmount"] = AmountOf(mate, kOathRankTwo, EFFECT_INDEX_0);
                m_rec.Note("his Fire spell crit is " + std::to_string(reads["ownAfter"]) + " thousandths of a percent after Oath, the friend's " + std::to_string(reads["friendAfter"]) +
                           " (the friend holds the aura: " + std::to_string(reads["friendAura"]) + ", amount " + std::to_string(reads["friendAmount"]) + ")");
                PutAura(&p, kLavaFlowsRankThree, &p);
                reads["flows1"] = AmountOf(&p, kLavaFlowsRankThree, EFFECT_INDEX_1);
                reads["flows2"] = AmountOf(&p, kLavaFlowsRankThree, EFFECT_INDEX_2);
                reads["critModAfter"] = ModOf(p, kLavaBurstSpell, SPELLMOD_CRIT_DAMAGE_BONUS, 100.0f);
                reads["dotMod"] = ModOf(p, kFlameShock, SPELLMOD_DOT, 1000.0f);
                reads["critProbeAfter"] = CritProbe(p, camel, kLavaBurstSpell);
                SetCrit(p, true);
                PutPrecision(p);
                p.Casting().RemoveSpellCooldown(kLavaBurstSpell, true);
                DamageBand const engine = DamageBandOf(p, camel, kLavaBurstSpell, EFFECT_INDEX_0, SPELL_DIRECT_DAMAGE);
                ClientBand const client = ClientBandOf(p, kLavaBurstSpell, kBurstRule);
                reads["lo"] = engine.known ? engine.low : 0;
                reads["hi"] = engine.known ? engine.high : 0;
                reads["clo"] = client.known ? client.low : 0;
                reads["chi"] = client.known ? client.high : 0;
                reads["cast"] = int64(CastAsHandler(&p, kLavaBurstSpell, &camel, uint8(k + 1)));
                m_rec.Note("Lava Flows rank 3 put on him (amounts " + std::to_string(reads["flows1"]) + "/" + std::to_string(reads["flows2"]) + "), the engine's crit rule gives " +
                           std::to_string(reads["critProbeAfter"]) + " of 10000; Lava Burst cast, certain crit: cast " + std::to_string(reads["cast"]) + ", the band " +
                           std::to_string(reads["lo"]) + " to " + std::to_string(reads["hi"]) + " by the engine, " + std::to_string(reads["clo"]) + " to " + std::to_string(reads["chi"]) +
                           " by the client's numbers (scaled base " + std::to_string(engine.points) + ", spread " + std::to_string(engine.spread) + ")");
            }

            /// His crit made none; Flame Shock on the Camel with the tick band read.
            void FlameAct(Player& p, Creature& camel, uint32 k, std::map<std::string, int64>& reads)
            {
                SetCrit(p, false);
                PutPrecision(p);
                p.Casting().RemoveSpellCooldown(kFlameShock, true);
                DamageBand const engine = DamageBandOf(p, camel, kFlameShock, EFFECT_INDEX_1, DOT);
                ClientBand const client = ClientBandOf(p, kFlameShock, kTickRule);
                reads["tlo"] = engine.known ? engine.low : 0;
                reads["thi"] = engine.known ? engine.high : 0;
                reads["tclo"] = client.known ? client.low : 0;
                reads["tchi"] = client.known ? client.high : 0;
                reads["cast"] = int64(CastAsHandler(&p, kFlameShock, &camel, uint8(k + 1)));
                m_rec.Note("Flame Shock cast: cast " + std::to_string(reads["cast"]) + "; the tick's band " + std::to_string(reads["tlo"]) + " to " + std::to_string(reads["thi"]) +
                           " by the engine, " + std::to_string(reads["tclo"]) + " to " + std::to_string(reads["tchi"]) + " by the client's numbers (scaled base " +
                           std::to_string(engine.points) + ")");
            }

            /// Lava Flows then Flame Shock taken off, and Elemental Mastery cast at himself, triggered.
            void CloseAct(St const& st, Player& p, Creature& camel, std::map<std::string, int64>& reads)
            {
                (void)st;
                p.Auras().RemoveAurasDueToSpell(kLavaFlowsRankThree);
                camel.Auras().RemoveAurasDueToSpell(kFlameShock);
                p.Casting().RemoveSpellCooldown(kElementalMastery, true);
                PutPrecision(p);
                p.CastSpell(&p, kElementalMastery, true);
                reads["emHeld"] = Holds(&p, kElementalMastery);
                m_rec.Note("Lava Flows and his Flame Shock taken off, Elemental Mastery cast at himself, triggered: held " + std::to_string(reads["emHeld"]));
            }

            /// Elemental Mastery's state read, the damage it takes probed, and the first Lightning Bolt cast (instant: it spends the charge).
            void BoltOneAct(Player& p, Creature& camel, uint32 k, std::map<std::string, int64>& reads)
            {
                reads["charges"] = ElementalChargesOf(&p, kElementalMastery);
                reads["buff"] = Holds(&p, kMasteryBuff);
                reads["buffHaste"] = AmountOf(&p, kMasteryBuff, EFFECT_INDEX_0);
                reads["buffDamage"] = AmountOf(&p, kMasteryBuff, EFFECT_INDEX_1);
                reads["buffTaken"] = AmountOf(&p, kMasteryBuff, EFFECT_INDEX_2);
                Aura const* taken = p.Auras().GetAura(kMasteryBuff, EFFECT_INDEX_2);
                reads["buffSchools"] = taken ? int64(taken->GetModifier()->m_miscvalue) : -1;
                reads["takenFire"] = TakenProbe(p, camel, kFlameShock);
                reads["takenNature"] = TakenProbe(p, camel, kLightningBolt);
                reads["castSpeed"] = int64(std::lround(p.GetFloatValue(UNIT_MOD_CAST_SPEED) * 1000000.0f));
                m_rec.Note("Elemental Mastery holds " + std::to_string(reads["charges"]) + " charge(s), its buff " + (reads["buff"] ? "stands" : "does not stand") + " (haste " +
                           std::to_string(reads["buffHaste"]) + ", damage " + std::to_string(reads["buffDamage"]) + ", taken " + std::to_string(reads["buffTaken"]) + " on schools " +
                           std::to_string(reads["buffSchools"]) + "); the engine's taken-damage path makes 1000 " + std::to_string(reads["takenFire"]) + " of Fire and " +
                           std::to_string(reads["takenNature"]) + " of Nature");
                BoltAct(p, camel, k, reads);
            }

            /// The first bolt's charge read gone, the second bolt cast.
            void BoltTwoAct(Player& p, Creature& camel, uint32 k, std::map<std::string, int64>& reads)
            {
                reads["charges"] = ElementalChargesOf(&p, kElementalMastery);
                reads["emHeld"] = Holds(&p, kElementalMastery);
                reads["buff"] = Holds(&p, kMasteryBuff);
                m_rec.Note("after the first bolt Elemental Mastery " + std::string(reads["emHeld"] ? "still holds" : "no longer holds") + " " + std::to_string(reads["charges"]) +
                           " charge(s), its buff " + (reads["buff"] ? "stands" : "does not stand"));
                BoltAct(p, camel, k, reads);
            }

            /// A Lightning Bolt cast as the cast handler makes it, its bands, cost and casting time kept; no crit.
            void BoltAct(Player& p, Creature& camel, uint32 k, std::map<std::string, int64>& reads)
            {
                PutPrecision(p);
                p.Casting().RemoveSpellCooldown(kLightningBolt, true);
                DamageBand const engine = DamageBandOf(p, camel, kLightningBolt, EFFECT_INDEX_0, SPELL_DIRECT_DAMAGE);
                ClientBand const client = ClientBandOf(p, kLightningBolt, kBoltRule);
                reads["lo"] = engine.known ? engine.low : 0;
                reads["hi"] = engine.known ? engine.high : 0;
                reads["clo"] = client.known ? client.low : 0;
                reads["chi"] = client.known ? client.high : 0;
                reads["castWant"] = CastTimeOf(p, kLightningBolt);
                reads["cast"] = int64(CastAsHandler(&p, kLightningBolt, &camel, uint8(k + 1)));
                m_rec.Note("Lightning Bolt cast as the handler makes it: cast " + std::to_string(reads["cast"]) + "; the band " + std::to_string(reads["lo"]) + " to " + std::to_string(reads["hi"]) +
                           " by the engine, " + std::to_string(reads["clo"]) + " to " + std::to_string(reads["chi"]) + " by the client's numbers; the casting time to come " +
                           std::to_string(reads["castWant"]));
            }

            /// His cast of `spellId` at the point (x, y, z) as the cast handler starts a ground cast: the spellbook check, then a spell whose
            /// targets hold the point alone, started. Answers whether the spell was started.
            bool CastAtPoint(Player& p, uint32 spellId, float x, float y, float z, uint8 castCount)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spellId);
                if (!info || !p.HasActiveSpell(spellId))
                {
                    m_rec.Note("his spellbook refuses " + U(spellId));
                    return false;
                }
                SpellCastTargets targets;
                targets.setDestination(x, y, z);
                Spell* spell = new Spell(&p, info, false, p.GetObjectGuid(), NULL);
                spell->m_cast_count = castCount;
                spell->m_glyphIndex = 0;
                spell->SpellStart(&targets, NULL);
                return true;
            }

            /// Earthquake at the Camel's feet, its cost read both ways first.
            void QuakeAct(Player& p, Creature& camel, uint32 k, std::map<std::string, int64>& reads)
            {
                p.Casting().RemoveSpellCooldown(kEarthquakeSpell, true);
                reads["costEngine"] = CostEngineOf(p, kEarthquakeSpell);
                reads["costRule"] = CostRuleOf(p, kEarthquakeSpell);
                reads["tickCast"] = RegenTickOf(p);
                Geometry::Placement const feet = camel.Where();
                reads["cast"] = CastAtPoint(p, kEarthquakeSpell, feet.X(), feet.Y(), feet.Z(), uint8(k + 1)) ? int64(kEarthquakeSpell) : 0;
                m_rec.Note("Earthquake cast at the Camel's feet: " + std::to_string(reads["cast"]) + "; the cost " + std::to_string(reads["costEngine"]) + " (the client's rule " +
                           std::to_string(reads["costRule"]) + ")");
            }

            /// Earthquake's cooldown read, then cast again with nothing taken off him.
            void RecastAct(Player& p, Creature& camel, uint32 k, std::map<std::string, int64>& reads)
            {
                reads["cooling"] = p.HasSpellCooldown(kEarthquakeSpell) ? 1 : 0;
                Geometry::Placement const feet = camel.Where();
                reads["cast"] = CastAtPoint(p, kEarthquakeSpell, feet.X(), feet.Y(), feet.Z(), uint8(k + 1)) ? int64(kEarthquakeSpell) : 0;
                m_rec.Note("his cooldown of Earthquake " + std::string(reads["cooling"] ? "runs" : "does not run") + "; cast again: " + std::to_string(reads["cast"]));
            }

            /// One periodic tick of his, as the log reader gives it.
            struct TickLog
            {
                uint32 amount = 0;
                bool crit = false;
            };

            /// The ticks of `spell` he dealt in step k's windows, in order, with their crit flags.
            std::vector<TickLog> TickLogsOf(uint32 k, uint32 spell) const
            {
                std::vector<TickLog> ticks;
                std::string const head = "tick self.tick." + U(spell) + "=";
                std::vector<std::string> const windows = StepWindows(k);
                for (size_t w = 0; w < windows.size(); ++w)
                {
                    std::vector<Recorder::Seen const*> logs = m_rec.SeenIn(windows[w], SMSG_PERIODICAURALOG);
                    for (size_t i = 0; i < logs.size(); ++i)
                    {
                        if (logs[i]->payload.empty())
                        {
                            continue;
                        }
                        std::vector<std::string> const fields = Trace::CombatLogFields(SMSG_PERIODICAURALOG, &logs[i]->payload[0], logs[i]->payload.size(), m_rec.Roles());
                        for (size_t f = 0; f < fields.size(); ++f)
                        {
                            unsigned amount = 0, crit = 0;
                            if (fields[f].compare(0, head.size(), head) == 0 && sscanf(fields[f].c_str() + head.size(), "%u/%u", &amount, &crit) == 2)
                            {
                                TickLog tick;
                                tick.amount = amount;
                                tick.crit = crit != 0;
                                ticks.push_back(tick);
                            }
                        }
                    }
                }
                return ticks;
            }

            /// The total (damage, absorbed and resisted) of one log.
            static int64 TotalOf(HitLog const& hit)
            {
                return int64(hit.damage) + int64(hit.absorbed) + int64(hit.resisted);
            }

            /// A cast's own hit: the first log of `spell` in step k's windows, a crit when `crit`, its total in the band the client's numbers give
            /// (`mille` thousandths of it for a crit) and in the engine's, the two bands agreeing at both ends.
            bool BandHolds(St const& st, uint32 k, uint32 spell, bool crit, int64 mille, char const* name, std::string& detail) const
            {
                std::vector<HitLog> const logs = HitLogsOf(k, spell);
                int64 const lo = Kept(st, k, "lo");
                int64 const hi = Kept(st, k, "hi");
                int64 const clo = Kept(st, k, "clo");
                int64 const chi = Kept(st, k, "chi");
                int64 const factor = crit ? mille : 1000;
                int64 const amount = logs.empty() ? -1 : TotalOf(logs[0]);
                bool const agree = Agree(lo, clo) && Agree(hi, chi);
                bool const inBand = !logs.empty() && logs[0].crit == crit && WithinBand(amount, clo * factor / 1000, chi * factor / 1000) && WithinBand(amount, lo * factor / 1000, hi * factor / 1000);
                detail += std::string(detail.empty() ? "" : "; ") + name + ": " + U(uint32(logs.size())) + " log(s), the first " + std::to_string(amount) + (crit ? " (wanted a crit)" : "") +
                          " against the client's " + std::to_string(clo * factor / 1000) + " to " + std::to_string(chi * factor / 1000) + " and the engine's " + std::to_string(lo * factor / 1000) +
                          " to " + std::to_string(hi * factor / 1000) + (agree ? "" : " (the two bands differ)");
                return agree && inBand;
            }

            /// The cast of step k went as told: the start and the go of the spell with its casting time (`want`; an instant spell has none to
            /// tell), and no refusal.
            bool PathHolds(uint32 k, uint32 spell, int64 want, std::string& detail) const
            {
                CastPath const path = CastPathOf(k);
                bool const timeOk = want == 0 ? path.go == spell : (path.start == spell && path.go == spell && std::llabs(int64(path.castTime) - want) <= 1);
                bool const refused = CastFailedResult(k, spell) != -1;
                detail += ", told " + std::to_string(path.castTime) + " ms (wanted " + std::to_string(want) + ")" + (refused ? ", refused" : "");
                return timeOk && !refused;
            }

            bool OathKey(St const& st, std::string& detail) const
            {
                int64 const friendDelta = Kept(st, kBurstStep, "friendAfter") - Kept(st, kOathStep, "friendBefore");
                int64 const ownDelta = Kept(st, kBurstStep, "ownAfter") - Kept(st, kOathStep, "ownBefore");
                bool const ok = Kept(st, kOathStep, "friendBefore") >= 0 && std::llabs(friendDelta - 5000) <= 50 && std::llabs(ownDelta - 5000) <= 50 &&
                                Kept(st, kBurstStep, "friendAura") == 1 && Kept(st, kBurstStep, "friendAmount") == 5;
                detail += std::string(detail.empty() ? "" : "; ") + "oath: the friend's Fire spell crit rose by " + std::to_string(friendDelta) + " thousandths of a percent and his own by " + std::to_string(ownDelta) +
                          " (wanted 5000), the friend's aura " + (Kept(st, kBurstStep, "friendAura") ? "held" : "not held") + " with amount " + std::to_string(Kept(st, kBurstStep, "friendAmount"));
                return ok;
            }

            bool LavaFlowsKey(St const& st, std::string& detail) const
            {
                bool const rule = std::llabs(Kept(st, kStageStep, "critProbeBefore") - 20000) <= 1 && Kept(st, kStageStep, "critModBefore") == 200 &&
                                  std::llabs(Kept(st, kBurstStep, "critProbeAfter") - 21200) <= 1 && Kept(st, kBurstStep, "critModAfter") == 224 &&
                                  Kept(st, kBurstStep, "flows1") == 24 && Kept(st, kBurstStep, "flows2") == 60 && Kept(st, kBurstStep, "dotMod") == 1600;
                bool const burst = BandHolds(st, kBurstStep, kLavaBurstSpell, true, 2120, "lavaFlows: Lava Burst", detail);
                std::vector<TickLog> const ticks = TickLogsOf(kFlameStep, kFlameShock);
                int64 const tlo = Kept(st, kFlameStep, "tlo");
                int64 const thi = Kept(st, kFlameStep, "thi");
                int64 const tclo = Kept(st, kFlameStep, "tclo");
                int64 const tchi = Kept(st, kFlameStep, "tchi");
                bool tickBand = ticks.size() >= 2 && Agree(tlo, tclo) && Agree(thi, tchi);
                std::string amounts;
                for (size_t i = 0; i < ticks.size(); ++i)
                {
                    tickBand = tickBand && !ticks[i].crit && WithinBand(int64(ticks[i].amount), tclo, tchi) && WithinBand(int64(ticks[i].amount), tlo, thi);
                    amounts += std::string(amounts.empty() ? "" : "+") + U(ticks[i].amount);
                }
                detail += "; lavaFlows: the engine's crit rule gives " + std::to_string(Kept(st, kStageStep, "critProbeBefore")) + " of 10000 with Fury alone and " +
                          std::to_string(Kept(st, kBurstStep, "critProbeAfter")) + " with Lava Flows (wanted 20000 and 21200), the crit bonus modifier reads " +
                          std::to_string(Kept(st, kStageStep, "critModBefore")) + " then " + std::to_string(Kept(st, kBurstStep, "critModAfter")) + " of 100, the amounts " +
                          std::to_string(Kept(st, kBurstStep, "flows1")) + "/" + std::to_string(Kept(st, kBurstStep, "flows2")) + ", the damage-over-time modifier " +
                          std::to_string(Kept(st, kBurstStep, "dotMod")) + " of 1000; Flame Shock's " + U(uint32(ticks.size())) + " tick(s) (" + (amounts.empty() ? std::string("none") : amounts) +
                          ") against the client's " + std::to_string(tclo) + " to " + std::to_string(tchi) + " and the engine's " + std::to_string(tlo) + " to " + std::to_string(thi);
                return rule && burst && tickBand;
            }

            bool MasteryKey(St const& st, std::string& detail) const
            {
                bool const staged = Kept(st, kCloseStep, "emHeld") == 1 && Kept(st, kBoltOneStep, "charges") == 1 && Kept(st, kBoltOneStep, "buff") == 1;
                bool const buff = Kept(st, kBoltOneStep, "buffHaste") == 20 && Kept(st, kBoltOneStep, "buffDamage") == 15 && Kept(st, kBoltOneStep, "buffTaken") == -20 &&
                                  Kept(st, kBoltOneStep, "buffSchools") == 127;
                bool const taken = std::llabs(Kept(st, kBoltOneStep, "takenFire") - 800) <= 1 && std::llabs(Kept(st, kBoltOneStep, "takenNature") - 800) <= 1;
                std::string firstText;
                bool const firstPath = PathHolds(kBoltOneStep, kLightningBolt, 0, firstText);
                bool const first = BandHolds(st, kBoltOneStep, kLightningBolt, false, 1000, "mastery: the first bolt", detail);
                bool const spent = Kept(st, kBoltTwoStep, "charges") == 0 && Kept(st, kBoltTwoStep, "emHeld") == 0 && Kept(st, kBoltTwoStep, "buff") == 1;
                std::string secondText;
                bool const secondPath = PathHolds(kBoltTwoStep, kLightningBolt, 1667, secondText);
                bool const second = BandHolds(st, kBoltTwoStep, kLightningBolt, false, 1000, "mastery: the second bolt", detail);
                bool const standing = Kept(st, kReadStep, "buffAfter") == 1;
                detail += "; mastery: the charge " + std::to_string(Kept(st, kBoltOneStep, "charges")) + " then " + std::to_string(Kept(st, kBoltTwoStep, "charges")) + ", the buff's amounts " +
                          std::to_string(Kept(st, kBoltOneStep, "buffHaste")) + "/" + std::to_string(Kept(st, kBoltOneStep, "buffDamage")) + "/" + std::to_string(Kept(st, kBoltOneStep, "buffTaken")) +
                          " on schools " + std::to_string(Kept(st, kBoltOneStep, "buffSchools")) + ", 1000 taken is " + std::to_string(Kept(st, kBoltOneStep, "takenFire")) + " Fire and " +
                          std::to_string(Kept(st, kBoltOneStep, "takenNature")) + " Nature (wanted 800), the first bolt" + firstText + ", the second" + secondText;
                return staged && buff && taken && firstPath && first && spent && secondPath && second && standing;
            }

            bool EarthquakeKey(St const& st, std::string& detail) const
            {
                int64 const engine = Kept(st, kQuakeStep, "costEngine");
                int64 const rule = Kept(st, kQuakeStep, "costRule");
                int64 const fall = Kept(st, kRecastStep, "deficit");
                int64 const tick = std::max(Kept(st, kQuakeStep, "tickCast"), Kept(st, kRecastStep, "tickRead"));
                bool const cost = engine > 0 && rule > 0 && std::llabs(engine - rule) <= 1 && fall >= engine - 3 * tick - 2 && fall <= engine + 2;
                CastPath const path = CastPathOf(kQuakeStep);
                bool const cast = Kept(st, kQuakeStep, "cast") == int64(kEarthquakeSpell) && path.go == kEarthquakeSpell && CastFailedResult(kQuakeStep, kEarthquakeSpell) == -1;
                int32 const refusal = CastFailedResult(kRecastStep, kEarthquakeSpell);
                bool const refused = Kept(st, kRecastStep, "cooling") == 1 && refusal == int32(SPELL_FAILED_NOT_READY);
                detail += std::string(detail.empty() ? "" : "; ") + "earthquake: cost " + std::to_string(engine) + " (60 percent of his base mana is " + std::to_string(rule) + "), the mana the cast took " +
                          std::to_string(fall) + ", cast " + (cast ? "went" : "did not go") + ", the second cast " + CastResultName(refusal) + " with his cooldown " +
                          (Kept(st, kRecastStep, "cooling") ? "running" : "not running");
                return cost && cast && refused;
            }

            bool CopiesKey(St const& st, std::string& detail) const
            {
                // 1686's record: the overload's amount is 2 for each point of his mastery (104 at 52 points)
                int64 const amount = Kept(st, kEndStep, "amount");
                int64 const points = Kept(st, kEndStep, "points");
                bool const ok = points > 0 && Kept(st, kStageStep, "overload1") == 200 && std::llabs(amount * 100 - 2 * points) <= 100;
                detail += "; copies: the overload mastery's amount is " + std::to_string(amount) + " at " + std::to_string(points) + " hundredths of a point of mastery (wanted 2 a point), its second effect " +
                          std::to_string(Kept(st, kStageStep, "overload1"));
                return ok;
            }
        };
    }

    void RegisterShamanElementalTier3KitScenarios(Runner& r)
    {
        r.Register(new ShamanElementalTierThreeKit());
    }
}
