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

#include "Harness/scenarios/paladin/holy/HolyScenarioHelpers.h"
#include "entities/player/PlayerRegistry.h"
#include "spells/pipeline/Spell.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPaladinAuraMastery.cpp
 * @brief The scenarios of Aura Mastery and the paladin's auras: the raid's immunity to silence and interrupt under
 * Concentration Aura (2150), the immunity following the aura that is up (2151), and the placeholders every paladin aura
 * casts beside itself, which Communion's 3 percent rides on (2152).
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The spells these scenarios cast or hold, by id (the 4.3.4 client data).
        constexpr uint32 kDevotionAuraId = 465;
        constexpr uint32 kConcentrationAuraId = 19746;
        constexpr uint32 kAuraMasteryId = 31821;            ///< Aura Mastery: 6 s
        constexpr uint32 kImmunityId = 64364;               ///< the raid area aura Aura Mastery puts beside Concentration Aura
        constexpr uint32 kOverflowIds[3] = { 63510, 63514, 63531 };
        constexpr uint32 kFrostboltId = 116;                ///< 2.5 s, interruptible: the cast the enemy breaks
        constexpr uint32 kKickId = 1766;                    ///< its first effect interrupts; the mechanic 26 is on the effect
        constexpr uint32 kSilenceId = 15487;                ///< a silence; the mechanic 9 is on the spell
        constexpr uint32 kCommunionId = 31876;

        /// How many holders of `spell` `unit` holds.
        uint32 HoldersOf(Unit const& unit, uint32 spell)
        {
            uint32 count = 0;
            UnitAuras::SpellAuraHolderConstBounds const bounds = unit.Auras().GetSpellAuraHolderBounds(spell);
            for (UnitAuras::SpellAuraHolderMap::const_iterator i = bounds.first; i != bounds.second; ++i)
            {
                ++count;
            }
            return count;
        }

        /// How many holders of `spell` `unit` holds that `caster` put on it.
        uint32 HoldersFrom(Unit const& unit, uint32 spell, ObjectGuid caster)
        {
            uint32 count = 0;
            UnitAuras::SpellAuraHolderConstBounds const bounds = unit.Auras().GetSpellAuraHolderBounds(spell);
            for (UnitAuras::SpellAuraHolderMap::const_iterator i = bounds.first; i != bounds.second; ++i)
            {
                if (i->second && i->second->GetCasterGuid() == caster)
                {
                    ++count;
                }
            }
            return count;
        }

        /// The three overflow holders' counts on `unit` (from `caster` when it is given), as a number of three digits:
        /// 63510 hundreds, 63514 tens and 63531 units (a count over 9 is held at 9).
        int64 OverflowDigits(Unit const& unit, ObjectGuid caster)
        {
            int64 digits = 0;
            for (uint32 spell : kOverflowIds)
            {
                uint32 const count = caster ? HoldersFrom(unit, spell, caster) : HoldersOf(unit, spell);
                digits = digits * 10 + int64(count > 9 ? 9 : count);
            }
            return digits;
        }

        /// 1 when `unit` is casting `spell` in its generic slot, else 0.
        int64 CastsNow(Unit const& unit, uint32 spell)
        {
            Spell const* cast = unit.Casting().GetCurrentSpell(CURRENT_GENERIC_SPELL);
            return cast && cast->m_spellInfo->ID == spell ? 1 : 0;
        }

        /// `yes` or `no` for 1 or anything else.
        char const* YesNo(int64 value)
        {
            return value == 1 ? "yes" : "no";
        }

        /// The fingerprints of what scenarios 2150 and 2151 reach beyond the Holy paths' prints (the talents of the
        /// two paths, Beacon of Light and what they trigger) and the base prints (the seals, the auras and their
        /// overflows): Aura Mastery and its immunity aura, the enemy's Kick and Silence and the friend's Frostbolt, as
        /// prints.py writes them from the client data.
        std::vector<SpellPrint> const& AuraMasteryPrints()
        {
            static std::vector<SpellPrint> const prints = HolyPrints(
            {
// 31821: 26 fields, fnv 41fdf650
{ 31821, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.EffectSpellClassMask.Flags", 68719476808 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 64364: 72 fields, fnv d4dfd2b6
{ 64364, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 149 }, { "eff0.EffectBasePoints", 1000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.EffectMiscValue_1", 15 }, { "eff0.EffectRadiusIndex_0", 23 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 65 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 26 }, { "eff1.EffectRadiusIndex_0", 23 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 65 }, { "eff2.EffectAura", 77 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 9 }, { "eff2.EffectRadiusIndex_0", 23 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 1766: 26 fields, fnv 4daf6710
{ 1766, { { "eff0.present", 1 }, { "eff0.Effect", 68 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 26 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 15487: 26 fields, fnv 3204750c
{ 15487, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 27 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 116: 72 fields, fnv e7ba11a7
{ 116, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 17 }, { "eff1.EffectBonusCoefficient", 1064396915 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 3 }, { "eff1.EffectRealPointsPerLevel", 1056964608 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 118 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
            });
            return prints;
        }

        /// The fingerprints of what scenario 2152 reaches beyond the base prints: what the Retribution path with
        /// Communion holds, as prints.py writes them from the client data.
        std::vector<SpellPrint> const& AurasMovedPrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
            {
// 20271: 26 fields, fnv cea984e9
{ 20271, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 31804: 26 fields, fnv f546586c
{ 31804, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1046764061 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 54158: 26 fields, fnv 78e37b50
{ 54158, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1048576000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 89901: 26 fields, fnv 54f2d9cc
{ 89901, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 89906: 26 fields, fnv 72e26b0b
{ 89906, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 24 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 85256: 26 fields, fnv a7931d17
{ 85256, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53503: 72 fields, fnv eb4c5ec7
{ 53503, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 237 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 238 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 55 }, { "eff2.EffectBasePoints", 8 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 20113: 26 fields, fnv 4beee85b
{ 20113, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 76672: 49 fields, fnv 553e62a0
{ 76672, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBonusCoefficient", 1074161254 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectSpellClassMask.Flags", 33554432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 210 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 96172: 26 fields, fnv 35fff313
{ 96172, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 31868: 72 fields, fnv dc3f4837
{ 31868, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 1548112374005760 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 1548112374005760 }, { "eff1.EffectSpellClassMask.Flags2", 532480 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 231 }, { "eff2.EffectBasePoints", 300 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 94686 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 94686: 26 fields, fnv 14bec0ba
{ 94686, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 2147483648 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 87175: 26 fields, fnv d89d18bb
{ 87175, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.EffectSpellClassMask.Flags", 8388608 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 20175: 49 fields, fnv 84097c7e
{ 20175, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -120000 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 128 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 4000 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectSpellClassMask.Flags", 16 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 87461: 26 fields, fnv fe60eb15
{ 87461, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 1266637395197952 }, { "eff0.EffectSpellClassMask.Flags2", 540672 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 31876: 72 fields, fnv 08b1de6e
{ 31876, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 12 }, { "eff1.EffectSpellClassMask.Flags2", 4096 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 79 }, { "eff2.EffectBasePoints", 2 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 57669: 26 fields, fnv b2f8c526
{ 57669, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 24 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S2150 `paladin-aura-mastery-silence`: a level 85 human paladin on the Holy path with Aura Mastery (31821), a
         * mage friend (level 85, in his group, eight yards to his left, taught Frostbolt) and the Camel three yards ahead, which is the
         * enemy: it casts the Kick and the Silence at the friend (a second player of his race is on his side whatever
         * faction a cast gives him, so a player cannot be the enemy). Concentration Aura's text and Aura Mastery's
         * text: "Causes your Concentration Aura to make all affected targets immune to Silence and Interrupt effects".
         * Four steps:
         *  - 0 (1.5 s): Concentration Aura entered (a triggered self-cast);
         *  - 1 (1.5 s): Aura Mastery cast as the cast handler makes it; the immunity aura 64364 on him is read;
         *  - 2 (6 s, 1.5 s after Aura Mastery, so the area aura has reached the friend): the friend's holder of 64364
         *    from him is read, the friend starts Frostbolt at the Camel, the enemy's Kick (1766) is cast at him
         *    (whether he still casts), then the enemy's Silence (15487) (whether he holds a silence);
         *  - 3 (1 s, 7.5 s after Aura Mastery, 1.5 s after it ended): the same, with the friend's silence taken off
         *    first (the 5 s school lock a Kick leaves in step 2, where it lands, has run out by then).
         * Kick carries the interrupt mechanic (26) on its effect and Silence the silence mechanic (9) on the spell, so
         * the immunity refuses the effect of the first (UnitAuras::IsImmuneToSpellEffect) and the whole of the second
         * (UnitAuras::IsImmuneToSpell). 64364's three effects are raid area auras of 40 yards: a reduction of pushback
         * and the two immunities.
         *
         * `auraMastery`: `him=<64364>,friend=<64364>/<interrupted>/<silenced>,late=<64364>/<interrupted>/<silenced>`
         * (yes or no each): his own 64364 in step 2, the friend's holder of 64364, whether the Kick took his Frostbolt, whether he holds a silence, in
         * step 2 and in step 3. OK at `him=yes,friend=yes/no/no,late=no/yes/yes`: the immunity stands on him and the friend while Aura
         * Mastery lasts and he is neither interrupted nor silenced, and after its 6 seconds he is both. The record puts
         * no 64364 on anyone, so it reads `him=no,friend=no/yes/yes,late=no/yes/yes` (BUG). INVALID when the friend was not
         * staged, the Kick or the Silence did not land in step 3 (the control: nothing protects the friend then), Concentration Aura or Aura Mastery did not hold, or the friend's Frostbolt did not start.
         */
        class PaladinAuraMasterySilence : public PaladinHolyScenario
        {
        public:
            PaladinAuraMasterySilence() : PaladinHolyScenario("paladin-aura-mastery-silence", 2150, "auraMastery") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return PaladinTalents(HolyDeepPath()); }

            void AfterStage(Player& p) override
            {
                m_friend = ObjectGuid();
                if (Player* mate = FriendCaster(CLASS_MAGE, kFriendLevel))
                {
                    StagePlan plan;
                    plan.level = p.getLevel();
                    plan.spells = std::vector<uint32>{ kFrostboltId };
                    if (StagePlayer(*mate, plan))
                    {
                        SetMana(*mate, mate->GetMaxPower(POWER_MANA));
                        PlaceAt(p, *mate, kFriendYards, 90.0f);
                        m_friend = mate->GetObjectGuid();
                    }
                }
                m_rec.Note(std::string("the friend ") + (m_friend ? "staged" : "not staged"));
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kAuraMs), Wait(kAreaMs), Wait(kLateMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override { return AuraMasteryPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    // every roll of the act was made by its read: what is left armed is dropped
                    DropForced();
                    if (k == kSteps - 1 && p)
                    {
                        GroupBreak(*p);
                    }
                    return;
                }
                if (!p || !camel)
                {
                    return;
                }
                Player* mate = m_friend ? sPlayerRegistry.Find(m_friend) : NULL;
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["staged"] = mate ? 1 : 0;
                if (!mate)
                {
                    return;
                }
                switch (k)
                {
                    case kConcentrationStep:
                        reads["entered"] = EnterAura(*p, kConcentrationAuraId).held ? 1 : 0;
                        break;
                    case kMasteryStep:
                        ReadyAgain(*p, kAuraMasteryId);
                        reads["cast"] = int64(CastAsHandler(p, kAuraMasteryId, p, uint8(k + 1)));
                        reads["mastery"] = Holds(p, kAuraMasteryId);
                        reads["him"] = Holds(p, kImmunityId);
                        break;
                    case kRaidStep:
                    case kLateStep:
                        Strike(reads, k, *p, *camel, *mate);
                        break;
                    default:
                        break;
                }
                m_rec.Note("step " + U(k + 1) + ": 64364 on him " + Word(Holds(p, kImmunityId) == 1) + ", on the friend " +
                           Word(HoldersFrom(*mate, kImmunityId, p->GetObjectGuid()) > 0));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (Kept(st, kConcentrationStep, "staged") != 1)
                {
                    return "INVALID(the friend was not staged)";
                }
                if (Kept(st, kConcentrationStep, "entered") != 1 || Kept(st, kMasteryStep, "cast") <= 0 ||
                    Kept(st, kMasteryStep, "mastery") != 1)
                {
                    return "INVALID(Concentration Aura did not hold or Aura Mastery was not cast)";
                }
                if (Kept(st, kRaidStep, "started") != 1 || Kept(st, kLateStep, "started") != 1)
                {
                    return "INVALID(the friend's Frostbolt did not start)";
                }
                // the control: with Aura Mastery gone nothing protects the friend, so both must land; if either does not,
                // the early phase proves nothing
                if (Kept(st, kLateStep, "interrupted") != 1 || Kept(st, kLateStep, "silenced") != 1)
                {
                    return "INVALID(the control failed: after Aura Mastery ended the Kick interrupted " +
                           U(uint32(Kept(st, kLateStep, "interrupted") == 1 ? 1 : 0)) + " and the Silence silenced " +
                           U(uint32(Kept(st, kLateStep, "silenced") == 1 ? 1 : 0)) + " of the friend)";
                }
                std::string const value =
                    std::string("him=") + YesNo(Kept(st, kRaidStep, "him")) + ",friend=" +
                    YesNo(Kept(st, kRaidStep, "friend64364")) + "/" +
                    YesNo(Kept(st, kRaidStep, "interrupted")) + "/" + YesNo(Kept(st, kRaidStep, "silenced")) +
                    ",late=" + YesNo(Kept(st, kLateStep, "friend64364")) + "/" +
                    YesNo(Kept(st, kLateStep, "interrupted")) + "/" + YesNo(Kept(st, kLateStep, "silenced"));
                bool const ok = value == "him=yes,friend=yes/no/no,late=no/yes/yes";
                std::string const detail =
                    "while Aura Mastery lasts the aura 64364 is on him and on the friend and the Camel's Kick (an effect "
                    "of the interrupt mechanic) and Silence (a spell of the silence mechanic) do nothing to the friend's "
                    "cast; 1.5 seconds after it ended the friend is interrupted and silenced";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The friend starts Frostbolt at the Camel, then the Camel's Kick and the Camel's Silence are cast at him;
            /// kept: `friend64364`, `him`, `started`, `interrupted` (the Kick ended his cast), `silenced`. His silence,
            /// his cast, his cooldowns of what he casts and his diminishing returns (the Kick counts in the group of the
            /// silences) are cleared first, so that each phase starts the same.
            void Strike(std::map<std::string, int64>& reads, uint32 k, Player& p, Creature& camel, Player& mate)
            {
                mate.Casting().InterruptNonMeleeSpells(false);
                mate.Auras().RemoveAurasDueToSpell(kSilenceId);
                mate.Auras().ClearDiminishings();
                ReadyAgain(mate, kFrostboltId);
                SetMana(mate, mate.GetMaxPower(POWER_MANA));
                reads["friend64364"] = HoldersFrom(mate, kImmunityId, p.GetObjectGuid()) > 0 ? 1 : 0;
                reads["him"] = Holds(&p, kImmunityId);
                reads["started"] =
                    CastAsHandler(&mate, kFrostboltId, &camel, uint8(k + 1)) != 0 && CastsNow(mate, kFrostboltId) == 1 ? 1 : 0;
                EnemyCastsAt(camel, mate, kKickId);
                reads["interrupted"] = reads["started"] == 1 && CastsNow(mate, kFrostboltId) == 0 ? 1 : 0;
                EnemyCastsAt(camel, mate, kSilenceId);
                reads["silenced"] = mate.Auras().HasAuraType(SPELL_AURA_MOD_SILENCE) ? 1 : 0;
            }

            static constexpr uint32 kFriendLevel = 85;
            static constexpr float kFriendYards = 8.0f;
            static constexpr uint32 kAuraMs = 1500;
            static constexpr uint32 kAreaMs = 1500;
            static constexpr uint32 kLateMs = 6000;
            static constexpr uint32 kEndMs = 1000;
            static constexpr uint32 kConcentrationStep = 0;
            static constexpr uint32 kMasteryStep = 1;
            static constexpr uint32 kRaidStep = 2;
            static constexpr uint32 kLateStep = 3;
            static constexpr size_t kSteps = 4;

            ObjectGuid m_friend;
        };

        /**
         * S2151 `paladin-aura-mastery-follows`: a level 85 human paladin on the Holy path with Aura Mastery, the Camel
         * three yards ahead. Four steps:
         *  - 0 (1.5 s): Concentration Aura entered;
         *  - 1 (1.5 s): Aura Mastery cast as the cast handler makes it;
         *  - 2 (1.5 s): Devotion Aura entered over Concentration Aura (the paladin's auras replace each other);
         *  - 3 (1 s): Concentration Aura entered again, 3 seconds after Aura Mastery.
         * The immunity aura 64364 has no duration of its own: it follows the aura that is up for the 6 seconds of Aura
         * Mastery, so it is gone under Devotion Aura and back under Concentration Aura. At each of the last three
         * moments (right after the act of steps 1, 2 and 3) it is read, and the holders on him of the three overflow
         * casts 63510, 63514 and 63531 which every paladin aura makes beside itself.
         *
         * `auraMasteryFollows`: `64364=<yes or no>/<>/<>,overflow=<63510><63514><63531>/<>/<>` (the holders on him, a
         * digit each, at the three moments). OK at `64364=yes/no/yes,overflow=111/111/111`: the immunity aura is on him
         * under Concentration Aura with Aura Mastery up, off under Devotion Aura and back under Concentration Aura, and
         * each aura has its three overflow holders once. The record puts no 64364 on him: `64364=no/no/no,
         * overflow=111/111/111` (BUG). INVALID when Concentration Aura, Devotion Aura or Aura Mastery did not hold.
         */
        class PaladinAuraMasteryFollows : public PaladinHolyScenario
        {
        public:
            PaladinAuraMasteryFollows() : PaladinHolyScenario("paladin-aura-mastery-follows", 2151, "auraMasteryFollows") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return PaladinTalents(HolyDeepPath()); }

            std::vector<Step> Steps() const override
            {
                return { Wait(kAuraMs), Wait(kAuraMs), Wait(kAuraMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override { return AuraMasteryPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    DropForced();
                    return;
                }
                if (!p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                switch (k)
                {
                    case kConcentrationStep:
                        reads["entered"] = EnterAura(*p, kConcentrationAuraId).held ? 1 : 0;
                        return;
                    case kMasteryStep:
                        ReadyAgain(*p, kAuraMasteryId);
                        reads["cast"] = int64(CastAsHandler(p, kAuraMasteryId, p, uint8(k + 1)));
                        reads["mastery"] = Holds(p, kAuraMasteryId);
                        break;
                    case kDevotionStep:
                        reads["entered"] = EnterAura(*p, kDevotionAuraId).held ? 1 : 0;
                        break;
                    default:
                        reads["entered"] = EnterAura(*p, kConcentrationAuraId).held ? 1 : 0;
                        break;
                }
                reads["64364"] = Holds(p, kImmunityId);
                reads["overflow"] = OverflowDigits(*p, ObjectGuid());
                reads["mastery"] = Holds(p, kAuraMasteryId);
                m_rec.Note("step " + U(k + 1) + ": 64364 " + Word(reads["64364"] == 1) + ", overflow holders " +
                           U(uint32(reads["overflow"])) + ", Aura Mastery " + Word(reads["mastery"] == 1));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (Kept(st, kConcentrationStep, "entered") != 1 || Kept(st, kMasteryStep, "cast") <= 0 ||
                    Kept(st, kDevotionStep, "entered") != 1 || Kept(st, kBackStep, "entered") != 1 ||
                    Kept(st, kBackStep, "mastery") != 1)
                {
                    return "INVALID(an aura did not hold or Aura Mastery was not cast or did not last to step 3)";
                }
                std::string const value =
                    std::string("64364=") + YesNo(Kept(st, kMasteryStep, "64364")) + "/" +
                    YesNo(Kept(st, kDevotionStep, "64364")) + "/" + YesNo(Kept(st, kBackStep, "64364")) + ",overflow=" +
                    Digits(Kept(st, kMasteryStep, "overflow")) + "/" + Digits(Kept(st, kDevotionStep, "overflow")) + "/" +
                    Digits(Kept(st, kBackStep, "overflow"));
                bool const ok = value == "64364=yes/no/yes,overflow=111/111/111";
                std::string const detail =
                    "the immunity aura 64364 follows the aura that is up for the 6 seconds of Aura Mastery: on him under "
                    "Concentration Aura, gone under Devotion Aura and on him again when Concentration Aura is back; each "
                    "aura has one holder of each of its three overflow casts";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// `digits` (a count of three digits as OverflowDigits keeps it) as text, three characters.
            static std::string Digits(int64 digits)
            {
                std::string text = std::to_string(digits < 0 ? 0 : digits);
                while (text.size() < 3)
                {
                    text = "0" + text;
                }
                return text;
            }

            static constexpr uint32 kAuraMs = 1500;
            static constexpr uint32 kEndMs = 1000;
            static constexpr uint32 kConcentrationStep = 0;
            static constexpr uint32 kMasteryStep = 1;
            static constexpr uint32 kDevotionStep = 2;
            static constexpr uint32 kBackStep = 3;
            static constexpr size_t kSteps = 4;
        };

        /**
         * S2152 `paladin-auras-moved`: a level 85 human paladin on the Retribution path with Communion (31876, as scenario
         * 2069 stages it), a paladin friend (level 85, in his group, four yards to his side) and the Camel. Eleven steps
         * of 1.5 s, each of the five auras (Devotion Aura 465, Retribution Aura 7294, Concentration Aura 19746,
         * Resistance Aura 19891, Crusader Aura 32223) in two:
         *  - even (2i): the aura before it was dropped, the holders of the three overflow casts (63510, 63514, 63531) on
         *    him and on the friend read once more; his auras and overflows taken off and the aura entered, the holders on
         *    him read;
         *  - odd (2i+1): the holders on the friend read (the area auras reached him) and the amount of the second effect
         *    of his 63531, which carries Communion's 3 percent for the raid; his aura dropped (it and the overflows).
         * Step 10 reads the last aura's drop.
         *
         * `aurasMoved`: `auras=<own>:<friend>:<after>/...,raid=+<amount>/...`: for each aura, in the order of the five, the
         * overflow holders on him (a digit each for 63510, 63514, 63531), those on the friend, and the six digits of
         * both after the aura was dropped; then the friend's amount of the second effect of 63531. OK at
         * `auras=111:111:000000/111:111:000000/111:111:000000/111:111:000000/111:111:000000,raid=+3/+3/+3/+3/+3`: each
         * aura casts its three overflows beside itself, they reach the friend, go with the aura, and Communion's 3
         * percent rides on 63531 under every aura. A guard: the base and the head read the same line.
         */
        class PaladinAurasMoved : public PaladinProofScenario
        {
        public:
            PaladinAurasMoved() : PaladinProofScenario("paladin-auras-moved", 2152, "aurasMoved") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return PaladinTalents(Appended(RetPath(), { kCommunionId }));
            }

            void AfterStage(Player& /*p*/) override
            {
                m_friend = ObjectGuid();
                if (Player* mate = FriendCaster(CLASS_PALADIN, kFriendLevel))
                {
                    m_friend = mate->GetObjectGuid();
                }
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k + 1 < kSteps; ++k)
                {
                    steps.push_back(Wait(kStepMs));
                }
                steps.push_back(Wait(kEndMs));
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return AurasMovedPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    DropForced();
                    if (k == kSteps - 1 && p)
                    {
                        GroupBreak(*p);
                    }
                    return;
                }
                Player* mate = m_friend ? sPlayerRegistry.Find(m_friend) : NULL;
                if (!p || !camel || !mate)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["friend"] = 1;
                if (k % 2 == 0)
                {
                    if (k > 0)
                    {
                        reads["after"] = OverflowDigits(*p, ObjectGuid()) * 1000 + OverflowDigits(*mate, p->GetObjectGuid());
                    }
                    if (k / 2 < kAuraCount)
                    {
                        ClearAuras(*p);
                        AuraRead const read = EnterAura(*p, kAuras[k / 2]);
                        reads["held"] = read.held ? 1 : 0;
                        reads["own"] = OverflowDigits(*p, ObjectGuid());
                    }
                }
                else
                {
                    reads["friendHolds"] = OverflowDigits(*mate, p->GetObjectGuid());
                    reads["raid"] = AmountAt(mate->Auras().GetSpellAuraHolder(kOverflowIds[2], p->GetObjectGuid()),
                                             EFFECT_INDEX_1);
                    ClearAuras(*p);
                }
                m_rec.Note("step " + U(k + 1) + ": he holds " + U(uint32(OverflowDigits(*p, ObjectGuid()))) +
                           " of the overflows, the friend " + U(uint32(OverflowDigits(*mate, p->GetObjectGuid()))));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (Kept(st, 0, "friend") != 1)
                {
                    return "INVALID(the friend was not staged)";
                }
                std::string auras;
                std::string raid;
                bool ok = true;
                for (uint32 i = 0; i < kAuraCount; ++i)
                {
                    if (Kept(st, 2 * i, "held") != 1)
                    {
                        return "INVALID(an aura did not hold: " + U(kAuras[i]) + ")";
                    }
                    int64 const own = Kept(st, 2 * i, "own");
                    int64 const mate = Kept(st, 2 * i + 1, "friendHolds");
                    int64 const after = Kept(st, 2 * i + 2, "after");
                    int64 const amount = Kept(st, 2 * i + 1, "raid");
                    auras += (i ? "/" : "") + Padded(own, 3) + ":" + Padded(mate, 3) + ":" + Padded(after, 6);
                    raid += (i ? "/" : "") + (amount < 0 ? std::string("none") : "+" + std::to_string(amount));
                    ok = ok && own == 111 && mate == 111 && after == 0 && amount == kRaidPercent;
                }
                std::string const value = "auras=" + auras + ",raid=" + raid;
                std::string const detail =
                    "each paladin aura casts the three overflows beside itself, they reach a friend of his group and "
                    "go with the aura, and Communion's 3 percent for the raid is on the second effect of 63531 under "
                    "every aura";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// `value` as text of `width` characters, zeros in front.
            static std::string Padded(int64 value, size_t width)
            {
                std::string text = std::to_string(value < 0 ? 0 : value);
                while (text.size() < width)
                {
                    text = "0" + text;
                }
                return text;
            }

            /// The amount of `holder`'s aura at `eff`; -1 for no holder or no aura there.
            static int64 AmountAt(SpellAuraHolder const* holder, SpellEffectIndex eff)
            {
                Aura const* aura = holder ? holder->GetAuraByEffectIndex(eff) : NULL;
                return aura ? int64(aura->GetModifier()->m_amount) : -1;
            }

            /// Every aura of the five and every overflow holder taken off `unit`.
            static void ClearAuras(Unit& unit)
            {
                for (uint32 aura : kAuras)
                {
                    unit.Auras().RemoveAurasDueToSpell(aura);
                }
                for (uint32 overflow : kOverflowIds)
                {
                    unit.Auras().RemoveAurasDueToSpell(overflow);
                }
                unit.Auras().RemoveAurasDueToSpell(kImmunityId);
            }

            static constexpr uint32 kAuraCount = 5;
            /// Devotion, Retribution, Concentration, Resistance and Crusader.
            static constexpr uint32 kAuras[kAuraCount] = { 465, 7294, 19746, 19891, 32223 };
            /// The percent Communion's second effect adds to the raid's damage, as 2069 reads it.
            static constexpr int64 kRaidPercent = 3;
            static constexpr uint32 kFriendLevel = 85;
            static constexpr uint32 kStepMs = 1500;
            static constexpr uint32 kEndMs = 1000;
            static constexpr size_t kSteps = 2 * kAuraCount + 1;

            ObjectGuid m_friend;
        };
    }

    void RegisterPaladinAuraMasteryScenarios(Runner& r)
    {
        r.Register(new PaladinAuraMasterySilence());
        r.Register(new PaladinAuraMasteryFollows());
        r.Register(new PaladinAurasMoved());
    }
}
