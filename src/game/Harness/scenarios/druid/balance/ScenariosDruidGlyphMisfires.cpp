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
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosDruidGlyphMisfires.cpp
 * @brief Two glyphs that reached spells they do not name (2425): Insect Swarm's and Starsurge's.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2425 `druid-glyph-misfires`: with his Insect Swarm (5570) and Moonfire (8921) on the Camel and one
         * Rejuvenation (774) of his on himself, the done steps are asked before and after each glyph. `wrath`: Wrath's
         * damage with Glyph of Insect Swarm (54830) in percent of it without. `crit`: the points the same glyph adds to
         * Starfire's critical chance. `nourish`: Nourish's heal with Glyph of Starsurge (62971) in percent of it
         * without. The chance is found by rolls: his arcane crit field is set so that 0, 3 or other points added tell
         * apart (no roll crits at a chance of 0, every roll at 100).
         *
         * OK at `wrath=100,crit=0,nourish=100` (each glyph's text names its own spell alone). BUG when the old talents'
         * rules still read the glyphs: `wrath=103,crit=3,nourish=105`.
         */
        class DruidGlyphMisfires : public DruidProofScenario
        {
        public:
            DruidGlyphMisfires() : DruidProofScenario("druid-glyph-misfires", 2425, "glyphMisfires") {}

        protected:
            bool Heals() const override { return true; }            // Rejuvenation's ticks
            bool TakesDamage() const override { return true; }      // the two damage over time draw the Camel

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 54830: 49 fields, fnv 0a19e84d
{ 54830, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 12 }, { "eff0.EffectSpellClassMask.Flags", 2097152 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 22 }, { "eff1.EffectSpellClassMask.Flags", 2097152 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 62971: 26 fields, fnv 0214518b
{ 62971, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags2", 64 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5570: 49 fields, fnv fd032c6a
{ 5570, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 24 }, { "eff0.EffectBonusCoefficient", 1040522936 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 271 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 5 }, { "eff1.EffectSpellClassMask.Flags2", 33554432 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 8921: 49 fields, fnv 1aa220b6
{ 8921, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1043878380 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1043878380 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 2912: 49 fields, fnv 509d745a
{ 2912, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1067290984 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 5176: 49 fields, fnv 271acc0b
{ 5176, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1063323173 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 13 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 50464: 26 fields, fnv d4969df0
{ 50464, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", -1 }, { "eff0.EffectBonusCoefficient", 1049112871 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 2 }, { "eff0.EffectRealPointsPerLevel", 1092301619 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 774: 49 fields, fnv 4fb4315b
{ 774, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 8 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1040791372 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 189 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 4 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                SpellEntry const* wrath = sSpellStore.LookupEntry(kWrath);
                SpellEntry const* starfire = sSpellStore.LookupEntry(kStarfire);
                SpellEntry const* nourish = sSpellStore.LookupEntry(kNourish);
                if (!wrath || !starfire || !nourish)
                {
                    return;
                }
                camel->SetMaxHealth(kCamelHealth);
                camel->SetHealth(kCamelHealth);
                for (uint32 dot : { kInsectSwarm, kMoonfire })
                {
                    DropForced();
                    Force(*p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                    p->CastSpell(camel, dot, true);
                }
                DropForced();
                p->CastSpell(p, kRejuvenation, true);
                bool const dots = Holds(camel, kInsectSwarm) && Holds(camel, kMoonfire);
                reads["held"] = dots && Holds(p, kRejuvenation) ? 1 : 0;

                int64 const plain = p->Combat().SpellDamageBonusDone(camel, wrath, kBase, SPELL_DIRECT_DAMAGE);
                p->CastSpell(p, kSwarmGlyph, true);
                reads["swarmGlyph"] = Holds(p, kSwarmGlyph);
                int64 const glyphed = p->Combat().SpellDamageBonusDone(camel, wrath, kBase, SPELL_DIRECT_DAMAGE);
                reads["wrath"] = Percent(glyphed, plain);
                reads["crit"] = Added(*p, *camel, *starfire);

                int64 const heal = p->Combat().SpellHealingBonusDone(p, nourish, kBase, HEAL);
                p->CastSpell(p, kSurgeGlyph, true);
                reads["surgeGlyph"] = Holds(p, kSurgeGlyph);
                reads["nourish"] = Percent(p->Combat().SpellHealingBonusDone(p, nourish, kBase, HEAL), heal);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1))
                {
                    return "BUG(the step did not run)";
                }
                if (Kept(st, 0, "held") != 1 || Kept(st, 0, "swarmGlyph") != 1 || Kept(st, 0, "surgeGlyph") != 1)
                {
                    return "INVALID(a damage over time, Rejuvenation or a glyph did not hold)";
                }
                std::string const value = "wrath=" + std::to_string(Kept(st, 0, "wrath")) + ",crit=" +
                                          std::to_string(Kept(st, 0, "crit")) + ",nourish=" +
                                          std::to_string(Kept(st, 0, "nourish"));
                return value + (value == "wrath=100,crit=0,nourish=100" ? "(OK: " : "(BUG: ") +
                       "neither glyph touches Wrath, Starfire or Nourish)";
            }

        private:
            static constexpr uint32 kInsectSwarm = 5570;
            static constexpr uint32 kMoonfire = 8921;
            static constexpr uint32 kRejuvenation = 774;
            static constexpr uint32 kWrath = 5176;
            static constexpr uint32 kStarfire = 2912;
            static constexpr uint32 kNourish = 50464;
            static constexpr uint32 kSwarmGlyph = 54830;
            static constexpr uint32 kSurgeGlyph = 62971;
            static constexpr uint32 kBase = 100000;
            static constexpr uint32 kRolls = 1000;
            static constexpr uint32 kActMs = 2000;
            static constexpr uint32 kCamelHealth = 1000000;

            /// `value` in percent of `of`, rounded; -1 for nothing to compare with.
            static int64 Percent(int64 value, int64 of)
            {
                return of > 0 ? (value * 100 + of / 2) / of : -1;
            }

            /// The critical strikes of kRolls rolls of `spell` at the Camel with his arcane crit field at `field`.
            static uint32 Crits(Player& p, Creature& camel, SpellEntry const& spell, float field)
            {
                p.SetFloatValue(PLAYER_SPELL_CRIT_PERCENTAGE1 + SPELL_SCHOOL_ARCANE, field);
                DropForced();
                uint32 crits = 0;
                for (uint32 n = 0; n < kRolls; ++n)
                {
                    crits += p.Combat().IsSpellCrit(&camel, &spell, SPELL_SCHOOL_MASK_ARCANE) ? 1u : 0u;
                }
                return crits;
            }

            /// The points added to his chance with `spell`: 0, 3, or -1 for any other. His field is put back.
            static int64 Added(Player& p, Creature& camel, SpellEntry const& spell)
            {
                float const field = p.GetFloatValue(PLAYER_SPELL_CRIT_PERCENTAGE1 + SPELL_SCHOOL_ARCANE);
                int64 added = -1;
                if (!Crits(p, camel, spell, 0.0f))
                {
                    added = 0;
                }
                else if (Crits(p, camel, spell, 97.0f) == kRolls && Crits(p, camel, spell, 96.0f) < kRolls)
                {
                    added = 3;
                }
                p.SetFloatValue(PLAYER_SPELL_CRIT_PERCENTAGE1 + SPELL_SCHOOL_ARCANE, field);
                return added;
            }
        };
    }

    void RegisterDruidGlyphMisfiresScenarios(Runner& r)
    {
        r.Register(new DruidGlyphMisfires());
    }
}
