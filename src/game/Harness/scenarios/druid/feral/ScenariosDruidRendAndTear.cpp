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

#include "Harness/scenarios/druid/DruidScenarioHelpers.h"
#include "data/dbc/DBCStores.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosDruidRendAndTear.cpp
 * @brief Rend and Tear (2472) and Predatory Strikes (2473).
 */

namespace Harness
{
    namespace
    {
        /// What both scenarios share: a Feral druid with one talent and the critical chance read by rolls.
        class DruidFeralCritScenario : public DruidProofScenario
        {
        public:
            DruidFeralCritScenario(char const* name, int order, char const* ownCategory)
                : DruidProofScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kCamelHealth = 1000000;
            static constexpr uint32 kActMs = 1500;

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            /// Whether each of 1000 rolls of `spell` at the Camel crits when his critical chance field is `field`; the
            /// field is put back.
            static int64 AllCrit(Player& p, Creature& camel, uint32 spell, float field)
            {
                SpellEntry const* entry = sSpellStore.LookupEntry(spell);
                if (!entry)
                {
                    return -1;
                }
                float const kept = p.GetFloatValue(PLAYER_CRIT_PERCENTAGE);
                p.SetFloatValue(PLAYER_CRIT_PERCENTAGE, field);
                DropForced();
                uint32 crits = 0;
                for (uint32 n = 0; n < kRolls; ++n)
                {
                    crits += p.Combat().IsSpellCrit(&camel, entry, SPELL_SCHOOL_MASK_NORMAL, BASE_ATTACK) ? 1u : 0u;
                }
                p.SetFloatValue(PLAYER_CRIT_PERCENTAGE, kept);
                return crits == kRolls ? 1 : 0;
            }

        private:
            static constexpr uint32 kRolls = 1000;
        };

        /**
         * S2472 `druid-rend-and-tear`: a level 85 Feral druid with Rend and Tear (48434) and a Camel without armor
         * that faces away from him, his weapon damage held to one value and attack power at 10000. Every strike is
         * triggered, hits and does not crit. `shred` (Cat Form) and `maul` (Bear Form): what the strike takes from the
         * Camel with his Rake on it, in percent of what it takes without. `bite`: whether 1000 rolls of Ferocious Bite
         * all crit on the bleeding Camel at a critical chance field of 74 and of 75.
         *
         * OK at `shred=120,maul=120,bite=0/1`: 20% more damage and 25 points of critical chance on a bleeding target.
         * BUG `shred=100,maul=100,bite=0/0`.
         */
        class DruidRendAndTear : public DruidFeralCritScenario
        {
        public:
            DruidRendAndTear() : DruidFeralCritScenario("druid-rend-and-tear", 2472, "druidRendAndTear") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kFeral, { kRendAndTear });
            }

