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

#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosDruidRazorClaws.cpp
 * @brief Razor Claws, the Cat's mastery: the bleed damage (2470).
 */

namespace Harness
{
    namespace
    {
        /**
         * S2470 `druid-razor-claws`: a level 85 Feral druid in Cat Form with 10000 attack power and a weapon held to
         * one value shreds the Camel, which turns its back, then learns his Mastery passive (86470: 8 points, which
         * Razor Claws 77493 takes at 3.125 percent a point). He rips at 5 combo points, rips again with 100 mastery
         * rating (179.28 a point), rakes without the rating and shreds again. Last he takes the rating back, leaves Cat
         * Form and enters it again, which puts Razor Claws on anew, and rips.
         *
         * `rip`, `rated` and `shifted` are the tick of each Rip as its aura holds it, `rake` Rake's first hit, `shred`
         * whether the second Shred dealt what the first did. OK at
         * `rip=2365,rated=2397,shifted=2397,rake=1907,shred=same` (1892 x 1.25, 1892 x 1.26743, 1526 x 1.25); BUG
         * `rip=1892,rated=1892,shifted=1892,rake=1526,shred=same`.
         */
        class DruidRazorClaws : public DruidProofScenario
        {
        public:
            DruidRazorClaws() : DruidProofScenario("druid-razor-claws", 2470, "druidRazorClaws") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return TreeTalents(kFeral); }
            std::vector<uint32> SpellsLearnedLater() const override { return { kMasteryPassive }; }
            std::vector<Step> Steps() const override { return { Wait(1500) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 768: 72 fields, fnv 1e7e342b
{ 768, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 23 }, { "eff2.EffectAuraPeriod", 5000 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 3025: 26 fields, fnv 1b2f1172
{ 3025, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1079: 72 fields, fnv b2ae7100
{ 1079, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.EffectPointsPerResource", 1082130432 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 2 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 6 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 1822: 72 fields, fnv 9b1da763
{ 1822, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 3 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 80 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 5221: 72 fields, fnv 199fab74
{ 5221, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBasePoints", 24 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 80 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 425 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1079542546 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 33876: 72 fields, fnv 1ec77a41
{ 33876, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBasePoints", 99 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 255 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 15 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 285 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1080633065 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 77493: 49 fields, fnv 38813b41
{ 77493, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 276 }, { "eff0.EffectBonusCoefficient", 1078460416 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 15 }, { "eff0.EffectSpellClassMask.Flags", 4096 }, { "eff0.EffectSpellClassMask.Flags2", 2097152 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 313 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 84840: 26 fields, fnv 2a1aaa36
{ 84840, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 17184063488 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 86470: 26 fields, fnv d7de8265
{ 86470, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 318 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void AfterStage(Player& p) override
            {
                StagedDruidScenario::AfterStage(p);
                m_cat = EnterForm(p, kCat);
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k != 0 || !Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                camel->SetMaxHealth(kCamelHealth);
                camel->SetHealth(kCamelHealth);
                m_staged = NoArmor(*camel) && StageAttackPower(*p, 10000);
                HoldWeaponDamage(*p);
                int64 const plain = Shred(*p, *camel);
                p->learnSpell(kMasteryPassive, false);
                m_shown = AmountOf(*p, kRazorClaws, EFFECT_INDEX_0);
                m_rip = Rip(*p, *camel);
                p->ApplyRatingMod(CR_MASTERY, kMasteryRating, true);
                m_rated = Rip(*p, *camel);
                p->ApplyRatingMod(CR_MASTERY, kMasteryRating, false);
                camel->Auras().RemoveAurasDueToSpell(kRip);
                m_rake = Strike(*p, *camel, kRake);
                camel->Auras().RemoveAurasDueToSpell(kRake);
                m_plain = plain;
                m_masterful = Shred(*p, *camel);
                p->ApplyRatingMod(CR_MASTERY, kMasteryRating, true);
                m_staged = EnterForm(*p, 0) && EnterForm(*p, kCat) && StageAttackPower(*p, 10000) && m_staged;
                m_shifted = Rip(*p, *camel);
                m_rec.Note("Razor Claws shows " + std::to_string(m_shown) + "; Shred " + std::to_string(m_plain) +
                           " without the mastery and " + std::to_string(m_masterful) + " with it");
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1))
                {
                    return "BUG(the step did not run)";
                }
                if (!m_cat || !m_staged || m_shown < 0 || m_rip < 0 || m_rated < 0 || m_shifted < 0 || m_rake <= 0 ||
                    m_plain <= 0 || m_masterful <= 0)
                {
                    return "INVALID(Cat Form, the stage, Razor Claws, a Rip, the Rake or a Shred did not hold)";
                }
                std::string const value = "rip=" + std::to_string(m_rip) + ",rated=" + std::to_string(m_rated) +
                                          ",shifted=" + std::to_string(m_shifted) +
                                          ",rake=" + std::to_string(m_rake) + ",shred=" +
                                          (m_plain == m_masterful ? std::string("same") :
                                               std::to_string(m_plain) + "/" + std::to_string(m_masterful));
                bool const ok = value == "rip=2365,rated=2397,shifted=2397,rake=1907,shred=same";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Rip and Rake take 3.125 percent a mastery point, Shred takes none)";
            }

        private:
            static constexpr uint32 kRip = 1079;
            static constexpr uint32 kRake = 1822;
            static constexpr uint32 kShred = 5221;
            static constexpr uint32 kRazorClaws = 77493;
            static constexpr uint32 kMasteryPassive = 86470;    ///< aura 318 MASTERY, 8 points; the stage teaches none
            static constexpr int32 kMasteryRating = 100;        ///< 179.28 rating a point at level 85
            static constexpr uint32 kCamelHealth = 50000000;

            /// `spell` at the Camel, a plain hit armed; the direct damage it dealt, -1 when not exactly one hit.
            int64 Strike(Player& p, Creature& camel, uint32 spell)
            {
                ReadyCast(p, spell);
                p.setRegenTimer(REGEN_TIME_FULL);
                p.SetInFront(&camel);
                ArmStrike(p, Combat::ForcedOutcome::Hit);
                size_t const from = m_rec.Packets().size();
                p.CastSpell(&camel, spell, false);
                DropForced();
                p.Combat().AttackStop();
                std::vector<int64> const hits = DamagesSince(m_rec, from, p, spell);
                return hits.size() == 1 ? hits.front() : -1;
            }

            /// The same from behind: the Camel turns its back to him first.
            int64 Shred(Player& p, Creature& camel)
            {
                camel.Place().Face(p.Where().BearingTo(camel.Where()));
                return Strike(p, camel, kShred);
            }

            /// His Rip at 5 combo points; the amount of each tick as the aura holds it, -1 when there is none.
            static int64 Rip(Player& p, Creature& camel)
            {
                camel.Auras().RemoveAurasDueToSpell(kRip);
                ReadyCast(p, kRip);
                SetCombo(p, camel, 5);
                p.SetInFront(&camel);
                ArmStrike(p, Combat::ForcedOutcome::Hit);
                p.CastSpell(&camel, kRip, false);
                DropForced();
                p.Combat().AttackStop();
                return AmountOf(camel, kRip, EFFECT_INDEX_0, p.GetObjectGuid());
            }

            int64 m_shown = -1;
            int64 m_rip = -1;
            int64 m_rated = -1;
            int64 m_shifted = -1;
            int64 m_rake = -1;
            int64 m_plain = -1;
            int64 m_masterful = -1;
            bool m_cat = false;
            bool m_staged = false;
        };
    }

    void RegisterDruidRazorClawsScenarios(Runner& r)
    {
        r.Register(new DruidRazorClaws());
    }
}
