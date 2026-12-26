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
 * @file ScenariosDruidStarfire.cpp
 * @brief Glyph of Starfire (2430): Starfire lengthens the newest Moonfire, on its own target only.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2430 `druid-glyph-of-starfire`: a level 85 night elf druid with Glyph of Starfire (54845) and two Camels. He
         * casts Moonfire (8921) on the first and then on the second, and a second druid casts his on the second. He
         * then casts Starfire (2912) once at the first Camel and four times at the second, all triggered in one step,
         * so that no time passes; both druids are given hit chance, so that nothing misses.
         *
         * `old=<seconds added to his Moonfire on the first Camel>,last=<seconds each of the four added to his on the
         * second>,other=<seconds added to the second druid's>`. OK at `old=0,last=3/3/3/0,other=0`: 3 s a hit, 9 s at
         * most, only on the target of his newest Moonfire. BUG on a tree with no rule for the glyph:
         * `old=0,last=0/0/0/0,other=0`.
         */
        class DruidGlyphOfStarfire : public DruidProofScenario
        {
        public:
            DruidGlyphOfStarfire() : DruidProofScenario("druid-glyph-of-starfire", 2430, "druidGlyphOfStarfire") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kStarfire, kMoonfire }; }

            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { std::make_pair(0.0f, kSecondSide) };
            }

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 2912: 49 fields, fnv 509d745a
{ 2912, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1067290984 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 8921: 49 fields, fnv 1aa220b6
{ 8921, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1043878380 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1043878380 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 93402: 49 fields, fnv 1aa220b6
{ 93402, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1043878380 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1043878380 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 54845: 49 fields, fnv 249e5643
{ 54845, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 36028797018963968 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 9 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p || !camel || st.targets.size() < 2)
                {
                    return;
                }
                Creature* second = Get(st.targets[1]);
                Player* other = FriendCaster(CLASS_DRUID);
                if (!second || !other)
                {
                    m_rec.Note("the second Camel or the second druid was not spawned");
                    return;
                }
                ObjectGuid const mine = p->GetObjectGuid();
                ObjectGuid const his = other->GetObjectGuid();
                p->CastSpell(p, kGlyph, true);
                p->Combat().m_modSpellHitChance += 100.0f;
                other->Combat().m_modSpellHitChance += 100.0f;
                p->CastSpell(camel, kMoonfire, true);
                p->CastSpell(second, kMoonfire, true);
                other->CastSpell(second, kMoonfire, true);
                bool const held = Holds(p, kGlyph) && Whole(*camel, mine) > 0 && Whole(*second, mine) > 0 &&
                                  Whole(*second, his) > 0;
                size_t const from = m_rec.Packets().size();
                int64 const otherBefore = Whole(*second, his);
                int64 const old = StarfireAt(*p, *camel);
                std::vector<int64> last;
                for (uint32 n = 0; n < kAtSecond; ++n)
                {
                    last.push_back(StarfireAt(*p, *second));
                }
                int64 const otherAdded = (Whole(*second, his) - otherBefore) / IN_MILLISECONDS;
                uint32 const hits = HitsSince(m_rec, from, kStarfire);
                st.seen[k].reads["cast"] = held && hits == 1 + kAtSecond ? 1 : 0;
                m_value = "old=" + std::to_string(old) + ",last=" + Slashed(last) + ",other=" +
                          std::to_string(otherAdded);
                m_rec.Note("the glyph and the three Moonfires hold: " + std::string(Word(held)) +
                           "; Starfires that hit: " + U(hits) + "; " + m_value);
                GroupBreak(*p);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || Kept(st, 0, "cast") != 1)
                {
                    return "BUG(staging: the step did not run, or a Moonfire or a Starfire did not land)";
                }
                bool const ok = m_value == "old=0,last=3/3/3/0,other=0";
                return m_value + (ok ? "(OK: " : "(BUG: ") + "with Glyph of Starfire each Starfire adds 3 s to his "
                       "newest Moonfire on its target, 9 s at most, and nothing to any other)";
            }

        private:
            static constexpr uint32 kStarfire = 2912;
            static constexpr uint32 kMoonfire = 8921;
            static constexpr uint32 kGlyph = 54845;
            static constexpr uint32 kAtSecond = 4;
            static constexpr float kSecondSide = 6.0f;
            static constexpr uint32 kActMs = 1500;
            static constexpr size_t kSteps = 1;

            std::string m_value;

            /// The whole duration of the Moonfire of `caster` on `unit` in ms; 0 when there is none.
            static int64 Whole(Unit const& unit, ObjectGuid caster)
            {
                SpellAuraHolder const* holder = unit.Auras().GetSpellAuraHolder(kMoonfire, caster);
                return holder ? int64(holder->GetAuraMaxDuration()) : 0;
            }

            /// The seconds one Starfire of `p` at `target` adds to his Moonfire there.
            static int64 StarfireAt(Player& p, Unit& target)
            {
                int64 const before = Whole(target, p.GetObjectGuid());
                p.CastSpell(&target, kStarfire, true);
                return (Whole(target, p.GetObjectGuid()) - before) / IN_MILLISECONDS;
            }
        };
    }

    void RegisterDruidStarfireScenarios(Runner& r)
    {
        r.Register(new DruidGlyphOfStarfire());
    }
}
