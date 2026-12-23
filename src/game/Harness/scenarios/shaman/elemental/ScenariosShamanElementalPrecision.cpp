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

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanElementalPrecision.cpp
 * @brief Elemental Precision's spell hit (1685): the rating counts the Spirit gained from items and effects, not his whole Spirit.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Elemental Precision rank 3 (30674) and of the Spirit elixir 89342, as prints.py writes them from
        /// the client data.
        std::vector<SpellPrint> const& ElementalPrecisionPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 30674: 49 fields, fnv 7f128cb9
                { 30674, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 28 }, { "eff0.EffectSpellClassMask.Flags", 3 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 220 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 128 }, { "eff1.EffectMiscValue_1", 4 }, { "eff1.EffectSpellClassMask.Flags", 576 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 89342: 26 fields, fnv bac20761
                { 89342, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 29 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 4 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1685 `shaman-elemental-precision-hit`: a level 85 dwarf shaman at 3000 spell power with no talent points, and a Camel
         * ten yards ahead. Elemental Precision rank 3 (30674: effect 1 is aura 220, spell hit rating from Spirit, 100 percent) is
         * put on him by call with him as the caster (lesson 22), and the Spirit elixir 89342 (aura 29, flat Spirit) after the
         * first read. His spell hit rating field, his total Spirit and his create Spirit (the level's class and race base,
         * written by InitStatsForLevel) are read at each read; the want is computed from those fields and the talent's percent
         * in the client data, never through the handler.
         * Steps:
         *  1. read his hit rating, total Spirit and create Spirit; the elixir put on him;
         *  2. the same three read again (a change of his Spirit reaches Player::UpdateRating through Unit::HandleStatModifier,
         *     Player::UpdateStats and ApplyRatingMod, in the act that puts the elixir);
         *  3. the last step, which only reads.
         *
         * `hit`: `<first read>/<second read>` of the spell hit rating field. OK at the hit rating he held before the talent
         * plus the percent of (total Spirit - create Spirit) at each read, and each value other than the old rule's (the
         * percent of the whole Spirit). The master holds the old rule: BUG at the whole-Spirit values for both reads.
         */
        class ShamanElementalPrecisionHit : public ShamanProofScenario
        {
        public:
            ShamanElementalPrecisionHit() : ShamanProofScenario("shaman-elemental-precision-hit", 1685, "hit") {}

        protected:
            void AfterStage(Player& p) override
            {
                ShamanProofScenario::AfterStage(p);
                m_before = int64(p.GetUInt32Value(PLAYER_FIELD_COMBAT_RATING_1 + CR_HIT_SPELL));
                PutAura(&p, kPrecisionRankThree, &p);
                m_rec.Note(U(kPrecisionRankThree) + " put on him with him as its caster: " + HolderOf(&p, kPrecisionRankThree));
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

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = PrintsFor({});
                prints.insert(prints.end(), ElementalPrecisionPrints().begin(), ElementalPrecisionPrints().end());
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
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
                if (k == 0 || k == 1)
                {
                    reads["hit"] = int64(p->GetUInt32Value(PLAYER_FIELD_COMBAT_RATING_1 + CR_HIT_SPELL));
                    reads["spirit"] = int64(p->GetStat(STAT_SPIRIT));
                    reads["create"] = int64(p->GetCreateStat(STAT_SPIRIT));
                    reads["amount"] = AmountOf(p, kPrecisionRankThree, EFFECT_INDEX_1);
                    m_rec.Note("his spell hit rating " + std::to_string(reads["hit"]) + ", total Spirit " + std::to_string(reads["spirit"]) +
                               ", create Spirit " + std::to_string(reads["create"]) + ", the talent's amount " + std::to_string(reads["amount"]));
                }
                if (k == 0)
                {
                    PutAura(p, kSpiritElixir, p);
                    m_rec.Note(U(kSpiritElixir) + " put on him: " + HolderOf(p, kSpiritElixir));
                }
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                SpellEntry const* talent = sSpellStore.LookupEntry(kPrecisionRankThree);
                SpellEffectEntry const* effect = talent ? talent->GetSpellEffect(EFFECT_INDEX_1) : NULL;
                int64 const percent = effect ? int64(effect->EffectBasePoints) : -1;
                int64 const hit1 = Kept(st, 0, "hit"), hit2 = Kept(st, 1, "hit");
                int64 const total1 = Kept(st, 0, "spirit"), total2 = Kept(st, 1, "spirit");
                int64 const base1 = Kept(st, 0, "create"), base2 = Kept(st, 1, "create");
                int64 const amount1 = Kept(st, 0, "amount"), amount2 = Kept(st, 1, "amount");
                int64 const want1 = Wanted(total1, base1, percent), want2 = Wanted(total2, base2, percent);
                int64 const old1 = Old(total1, percent), old2 = Old(total2, percent);
                bool const standing = percent > 0 && amount1 == percent && amount2 == percent;
                bool const reached = total2 > total1 && base1 > 0 && base1 == base2;
                bool const refused = want1 != old1 && want2 != old2;
                bool const ok = standing && reached && refused && hit1 == want1 && hit2 == want2;
                std::string const line = std::to_string(hit1) + "/" + std::to_string(hit2);
                std::string const detail =
                    "Elemental Precision (30674: " + std::to_string(percent) + " percent, spell hit from Spirit) gives the percent of the Spirit gained, his "
                    "total less his create Spirit, on top of the " + std::to_string(m_before) + " he held before it: wanted " + std::to_string(want1) + "/" +
                    std::to_string(want2) + " from total Spirit " + std::to_string(total1) + "/" + std::to_string(total2) + " and create Spirit " +
                    std::to_string(base1) + "/" + std::to_string(base2) + "; the old rule's whole-Spirit values " + std::to_string(old1) + "/" +
                    std::to_string(old2) + " are refused (" + (refused ? "they differ" : "they do not differ") + "); the talent stood at its percent (" +
                    (standing ? "yes" : "no") + ") and the elixir raised his Spirit (" + (reached ? "yes" : "no") + ")";
                return line + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// What the rule wants: the hit he held before the talent plus the percent of the Spirit gained (none at or below his
            /// create Spirit), floored at 0 as the rating sum is.
            int64 Wanted(int64 total, int64 base, int64 percent) const
            {
                int64 const gained = total > base ? total - base : 0;
                int64 const sum = m_before + gained * percent / 100;
                return sum < 0 ? 0 : sum;
            }

            /// What the old rule held: the percent of the whole Spirit on top of the hit he held before the talent.
            int64 Old(int64 total, int64 percent) const
            {
                return m_before + total * percent / 100;
            }

            static constexpr uint32 kPrecisionRankThree = 30674;       ///< effect 1: aura 220, 100 percent of the Spirit gained, spell hit
            static constexpr uint32 kSpiritElixir = 89342;             ///< aura 29: flat Spirit
            static constexpr uint32 kStepMs = 1500;
            static constexpr uint32 kSteps = 3;

            int64 m_before = 0;     ///< his spell hit rating before the talent is put on him
        };
    }

    void RegisterShamanElementalPrecisionScenarios(Runner& r)
    {
        r.Register(new ShamanElementalPrecisionHit());
    }
}
