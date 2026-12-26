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
#include "entities/player/PlayerRegistry.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosDruidRegrowth.cpp
 * @brief Glyph of Regrowth (2429): the heal over time starts its time again on a target at half health or less.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2429 `druid-glyph-of-regrowth`: a level 85 night elf druid with Glyph of Regrowth (54743) casts Regrowth
         * (8936, triggered) on two friends, level 85 warriors of his group, and a second druid without the glyph casts
         * his on the first of them. Ten steps one second apart: each sets the first friend to 40 and the second to 80
         * percent of his health; the last is read 9.3 s after the casts, past Regrowth's 6 s.
         *
         * `low=<runs or ended>,high=<...>,bare=<...>`: his Regrowth on the friend at 40 percent, his on the friend at
         * 80, and the second druid's on the friend at 40. OK at `low=runs,high=ended,bare=ended`: each tick of the
         * glyph holder's Regrowth at or below 50 percent sets its time back to full. BUG on a tree with no rule for
         * the glyph: `low=ended,high=ended,bare=ended`.
         */
        class DruidGlyphOfRegrowth : public DruidProofScenario
        {
        public:
            DruidGlyphOfRegrowth() : DruidProofScenario("druid-glyph-of-regrowth", 2429, "druidGlyphOfRegrowth") {}

        protected:
            bool Heals() const override { return true; }

            std::vector<uint32> KitSpells() const override { return { kRegrowth }; }

            std::vector<Step> Steps() const override { return std::vector<Step>(kSteps, Wait(kStepMs)); }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 8936: 49 fields, fnv 0844db7c
{ 8936, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1050038973 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1072064102 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 8 }, { "eff1.EffectAuraPeriod", 2000 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1022524339 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 54743: 26 fields, fnv 8d12d6c5
{ 54743, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7798 }, { "eff0.EffectSpellClassMask.Flags", 64 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (!p)
                {
                    return;
                }
                if (k == 0 && !atRead)
                {
                    CastAll(st, *p);
                }
                Player* low = m_low ? sPlayerRegistry.Find(m_low) : NULL;
                Player* high = m_high ? sPlayerRegistry.Find(m_high) : NULL;
                if (!low || !high)
                {
                    return;
                }
                if (!atRead)
                {
                    SetShare(*low, kLowPct);
                    SetShare(*high, kHighPct);
                }
                else if (k == kSteps - 1)
                {
                    std::map<std::string, int64>& reads = st.seen[k].reads;
                    reads["low"] = Runs(*low, p->GetObjectGuid());
                    reads["high"] = Runs(*high, p->GetObjectGuid());
                    reads["bare"] = Runs(*low, m_other);
                    m_rec.Note("9.3 s after the casts his Regrowth is held by the friend at 40 percent: " +
                               std::string(Word(reads["low"] == 1)) + ", by the friend at 80 percent: " +
                               Word(reads["high"] == 1) + "; the second druid's by the friend at 40 percent: " +
                               Word(reads["bare"] == 1));
                    GroupBreak(*p);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || Kept(st, 0, "cast") != 1)
                {
                    return "BUG(staging: the steps did not all run, or a Regrowth did not land)";
                }
                std::string const value = "low=" + State(st, "low") + ",high=" + State(st, "high") +
                                          ",bare=" + State(st, "bare");
                bool const ok = value == "low=runs,high=ended,bare=ended";
                return value + (ok ? "(OK: " : "(BUG: ") + "with Glyph of Regrowth the heal over time starts its time "
                       "again at each tick on a target at or below 50 percent health, and only the glyph holder's)";
            }

        private:
            static constexpr uint32 kRegrowth = 8936;
            static constexpr uint32 kGlyph = 54743;
            static constexpr uint32 kLowPct = 40;
            static constexpr uint32 kHighPct = 80;
            static constexpr uint32 kStepMs = 1000;
            static constexpr size_t kSteps = 10;

            ObjectGuid m_low;
            ObjectGuid m_high;
            ObjectGuid m_other;

            /// The friends and the second druid, the glyph, and the three Regrowths.
            void CastAll(St& st, Player& p)
            {
                Player* low = FriendCaster(CLASS_WARRIOR);
                Player* high = FriendCaster(CLASS_WARRIOR);
                Player* other = FriendCaster(CLASS_DRUID);
                if (!low || !high || !other)
                {
                    m_rec.Note("the friends were not all spawned");
                    return;
                }
                m_low = low->GetObjectGuid();
                m_high = high->GetObjectGuid();
                m_other = other->GetObjectGuid();
                p.CastSpell(&p, kGlyph, true);
                p.CastSpell(low, kRegrowth, true);
                p.CastSpell(high, kRegrowth, true);
                other->CastSpell(low, kRegrowth, true);
                ObjectGuid const mine = p.GetObjectGuid();
                bool const cast = Holds(&p, kGlyph) && Runs(*low, mine) && Runs(*high, mine) && Runs(*low, m_other);
                st.seen[0].reads["cast"] = cast ? 1 : 0;
                m_rec.Note(std::string("the glyph and the three Regrowths hold: ") + Word(cast));
            }

            static void SetShare(Player& friendPlayer, uint32 percent)
            {
                friendPlayer.SetHealth(uint32(uint64(friendPlayer.GetMaxHealth()) * percent / 100u));
            }

            static int64 Runs(Unit const& unit, ObjectGuid caster)
            {
                return unit.Auras().GetSpellAuraHolder(kRegrowth, caster) ? 1 : 0;
            }

            static std::string State(St const& st, char const* name)
            {
                return Kept(st, kSteps - 1, name) == 1 ? "runs" : "ended";
            }
        };
    }

    void RegisterDruidRegrowthScenarios(Runner& r)
    {
        r.Register(new DruidGlyphOfRegrowth());
    }
}
