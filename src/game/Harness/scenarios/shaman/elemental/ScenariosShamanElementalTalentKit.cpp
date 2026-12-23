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

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <iterator>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanElementalTalentKit.cpp
 * @brief The Elemental talent kit (1746): the first three tiers of the Elemental tree as he holds them with sixteen points in
 * it, each judged against the client's numbers by the logs of his casts, the modifiers he holds and the engine's own reckoning.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of what the talent kit casts, holds and triggers, as prints.py writes them from the client data: the
        /// seven staged talent spells (Convection rank 2 16109, Concussion rank 3 16106, Call of Flame rank 2 16160, Elemental
        /// Warding rank 3 28998, Elemental Precision rank 3 30674, Elemental Reach rank 2 29000, Elemental Focus 16164 with the
        /// Clearcasting it triggers, 16246), Acuity rank 3 (17487, learned by call), the Elemental tree's first-talent spells
        /// (the mastery 77222, Thunderstorm 51490, Elemental Fury 60188, Shamanism 62099), Precision (13843), the six spells he
        /// casts (Lightning Bolt 403, Chain Lightning 421, Lava Burst 51505, Flame Shock 8050, Earth Shock 8042, Searing Totem
        /// 3599) and the bolt of the totem (3606).
        std::vector<SpellPrint> const& TalentKitPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 16109: 26 fields, fnv becdd82e
                { 16109, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 52779109318659 }, { "eff0.EffectSpellClassMask.Flags2", 524288 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 16106: 49 fields, fnv 5c4488c4
                { 16106, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 52778975100931 }, { "eff0.EffectSpellClassMask.Flags2", 32768 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 22 }, { "eff1.EffectSpellClassMask.Flags", 268435456 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 16160: 72 fields, fnv 3fac7173
                { 16160, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 1125900980584448 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 17592186044416 }, { "eff1.EffectSpellClassMask.Flags2", 4194304 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 4 }, { "eff2.EffectBasePoints", 6 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 28998: 26 fields, fnv ce53f463
                { 28998, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 30674: 49 fields, fnv 7f128cb9
                { 30674, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 28 }, { "eff0.EffectSpellClassMask.Flags", 3 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 220 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 128 }, { "eff1.EffectMiscValue_1", 4 }, { "eff1.EffectSpellClassMask.Flags", 576 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 29000: 72 fields, fnv 6bbb5ad2
                { 29000, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.EffectSpellClassMask.Flags", 17592320262147 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 6 }, { "eff1.EffectSpellClassMask.Flags", 35184372088832 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 107 }, { "eff2.EffectBasePoints", 15 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 5 }, { "eff2.EffectSpellClassMask.Flags", 3490709504 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 16164: 26 fields, fnv 51cf3a5a
                { 16164, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 16246 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 16246: 72 fields, fnv 26f18ed3
                { 16246, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 21992783741379 }, { "eff0.EffectSpellClassMask.Flags2", 1639440 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 79 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 28 }, { "eff1.EffectSpellClassMask.Flags", 26459415511043 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags2", 524288 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 17487: 26 fields, fnv 9e764c0f
                { 17487, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 290 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 77222: 49 fields, fnv ee333e33
                { 77222, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1073741824 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 18 }, { "eff0.EffectSpellClassMask.Flags2", 32768 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 200 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 51490: 72 fields, fnv d19018f1
                { 51490, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 550 }, { "eff0.EffectBonusCoefficient", 1058155790 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 79 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.EffectRealPointsPerLevel", 1077936128 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 137 }, { "eff1.EffectBasePoints", 8 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 98 }, { "eff2.EffectBasePoints", 60 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 300 }, { "eff2.EffectRadiusIndex_0", 13 }, { "eff2.ImplicitTarget_0", 22 }, { "eff2.ImplicitTarget_1", 15 }, { "eff2.EffectIndex", 2 } } },
                // 60188: 49 fields, fnv 480072b3
                { 60188, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 15 }, { "eff0.EffectSpellClassMask.Flags", 1178679974560771 }, { "eff0.EffectSpellClassMask.Flags2", 2654208 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -3000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 11 }, { "eff1.EffectSpellClassMask.Flags", 2 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 62099: 72 fields, fnv 6ebbb652
                { 62099, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 24 }, { "eff0.EffectSpellClassMask.Flags", 17592186044419 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 27 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 24 }, { "eff1.EffectSpellClassMask.Flags2", 32768 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 107 }, { "eff2.EffectBasePoints", -500 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 10 }, { "eff2.EffectSpellClassMask.Flags", 17592186044419 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 13843: 49 fields, fnv c66a1548
                { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 403: 26 fields, fnv f4bb39fb
                { 403, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectBonusCoefficient", 1060554932 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.EffectRealPointsPerLevel", 1053609165 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 421: 26 fields, fnv 03f68b44
                { 421, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 190 }, { "eff0.EffectBonusCoefficient", 1058155790 }, { "eff0.EffectChainAmplitude", 1060320051 }, { "eff0.EffectChainTargets", 3 }, { "eff0.EffectDieSides", 27 }, { "eff0.EffectRealPointsPerLevel", 1072902963 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 51505: 26 fields, fnv a7771e5a
                { 51505, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1011 }, { "eff0.EffectBonusCoefficient", 1059112092 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 279 }, { "eff0.EffectRealPointsPerLevel", 1084647014 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 8050: 49 fields, fnv 82ea7a2a
                { 8050, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 21 }, { "eff0.EffectBonusCoefficient", 1046160081 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1061997773 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 3 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectBasePoints", 7 }, { "eff1.EffectBonusCoefficient", 1036831949 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 8042: 49 fields, fnv f993f465
                { 8042, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 342 }, { "eff0.EffectBasePoints", -20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 8 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 16 }, { "eff1.EffectBonusCoefficient", 1053139403 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 3 }, { "eff1.EffectRealPointsPerLevel", 1056964608 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 3599: 26 fields, fnv 16f6ada6
                { 3599, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2523 }, { "eff0.EffectMiscValue_1", 63 }, { "eff0.ImplicitTarget_0", 44 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 3606: 26 fields, fnv 12de2463
                { 3606, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectBonusCoefficient", 1043005964 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 100955: 26 fields, fnv 87e23d1d
                { 100955, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /// What a spell's damage rule is, from the client's data: its school, the coefficient points a talent adds on the spell
        /// power term (Shamanism, a flat add on the coefficient as a percent), the percents the ADD_PCT modifiers of the damage
        /// operation add together (Concussion, Call of Flame), the percent of the damage-done aura Elemental Precision holds, the
        /// effect and the kind of amount.
        struct Rule
        {
            SpellSchoolMask school;
            int32 coefficientPlus;
            int32 percentAdd;
            int32 donePercent;
            SpellEffectIndex effect;
            DamageEffectType type;
        };

        /// The two ends of the amount the client's rule gives a spell: the scaled effect (the table value at his
        /// level, the integer of the coefficient times it, or its nearest whole number for a tick of an aura (CW16),
        /// the integer spread), his spell power of the school times the effect's coefficient plus the talent's
        /// points, the damage-done percent, then the added modifier percents, truncated. Nothing here reads a
        /// modifier he holds: every number is the client's, so that a talent that is not applied makes the engine's
        /// band and this one differ.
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

        /// What the engine's done-damage path makes of 100000 more of a spell's damage than of none: 100000 times the done
        /// percent of its school (the spell power term cancels in the difference), through no modifier of a shaman spell when
        /// the spell is another class's.
        int64 DonePercentProbe(Player& p, Unit& target, uint32 spell)
        {
            SpellEntry const* info = sSpellStore.LookupEntry(spell);
            if (!info)
            {
                return -1;
            }
            int64 const big = int64(p.Combat().SpellDamageBonusDone(&target, info, 100000, SPELL_DIRECT_DAMAGE));
            int64 const none = int64(p.Combat().SpellDamageBonusDone(&target, info, 0, SPELL_DIRECT_DAMAGE));
            return big - none;
        }

        /// What the engine's taken-damage path makes of 1000 of `spell`'s damage on him, the Camel the caster.
        int64 TakenProbe(Player& p, Unit& attacker, uint32 spell)
        {
            SpellEntry const* info = sSpellStore.LookupEntry(spell);
            return info ? int64(p.Combat().SpellDamageBonusTaken(&attacker, info, 1000, SPELL_DIRECT_DAMAGE)) : -1;
        }

        /**
         * S1746 `shaman-elemental-talent-kit`: the Elemental stage (a level 85 dwarf shaman at 3000 spell power, the crit aura at
         * -100) with seven talents taught in the order the client's tiers allow: Convection rank 2 (564, first, so the tree is
         * his primary one: it teaches the mastery 77222 and Thunderstorm, Elemental Fury and Shamanism), Concussion rank 3 (563),
         * Call of Flame rank 2 (561), Elemental Warding rank 3 (1640), Elemental Precision rank 3 (1685), Elemental Reach rank 2
         * (1641) and Elemental Focus (574); sixteen points. Acuity (11218) is not staged: the acuity key learns its rank 3 by call.
         * The Camel stands 38 yards ahead (Elemental Reach: Lightning Bolt, Chain Lightning and Lava Burst 30 + 10, the shocks
         * 25 + 15), Precision (13843) is put on him so that no spell of his misses it, and his mastery rating is 0 (the Mastery
         * passive is not taught: the overload's chance is 0). Fifteen steps, each acting at its start; a cast is made as the cast
         * handler makes it, with Clearcasting taken off him and his mana full, and is read by its logs, the modifiers he holds and
         * the next act's fall of mana:
         *  0. the stage read: spell power, base mana, the talents held, the modifiers (the client's numbers on the spells), the
         *     engine's probes of the done percent and of the damage taken (Elemental Warding);
         *  1. Acuity: his Nature spell crit with the crit aura off, then Acuity rank 3 learned (LearnTalent) and the crit again;
         *  2. Lightning Bolt; 3. Chain Lightning; 4. Chain Lightning again at once (no cooldown taken off him);
         *  5. Flame Shock, no crit; 6. his crit made certain before its ticks (2 s on);
         *  7. the ticks read, Clearcasting read (none), the crit made none again; Lava Burst on the Flame Shocked Camel;
         *  8. Earth Shock; 9. the Camel moved 4 yards from him, Thunderstorm (his mana half); 10. the Camel put back at 38 yards,
         *     Thunderstorm read (the Camel knocked back, the mana it gave);
         *  11. his crit made certain: Lightning Bolt (a certain crit); 12. Clearcasting read, the crit made none again;
         *  13. the Camel moved 25 yards from him, Searing Totem dropped and the Camel struck (the totem bolts once he is in combat);
         *  14. the bolts read, the totem ended.
         *
         * Eleven keys (`elementalTalentKit=<ok|off>,keys=<n>/11,off=<the keys that failed joined by +, or ->`; OK when all hold):
         *  acuity: the Nature spell crit field rises by 3.0 when rank 3 (17487, aura 290, +3) is learned;
         *  convection: Lightning Bolt's cost is 6 percent of his base mana times 0.90 (16109: -10 on the cost operation), the
         *    engine's cost within a point of the rule and the mana the cast took the same;
         *  concussion: the damage operation reads 1060 of 1000 on Lightning Bolt and Earth Shock and the damage-over-time one on
         *    Flame Shock (16106: +6, +6), and the bolt's and the shock's logs lie in the client's band with it;
         *  precision: the aura holds +3 on schools 28 (16106's neighbour 30674: Fire, Frost, Nature) and 100 percent of Spirit as
         *    hit; the engine adds 3 percent to the damage of a spell of each of the three schools;
         *  shamanism: the coefficient reads 136 of 100 (+36) on Lightning Bolt and 127 on its overload copy (+27), the casting time
         *    reads 2000, 1500 and 1500 ms on Lightning Bolt, Chain Lightning and Lava Burst (62099: -500) and the cast packets tell
         *    those times;
         *  callOfFlame: the damage operation reads 1160 on Lava Burst (Concussion's 6 and 10) and 1200 on Searing Bolt (20); the
         *    Lava Burst on a Flame Shocked Camel crits (twice its band: Elemental Fury) and the bolts of the totem lie in the band;
         *  warding: 28998 holds -12 on schools 126 and the engine's taken-damage path takes 12 percent off Fire, Frost and Nature
         *    damage (1000 becomes 880; a Blow of the harness never reads it: DealDamageMods and CalculateDamageAbsorbAndResist
         *    leave aura 87 to UnitCombat::SpellDamageBonusTaken);
         *  reach: Lightning Bolt, Chain Lightning, Lava Burst, Flame Shock and Earth Shock land at 38 yards (29000: +10 and +15
         *    on their ranges, Searing Bolt's 20 to 35), none refused;
         *  focus: Flame Shock's ticks crit once the crit is certain and Clearcasting stays absent; the Lightning Bolt crit then
         *    gives 16246 at 2 charges (1681 is the record of the spend);
         *  thunderstorm: its hit lies in the band (550 + die 79 scaled, 0.571 of his Nature power), he gains 8 percent of his mana
         *    and the Camel is knocked back;
         *  fury: a Lightning Bolt crit is twice its band and the engine's crit rule gives 20000 of 10000 (60188: +100 on the crit
         *    bonus), and Chain Lightning cast twice at once is not refused (60188: -3000 on its category cooldown of 3000).
         */
        class ShamanElementalTalentKit : public ElementalProofScenario
        {
        public:
            ShamanElementalTalentKit() : ElementalProofScenario("shaman-elemental-talent-kit", 1746, "elementalTalentKit") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return { { kConvection, 1 }, { kConcussion, 2 }, { kCallOfFlame, 1 }, { kWarding, 2 }, { kPrecisionTalent, 2 }, { kReach, 1 }, { kFocus, 0 } };
            }

            std::vector<uint32> Spells() const override
            {
                return { kLightningBolt, kChainLightning, kLavaBurstSpell, kFlameShock, kEarthShock, kSearingTotemSpell };
            }

            /// Acuity rank 3, which the acuity step teaches him.
            std::vector<uint32> SpellsLearnedLater() const override { return { kAcuityRankThree }; }

            float TargetDistance() const override { return kCamelYards; }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = PrintsFor({});
                prints.insert(prints.end(), TalentKitPrints().begin(), TalentKitPrints().end());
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
                    return;
                }
                reads["ran"] = 1;
                if (k > kStageStep)
                {
                    // the mana the cast before took, read before it is made full again
                    reads["deficit"] = int64(p->GetMaxPower(POWER_MANA)) - int64(p->GetPower(POWER_MANA));
                    reads["tickRead"] = RegenTickOf(*p);
                    reads["combatRead"] = p->IsInCombat() ? 1 : 0;
                }
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                camel->SetHealth(camel->GetMaxHealth());
                switch (k)
                {
                    case kStageStep:
                        ReadTheStage(*p, *camel, reads);
                        break;
                    case kAcuityStep:
                        AcuityAct(*p, reads);
                        break;
                    case kBoltStep:
                        CastAct(*p, *camel, k, kLightningBolt, kBoltRule, true, reads);
                        break;
                    case kChainStep:
                        CastAct(*p, *camel, k, kChainLightning, kBoltRule, true, reads);
                        break;
                    case kChainAgainStep:
                        reads["cooling"] = p->HasSpellCooldown(kChainLightning) ? 1 : 0;
                        CastAct(*p, *camel, k, kChainLightning, kBoltRule, false, reads);
                        break;
                    case kFlameStep:
                        ClearShocks(*p);
                        CastAct(*p, *camel, k, kFlameShock, kFlameRule, false, reads);
                        {
                            ClientBand const tick = ClientBandOf(*p, kFlameShock, kTickRule);
                            DamageBand const engine = DamageBandOf(*p, *camel, kFlameShock, EFFECT_INDEX_1, DOT);
                            reads["tlo"] = engine.known ? engine.low : 0;
                            reads["thi"] = engine.known ? engine.high : 0;
                            reads["tclo"] = tick.known ? tick.low : 0;
                            reads["tchi"] = tick.known ? tick.high : 0;
                            m_rec.Note("the tick's band " + std::to_string(reads["tlo"]) + " to " + std::to_string(reads["thi"]) + " by the engine, " +
                                       std::to_string(reads["tclo"]) + " to " + std::to_string(reads["tchi"]) + " by the client's numbers");
                        }
                        break;
                    case kTickStep:
                        SetCrit(*p, true);
                        m_rec.Note("his crit made certain before Flame Shock's first tick");
                        break;
                    case kBurstStep:
                        reads["clearcastingAfterTicks"] = ElementalChargesOf(p, kClearcastingAura);
                        SetCrit(*p, false);
                        reads["flameHeld"] = camel->Auras().GetSpellAuraHolder(kFlameShock, p->GetObjectGuid()) ? 1 : 0;
                        CastAct(*p, *camel, k, kLavaBurstSpell, kBurstRule, true, reads);
                        break;
                    case kEarthStep:
                        // his Flame Shock off the Camel: no tick lands under the certain crit of the bolt at step 11
                        camel->Auras().RemoveAurasDueToSpell(kFlameShock);
                        ClearShocks(*p);
                        CastAct(*p, *camel, k, kEarthShock, kEarthRule, false, reads);
                        break;
                    case kStormStep:
                        StormAct(*p, *camel, k, reads);
                        break;
                    case kBackStep:
                        StormRead(st, *p, *camel, reads);
                        break;
                    case kFuryStep:
                        SetCrit(*p, true);
                        reads["critProbe"] = CritProbe(*p, *camel);
                        CastAct(*p, *camel, k, kLightningBolt, kBoltRule, true, reads);
                        break;
                    case kGainStep:
                        reads["charges"] = ElementalChargesOf(p, kClearcastingAura);
                        SetCrit(*p, false);
                        m_rec.Note("Clearcasting holds " + std::to_string(reads["charges"]) + " charges after the certain crit");
                        break;
                    case kSearStep:
                        SearingAct(*p, *camel, reads);
                        break;
                    default:
                        EndTotems(p);
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps) || Kept(st, kStageStep, "ok") != 1)
                {
                    return "BUG(staging: the steps did not all run, or his spell power, base mana, the seven talents, the tree's spells or the crit aura were not staged as wanted)";
                }
                std::vector<std::pair<std::string, bool> > keys;
                std::string detail;
                keys.push_back(std::make_pair("acuity", AcuityKey(st, detail)));
                keys.push_back(std::make_pair("convection", ConvectionKey(st, detail)));
                keys.push_back(std::make_pair("concussion", ConcussionKey(st, detail)));
                keys.push_back(std::make_pair("precision", PrecisionKey(st, detail)));
                keys.push_back(std::make_pair("shamanism", ShamanismKey(st, detail)));
                keys.push_back(std::make_pair("callOfFlame", CallOfFlameKey(st, detail)));
                keys.push_back(std::make_pair("warding", WardingKey(st, detail)));
                keys.push_back(std::make_pair("reach", ReachKey(st, detail)));
                keys.push_back(std::make_pair("focus", FocusKey(st, detail)));
                keys.push_back(std::make_pair("thunderstorm", ThunderstormKey(st, detail)));
                keys.push_back(std::make_pair("fury", FuryKey(st, detail)));
                return KitLine("elementalTalentKit", keys, detail);
            }

        private:
            static constexpr uint32 kConvection = 564;
            static constexpr uint32 kConcussion = 563;
            static constexpr uint32 kCallOfFlame = 561;
            static constexpr uint32 kWarding = 1640;
            static constexpr uint32 kPrecisionTalent = 1685;
            static constexpr uint32 kReach = 1641;
            static constexpr uint32 kFocus = 574;
            static constexpr uint32 kConvectionRankTwo = 16109;
            static constexpr uint32 kConcussionRankThree = 16106;
            static constexpr uint32 kCallOfFlameRankTwo = 16160;
            static constexpr uint32 kWardingRankThree = 28998;
            static constexpr uint32 kPrecisionRankThree = 30674;
            static constexpr uint32 kReachRankTwo = 29000;
            static constexpr uint32 kAcuityRankThree = 17487;
            static constexpr uint32 kFury = 60188;
            static constexpr uint32 kShamanism = 62099;
            static constexpr uint32 kThunderstorm = 51490;
            static constexpr uint32 kFlameShock = 8050;
            static constexpr uint32 kEarthShock = 8042;
            static constexpr uint32 kFrostShock = 8056;
            static constexpr uint32 kSearingTotemSpell = 3599;
            static constexpr uint32 kSearingBolt = 3606;
            static constexpr uint32 kFrostbolt = 116;            ///< a Frost spell of the mage, a probe of the done percent
            static constexpr uint32 kFireball = 133;             ///< a Fire spell of the mage
            static constexpr uint32 kWrath = 5176;               ///< a Nature spell of the druid
            static constexpr float kCamelYards = 38.0f;
            static constexpr float kStormYards = 4.0f;
            static constexpr float kSearingYards = 25.0f;
            static constexpr uint32 kStageStep = 0;
            static constexpr uint32 kAcuityStep = 1;
            static constexpr uint32 kBoltStep = 2;
            static constexpr uint32 kChainStep = 3;
            static constexpr uint32 kChainAgainStep = 4;
            static constexpr uint32 kFlameStep = 5;
            static constexpr uint32 kTickStep = 6;
            static constexpr uint32 kBurstStep = 7;
            static constexpr uint32 kEarthStep = 8;
            static constexpr uint32 kStormStep = 9;
            static constexpr uint32 kBackStep = 10;
            static constexpr uint32 kFuryStep = 11;
            static constexpr uint32 kGainStep = 12;
            static constexpr uint32 kSearStep = 13;
            static constexpr uint32 kEndStep = 14;
            static constexpr uint32 kSteps = 15;
            /// How long each step lasts: Lightning Bolt's 2000 ms and its flight over 38 yards at 35 a second; Chain Lightning's
            /// 1500; Flame Shock's two ticks (3000 ms apart from its cast) in the step after its own; Lava Burst's 1500 and its
            /// flight at 24 a second; the totem's bolts 7 s.
            static constexpr uint32 kStepMs[kSteps] = { 1500, 1500, 4000, 2800, 2800, 2000, 4500, 3900, 2600, 2500, 1500, 4000, 1500, 7000, 1500 };

            /// The client's damage rules of what he casts (see Rule): Concussion's 6 on the damage operation of Lightning Bolt, Chain
            /// Lightning, Lava Burst, Earth Shock, Flame Shock and Thunderstorm, Call of Flame's 10 on Lava Burst and 20 on Searing
            /// Bolt, Shamanism's 36 on the coefficient of Lightning Bolt, Chain Lightning and Lava Burst, Elemental Precision's 3 on
            /// the three schools.
            static constexpr Rule kBoltRule = { SPELL_SCHOOL_MASK_NATURE, 36, 6, 3, EFFECT_INDEX_0, SPELL_DIRECT_DAMAGE };
            static constexpr Rule kBurstRule = { SPELL_SCHOOL_MASK_FIRE, 36, 16, 3, EFFECT_INDEX_0, SPELL_DIRECT_DAMAGE };
            static constexpr Rule kFlameRule = { SPELL_SCHOOL_MASK_FIRE, 0, 6, 3, EFFECT_INDEX_0, SPELL_DIRECT_DAMAGE };
            static constexpr Rule kTickRule = { SPELL_SCHOOL_MASK_FIRE, 0, 6, 3, EFFECT_INDEX_1, DOT };
            static constexpr Rule kEarthRule = { SPELL_SCHOOL_MASK_NATURE, 0, 6, 3, EFFECT_INDEX_1, SPELL_DIRECT_DAMAGE };
            static constexpr Rule kStormRule = { SPELL_SCHOOL_MASK_NATURE, 0, 6, 3, EFFECT_INDEX_0, SPELL_DIRECT_DAMAGE };
            static constexpr Rule kSearingRule = { SPELL_SCHOOL_MASK_FIRE, 0, 20, 3, EFFECT_INDEX_0, SPELL_DIRECT_DAMAGE };

            /// The cooldowns of the three shocks, which share a category, taken off him by call.
            static void ClearShocks(Player& p)
            {
                p.Casting().RemoveSpellCooldown(kEarthShock, true);
                p.Casting().RemoveSpellCooldown(kFrostShock, true);
                p.Casting().RemoveSpellCooldown(kFlameShock, true);
            }

            /// The engine's crit rule on 10000 of Lightning Bolt's damage: the damage plus its crit bonus.
            static int64 CritProbe(Player& p, Unit& target)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(kLightningBolt);
                return info ? int64(p.Combat().SpellCriticalDamageBonus(info, 10000, &target)) : -1;
            }

            /// Whether two band ends agree within the room a float truncation leaves: 3 points and a third of a percent.
            static bool Agree(int64 a, int64 b)
            {
                return a > 0 && b > 0 && std::llabs(a - b) <= 3 + a / 300;
            }

            /// What the stage holds, and what the client's numbers read as through the modifiers and the engine's own probes.
            void ReadTheStage(Player& p, Creature& camel, std::map<std::string, int64>& reads)
            {
                reads["nature"] = int64(p.Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_NATURE));
                reads["fire"] = int64(p.Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_FIRE));
                reads["frost"] = int64(p.Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_FROST));
                reads["baseMana"] = int64(p.GetCreateMana());
                reads["crit"] = Holds(&p, kCritAura);
                reads["talents"] = Holds(&p, kConvectionRankTwo) + Holds(&p, kConcussionRankThree) + Holds(&p, kCallOfFlameRankTwo) + Holds(&p, kWardingRankThree) +
                                   Holds(&p, kPrecisionRankThree) + Holds(&p, kReachRankTwo) + Holds(&p, kElementalFocusAura);
                reads["tree"] = Holds(&p, kFury) + Holds(&p, kShamanism) + Holds(&p, kOverloadMastery) + (p.HasSpell(kThunderstorm) ? 1 : 0);
                reads["acuityOff"] = p.HasSpell(kAcuityRankThree) || Holds(&p, kAcuityRankThree) ? 0 : 1;
                reads["yards"] = int64(std::lround(p.Where().DistanceTo(camel.Where()) * 100.0f));
                reads["ok"] = reads["nature"] >= kSpellPower * 9 / 10 && reads["fire"] >= kSpellPower * 9 / 10 && reads["frost"] >= kSpellPower * 9 / 10 &&
                              reads["baseMana"] > 0 && reads["crit"] == 1 && reads["talents"] == 7 && reads["tree"] == 4 && reads["acuityOff"] == 1 ? 1 : 0;
                // the amounts the talent auras hold
                reads["concussion0"] = AmountOf(&p, kConcussionRankThree, EFFECT_INDEX_0);
                reads["concussion1"] = AmountOf(&p, kConcussionRankThree, EFFECT_INDEX_1);
                reads["callOfFlame0"] = AmountOf(&p, kCallOfFlameRankTwo, EFFECT_INDEX_0);
                reads["callOfFlame1"] = AmountOf(&p, kCallOfFlameRankTwo, EFFECT_INDEX_1);
                reads["warding"] = AmountOf(&p, kWardingRankThree, EFFECT_INDEX_0);
                Aura const* warding = p.Auras().GetAura(kWardingRankThree, EFFECT_INDEX_0);
                reads["wardingSchools"] = warding ? int64(warding->GetModifier()->m_miscvalue) : -1;
                reads["precision0"] = AmountOf(&p, kPrecisionRankThree, EFFECT_INDEX_0);
                reads["precision1"] = AmountOf(&p, kPrecisionRankThree, EFFECT_INDEX_1);
                Aura const* precision = p.Auras().GetAura(kPrecisionRankThree, EFFECT_INDEX_0);
                reads["precisionSchools"] = precision ? int64(precision->GetModifier()->m_miscvalue) : -1;
                reads["shamanism0"] = AmountOf(&p, kShamanism, EFFECT_INDEX_0);
                reads["shamanism1"] = AmountOf(&p, kShamanism, EFFECT_INDEX_1);
                reads["shamanism2"] = AmountOf(&p, kShamanism, EFFECT_INDEX_2);
                reads["fury0"] = AmountOf(&p, kFury, EFFECT_INDEX_0);
                reads["fury1"] = AmountOf(&p, kFury, EFFECT_INDEX_1);
                // the modifiers he holds, as the engine reads them
                reads["costBolt"] = ModOf(p, kLightningBolt, SPELLMOD_COST, 1000.0f);
                reads["damageBolt"] = ModOf(p, kLightningBolt, SPELLMOD_DAMAGE, 1000.0f);
                reads["damageEarth"] = ModOf(p, kEarthShock, SPELLMOD_DAMAGE, 1000.0f);
                reads["damageBurst"] = ModOf(p, kLavaBurstSpell, SPELLMOD_DAMAGE, 1000.0f);
                reads["damageSearing"] = ModOf(p, kSearingBolt, SPELLMOD_DAMAGE, 1000.0f);
                reads["dotFlame"] = ModOf(p, kFlameShock, SPELLMOD_DOT, 1000.0f);
                reads["bonusBolt"] = ModOf(p, kLightningBolt, SPELLMOD_SPELL_BONUS_DAMAGE, 100.0f);
                reads["bonusCopy"] = ModOf(p, kBoltCopy, SPELLMOD_SPELL_BONUS_DAMAGE, 100.0f);
                reads["bonusEarth"] = ModOf(p, kEarthShock, SPELLMOD_SPELL_BONUS_DAMAGE, 100.0f);
                reads["timeBolt"] = ModOf(p, kLightningBolt, SPELLMOD_CASTING_TIME, 2500.0f);
                reads["timeChain"] = ModOf(p, kChainLightning, SPELLMOD_CASTING_TIME, 2000.0f);
                reads["timeBurst"] = ModOf(p, kLavaBurstSpell, SPELLMOD_CASTING_TIME, 2000.0f);
                reads["rangeBolt"] = ModOf(p, kLightningBolt, SPELLMOD_RANGE, 30.0f);
                reads["rangeChain"] = ModOf(p, kChainLightning, SPELLMOD_RANGE, 30.0f);
                reads["rangeBurst"] = ModOf(p, kLavaBurstSpell, SPELLMOD_RANGE, 30.0f);
                reads["rangeFlame"] = ModOf(p, kFlameShock, SPELLMOD_RANGE, 25.0f);
                reads["rangeEarth"] = ModOf(p, kEarthShock, SPELLMOD_RANGE, 25.0f);
                reads["rangeSearing"] = ModOf(p, kSearingBolt, SPELLMOD_RANGE, 20.0f);
                reads["critBolt"] = ModOf(p, kLightningBolt, SPELLMOD_CRIT_DAMAGE_BONUS, 100.0f);
                reads["cooldownChain"] = ModOf(p, kChainLightning, SPELLMOD_COOLDOWN, 3000.0f);
                // the engine's probes
                reads["doneFrost"] = DonePercentProbe(p, camel, kFrostbolt);
                reads["doneFire"] = DonePercentProbe(p, camel, kFireball);
                reads["doneNature"] = DonePercentProbe(p, camel, kWrath);
                reads["takenFire"] = TakenProbe(p, camel, kFlameShock);
                reads["takenFrost"] = TakenProbe(p, camel, kFrostShock);
                reads["takenNature"] = TakenProbe(p, camel, kLightningBolt);
                m_rec.Note("his spell power nature " + std::to_string(reads["nature"]) + ", fire " + std::to_string(reads["fire"]) + ", frost " + std::to_string(reads["frost"]) +
                           "; base mana " + std::to_string(reads["baseMana"]) + "; the seven talents held " + std::to_string(reads["talents"]) + ", the tree's four spells " +
                           std::to_string(reads["tree"]) + "; the Camel " + std::to_string(reads["yards"]) + " hundredths of a yard away");
                m_rec.Note("modifiers on 1000 (cost of the bolt " + std::to_string(reads["costBolt"]) + ", damage of the bolt, Earth Shock, Lava Burst, Searing Bolt " +
                           std::to_string(reads["damageBolt"]) + "/" + std::to_string(reads["damageEarth"]) + "/" + std::to_string(reads["damageBurst"]) + "/" +
                           std::to_string(reads["damageSearing"]) + ", Flame Shock's damage over time " + std::to_string(reads["dotFlame"]) + "); coefficient of the bolt and its copy " +
                           std::to_string(reads["bonusBolt"]) + "/" + std::to_string(reads["bonusCopy"]) + " of 100; casting times " + std::to_string(reads["timeBolt"]) + "/" +
                           std::to_string(reads["timeChain"]) + "/" + std::to_string(reads["timeBurst"]) + "; ranges " + std::to_string(reads["rangeBolt"]) + "/" +
                           std::to_string(reads["rangeChain"]) + "/" + std::to_string(reads["rangeBurst"]) + "/" + std::to_string(reads["rangeFlame"]) + "/" +
                           std::to_string(reads["rangeEarth"]) + "/" + std::to_string(reads["rangeSearing"]) + "; crit bonus " + std::to_string(reads["critBolt"]) +
                           " of 100; Chain Lightning's cooldown " + std::to_string(reads["cooldownChain"]) + " of 3000");
                m_rec.Note("the engine's probes: 100000 more damage is " + std::to_string(reads["doneFrost"]) + " Frost, " + std::to_string(reads["doneFire"]) + " Fire and " +
                           std::to_string(reads["doneNature"]) + " Nature; 1000 taken is " + std::to_string(reads["takenFire"]) + " Fire, " + std::to_string(reads["takenFrost"]) +
                           " Frost and " + std::to_string(reads["takenNature"]) + " Nature");
            }

            /// Acuity: his Nature spell crit with the crit aura off, rank 3 learned, the crit again; the crit aura put back at none.
            void AcuityAct(Player& p, std::map<std::string, int64>& reads)
            {
                p.Auras().RemoveAurasDueToSpell(kCritAura);
                float const before = p.GetFloatValue(PLAYER_SPELL_CRIT_PERCENTAGE1 + SPELL_SCHOOL_NATURE);
                bool const learned = p.LearnTalent(kAcuityTalent, 2);
                float const after = p.GetFloatValue(PLAYER_SPELL_CRIT_PERCENTAGE1 + SPELL_SCHOOL_NATURE);
                reads["learned"] = learned && p.HasSpell(kAcuityRankThree) ? 1 : 0;
                reads["held"] = Holds(&p, kAcuityRankThree);
                reads["amount"] = AmountOf(&p, kAcuityRankThree, EFFECT_INDEX_0);
                reads["critBefore"] = int64(std::lround(before * 1000.0f));
                reads["critAfter"] = int64(std::lround(after * 1000.0f));
                SetCrit(p, false);
                m_rec.Note("his Nature spell crit " + std::to_string(reads["critBefore"]) + " thousandths of a percent, Acuity rank 3 " + (reads["learned"] ? "learned" : "not learned") +
                           " (the aura " + (reads["held"] ? "held" : "not held") + ", amount " + std::to_string(reads["amount"]) + "), then " + std::to_string(reads["critAfter"]));
            }

            /// Keeps what a cast of `spell` needs judged (both bands of its effect, the cost both ways, the casting time, his regeneration
            /// state) and makes the cast as the cast handler does, Clearcasting off him and his mana full; `clear` takes the spell's
            /// cooldown off him first.
            void CastAct(Player& p, Creature& camel, uint32 k, uint32 spell, Rule const& rule, bool clear, std::map<std::string, int64>& reads)
            {
                p.Auras().RemoveAurasDueToSpell(kClearcastingAura);
                PutPrecision(p);
                if (clear)
                {
                    p.Casting().RemoveSpellCooldown(spell, true);
                }
                DamageBand const engine = DamageBandOf(p, camel, spell, rule.effect, rule.type);
                ClientBand const client = ClientBandOf(p, spell, rule);
                reads["lo"] = engine.known ? engine.low : 0;
                reads["hi"] = engine.known ? engine.high : 0;
                reads["clo"] = client.known ? client.low : 0;
                reads["chi"] = client.known ? client.high : 0;
                reads["tickCast"] = RegenTickOf(p);
                reads["combatCast"] = p.IsInCombat() ? 1 : 0;
                reads["costEngine"] = CostEngineOf(p, spell);
                reads["costRule"] = CostRuleOf(p, spell);
                reads["castWant"] = CastTimeOf(p, spell);
                reads["yards"] = int64(std::lround(p.Where().DistanceTo(camel.Where()) * 100.0f));
                reads["cast"] = int64(CastAsHandler(&p, spell, &camel, uint8(k + 1)));
                m_rec.Note(U(spell) + " cast as the handler makes it at " + std::to_string(reads["yards"]) + " hundredths of a yard: cast " + std::to_string(reads["cast"]) +
                           "; the engine's band " + std::to_string(reads["lo"]) + " to " + std::to_string(reads["hi"]) + " (scaled base " + std::to_string(engine.points) +
                           ", spread " + std::to_string(engine.spread) + "), the client's " + std::to_string(reads["clo"]) + " to " + std::to_string(reads["chi"]) + "; the cost " +
                           std::to_string(reads["costEngine"]) + " (the client's rule " + std::to_string(reads["costRule"]) + "), the casting time to come " +
                           std::to_string(reads["castWant"]));
            }

            /// Thunderstorm: the Camel moved 4 yards from him, his mana half, both bands kept, then the cast.
            void StormAct(Player& p, Creature& camel, uint32 k, std::map<std::string, int64>& reads)
            {
                float const x = p.Where().X() + kStormYards;
                float const y = p.Where().Y();
                camel.NearTeleportTo(x, y, Ground(x, y, camel.Where().Z()), camel.Where().Facing());
                reads["sx"] = int64(std::lround(camel.Where().X() * 100.0f));
                reads["sy"] = int64(std::lround(camel.Where().Y() * 100.0f));
                reads["sz"] = int64(std::lround(camel.Where().Z() * 100.0f));
                PutPrecision(p);
                HalfMana(p);
                p.Casting().RemoveSpellCooldown(kThunderstorm, true);
                DamageBand const engine = DamageBandOf(p, camel, kThunderstorm, EFFECT_INDEX_0, SPELL_DIRECT_DAMAGE);
                ClientBand const client = ClientBandOf(p, kThunderstorm, kStormRule);
                reads["lo"] = engine.known ? engine.low : 0;
                reads["hi"] = engine.known ? engine.high : 0;
                reads["clo"] = client.known ? client.low : 0;
                reads["chi"] = client.known ? client.high : 0;
                reads["cast"] = int64(CastAsHandler(&p, kThunderstorm, &p, uint8(k + 1)));
                m_rec.Note("the Camel moved to " + std::to_string(int64(kStormYards)) + " yards ahead of him; Thunderstorm cast as the handler makes it: cast " + std::to_string(reads["cast"]) +
                           "; the band " + std::to_string(reads["lo"]) + " to " + std::to_string(reads["hi"]) + " by the engine, " + std::to_string(reads["clo"]) + " to " +
                           std::to_string(reads["chi"]) + " by the client's numbers (scaled base " + std::to_string(engine.points) + ", spread " + std::to_string(engine.spread) + ")");
            }

            /// What Thunderstorm did, read two seconds on: how far the Camel stands from where it stood and the mana it gave; the Camel then put
            /// back 38 yards ahead of him.
            void StormRead(St const& st, Player& p, Creature& camel, std::map<std::string, int64>& reads)
            {
                Geometry::Vector3 const start(float(double(Kept(st, kStormStep, "sx")) / 100.0), float(double(Kept(st, kStormStep, "sy")) / 100.0),
                                              float(double(Kept(st, kStormStep, "sz")) / 100.0));
                reads["moved"] = int64(std::lround(camel.Where().DistanceTo(start) * 100.0f));
                std::string const amounts = EnergizeAmounts(kStormStep, kThunderstorm);
                uint32 const gained = amounts.empty() ? 0 : uint32(std::strtoul(amounts.c_str(), NULL, 10));
                uint32 const full = p.GetMaxPower(POWER_MANA);
                reads["mana"] = full ? int64((uint64(gained) * 100 + full / 2) / full) : -1;
                reads["hits"] = int64(HitLogsOf(kStormStep, kThunderstorm).size());
                m_rec.Note("Thunderstorm hit " + std::to_string(reads["hits"]) + " time(s); the Camel moved " + std::to_string(reads["moved"]) + " hundredths of a yard; he gained " +
                           std::to_string(gained) + " mana, " + std::to_string(reads["mana"]) + " percent of his maximum");
                float const x = p.Where().X() + kCamelYards;
                float const y = p.Where().Y();
                camel.NearTeleportTo(x, y, Ground(x, y, camel.Where().Z()), camel.Where().Facing());
                m_rec.Note("the Camel put back 38 yards ahead of him");
            }

            /// Searing Totem dropped with the Camel moved 25 yards from him (outside its bolt's 20, inside the 35 Elemental Reach makes it)
            /// and struck, so that he is in combat: the totem bolts once its owner is.
            void SearingAct(Player& p, Creature& camel, std::map<std::string, int64>& reads)
            {
                PutPrecision(p);
                float const x = p.Where().X() + kSearingYards;
                float const y = p.Where().Y();
                camel.NearTeleportTo(x, y, Ground(x, y, camel.Where().Z()), camel.Where().Facing());
                p.Casting().RemoveSpellCooldown(kSearingTotemSpell, true);
                DamageBand const engine = DamageBandOf(p, camel, kSearingBolt, EFFECT_INDEX_0, SPELL_DIRECT_DAMAGE);
                ClientBand const client = ClientBandOf(p, kSearingBolt, kSearingRule);
                reads["lo"] = engine.known ? engine.low : 0;
                reads["hi"] = engine.known ? engine.high : 0;
                reads["clo"] = client.known ? client.low : 0;
                reads["chi"] = client.known ? client.high : 0;
                DropTotem(p, kSearingTotemSpell);
                Totem* totem = FirstTotem(p);
                reads["totem"] = totem && totem->GetEntry() == kSearingTotem ? 1 : 0;
                p.Combat().DealDamage(&camel, 1, NULL, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, NULL, false);
                reads["combat"] = p.IsInCombat() ? 1 : 0;
                m_rec.Note("Searing Totem dropped (" + std::string(reads["totem"] ? "standing" : "not standing") + "), the Camel moved to 25 yards and struck, he is " +
                           (reads["combat"] ? "in" : "not in") + " combat; the bolt's band " + std::to_string(reads["lo"]) + " to " + std::to_string(reads["hi"]) + " by the engine, " +
                           std::to_string(reads["clo"]) + " to " + std::to_string(reads["chi"]) + " by the client's numbers (scaled base " + std::to_string(engine.points) +
                           ", spread " + std::to_string(engine.spread) + ")");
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
            /// (twice it for a crit: Elemental Fury) and in the engine's, the two bands agreeing at both ends.
            bool BandHolds(St const& st, uint32 k, uint32 spell, bool crit, char const* name, std::string& detail) const
            {
                std::vector<HitLog> const logs = HitLogsOf(k, spell);
                int64 const lo = Kept(st, k, "lo");
                int64 const hi = Kept(st, k, "hi");
                int64 const clo = Kept(st, k, "clo");
                int64 const chi = Kept(st, k, "chi");
                int64 const factor = crit ? 2 : 1;
                int64 const amount = logs.empty() ? -1 : TotalOf(logs[0]);
                bool const agree = Agree(lo, clo) && Agree(hi, chi);
                bool const inBand = !logs.empty() && logs[0].crit == crit && WithinBand(amount, clo * factor, chi * factor) && WithinBand(amount, lo * factor, hi * factor);
                detail += std::string(detail.empty() ? "" : "; ") + name + ": " + U(uint32(logs.size())) + " log(s), the first " + std::to_string(amount) + (crit ? " (wanted a crit)" : "") +
                          " against the client's " + std::to_string(clo * factor) + " to " + std::to_string(chi * factor) + " and the engine's " + std::to_string(lo * factor) + " to " +
                          std::to_string(hi * factor) + (agree ? "" : " (the two bands differ)");
                return agree && inBand;
            }

            /// The cast of step k went as told: the start and the go of the spell with its casting time (`want`; an instant spell has none to tell),
            /// and no refusal.
            bool PathHolds(uint32 k, uint32 spell, int64 want, std::string& detail) const
            {
                CastPath const path = CastPathOf(k);
                bool const timeOk = want == 0 ? path.go == spell : (path.start == spell && path.go == spell && std::llabs(int64(path.castTime) - want) <= 1);
                bool const refused = CastFailedResult(k, spell) != -1;
                detail += ", told " + std::to_string(path.castTime) + " ms (wanted " + std::to_string(want) + ")" + (refused ? ", refused" : "");
                return timeOk && !refused;
            }

            /// The cost of the cast of step k: the engine's within a point of `percent` of the client's rule, and the mana the cast took (the fall the
            /// next act read) between the cost less the regeneration of up to three ticks and the cost.
            bool CostHolds(St const& st, uint32 k, int64 percent, std::string& detail) const
            {
                int64 const engine = Kept(st, k, "costEngine");
                int64 const rule = Kept(st, k, "costRule");
                int64 const want = rule * percent / 100;
                int64 const fall = Kept(st, k + 1, "deficit");
                int64 const tick = std::max(Kept(st, k, "tickCast"), Kept(st, k + 1, "tickRead"));
                detail += ", cost " + std::to_string(engine) + " (the client's rule " + std::to_string(rule) + " at " + std::to_string(percent) + " percent is " + std::to_string(want) +
                          "), the mana the cast took " + std::to_string(fall);
                return engine > 0 && rule > 0 && std::llabs(engine - want) <= 1 && engine < rule && fall >= engine - 3 * tick - 2 && fall <= engine + 2;
            }

            bool AcuityKey(St const& st, std::string& detail) const
            {
                int64 const before = Kept(st, kAcuityStep, "critBefore");
                int64 const after = Kept(st, kAcuityStep, "critAfter");
                bool const ok = Kept(st, kAcuityStep, "learned") == 1 && Kept(st, kAcuityStep, "held") == 1 && Kept(st, kAcuityStep, "amount") == 3 &&
                                std::llabs(after - before - 3000) <= 50;
                detail += std::string(detail.empty() ? "" : "; ") + "acuity: Nature spell crit " + std::to_string(before) + " then " + std::to_string(after) + " thousandths of a percent (wanted +3000), learned " +
                          std::to_string(Kept(st, kAcuityStep, "learned")) + ", amount " + std::to_string(Kept(st, kAcuityStep, "amount"));
                return ok;
            }

            bool ConvectionKey(St const& st, std::string& detail) const
            {
                std::string text;
                bool const cost = CostHolds(st, kBoltStep, 90, text);
                detail += "; convection: the cost modifier reads " + std::to_string(Kept(st, kStageStep, "costBolt")) + " of 1000" + text;
                return Kept(st, kStageStep, "costBolt") == 900 && cost;
            }

            bool ConcussionKey(St const& st, std::string& detail) const
            {
                bool const modifiers = Kept(st, kStageStep, "damageBolt") == 1060 && Kept(st, kStageStep, "damageEarth") == 1060 && Kept(st, kStageStep, "dotFlame") == 1060 &&
                                       Kept(st, kStageStep, "concussion0") == 6 && Kept(st, kStageStep, "concussion1") == 6;
                bool const bolt = BandHolds(st, kBoltStep, kLightningBolt, false, "concussion: the bolt", detail);
                bool const earth = BandHolds(st, kEarthStep, kEarthShock, false, "concussion: Earth Shock", detail);
                detail += "; concussion: the modifiers read " + std::to_string(Kept(st, kStageStep, "damageBolt")) + "/" + std::to_string(Kept(st, kStageStep, "damageEarth")) + "/" +
                          std::to_string(Kept(st, kStageStep, "dotFlame")) + " of 1000, the amounts " + std::to_string(Kept(st, kStageStep, "concussion0")) + "/" +
                          std::to_string(Kept(st, kStageStep, "concussion1"));
                return modifiers && bolt && earth;
            }

            bool PrecisionKey(St const& st, std::string& detail) const
            {
                int64 const frost = Kept(st, kStageStep, "doneFrost");
                int64 const fire = Kept(st, kStageStep, "doneFire");
                int64 const nature = Kept(st, kStageStep, "doneNature");
                bool const probes = std::llabs(frost - 103000) <= 5 && std::llabs(fire - 103000) <= 5 && std::llabs(nature - 103000) <= 5;
                bool const aura = Kept(st, kStageStep, "precision0") == 3 && Kept(st, kStageStep, "precision1") == 100 && Kept(st, kStageStep, "precisionSchools") == 28;
                detail += std::string(detail.empty() ? "" : "; ") + "precision: amounts " + std::to_string(Kept(st, kStageStep, "precision0")) + "/" + std::to_string(Kept(st, kStageStep, "precision1")) + " on schools " +
                          std::to_string(Kept(st, kStageStep, "precisionSchools")) + ", the engine's 100000 more damage is " + std::to_string(frost) + " Frost, " + std::to_string(fire) + " Fire, " +
                          std::to_string(nature) + " Nature (wanted 103000)";
                return aura && probes;
            }

            bool ShamanismKey(St const& st, std::string& detail) const
            {
                bool const amounts = Kept(st, kStageStep, "shamanism0") == 36 && Kept(st, kStageStep, "shamanism1") == 27 && Kept(st, kStageStep, "shamanism2") == -500;
                bool const mods = Kept(st, kStageStep, "bonusBolt") == 136 && Kept(st, kStageStep, "bonusCopy") == 127 && Kept(st, kStageStep, "bonusEarth") == 100 &&
                                  Kept(st, kStageStep, "timeBolt") == 2000 && Kept(st, kStageStep, "timeChain") == 1500 && Kept(st, kStageStep, "timeBurst") == 1500;
                std::string text;
                bool const bolt = PathHolds(kBoltStep, kLightningBolt, 2000, text);
                std::string chainText;
                bool const chain = PathHolds(kChainStep, kChainLightning, 1500, chainText);
                std::string burstText;
                bool const burst = PathHolds(kBurstStep, kLavaBurstSpell, 1500, burstText);
                detail += std::string(detail.empty() ? "" : "; ") + "shamanism: amounts " + std::to_string(Kept(st, kStageStep, "shamanism0")) + "/" + std::to_string(Kept(st, kStageStep, "shamanism1")) + "/" +
                          std::to_string(Kept(st, kStageStep, "shamanism2")) + ", the coefficient reads " + std::to_string(Kept(st, kStageStep, "bonusBolt")) + " of 100 on the bolt and " +
                          std::to_string(Kept(st, kStageStep, "bonusCopy")) + " on its copy, the casting times " + std::to_string(Kept(st, kStageStep, "timeBolt")) + "/" +
                          std::to_string(Kept(st, kStageStep, "timeChain")) + "/" + std::to_string(Kept(st, kStageStep, "timeBurst")) + "; bolt" + text + "; chain" + chainText + "; burst" + burstText;
                return amounts && mods && bolt && chain && burst;
            }

            /// The bolts Searing Totem threw at the Camel in the windows of step k, each in the band the act read (twice it for a crit): at least one.
            bool BoltsHold(St const& st, uint32 k, std::string& detail) const
            {
                std::vector<DamageLog> const logs = DamageLogsOf(k, kSearingBolt);
                int64 const lo = Kept(st, k, "lo");
                int64 const hi = Kept(st, k, "hi");
                int64 const clo = Kept(st, k, "clo");
                int64 const chi = Kept(st, k, "chi");
                uint32 landed = 0;
                bool inBand = Agree(lo, clo) && Agree(hi, chi);
                std::string amounts;
                for (size_t i = 0; i < logs.size(); ++i)
                {
                    if (logs[i].target != st.target.GetRawValue())
                    {
                        continue;
                    }
                    ++landed;
                    int64 const amount = int64(logs[i].damage) + int64(logs[i].absorbed) + int64(logs[i].resisted);
                    int64 const factor = logs[i].crit ? 2 : 1;
                    inBand = inBand && WithinBand(amount, clo * factor, chi * factor) && WithinBand(amount, lo * factor, hi * factor);
                    amounts += std::string(amounts.empty() ? "" : "+") + std::to_string(amount) + (logs[i].crit ? "c" : "");
                }
                detail += "; callOfFlame: " + U(landed) + " bolt(s) (" + (amounts.empty() ? std::string("none") : amounts) + ") against the client's " + std::to_string(clo) + " to " + std::to_string(chi) +
                          " and the engine's " + std::to_string(lo) + " to " + std::to_string(hi) + ", the totem " + (Kept(st, k, "totem") ? "standing" : "not standing");
                return landed >= 1 && inBand && Kept(st, k, "totem") == 1;
            }

            bool CallOfFlameKey(St const& st, std::string& detail) const
            {
                bool const modifiers = Kept(st, kStageStep, "callOfFlame0") == 20 && Kept(st, kStageStep, "callOfFlame1") == 10 && Kept(st, kStageStep, "damageBurst") == 1160 &&
                                       Kept(st, kStageStep, "damageSearing") == 1200;
                bool const burst = BandHolds(st, kBurstStep, kLavaBurstSpell, true, "callOfFlame: Lava Burst on the Flame Shocked Camel", detail);
                bool const bolts = BoltsHold(st, kSearStep, detail);
                detail += "; callOfFlame: the modifiers read " + std::to_string(Kept(st, kStageStep, "damageBurst")) + " on Lava Burst and " + std::to_string(Kept(st, kStageStep, "damageSearing")) +
                          " on Searing Bolt of 1000, the amounts " + std::to_string(Kept(st, kStageStep, "callOfFlame0")) + "/" + std::to_string(Kept(st, kStageStep, "callOfFlame1")) +
                          ", his Flame Shock on the Camel " + (Kept(st, kBurstStep, "flameHeld") ? "held" : "not held");
                return modifiers && burst && bolts && Kept(st, kBurstStep, "flameHeld") == 1;
            }

            bool WardingKey(St const& st, std::string& detail) const
            {
                int64 const fire = Kept(st, kStageStep, "takenFire");
                int64 const frost = Kept(st, kStageStep, "takenFrost");
                int64 const nature = Kept(st, kStageStep, "takenNature");
                bool const aura = Kept(st, kStageStep, "warding") == -12 && Kept(st, kStageStep, "wardingSchools") == 126;
                bool const taken = std::llabs(fire - 880) <= 1 && std::llabs(frost - 880) <= 1 && std::llabs(nature - 880) <= 1;
                detail += "; warding: amount " + std::to_string(Kept(st, kStageStep, "warding")) + " on schools " + std::to_string(Kept(st, kStageStep, "wardingSchools")) +
                          ", the engine's taken-damage path makes 1000 " + std::to_string(fire) + " Fire, " + std::to_string(frost) + " Frost, " + std::to_string(nature) + " Nature (wanted 880)";
                return aura && taken;
            }

            bool ReachKey(St const& st, std::string& detail) const
            {
                bool const ranges = Kept(st, kStageStep, "rangeBolt") == 40 && Kept(st, kStageStep, "rangeChain") == 40 && Kept(st, kStageStep, "rangeBurst") == 40 &&
                                    Kept(st, kStageStep, "rangeFlame") == 40 && Kept(st, kStageStep, "rangeEarth") == 40 && Kept(st, kStageStep, "rangeSearing") == 35;
                struct Cast
                {
                    uint32 step;
                    uint32 spell;
                };
                Cast const casts[] = { { kBoltStep, kLightningBolt }, { kChainStep, kChainLightning }, { kBurstStep, kLavaBurstSpell }, { kFlameStep, kFlameShock }, { kEarthStep, kEarthShock } };
                bool landed = true;
                std::string text;
                for (size_t i = 0; i < std::size(casts); ++i)
                {
                    bool const done = Kept(st, casts[i].step, "cast") == int64(casts[i].spell) && CastFailedResult(casts[i].step, casts[i].spell) == -1 &&
                                      !HitLogsOf(casts[i].step, casts[i].spell).empty() && Kept(st, casts[i].step, "yards") >= 3700;
                    landed = landed && done;
                    text += std::string(text.empty() ? "" : ",") + U(casts[i].spell) + (done ? " landed at " : " NOT landed at ") + std::to_string(Kept(st, casts[i].step, "yards")) + " hundredths";
                }
                detail += "; reach: his range modifiers read " + std::to_string(Kept(st, kStageStep, "rangeBolt")) + "/" + std::to_string(Kept(st, kStageStep, "rangeChain")) + "/" +
                          std::to_string(Kept(st, kStageStep, "rangeBurst")) + "/" + std::to_string(Kept(st, kStageStep, "rangeFlame")) + "/" + std::to_string(Kept(st, kStageStep, "rangeEarth")) +
                          "/" + std::to_string(Kept(st, kStageStep, "rangeSearing")) + " yards; " + text;
                return ranges && landed;
            }

            bool FocusKey(St const& st, std::string& detail) const
            {
                std::vector<TickLog> ticks = TickLogsOf(kFlameStep, kFlameShock);
                std::vector<TickLog> const more = TickLogsOf(kTickStep, kFlameShock);
                ticks.insert(ticks.end(), more.begin(), more.end());
                int64 const tlo = Kept(st, kFlameStep, "tlo");
                int64 const thi = Kept(st, kFlameStep, "thi");
                int64 const tclo = Kept(st, kFlameStep, "tclo");
                int64 const tchi = Kept(st, kFlameStep, "tchi");
                bool allCrit = !ticks.empty() && Agree(tlo, tclo) && Agree(thi, tchi);
                std::string amounts;
                for (size_t i = 0; i < ticks.size(); ++i)
                {
                    allCrit = allCrit && ticks[i].crit && WithinBand(int64(ticks[i].amount), tclo * 2, tchi * 2) && WithinBand(int64(ticks[i].amount), tlo * 2, thi * 2);
                    amounts += std::string(amounts.empty() ? "" : "+") + U(ticks[i].amount) + (ticks[i].crit ? "c" : "");
                }
                std::vector<HitLog> const direct = HitLogsOf(kFlameStep, kFlameShock);
                bool const plainDirect = direct.size() == 1 && !direct[0].crit;
                bool const quiet = Kept(st, kBurstStep, "clearcastingAfterTicks") == 0;
                bool const gain = Kept(st, kGainStep, "charges") == 2;
                detail += "; focus: Flame Shock's direct hit " + std::string(plainDirect ? "plain" : "not plain") + ", " + U(uint32(ticks.size())) + " tick(s) (" + (amounts.empty() ? std::string("none") : amounts) +
                          ") against twice " + std::to_string(tclo) + " to " + std::to_string(tchi) + " (the engine's " + std::to_string(tlo) + " to " + std::to_string(thi) +
                          "), Clearcasting after them " + std::to_string(Kept(st, kBurstStep, "clearcastingAfterTicks")) + " charges (wanted 0), after the bolt's crit " +
                          std::to_string(Kept(st, kGainStep, "charges")) + " (wanted 2)";
                return plainDirect && allCrit && quiet && gain;
            }

            bool ThunderstormKey(St const& st, std::string& detail) const
            {
                std::string text;
                bool const band = BandHolds(st, kStormStep, kThunderstorm, false, "thunderstorm", text);
                bool const moved = Kept(st, kBackStep, "moved") > 300;
                bool const mana = Kept(st, kBackStep, "mana") == 8;
                detail += "; " + text + "; the Camel moved " + std::to_string(Kept(st, kBackStep, "moved")) + " hundredths of a yard, he gained " + std::to_string(Kept(st, kBackStep, "mana")) +
                          " percent of his mana (wanted 8)";
                return band && moved && mana && Kept(st, kStormStep, "cast") == int64(kThunderstorm);
            }

            bool FuryKey(St const& st, std::string& detail) const
            {
                bool const modifiers = Kept(st, kStageStep, "fury0") == 100 && Kept(st, kStageStep, "fury1") == -3000 && Kept(st, kStageStep, "critBolt") == 200 &&
                                       Kept(st, kStageStep, "cooldownChain") == 0;
                bool const crit = BandHolds(st, kFuryStep, kLightningBolt, true, "fury: the bolt", detail);
                int64 const probe = Kept(st, kFuryStep, "critProbe");
                bool const rule = std::llabs(probe - 20000) <= 1;
                bool const chain = Kept(st, kChainAgainStep, "cooling") == 0 && Kept(st, kChainAgainStep, "cast") == int64(kChainLightning) && CastFailedResult(kChainAgainStep, kChainLightning) == -1 &&
                                   !HitLogsOf(kChainAgainStep, kChainLightning).empty();
                detail += "; fury: the engine's crit rule gives " + std::to_string(probe) + " of 10000 (wanted 20000), the crit bonus modifier reads " + std::to_string(Kept(st, kStageStep, "critBolt")) +
                          " of 100, Chain Lightning's cooldown " + std::to_string(Kept(st, kStageStep, "cooldownChain")) + " of 3000, the second Chain Lightning " +
                          (chain ? "landed, none refused" : "did not land, or was refused") + " (his cooldown of it before it: " + std::to_string(Kept(st, kChainAgainStep, "cooling")) + ")";
                return modifiers && crit && rule && chain;
            }
        };
    }

    void RegisterShamanElementalTalentKitScenarios(Runner& r)
    {
        r.Register(new ShamanElementalTalentKit());
    }
}