            std::vector<uint32> KitSpells() const override { return { kCat, kBear, kRake, kShred, kMaul, kBite }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 48434: 49 fields, fnv b39da359
{ 48434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 34816 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 768: 72 fields, fnv 1e7e342b
{ 768, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 23 }, { "eff2.EffectAuraPeriod", 5000 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 3025: 26 fields, fnv 1b2f1172
{ 3025, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5487: 72 fields, fnv 0ad8ba6e
{ 5487, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 142 }, { "eff2.EffectBasePoints", 120 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 1 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 1178: 26 fields, fnv 708e0e18
{ 1178, { { "eff0.present", 0 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 137 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 2 }, { "eff1.EffectMiscValue_1", 4 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 21178: 49 fields, fnv 6307d4e3
{ 21178, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 10 }, { "eff0.EffectBasePoints", 400 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 49 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 1822: 72 fields, fnv 9b1da763
{ 1822, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 3 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 80 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 5221: 72 fields, fnv 199fab74
{ 5221, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBasePoints", 24 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 80 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 425 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1079542546 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 6807: 49 fields, fnv 97c1bb95
{ 6807, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 18 }, { "eff0.EffectChainAmplitude", 1056964608 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 22568: 49 fields, fnv dab2c7d0
{ 22568, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 13 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1060320051 }, { "eff0.EffectDieSides", 17 }, { "eff0.EffectPointsPerResource", 1108344832 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 84840: 26 fields, fnv 2a1aaa36
{ 84840, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 17184063488 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                camel->SetMaxHealth(kCamelHealth * 50);
                camel->Place().Face(p->Where().BearingTo(camel->Where()));
                bool staged = p->Auras().HasAura(kRendAndTear) && !camel->Auras().HasAuraState(AURA_STATE_BLEEDING);
                int64 const shred = Lost(*p, *camel, kCat, kShred, staged);
                int64 const maul = Lost(*p, *camel, kBear, kMaul, staged);
                Lost(*p, *camel, kCat, kRake, staged);
                staged = staged && Holds(camel, kRake) && camel->Auras().HasAuraState(AURA_STATE_BLEEDING);
                reads["shred"] = Percent(Lost(*p, *camel, kCat, kShred, staged), shred);
                reads["maul"] = Percent(Lost(*p, *camel, kBear, kMaul, staged), maul);
                reads["bite74"] = AllCrit(*p, *camel, kBite, 74.0f);
                reads["bite75"] = AllCrit(*p, *camel, kBite, 75.0f);
                reads["staged"] = staged && shred > 0 && maul > 0 ? 1 : 0;
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1))
                {
                    return "BUG(the step did not run)";
                }
                if (Kept(st, 0, "staged") != 1)
                {
                    return "INVALID(the talent, a form, the attack power, a strike or the bleed did not hold)";
                }
                std::string const value = "shred=" + std::to_string(Kept(st, 0, "shred")) +
                                          ",maul=" + std::to_string(Kept(st, 0, "maul")) +
                                          ",bite=" + Slashed({ Kept(st, 0, "bite74"), Kept(st, 0, "bite75") });
                bool const ok = value == "shred=120,maul=120,bite=0/1";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "20% more Shred and Maul damage and 25% more Ferocious Bite crit on a bleeding target)";
            }

        private:
            static constexpr uint32 kRendAndTear = 48434;
            static constexpr uint32 kRake = 1822;
            static constexpr uint32 kShred = 5221;
            static constexpr uint32 kMaul = 6807;
            static constexpr uint32 kBite = 22568;
            static constexpr int32 kPower = 10000;

            static int64 Percent(int64 part, int64 whole)
            {
                return whole > 0 ? (part * 100 + whole / 2) / whole : -1;
            }

            /// One triggered cast of `spell` at the Camel in `form`, a plain hit; what the Camel loses at the cast.
            /// `staged` turns false when the form or the attack power did not hold.
            int64 Lost(Player& p, Creature& camel, uint32 form, uint32 spell, bool& staged)
            {
                staged = EnterForm(p, form) && StageAttackPower(p, kPower) && staged;
                HoldWeaponDamage(p);
                camel.SetHealth(camel.GetMaxHealth());
                NoArmor(camel);
                ReadyCast(p, spell);
                DropForced();
                Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                Force(p, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
                Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                p.CastSpell(&camel, spell, true);
                DropForced();
                p.Combat().AttackStop();
                int64 const lost = int64(camel.GetMaxHealth()) - int64(camel.GetHealth());
                m_rec.Note("spell " + U(spell) + " took " + std::to_string(lost));
                return lost;
            }
        };

        /**
         * S2473 `druid-predatory-strikes`: a level 85 Feral druid with Predatory Strikes (16974) at a critical chance
         * field of 50. `80` and `79`: the Camel's health in percent; each pair says whether 1000 rolls of Ravage (6785)
         * and of Ravage! (81170) all crit.
         *
         * OK at `80=1/1,79=0/0`: 50 points of critical chance at 80% health or more. BUG `80=0/0,79=0/0`.
         */
        class DruidPredatoryStrikes : public DruidFeralCritScenario
        {
        public:
            DruidPredatoryStrikes()
                : DruidFeralCritScenario("druid-predatory-strikes", 2473, "druidPredatoryStrikes") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kFeral, { kPredatoryStrikes });
            }

            std::vector<uint32> KitSpells() const override { return { kCat, kRavage }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 16974: 72 fields, fnv dda970f4
{ 16974, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 80 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 109 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectPointsPerResource", 1101004800 }, { "eff2.EffectSpellClassMask.Flags", 1152922054371049472 }, { "eff2.EffectTriggerSpell", 69369 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 69369: 49 fields, fnv bd2022e1
{ 69369, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 144115325783245409 }, { "eff0.EffectSpellClassMask.Flags2", 16809984 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", -100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 14 }, { "eff1.EffectSpellClassMask.Flags", 144115325783245409 }, { "eff1.EffectSpellClassMask.Flags2", 16809984 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 768: 72 fields, fnv 1e7e342b
{ 768, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 23 }, { "eff2.EffectAuraPeriod", 5000 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 3025: 26 fields, fnv 1b2f1172
{ 3025, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 6785: 72 fields, fnv 47137434
{ 6785, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 42 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 625 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1085494264 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 80 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 81170: 72 fields, fnv 47137434
{ 81170, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 42 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 625 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1085494264 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 80 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 84840: 26 fields, fnv 2a1aaa36
{ 84840, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 17184063488 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["staged"] = EnterForm(*p, kCat) && p->Auras().HasAura(kPredatoryStrikes) ? 1 : 0;
                camel->SetMaxHealth(kCamelHealth);
                camel->SetHealth(kCamelHealth / 100 * 80);
                reads["ravage80"] = AllCrit(*p, *camel, kRavage, 50.0f);
                reads["stampede80"] = AllCrit(*p, *camel, kStampede, 50.0f);
                camel->SetHealth(kCamelHealth / 100 * 79);
                reads["ravage79"] = AllCrit(*p, *camel, kRavage, 50.0f);
                reads["stampede79"] = AllCrit(*p, *camel, kStampede, 50.0f);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1))
                {
                    return "BUG(the step did not run)";
                }
                if (Kept(st, 0, "staged") != 1)
                {
                    return "INVALID(Cat Form or the talent did not hold)";
                }
                std::string const value = "80=" + Slashed({ Kept(st, 0, "ravage80"), Kept(st, 0, "stampede80") }) +
                                          ",79=" + Slashed({ Kept(st, 0, "ravage79"), Kept(st, 0, "stampede79") });
                bool const ok = value == "80=1/1,79=0/0";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "50% more Ravage and Ravage! crit at 80% health or more)";
            }

        private:
            static constexpr uint32 kPredatoryStrikes = 16974;
            static constexpr uint32 kRavage = 6785;
            static constexpr uint32 kStampede = 81170;
        };
    }

    void RegisterDruidRendAndTearScenarios(Runner& r)
    {
        r.Register(new DruidRendAndTear());
        r.Register(new DruidPredatoryStrikes());
    }
}
