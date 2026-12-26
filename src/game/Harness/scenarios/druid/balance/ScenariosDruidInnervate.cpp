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
 * @file ScenariosDruidInnervate.cpp
 * @brief Innervate (2423): the mana its ten ticks give, on himself and on another, and what the glyph pays.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2423 `druid-innervate`: a druid with Glyph of Innervate (54832) casts Innervate (29166, triggered) on
         * himself, then on a mage of his group. Each target's maximum mana is set to 20000 and his mana to a tenth of
         * it. `self` and `other` are the mana the ticks of 29166 gave the target, read from the periodic log (so his
         * regeneration does not count), in thousandths of his maximum; `glyphself` and `glyphother` whether the druid
         * holds the glyph's 54833 after the cast.
         *
         * OK at `self=200,other=50,glyphself=no,glyphother=yes` (patch 4.2.0: 5% of maximum mana, 20% on himself; the
         * glyph pays for another). BUG with 20% of the caster's base mana (18635 for a druid) for either, over ten
         * ticks of 372: `self=186,other=186,glyphself=yes,glyphother=yes`.
         */
        class DruidInnervate : public DruidProofScenario
        {
        public:
            DruidInnervate() : DruidProofScenario("druid-innervate", 2423, "innervate") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kInnervate }; }

            std::vector<Step> Steps() const override
            {
                return std::vector<Step>(kSteps, WaitRead(kActMs, kReadAtMs));
            }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 29166: 26 fields, fnv 97a95752
{ 29166, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 24 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 54832: 26 fields, fnv edd4f0fe
{ 54832, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 4672924418048 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 54833: 26 fields, fnv b7a38eda
{ 54833, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 21 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (!Mark(st, k, atRead) || k >= kSteps || !p)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (!atRead)
                {
                    Cast(*p, k, reads);
                    return;
                }
                Unit* target = k == 0 ? static_cast<Unit*>(p) : static_cast<Unit*>(m_mate);
                if (target)
                {
                    reads["full"] = target->GetMaxPower(POWER_MANA) == kMana ? 1 : 0;
                    reads["gain"] = (Gain(*target) * 1000 + kMana / 2) / kMana;
                }
                if (k == 1)
                {
                    GroupBreak(*p);
                    m_mate = NULL;
                }
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run)";
                }
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    if (Kept(st, k, "held") != 1 || Kept(st, k, "full") != 1)
                    {
                        return "INVALID(Innervate or the staged mana of step " + U(k) + " did not hold)";
                    }
                }
                std::string const value = "self=" + std::to_string(Kept(st, 0, "gain")) + ",other=" +
                                          std::to_string(Kept(st, 1, "gain")) + ",glyphself=" +
                                          Word(Kept(st, 0, "glyph") == 1) + ",glyphother=" +
                                          Word(Kept(st, 1, "glyph") == 1);
                return value + (value == "self=200,other=50,glyphself=no,glyphother=yes" ? "(OK: " : "(BUG: ") +
                       "20% of his own maximum mana, 5% of another's, and the glyph pays for another)";
            }

        private:
            static constexpr uint32 kInnervate = 29166;
            static constexpr uint32 kGlyph = 54832;
            static constexpr uint32 kGlyphMana = 54833;
            static constexpr uint32 kMana = 20000;
            static constexpr size_t kSteps = 2;
            static constexpr uint32 kActMs = 11500;
            static constexpr uint32 kReadAtMs = 10700;

            /// Innervate on himself (step 0) or on a mage of his group (step 1), the target's mana staged.
            void Cast(Player& p, uint32 k, std::map<std::string, int64>& reads)
            {
                p.Auras().RemoveAurasDueToSpell(kInnervate);
                p.Auras().RemoveAurasDueToSpell(kGlyphMana);
                p.CastSpell(&p, kGlyph, true);
                Player* target = &p;
                if (k == 1)
                {
                    m_mate = FriendCaster(CLASS_MAGE);
                    target = m_mate;
                }
                if (!target)
                {
                    return;
                }
                target->SetMaxPower(POWER_MANA, kMana);
                SetMana(*target, 10);
                ReadyAgain(p, kInnervate);
                m_from = m_rec.Packets().size();
                p.CastSpell(target, kInnervate, true);
                reads["held"] = Holds(target, kInnervate);
                reads["glyph"] = Holds(&p, kGlyphMana);
            }

            /// The mana the periodic log gave `target` by Innervate since the cast.
            int64 Gain(Unit const& target) const
            {
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                int64 gain = 0;
                for (size_t i = m_from; i < packets.size(); ++i)
                {
                    Trace::PeriodicAuraLog tick;
                    if (packets[i].opcode != SMSG_PERIODICAURALOG || packets[i].payload.empty() ||
                        !Trace::ReadPeriodicAuraLog(&packets[i].payload[0], packets[i].payload.size(), tick) ||
                        tick.target != target.GetObjectGuid().GetRawValue() || tick.spell != kInnervate)
                    {
                        continue;
                    }
                    for (Trace::PeriodicAuraLogEntry const& entry : tick.entries)
                    {
                        gain += entry.aura == SPELL_AURA_PERIODIC_ENERGIZE ? int64(entry.amount) : 0;
                    }
                }
                return gain;
            }

            Player* m_mate = NULL;
            size_t m_from = 0;
        };
    }

    void RegisterDruidInnervateScenarios(Runner& r)
    {
        r.Register(new DruidInnervate());
    }
}
