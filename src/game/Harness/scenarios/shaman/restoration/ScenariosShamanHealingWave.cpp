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

#include <cmath>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanHealingWave.cpp
 * @brief Glyph of Healing Wave (1729): a Healing Wave on another heals him for a share of it; one on himself heals nothing.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of the Glyph of Healing Wave (55440), its heal (55533) and Healing Wave (331), as prints.py writes
        /// them from the client data.
        std::vector<SpellPrint> const& HealingWaveGlyphPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 55440: 49 fields, fnv bbb10a70
                { 55440, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 17 }, { "eff0.EffectSpellClassMask.Flags", 256 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 16384 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 55533: 26 fields, fnv 9f4b84ba
                { 55533, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 331: 26 fields, fnv aa4b5bdb
                { 331, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 33 }, { "eff0.EffectBonusCoefficient", 1050320830 }, { "eff0.EffectChainAmplitude", 1045220557 }, { "eff0.EffectDieSides", 11 }, { "eff0.EffectRealPointsPerLevel", 1060320051 }, { "eff0.ImplicitTarget_0", 45 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1729 `shaman-healing-wave-glyph`: the Restoration stage, the Glyph of Healing Wave (55440) put on him by call with himself
         * as its caster, and his friend 15 yards away in his group at half health. Three steps of 2.5 s (the first of 1.5 s), each
         * acting at its start: 0. the stage; 1. a Healing Wave at the friend, triggered, his own health halved by call first, so
         * that no heal of 55533 is held back by a full bar; 2. a Healing Wave at himself, triggered, the same. Each step's heal logs
         * are read from its own windows, never by a unit's health. His spell crit is none (the stage's crit aura), so the heal is a
         * plain one.
         *
         * `glyph=<heals of 55533 on him in step 1>/<percent of the friend's logged heal it holds>,self=<heals of 55533 in step 2>`.
         * The glyph's heal is the aura's percent (20) of the logged heal of 331 on the friend, rounded down, one point of tolerance
         * (it takes no spell power: 55533 holds no coefficient; the stage's healing-done percents are folded into the want). The
         * rule is a moved row: the master's dummy-proc row and the head's on-proc row give the same line, OK at
         * `glyph=1/20pct,self=0` on both.
         */
        class ShamanHealingWaveGlyph : public RestorationProofScenario
        {
        public:
            ShamanHealingWaveGlyph() : RestorationProofScenario("shaman-healing-wave-glyph", 1729, "healingWaveGlyph") {}

        protected:
            std::vector<uint32> Spells() const override
            {
                return { kHealingWave };
            }

            /// The friend, 15 yards from him in his group.
            void AfterStage(Player& p) override
            {
                RestorationProofScenario::AfterStage(p);
                m_staged = StageFriend(p, kAheadYards);
                m_rec.Note(std::string("the friend ") + (m_staged ? "spawned" : "not spawned") + ", 15 yards from him, in his group");
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(kStageMs));
                for (uint32 k = 1; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kStepMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = RestorationPrintsFor({});
                prints.insert(prints.end(), HealingWaveGlyphPrints().begin(), HealingWaveGlyphPrints().end());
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
                    if (k == kSteps - 1)
                    {
                        LeaveTheGroup(p);
                    }
                    return;
                }
                reads["ran"] = 1;
                Player* friendPlayer = Friend();
                bool const here = m_staged && friendPlayer && friendPlayer->GetGroup() == m_group.get();
                reads["staged"] = here ? 1 : 0;
                if (!here)
                {
                    m_rec.Note("the friend was not staged as wanted");
                    return;
                }
                m_shaman = p->GetObjectGuid();
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                if (k == 0)
                {
                    PutAura(p, kGlyph, p);
                    reads["percent"] = AmountOf(p, kGlyph, EFFECT_INDEX_0);
                    reads["done"] = int64(std::lround(DonePercent(*p) * 1000.0));
                    m_rec.Note("the Glyph of Healing Wave put on him by call: " + std::string(p->Auras().HasAura(kGlyph) ? "held" : "not held") + ", its percent " +
                               std::to_string(Kept(st, 0, "percent")));
                    return;
                }
                HalveHealth(p);
                HalveFriend();
                p->Casting().RemoveSpellCooldown(kHealingWave, true);
                Unit* healed = k == 1 ? static_cast<Unit*>(friendPlayer) : static_cast<Unit*>(p);
                m_rec.Note(std::string("a Healing Wave at ") + (k == 1 ? "the friend" : "himself") + ", triggered, his health halved by call");
                p->CastSpell(healed, kHealingWave, true);
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps) || Kept(st, 0, "staged") != 1 || Kept(st, 0, "percent") <= 0)
                {
                    return "BUG(staging: the steps did not all run, or the friend or the glyph were not staged as wanted)";
                }
                int64 const percent = Kept(st, 0, "percent");
                double const done = double(Kept(st, 0, "done")) / 1000.0;
                std::vector<HealLog> const wave = HealLogsOf(1, kHealingWave, m_friend);
                std::vector<HealLog> const glyph = HealLogsOf(1, kGlyphHeal, m_shaman);
                std::vector<HealLog> const selfWave = HealLogsOf(2, kHealingWave, m_shaman);
                std::vector<HealLog> const selfGlyph = HealLogsOf(2, kGlyphHeal, m_shaman);
                if (wave.size() != 1 || selfWave.size() != 1)
                {
                    return "BUG(staging: a Healing Wave of the scenario did not heal once: " + U(uint32(wave.size())) + " on the friend, " + U(uint32(selfWave.size())) +
                           " on him)";
                }
                int64 const want = int64(double(int64(wave[0].heal) * percent / 100) * done);
                int64 const got = glyph.size() == 1 ? int64(glyph[0].heal) : -1;
                bool const right = glyph.size() == 1 && got >= want - 1 && got <= want + 1 && want > 0;
                // the share of the friend's logged heal, in whole percent, as a reader sees it
                int64 const share = glyph.size() == 1 && wave[0].heal ? int64(std::lround(double(got) * 100.0 / double(wave[0].heal))) : 0;
                std::string const line = "glyph=" + U(uint32(glyph.size())) + "/" + std::to_string(share) + "pct,self=" + U(uint32(selfGlyph.size()));
                bool const ok = right && selfGlyph.empty();
                return line + (ok ? "(OK: " : "(BUG: ") +
                       std::string("a Healing Wave of his on his friend heals him for the glyph's percent of it: the heal logged ") + std::to_string(int64(wave[0].heal)) +
                       ", the glyph's heal " + std::to_string(got) + " for a wanted " + std::to_string(want) + " (" + std::to_string(percent) +
                       " percent, one point of tolerance); a Healing Wave on himself casts no glyph heal)";
            }

        private:
            static constexpr uint32 kGlyph = 55440;
            static constexpr uint32 kGlyphHeal = 55533;
            static constexpr uint32 kStageMs = 1500;
            static constexpr uint32 kStepMs = 2500;
            static constexpr uint32 kSteps = 3;
            static constexpr float kAheadYards = 15.0f;        ///< the friend's distance ahead of him, in his +y direction

            bool m_staged = false;
            ObjectGuid m_shaman;

            /// The product of the healing-done percent auras on `p` and the percent the damage modifiers that name the glyph's heal
            /// make of 100: what 55533 takes on this stage (none: read to prove it).
            static double DonePercent(Player& p)
            {
                double done = 1.0;
                UnitAuras::AuraList const& percents = p.Auras().GetAurasByType(SPELL_AURA_MOD_HEALING_DONE_PERCENT);
                for (UnitAuras::AuraList::const_iterator i = percents.begin(); i != percents.end(); ++i)
                {
                    done *= (100.0 + (*i)->GetModifier()->m_amount) / 100.0;
                }
                return done * double(ModifiedPercent(p, kGlyphHeal, SPELLMOD_DAMAGE)) / 100.0;
            }
        };
    }

    void RegisterShamanHealingWaveScenarios(Runner& r)
    {
        r.Register(new ShamanHealingWaveGlyph());
    }
}
