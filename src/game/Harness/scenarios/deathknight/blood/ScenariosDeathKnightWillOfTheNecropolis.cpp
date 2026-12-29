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
#include "spells/SpellCooldownMgr.h"
#include "Utilities/WorldClock.h"

#include <ctime>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosDeathKnightWillOfTheNecropolis.cpp
 * @brief Will of the Necropolis (2314, 2315): the damage cut starts when a hit takes him below 30 percent of his
 * health, once in 45 s, and with it Rune Tap is ready again and free.
 */

namespace Harness
{
    namespace
    {
        /// The spells the scenarios below stage (Spell.dbc).
        constexpr uint32 kWillRank1 = 52284;
        constexpr uint32 kWillRank3 = 81164;
        constexpr uint32 kWillCut = 81162;
        constexpr uint32 kWillFreeRuneTap = 96171;
        constexpr uint32 kRuneTap = 48982;

        /// The maximum health they give him, the health a swing crosses from and the swing's size.
        constexpr uint32 kWillMaxHealth = 100000;
        constexpr uint32 kCrossHealth = 30000;          ///< 30 percent of the maximum: any swing takes him below
        constexpr uint32 kWillSwing = 1000;             ///< the Camel's swing, on him with no armor

        /// The fingerprints beyond the base prints, as prints.py writes them from the client data.
        std::vector<SpellPrint> const& WillPrints()
        {
            static std::vector<SpellPrint> const prints = DeathKnightPrints(
            {
// 52284: 26 fields, fnv e41328d2
{ 52284, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 231 }, { "eff0.EffectBasePoints", -8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectTriggerSpell", 81162 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 81163: 26 fields, fnv 395a8d6d
{ 81163, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 231 }, { "eff0.EffectBasePoints", -16 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectTriggerSpell", 81162 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 81164: 26 fields, fnv 29e8f197
{ 81164, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 231 }, { "eff0.EffectBasePoints", -25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectTriggerSpell", 81162 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 81162: 26 fields, fnv bc3a5be3
{ 81162, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 96171: 26 fields, fnv fa35cb84
{ 96171, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 134217728 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 48982: 26 fields, fnv 6a5ed4fe
{ 48982, { { "eff0.present", 1 }, { "eff0.Effect", 136 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /// What both scenarios share: the talent's rank 3 learnt, a maximum health of 100000 and one white swing of
        /// the Camel that finds him at a chosen health.
        class WillOfTheNecropolisBase : public DeathKnightProofScenario
        {
        public:
            WillOfTheNecropolisBase(char const* name, int order, char const* category)
                : DeathKnightProofScenario(name, order, category) {}

        protected:
            static constexpr uint32 kActMs = 1500;

            std::vector<SpellPrint> Prints() const override { return WillPrints(); }
            bool TakesDamage() const override { return true; }

            /// The cut and the free Rune Tap taken off him.
            static void Clear(Player& p)
            {
                p.Auras().RemoveAurasDueToSpell(kWillCut);
                p.Auras().RemoveAurasDueToSpell(kWillFreeRuneTap);
            }

            /// One landed swing of the Camel at him at `health` of 100000; false when it took nothing.
            bool Swung(Player& p, Creature& camel, uint32 health)
            {
                bool const staged = StageMaxHealth(p, kWillMaxHealth) == kWillMaxHealth &&
                                    CamelDamage(camel, kWillSwing) && NoArmor(p);
                StagedWarriorScenario::CamelSwing const swing = SwingFrom(camel, p, health, m_rec);
                return staged && swing.logged && swing.damage > 0;
            }
        };

        /**
         * S2314 `deathknight-will-of-the-necropolis`: rank 3. Before each step the cut 81162 and the free Rune Tap
         * 96171 are taken off; each step reads the cut's amount and seconds right after the damage:
         *  - `high`: a swing at 100000 health;
         *  - `fall`: an environmental hit of 75000 from full health;
         *  - `cross`: a swing at 30000, and whether 96171 is held;
         *  - `again`: a swing at 30000, 10 s later;
         *  - `below`: a swing at 20000, 46 s after `cross`;
         *  - `later`: a swing at 30000 right after, 81162's cooldown taken away (the 45 s run on the wall clock, which
         *    the stepped waits do not move).
         *
         * OK at `high=none,fall=none,cross=-25/8/yes,again=none,below=none,later=-25/8`. At the base (BUG) the
         * client's proc starts the cut on every hit taken and nothing makes Rune Tap free.
         */
        class DeathKnightWillOfTheNecropolis : public WillOfTheNecropolisBase
        {
        public:
            DeathKnightWillOfTheNecropolis()
                : WillOfTheNecropolisBase("deathknight-will-of-the-necropolis", 2314, "deathknightWillOfNecropolis") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kWillRank3 }; }

            std::vector<Step> Steps() const override
            {
                // `again` comes 10 s after `cross`, `below` 46 s after it
                return { Wait(kActMs), Wait(kActMs), Wait(10000), Wait(36000), Wait(kActMs), Wait(kActMs) };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }

                Clear(*p);
                if (k == kLater)
                {
                    // `later` comes after the cut's cooldown was taken away: the steps' time is not the wall clock's
                    p->Casting().RemoveSpellCooldown(kWillCut, true);
                }
                if (k == kFall)
                {
                    bool const staged = StageMaxHealth(*p, kWillMaxHealth) == kWillMaxHealth;
                    m_staged = m_staged && staged &&
                               StagedWarriorScenario::EnvironmentalHit(*p, DAMAGE_FALL, kFallDamage).lost ==
                                   int64(kFallDamage);
                }
                else
                {
                    uint32 const health = k == kHigh ? kWillMaxHealth : k == kBelow ? 20000 : kCrossHealth;
                    bool const swung = Swung(*p, *camel, health);
                    m_staged = m_staged && swung;
                }

                m_cut[k] = AmountAndLeft(*p, kWillCut, EFFECT_INDEX_0);
                if (k == kCross)
                {
                    m_cut[k] += std::string("/") + Word(Holds(p, kWillFreeRuneTap) == 1);
                }
                m_rec.Note("step " + U(k) + ": the cut is " + m_cut[k]);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_staged)
                {
                    return "INVALID(his maximum health or a hit did not hold)";
                }
                std::string const value = "high=" + m_cut[kHigh] + ",fall=" + m_cut[kFall] + ",cross=" + m_cut[kCross] +
                                          ",again=" + m_cut[3] + ",below=" + m_cut[kBelow] + ",later=" + m_cut[5];
                bool const ok = value == "high=none,fall=none,cross=-25/8/yes,again=none,below=none,later=-25/8";
                return value + (ok ? "(OK: " : "(BUG: ") + "the cut starts below 30 percent, once in 45 s)";
            }

        private:
            static constexpr size_t kSteps = 6;
            static constexpr uint32 kHigh = 0;
            static constexpr uint32 kFall = 1;
            static constexpr uint32 kCross = 2;
            static constexpr uint32 kBelow = 4;
            static constexpr uint32 kLater = 5;
            static constexpr uint32 kFallDamage = 75000;

            std::string m_cut[kSteps];
            bool m_staged = true;
        };

        /**
         * S2315 `deathknight-will-rune-tap`: rank 3 and Rune Tap 48982. Rune Tap is cast at 50000 health, so that its
         * cooldown runs; then, all blood runes spent, a swing finds him at 30000. `ready`: Rune Tap off cooldown.
         * Rune Tap is cast again at 25000: `went`, `heal`, `blood` (the blood runes ready after it) and `spent` (96171
         * held before the cast and gone after it). `rank1`: the cut's amount after a swing at 30000 with 52284 alone,
         * the cut's cooldown taken off.
         * `blood` is 0 on any code, the runes having been spent: `went` with no rune ready is what proves the free cost.
         *
         * OK at `ready=yes,went=1,heal=10000,blood=0,spent=yes,rank1=-8`. At the base (BUG) the cooldown stays and
         * nothing is free: `ready=no,went=0,heal=0,blood=0,spent=no,rank1=-8`.
         */
        class DeathKnightWillRuneTap : public WillOfTheNecropolisBase
        {
        public:
            DeathKnightWillRuneTap()
                : WillOfTheNecropolisBase("deathknight-will-rune-tap", 2315, "deathknightWillRuneTap") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kWillRank3, kRuneTap }; }
            bool Heals() const override { return true; }

            std::vector<Step> Steps() const override
            {
                return std::vector<Step>(kSteps, Wait(kActMs));
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                Clear(*p);

                if (k == 0)
                {
                    bool const staged = StageMaxHealth(*p, kWillMaxHealth) == kWillMaxHealth;
                    ReadyCast(*p, kRuneTap);
                    p->SetHealth(50000);
                    size_t const from = m_rec.Packets().size();
                    p->CastSpell(p, kRuneTap, false);
                    m_staged = staged && CastsSince(m_rec, from, *p, kRuneTap) == 1 && OnCooldown(*p);
                }
                else if (k == 1)
                {
                    SpendRunes(*p);
                    bool const swung = Swung(*p, *camel, kCrossHealth);
                    m_staged = m_staged && swung;
                    reads["ready"] = OnCooldown(*p) ? 0 : 1;
                    int64 const free = Holds(p, kWillFreeRuneTap);
                    p->SetHealth(kTapHealth);
                    size_t const from = m_rec.Packets().size();
                    p->CastSpell(p, kRuneTap, false);
                    reads["went"] = CastsSince(m_rec, from, *p, kRuneTap);
                    reads["heal"] = int64(p->GetHealth()) - int64(kTapHealth);
                    uint8 const ready = ReadRunes(*p).ready;
                    reads["blood"] = (ready & 1u) + ((ready >> 1) & 1u);
                    reads["spent"] = free == 1 && Holds(p, kWillFreeRuneTap) == 0 ? 1 : 0;
                }
                else
                {
                    p->Auras().RemoveAurasDueToSpell(kWillRank3);
                    p->CastSpell(p, kWillRank1, true);
                    // the 45 s outlast a change of rank: this step reads rank 1's amount, not the gate
                    p->Casting().RemoveSpellCooldown(kWillCut, true);
                    bool const swung = Swung(*p, *camel, kCrossHealth);
                    m_staged = m_staged && swung && Holds(p, kWillRank1) == 1;
                    reads["rank1"] = AmountOf(*p, kWillCut, EFFECT_INDEX_0);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_staged)
                {
                    return "INVALID(his health, a swing, the first Rune Tap or rank 1 did not hold)";
                }
                std::string const value = "ready=" + std::string(Word(Kept(st, 1, "ready") == 1)) +
                                          ",went=" + std::to_string(Kept(st, 1, "went")) +
                                          ",heal=" + std::to_string(Kept(st, 1, "heal")) +
                                          ",blood=" + std::to_string(Kept(st, 1, "blood")) +
                                          ",spent=" + Word(Kept(st, 1, "spent") == 1) +
                                          ",rank1=" + std::to_string(Kept(st, 2, "rank1"));
                bool const ok = value == "ready=yes,went=1,heal=10000,blood=0,spent=yes,rank1=-8";
                return value + (ok ? "(OK: " : "(BUG: ") + "Rune Tap is ready and free after the crossing)";
            }

        private:
            static constexpr size_t kSteps = 3;
            static constexpr uint32 kTapHealth = 25000;

            static bool OnCooldown(Player& p)
            {
                return p.Casting().GetSpellCooldownMgr().HasSpellCooldown(kRuneTap, WorldClock::NowUnixMs());
            }

            bool m_staged = true;
        };
    }

    void RegisterDeathKnightWillOfTheNecropolisScenarios(Runner& r)
    {
        r.Register(new DeathKnightWillOfTheNecropolis());
        r.Register(new DeathKnightWillRuneTap());
    }
}
