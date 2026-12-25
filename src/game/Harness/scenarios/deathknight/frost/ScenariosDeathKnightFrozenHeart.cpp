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

#include "Harness/scenarios/deathknight/DeathKnightScenarioHelpers.h"

#include "entities/unit/UnitCombat.h"

#include <cmath>
#include <cstdlib>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosDeathKnightFrozenHeart.cpp
 * @brief Frozen Heart's scenario: the mastery's Frost damage with its fraction (2310).
 */

namespace Harness
{
    namespace
    {
        /// The fingerprints beyond the base prints, as prints.py writes them from the client data.
        std::vector<SpellPrint> const& FrozenHeartPrints()
        {
            static std::vector<SpellPrint> const prints = DeathKnightPrints(
            {
// 77514: 49 fields, fnv fba6ea8f
{ 77514, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBonusCoefficient", 1073741824 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 16 }, { "eff0.EffectSpellClassMask.Flags", 1125918966286 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 200 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 86471: 26 fields, fnv d7de8265
{ 86471, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 318 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 55061: 26 fields, fnv eb9c592d
{ 55061, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.EffectSpellClassMask.Flags", 8589934598 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 49184: 72 fields, fnv e5f57413
{ 49184, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 150 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 14684919 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 197 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 17 }, { "eff1.EffectRadiusIndex_0", 13 }, { "eff1.EffectSpellClassMask.Flags", 12589815 }, { "eff1.ImplicitTarget_0", 53 }, { "eff1.ImplicitTarget_1", 16 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 50 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags", 4194437 }, { "eff2.EffectIndex", 2 } } },
// 49143: 49 fields, fnv f6964980
{ 49143, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 87 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 130 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 50887: 26 fields, fnv 9d24d2e6
{ 50887, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 319 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 54637: 49 fields, fnv 6f476ebc
{ 54637, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 249 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_1", 3 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 249 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_1", 3 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S2310 `deathknight-frozen-heart-fraction`: a level 85 human death knight whose primary tree is Frost (Icy
         * Reach, which teaches Frozen Heart 77514: 2.0 percent Frost damage for every point of mastery) learns his
         * Mastery passive (86471: 8 points) and takes 174 mastery rating (0.97 points at level 85).
         *
         * `points=<hundredths of a point>,shown=<the aura's amount>,spell=<n>,melee=<n>,field=<with>/<after>`: 10000
         * damage through the done step for Howling Blast (the magic path) and Frost Strike (the weapon path), each
         * taken as the difference of the done step at 110000 and at 10000, over ten, so that flat bonuses drop out.
         * `field` is the client's Frost damage percent field (PLAYER_FIELD_MOD_DAMAGE_DONE_PCT) in ten thousandths:
         * with the rating on, then after the rating has been taken off and put on 100 times and Frozen Heart taken off
         * him. OK where spell, melee and the first field are 10000 raised by 2.0 percent a point with its fraction and
         * the last field is back at 10000; BUG where the fraction is cut to the shown percent or a change left a
         * remainder on the field.
         */
        class DeathKnightFrozenHeartFraction : public DeathKnightProofScenario
        {
        public:
            DeathKnightFrozenHeartFraction()
                : DeathKnightProofScenario("deathknight-frozen-heart-fraction", 2310, "deathknightFrozenHeart") {}

        protected:
            std::vector<SpellPrint> Prints() const override { return FrozenHeartPrints(); }
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return DeathKnightTalents({ kIcyReach });
            }
            std::vector<uint32> SpellsLearnedLater() const override { return { kMasteryPassive }; }

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= 1)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                p->learnSpell(kMasteryPassive, false);
                p->ApplyRatingMod(CR_MASTERY, kMasteryRating, true);
                reads["learned"] = p->HasSpell(kMasteryPassive) ? 1 : 0;
                float const points = p->GetFloatValue(PLAYER_MASTERY);
                reads["points"] = int64(std::lround(points * 100.0f));
                reads["shown"] = AmountOf(*p, kFrozenHeart, EFFECT_INDEX_0);
                SpellEntry const* blast = sSpellStore.LookupEntry(kHowlingBlast);
                SpellEntry const* strike = sSpellStore.LookupEntry(kFrostStrike);
                reads["spells"] = blast && strike ? 1 : 0;
                if (!blast || !strike)
                {
                    return;
                }
                UnitCombat& combat = p->Combat();
                WeaponAttackType const hand = BASE_ATTACK;
                reads["spell"] = Raised(combat.SpellDamageBonusDone(camel, blast, kLow, SPELL_DIRECT_DAMAGE),
                                       combat.SpellDamageBonusDone(camel, blast, kHigh, SPELL_DIRECT_DAMAGE));
                reads["melee"] = Raised(combat.MeleeDamageBonusDone(camel, kLow, hand, strike, SPELL_DIRECT_DAMAGE),
                                       combat.MeleeDamageBonusDone(camel, kHigh, hand, strike, SPELL_DIRECT_DAMAGE));
                reads["field"] = FrostField(*p);
                for (uint32 change = 0; change < kRatingChanges; ++change)
                {
                    p->ApplyRatingMod(CR_MASTERY, kMasteryRating, false);
                    p->ApplyRatingMod(CR_MASTERY, kMasteryRating, true);
                }
                p->Auras().RemoveAurasDueToSpell(kFrozenHeart);
                reads["after"] = FrostField(*p);
                m_rec.Note("mastery " + std::to_string(reads["points"]) + " hundredths, Frozen Heart shows " +
                           std::to_string(reads["shown"]) + ", 10000 done reads " + std::to_string(reads["spell"]) +
                           " and " + std::to_string(reads["melee"]) + "; his Frost percent field " +
                           std::to_string(reads["field"]) + ", " + std::to_string(reads["after"]) + " after " +
                           std::to_string(kRatingChanges) + " rating changes and the aura off");
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, 1))
                {
                    return "BUG(the step did not run)";
                }
                if (Kept(st, 0, "learned") != 1 || Kept(st, 0, "spells") != 1 || Kept(st, 0, "shown") < 0 ||
                    Kept(st, 0, "points") <= 800)
                {
                    return "INVALID(his mastery passive, its rating or Frozen Heart did not hold)";
                }
                int64 const points = Kept(st, 0, "points");
                // 2.0 percent a point, the points read in hundredths: 10000 + 10000 * 2 * points / 10000
                int64 const want = 10000 + 2 * points;
                int64 const spell = Kept(st, 0, "spell");
                int64 const melee = Kept(st, 0, "melee");
                std::string const value = "points=" + std::to_string(points) +
                                          ",shown=" + std::to_string(Kept(st, 0, "shown")) +
                                          ",spell=" + std::to_string(spell) + ",melee=" + std::to_string(melee) +
                                          ",field=" + std::to_string(Kept(st, 0, "field")) + "/" +
                                          std::to_string(Kept(st, 0, "after"));
                bool const ok = std::llabs(spell - want) <= 1 && std::llabs(melee - want) <= 1 &&
                                std::llabs(Kept(st, 0, "field") - want) <= 1 && Kept(st, 0, "after") == 10000;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Frost damage rises by 2.0 percent a point, fraction kept, and nothing is left on the field)";
            }

        private:
            /// The done step's rise for 100000 more damage, per 10000 of it.
            static int64 Raised(uint32 low, uint32 high) { return (int64(high) - int64(low) + 5) / 10; }

            /// His client's Frost damage percent field, 1.0 with nothing on it, in ten thousandths.
            static int64 FrostField(Player const& p)
            {
                float const percent = p.GetFloatValue(PLAYER_FIELD_MOD_DAMAGE_DONE_PCT + SPELL_SCHOOL_FROST);
                return int64(std::lround(percent * 10000.0f));
            }

            static constexpr uint32 kFrozenHeart = 77514;
            static constexpr uint32 kMasteryPassive = 86471;    ///< aura 318 MASTERY, 8 points; the stage teaches none
            static constexpr uint32 kIcyReach = 55061;          ///< a first-tier Frost talent: the tree is Frost
            static constexpr uint32 kHowlingBlast = 49184;
            static constexpr uint32 kFrostStrike = 49143;
            static constexpr int32 kMasteryRating = 174;        ///< 179.28 rating a point at level 85
            static constexpr uint32 kLow = 10000;
            static constexpr uint32 kHigh = 110000;
            static constexpr uint32 kRatingChanges = 100;
            static constexpr uint32 kActMs = 1500;
        };
    }

    void RegisterDeathKnightFrozenHeartScenarios(Runner& r)
    {
        r.Register(new DeathKnightFrozenHeartFraction());
    }
}
