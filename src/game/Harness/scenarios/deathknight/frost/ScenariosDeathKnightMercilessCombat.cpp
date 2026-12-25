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

#include <cstdlib>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosDeathKnightMercilessCombat.cpp
 * @brief The scenario of Merciless Combat on the four Frost strikes and spells (2297).
 */

namespace Harness
{
    namespace
    {
        /// The fingerprints beyond the base prints, as prints.py writes them from the client data.
        std::vector<SpellPrint> const& MercilessCombatPrints()
        {
            static std::vector<SpellPrint> const prints = DeathKnightPrints(
            {
// 45477: 49 fields, fnv 9456ea33
{ 45477, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 126 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 11 }, { "eff0.EffectSpellClassMask.Flags", 14684919 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 12589815 }, { "eff1.EffectTriggerSpell", 55095 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 55095: 49 fields, fnv 2afaf84b
{ 55095, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1050924810 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 342 }, { "eff1.EffectBasePoints", -20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 8 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 49184: 72 fields, fnv e5f57413
{ 49184, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 150 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 14684919 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 197 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 17 }, { "eff1.EffectRadiusIndex_0", 13 }, { "eff1.EffectSpellClassMask.Flags", 12589815 }, { "eff1.ImplicitTarget_0", 53 }, { "eff1.ImplicitTarget_1", 16 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 50 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags", 4194437 }, { "eff2.EffectIndex", 2 } } },
// 49020: 72 fields, fnv 50e56a9c
{ 49020, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 248 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 150 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 25 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 66198: 72 fields, fnv 051c2b31
{ 66198, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 124 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 150 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 25 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 49143: 49 fields, fnv f6964980
{ 49143, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 87 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 130 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 66196: 49 fields, fnv ea6d69d0
{ 66196, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 43 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 130 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 49024: 26 fields, fnv 9e1f6663
{ 49024, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 49538: 26 fields, fnv 6f5c1a3c
{ 49538, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /// `amount` in percent of `whole`, rounded; a value one point from 100, 106 or 112 reads as that number.
        int64 MercilessPercent(int64 amount, int64 whole)
        {
            if (whole <= 0 || amount <= 0)
            {
                return -1;
            }
            int64 const percent = (amount * 100 + whole / 2) / whole;
            for (int64 expected : { int64(100), int64(106), int64(112) })
            {
                if (std::llabs(percent - expected) <= 1)
                {
                    return expected;
                }
            }
            return percent;
        }

        /**
         * S2297 `deathknight-merciless-combat`: two one-handers, his attack power staged to 20000, normal hits forced.
         * Icy Touch, Howling Blast, Obliterate, its off hand, Frost Strike and its off hand, each once without and once
         * with Merciless Combat (49538) at a Camel with 100000 health; the off-hand spells are cast by call.
         *
         * `below`: each with the talent in percent of that without, the Camel at 34% health; `at`: Icy Touch at 35%.
         * OK at `below=112/112/112/112/112/112,at=100`; at the base (BUG) every one is 100.
         */
        class DeathKnightMercilessCombatStrikes : public DeathKnightProofScenario
        {
        public:
            DeathKnightMercilessCombatStrikes()
                : DeathKnightProofScenario("deathknight-merciless-combat", 2297, "deathknightMercilessCombat") {}

        protected:
            std::vector<SpellPrint> Prints() const override { return MercilessCombatPrints(); }
            std::vector<uint32> KitSpells() const override
            {
                return { kIcyTouch, kHowlingBlast, kObliterate, kFrostStrike };
            }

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
                reads["armed"] = GiveDualWield(*p) ? 1 : 0;
                HoldWeaponDamage(*p, BASE_ATTACK);
                HoldWeaponDamage(*p, OFF_ATTACK);
                p->HandleStatModifier(UNIT_MOD_ATTACK_POWER, TOTAL_VALUE,
                                      float(kAttackPower) - p->GetTotalAttackPowerValue(BASE_ATTACK), true);
                uint32 const spells[kSpells] = { kIcyTouch, kHowlingBlast, kObliterate, kObliterateOffHand,
                                                 kFrostStrike, kFrostStrikeOffHand };
                m_held = true;
                for (uint32 i = 0; i < kSpells; ++i)
                {
                    bool const offHand = spells[i] == kObliterateOffHand || spells[i] == kFrostStrikeOffHand;
                    int64 const without = Hit(*p, *camel, spells[i], offHand, kBelow, false);
                    int64 const with = Hit(*p, *camel, spells[i], offHand, kBelow, true);
                    reads["below" + std::to_string(i)] = MercilessPercent(with, without);
                }
                int64 const without = Hit(*p, *camel, kIcyTouch, false, kAt, false);
                int64 const with = Hit(*p, *camel, kIcyTouch, false, kAt, true);
                reads["at"] = MercilessPercent(with, without);
                reads["held"] = m_held ? 1 : 0;
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1))
                {
                    return "BUG(the step did not run)";
                }
                if (Kept(st, 0, "armed") != 1 || Kept(st, 0, "held") != 1)
                {
                    return "INVALID(the weapons or Merciless Combat did not hold)";
                }
                std::vector<int64> below;
                for (uint32 i = 0; i < kSpells; ++i)
                {
                    below.push_back(Kept(st, 0, ("below" + std::to_string(i)).c_str()));
                }
                int64 const at = Kept(st, 0, "at");
                for (int64 percent : below)
                {
                    if (percent < 0 || at < 0)
                    {
                        return "INVALID(a cast did not make exactly one damage line)";
                    }
                }
                std::string const value = "below=" + Slashed(below) + ",at=" + std::to_string(at);
                return value + (value == "below=112/112/112/112/112/112,at=100" ? "(OK: " : "(BUG: ") +
                       "below 35% health the four strikes, both hands, hit 12% harder)";
            }

        private:
            static constexpr uint32 kIcyTouch = 45477;
            static constexpr uint32 kHowlingBlast = 49184;
            static constexpr uint32 kObliterate = 49020;
            static constexpr uint32 kObliterateOffHand = 66198;
            static constexpr uint32 kFrostStrike = 49143;
            static constexpr uint32 kFrostStrikeOffHand = 66196;
            static constexpr uint32 kMercilessCombat = 49538;
            static constexpr uint32 kSpells = 6;
            static constexpr uint32 kAttackPower = 20000;
            static constexpr uint32 kCamelHealth = 100000;
            static constexpr uint32 kBelow = 34000;
            static constexpr uint32 kAt = 35000;
            static constexpr uint32 kActMs = 1500;

            /// One cast of `spell` at the Camel set to `health`, with the talent or without it; its damage, -1 when it
            /// did not make exactly one damage line.
            int64 Hit(Player& p, Creature& camel, uint32 spell, bool offHand, uint32 health, bool talent)
            {
                p.Auras().RemoveAurasDueToSpell(kMercilessCombat);
                if (talent)
                {
                    p.CastSpell(&p, kMercilessCombat, true);
                    m_held = m_held && p.Auras().HasAura(kMercilessCombat);
                }
                camel.Auras().RemoveAurasDueToSpell(55095);     // Icy Touch's Frost Fever
                camel.SetMaxHealth(kCamelHealth);
                camel.SetHealth(health);
                ReadyCast(p, spell);
                SetRunicPower(p, 1000);
                DropForced();
                for (uint32 n = 0; n < 2; ++n)
                {
                    Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::PartialResist, Combat::ForcedOutcome::Hit);
                }
                size_t const from = m_rec.Packets().size();
                p.CastSpell(&camel, spell, offHand);
                DropForced();
                std::vector<HitLine> const hits = HitLinesSince(m_rec, from, { spell });
                int64 const amount = hits.size() == 1 ? hits.front().amount : -1;
                m_rec.Note(std::to_string(spell) + " at " + std::to_string(health) + (talent ? " with" : " without") +
                           " Merciless Combat: " + std::to_string(amount));
                return amount;
            }

            bool m_held = false;
        };
    }

    void RegisterDeathKnightMercilessCombatScenarios(Runner& r)
    {
        r.Register(new DeathKnightMercilessCombatStrikes());
    }
}
