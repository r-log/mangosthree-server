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

#include <cmath>
#include <map>
#include <numeric>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosDruidNourish.cpp
 * @brief Nourish (2562): the heals over time it counts.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2562 `druid-nourish`: a level 85 night elf druid of the Restoration tree with 60000 spell power and
         * Harmony's 10 percent casts Nourish (50464, triggered) on himself with no heal over time on him, with a second
         * druid's Rejuvenation (774), with his own, with his Lifebloom (33763) too, and with his two and the idol's
         * 60137 (`n` percent a heal).
         *
         * `others=,own=,two=,idol=`: each heal, the sum of twenty casts, as a whole percent of the plain one. The
         * rolled base moves such a sum by a few tenths of a percent, so a ratio within 2 of its value prints that
         * value. OK on every tree at `others=100,own=120,two=120` and `idol` = 1.2 x (100 + 2n), 132 for the client's
         * n of 5.
         */
        class DruidNourish : public DruidProofScenario
        {
        public:
            DruidNourish() : DruidProofScenario("druid-nourish", 2562, "druidNourish") {}

        protected:
            bool Heals() const override { return true; }

            std::vector<std::pair<uint32, uint32> > Talents() const override { return TreeTalents(kRestoration); }

            std::vector<uint32> KitSpells() const override { return { kNourish }; }

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 50464: 26 fields, fnv d4969df0
{ 50464, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", -1 }, { "eff0.EffectBonusCoefficient", 1049112871 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 2 }, { "eff0.EffectRealPointsPerLevel", 1092301619 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 774: 49 fields, fnv 4fb4315b
{ 774, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 8 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1040791372 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 189 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 4 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 33763: 49 fields, fnv 5004a2a1
{ 33763, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 8 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1019195739 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1049716851 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 60137: 26 fields, fnv 5a4cba06
{ 60137, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 112 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8477 }, { "eff0.EffectSpellClassMask.Flags", 144115188075855872 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 16833: 49 fields, fnv 59b4dba3
{ 16833, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 527769339428864 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 3000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectSpellClassMask.Flags", 281474976710656 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 18562: 26 fields, fnv b2933cbe
{ 18562, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1057568588 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 85101: 26 fields, fnv 09f03e36
{ 85101, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 134 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 87305: 49 fields, fnv c86cfbce
{ 87305, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 432345572817502432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 22 }, { "eff1.EffectSpellClassMask.Flags", 288230444871188688 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 96429: 26 fields, fnv 05e31643
{ 96429, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 144115196665790688 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 77495: 49 fields, fnv a90c78e6
{ 77495, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBonusCoefficient", 1067450368 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 144115196665790560 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 125 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 100977: 49 fields, fnv 57682f0e
{ 100977, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 22 }, { "eff0.EffectSpellClassMask.Flags", 288230444871188688 }, { "eff0.EffectSpellClassMask.Flags2", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 128 }, { "eff1.EffectSpellClassMask.Flags2", 2 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (!Mark(st, k, atRead) || atRead || !p)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["staged"] = StageNumbers(*p) ? 1 : 0;
                reads["plain"] = Heal(*p);
                if (Player* other = FriendCaster(CLASS_DRUID))
                {
                    other->CastSpell(p, kRejuvenation, true);
                    reads["second"] = p->Auras().GetSpellAuraHolder(kRejuvenation, other->GetObjectGuid()) ? 1 : 0;
                }
                reads["others"] = Heal(*p);
                p->Auras().RemoveAurasDueToSpell(kRejuvenation);
                GroupBreak(*p);
                p->CastSpell(p, kRejuvenation, true);
                reads["own"] = Heal(*p);
                p->CastSpell(p, kLifebloom, true);
                reads["two"] = Heal(*p);
                p->CastSpell(p, kIdol, true);
                reads["percent"] = AmountOf(*p, kIdol, EFFECT_INDEX_0);
                reads["idol"] = Heal(*p);
                reads["held"] = Holds(p, kRejuvenation) && Holds(p, kLifebloom) ? 1 : 0;
                p->Auras().RemoveAurasDueToSpell(kIdol);
                p->Auras().RemoveAurasDueToSpell(kRejuvenation);
                p->Auras().RemoveAurasDueToSpell(kLifebloom);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1) || Kept(st, 0, "staged") != 1 || Kept(st, 0, "held") != 1 ||
                    Kept(st, 0, "second") != 1 || Kept(st, 0, "plain") <= 0 ||
                    Kept(st, 0, "percent") <= 0)
                {
                    return "INVALID(the numbers, a heal over time or the idol's aura did not hold)";
                }
                long long const percent = Kept(st, 0, "percent");
                long long const withIdol = std::llround(1.2 * double(100 + 2 * percent));
                std::string const value = "others=" + Ratio(st, "others", 100) + ",own=" + Ratio(st, "own", 120) +
                                          ",two=" + Ratio(st, "two", 120) + ",idol=" + Ratio(st, "idol", withIdol);
                bool const ok = value == "others=100,own=120,two=120,idol=" + std::to_string(withIdol);
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Nourish heals 20 percent more with a heal over time of his, and the idol's percent for each)";
            }

        private:
            static constexpr uint32 kNourish = 50464;
            static constexpr uint32 kRejuvenation = 774;
            static constexpr uint32 kLifebloom = 33763;
            static constexpr uint32 kIdol = 60137;
            static constexpr uint32 kActMs = 1500;
            static constexpr uint32 kCasts = 20;

            /// The heal kept under `name` as a percent of the plain one: `expected` when within 2 of it, which the
            /// rolled base cannot leave, else the measured whole percent.
            static std::string Ratio(St const& st, char const* name, long long expected)
            {
                double const ratio = 100.0 * double(Kept(st, 0, name)) / double(Kept(st, 0, "plain"));
                return std::to_string(std::fabs(ratio - double(expected)) <= 2.0 ? expected : std::llround(ratio));
            }

            /// Twenty times Nourish on himself, from a tenth of his health, with no critical strike; the sum of the
            /// heals, 0 when one is missing.
            int64 Heal(Player& p)
            {
                size_t const from = m_rec.Packets().size();
                for (uint32 n = 0; n < kCasts; ++n)
                {
                    p.SetHealth(p.GetMaxHealth() / 10);
                    DropForced();
                    Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                    p.CastSpell(&p, kNourish, true);
                }
                DropForced();
                std::vector<int64> const heals = HealsSince(m_rec, from, p, kNourish);
                return heals.size() == kCasts ? std::accumulate(heals.begin(), heals.end(), int64(0)) : 0;
            }

            /// His spell power held to 60000 and Harmony's direct half (77495) held to 10 percent; false when either
            /// does not hold.
            static bool StageNumbers(Player& p)
            {
                SpellAuraHolder* harmony = p.Auras().GetSpellAuraHolder(77495);
                Aura* direct = harmony ? harmony->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
                if (!direct || !StageSpellPower(p, 60000))
                {
                    return false;
                }
                if (direct->GetModifier()->m_amount != 10)
                {
                    direct->SetModifierValue(10.0f);
                }
                return true;
            }
        };
    }

    void RegisterDruidNourishScenarios(Runner& r)
    {
        r.Register(new DruidNourish());
    }
}
