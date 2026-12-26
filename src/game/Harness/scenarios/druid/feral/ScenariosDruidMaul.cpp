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
#include <utility>
#include <vector>

/**
 * @file ScenariosDruidMaul.cpp
 * @brief Maul (2416): the bonus a bleed debuff gives it, beside Shred's, and the second target of its glyph.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2416 `druid-maul`: a level 85 druid with no talents in Bear Form, attack power brought to 10000, and two
         * Camels without armor, one yard apart across his front, facing away from him. Every cast is triggered, hits
         * and does not crit. `maul` and `shred`: what each takes from the first Camel holding Mangle's debuff (33876),
         * in percent of what it takes without it; `second`: with Glyph of Maul (54811), what the second Camel loses in
         * percent of the first one's loss.
         *
         * OK at `maul=130,shred=130,second=50`: Mangle's 30% on bleed damage counts for Maul as for Shred, and the
         * glyph's second target takes half.
         */
        class DruidMaul : public DruidProofScenario
        {
        public:
            DruidMaul() : DruidProofScenario("druid-maul", 2416, "maul") {}

        protected:
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { std::make_pair(0.0f, 1.0f) };
            }

            std::vector<uint32> KitSpells() const override { return { kBear, kMaul, kShred, kMangle }; }

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 5487: 72 fields, fnv 0ad8ba6e
{ 5487, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 142 }, { "eff2.EffectBasePoints", 120 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 1 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 1178: 26 fields, fnv 708e0e18
{ 1178, { { "eff0.present", 0 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 137 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 2 }, { "eff1.EffectMiscValue_1", 4 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 21178: 49 fields, fnv 6307d4e3
{ 21178, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 10 }, { "eff0.EffectBasePoints", 400 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 49 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 6807: 49 fields, fnv 97c1bb95
{ 6807, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 18 }, { "eff0.EffectChainAmplitude", 1056964608 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 54811: 72 fields, fnv 01d28f75
{ 54811, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 2048 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 2 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.EffectSpellClassMask.Flags", 2048 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 50 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 5221: 72 fields, fnv 199fab74
{ 5221, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBasePoints", 24 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 80 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 425 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1079542546 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 33876: 72 fields, fnv 1ec77a41
{ 33876, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBasePoints", 99 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 255 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 15 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 285 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1080633065 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (!Mark(st, k, atRead) || atRead || !p || st.targets.size() != 2)
                {
                    return;
                }
                Creature* first = Get(st.targets[0]);
                Creature* second = Get(st.targets[1]);
                if (!first || !second)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["bear"] = EnterForm(*p, kBear) && StageAttackPower(*p, kPower) ? 1 : 0;
                HoldWeaponDamage(*p);
                for (Creature* camel : { first, second })
                {
                    camel->Place().MoveTo(camel->Where().X(), camel->Where().Y(), camel->Where().Z(),
                                          p->Where().Facing());
                }
                int64 const maul = Lost(*p, *first, *first, kMaul, 1);
                int64 const shred = Lost(*p, *first, *first, kShred, 1);
                PutAura(first, kMangle, p);
                reads["debuff"] = Holds(first, kMangle);
                reads["maul"] = Percent(Lost(*p, *first, *first, kMaul, 1), maul);
                reads["shred"] = Percent(Lost(*p, *first, *first, kShred, 1), shred);
                first->Auras().RemoveAurasDueToSpell(kMangle);
                p->CastSpell(p, kGlyph, true);
                reads["glyph"] = Holds(p, kGlyph);
                second->SetMaxHealth(kCamelHealth);
                second->SetHealth(kCamelHealth);
                NoArmor(*second);
                int64 const struck = Lost(*p, *first, *first, kMaul, 2);
                reads["second"] = Percent(int64(kCamelHealth) - int64(second->GetHealth()), struck);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1))
                {
                    return "BUG(the step did not run)";
                }
                if (Kept(st, 0, "bear") != 1 || Kept(st, 0, "debuff") != 1 || Kept(st, 0, "glyph") != 1)
                {
                    return "INVALID(Bear Form, the debuff or the glyph did not hold)";
                }
                std::string const value = "maul=" + std::to_string(Kept(st, 0, "maul")) +
                                          ",shred=" + std::to_string(Kept(st, 0, "shred")) +
                                          ",second=" + std::to_string(Kept(st, 0, "second"));
                bool const ok = value == "maul=130,shred=130,second=50";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "bleed debuffs count for Maul as for Shred, and the glyph's second target takes half)";
            }

        private:
            static constexpr uint32 kMaul = 6807;
            static constexpr uint32 kShred = 5221;
            static constexpr uint32 kMangle = 33876;
            static constexpr uint32 kGlyph = 54811;
            static constexpr int32 kPower = 10000;
            static constexpr uint32 kCamelHealth = 50000000;
            static constexpr uint32 kActMs = 1500;

            static int64 Percent(int64 part, int64 whole)
            {
                return whole > 0 ? (part * 100 + whole / 2) / whole : -1;
            }

            /// One cast of `spell` at `victim`, its rolls forced for `targets` targets; what `read` loses.
            int64 Lost(Player& p, Creature& victim, Creature& read, uint32 spell, uint32 targets)
            {
                read.SetMaxHealth(kCamelHealth);
                read.SetHealth(kCamelHealth);
                NoArmor(read);
                ReadyCast(p, spell);
                DropForced();
                for (uint32 n = 0; n < targets; ++n)
                {
                    Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                }
                p.CastSpell(&victim, spell, true);
                DropForced();
                p.Combat().AttackStop();
                int64 const lost = int64(kCamelHealth) - int64(read.GetHealth());
                m_rec.Note("spell " + U(spell) + " took " + std::to_string(lost));
                return lost;
            }
        };
    }

    void RegisterDruidMaulScenarios(Runner& r)
    {
        r.Register(new DruidMaul());
    }
}
