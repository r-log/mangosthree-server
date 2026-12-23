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

#include "Harness/StagedWarlockScenario.h"
#include "Harness/scenarios/warlock/WarlockScenarioHelpers.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarlockDrainLife.cpp
 * @brief The drains' scenario: Drain Life (689) and Drain Soul (1120) at the Camel, the heal of the first and the
 * execute of the second. Order 1312.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1312 `warlock-drains`: Drain Life (689) and Drain Soul (1120) at the Camel ten yards ahead, by a level 85 human
         * warlock with no talents, spell power 1000, three Soul Shards and no crit (23434 at -100). His health is set to
         * half by call before each Drain Life, so that no heal is cut by his full health; his mana is set to its maximum
         * before each cast. A channel is cast at the next update, so each step is long enough for its ticks, and a step
         * starts 300 ms after a multiple of 2 s, which no regeneration pulse of a Camel falls on. Steps, each a wait whose
         * act is named:
         *  1. at 0.3 s: his health to half, then Drain Life at the Camel, a channel of 3 s with a tick every second; the
         *     step lasts 4 s;
         *  2. at 4.3 s: Soulburn (74434) at himself; the step lasts 2 s;
         *  3. at 6.3 s: his health to half, then Drain Life as his client casts it (689), which the cast handler swaps for
         *     Drain Life under Soulburn (89420: 1.5 s, a tick every half second); the step lasts 2 s;
         *  4. at 8.3 s: Soulburn taken off by call if he holds it, the Camel's health to its maximum, then Drain Soul at
         *     the Camel, a channel of 15 s with a tick every 3 s; the step lasts 16 s;
         *  5. at 24.3 s: the Camel's health to 20% of its maximum, then Drain Soul again; the step lasts 16 s;
         *  6. at 40.3 s: the Camel's health to 30% of its maximum, then Drain Soul; the step lasts 8 s, which holds its
         *     ticks 1 and 2 (about 43.4 and 46.4 s);
         *  7. at 48.3 s: the Camel's health to 20%, between ticks 2 and 3, nothing cast; the step lasts 10 s, which holds
         *     the channel's ticks 3 to 5 (about 49.4, 52.4 and 55.4 s);
         *  8. at 58.3 s: nothing done; the step marks the end.
         * Each heal is the SMSG_SPELLHEALLOG of 89653 about him in its step's windows; each tick is the periodic log of its
         * spell. Drain Soul's execute is read at each tick: the channel begun at 30% deals its plain tick until the Camel
         * falls to 20%, then double.
         *
         * `drains`: `drains=life=<ticks of 689 in step 1>/<the heals joined by +>,soulburn=<ticks of 89420 in step 3>/<the
         * heals joined by +>,soul=<a tick at full health>/<a tick at 20%>/<the second over the first, in hundredths>,
         * cross=<ticks at 30%>:<the first>/<ticks after the fall>:<the first>`.
         * OK when each tick of Drain Life and of its Soulburn twin comes with one heal of 2% of his maximum health, the
         * fraction cut off (89653's effect, 2: "restoring $89653s1% of the caster's total health"), every tick of Drain
         * Soul at 20% is double every tick at full health within a point (the text: "at or below 25% health ... double the
         * normal damage"; the ratio is 200), and in the channel begun at 30% two ticks are plain and the three after the
         * Camel's fall to 20% are double within a point. The master heals nothing, deals four times the damage at 20%
         * (ratio 400) and decides that at the channel's apply, so the channel begun at 30% stays plain throughout: BUG.
         */
        class WarlockDrains : public WarlockDotsScenario
        {
        public:
            WarlockDrains() : WarlockDotsScenario("warlock-drains", 1312, "drains") {}

        protected:
            std::vector<uint32> Spells() const override { return { kDrainLife, kDrainSoul, kSoulburn }; }
            int32 SpellPower() const override { return kSpellPower; }
            bool Heals() const override { return true; }

            void AfterStage(Player& p) override
            {
                WarlockDotsScenario::AfterStage(p);
                StageShards(p, kShards);
                m_rec.Note("his shards " + U(Shards(p)) + " of " + U(p.GetMaxPower(POWER_SOUL_SHARDS)) + " set by call");
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kLifeMs), Wait(kSoulburnMs), Wait(kBurnMs), Wait(kFullMs), Wait(kLowMs), Wait(kCrossMs), Wait(kFallMs),
                         Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return {
                    // 689: 49 fields, fnv 77210027
                    { 689, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1040455827 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 89420: 49 fields, fnv f4519041
                    { 89420, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 500 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1040455827 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 89653: 26 fields, fnv d429812f
                    { 89653, { { "eff0.present", 1 }, { "eff0.Effect", 136 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 8796093022208 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 74434: 49 fields, fnv c32df9e6
                    { 74434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 550292684800 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 332 }, { "eff1.EffectBasePoints", 89420 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 10 }, { "eff1.EffectSpellClassMask.Flags", 8 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 93312: 26 fields, fnv 4d8bc7ed
                    { 93312, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 8589935616 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 1120: 49 fields, fnv 5d0fcd98
                    { 1120, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1052870967 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 25 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
                    // 13843: 49 fields, fnv c66a1548
                    { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 23434: 26 fields, fnv 6bb46cc2
                    { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || atRead)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["ran"] = 1;
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                if (k == kLife || k == kBurn)
                {
                    p->SetHealth(p->GetMaxHealth() / 2);
                    reads["maxHealth"] = p->GetMaxHealth();
                    reads["soulburn"] = Holds(p, kSoulburn);
                    reads["cast"] = k == kLife ? int64(CastAsHandler(p, kDrainLife, camel, uint8(k + 1)))
                                               : int64(CastAsClient(p, kDrainLife, camel, uint8(k + 1)));
                    m_rec.Note("his health " + U(p->GetHealth()) + " of " + U(p->GetMaxHealth()) + " set to half by call; he casts Drain Life with Soulburn " +
                               (reads["soulburn"] ? "held" : "not held") + (k == kLife ? " through the cast handler" : " as his client does") +
                               ": cast " + U(uint32(reads["cast"])));
                }
                else if (k == kSoulburnStep)
                {
                    reads["cast"] = int64(CastAsHandler(p, kSoulburn, p, uint8(k + 1)));
                    reads["held"] = Holds(p, kSoulburn);
                    m_rec.Note("he casts Soulburn: cast " + U(uint32(reads["cast"])) + ", his 74434 " + HolderOf(p, kSoulburn) +
                               ", his shards " + U(Shards(*p)));
                }
                else if (k == kFull || k == kLow || k == kCross)
                {
                    if (k == kFull)
                    {
                        reads["soulburn"] = Holds(p, kSoulburn);
                        p->Auras().RemoveAurasDueToSpell(kSoulburn);
                        m_rec.Note(std::string("his Soulburn ") + (reads["soulburn"] ? "was still on him; taken off by call" : "is gone"));
                    }
                    camel->SetHealth(k == kFull ? camel->GetMaxHealth() : camel->GetMaxHealth() * (k == kLow ? kLowPercent : kCrossPercent) / 100);
                    reads["camelHealth"] = camel->GetHealth();
                    reads["camelMax"] = camel->GetMaxHealth();
                    reads["cast"] = int64(CastAsHandler(p, kDrainSoul, camel, uint8(k + 1)));
                    m_rec.Note("the Camel's health " + U(camel->GetHealth()) + " of " + U(camel->GetMaxHealth()) + " set by call; he casts Drain Soul: cast " +
                               U(uint32(reads["cast"])));
                }
                else if (k == kFall)
                {
                    camel->SetHealth(camel->GetMaxHealth() * kLowPercent / 100);
                    reads["camelHealth"] = camel->GetHealth();
                    reads["camelMax"] = camel->GetMaxHealth();
                    reads["held"] = Holds(camel, kDrainSoul);
                    m_rec.Note("the Camel's health " + U(camel->GetHealth()) + " of " + U(camel->GetMaxHealth()) + " set by call, between two ticks of the "
                               "channel begun at 30%, which the Camel " + (reads["held"] ? "still holds" : "no longer holds"));
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                bool ran = true;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    ran = ran && Kept(st, k, "ran") == 1;
                }
                ran = ran && Kept(st, kLife, "cast") == int64(kDrainLife) && Kept(st, kBurn, "cast") == int64(kDrainLife) &&
                      Kept(st, kSoulburnStep, "held") == 1 && Kept(st, kBurn, "soulburn") == 1 && Kept(st, kLife, "soulburn") == 0 &&
                      Kept(st, kFull, "cast") == int64(kDrainSoul) && Kept(st, kLow, "cast") == int64(kDrainSoul) &&
                      Kept(st, kCross, "cast") == int64(kDrainSoul);

                // Drain Life, and Drain Life under Soulburn: a heal of 2% of his maximum health with each tick.
                std::vector<uint32> const lifeTicks = TickAmounts(kLife, kDrainLife);
                std::vector<uint32> const lifeHeals = HealAmounts(kLife, kHeal);
                std::vector<uint32> const burnTicks = TickAmounts(kBurn, kBurnLife);
                std::vector<uint32> const burnHeals = HealAmounts(kBurn, kHeal);
                int64 const maxHealth = Kept(st, kLife, "maxHealth");
                uint32 const percent = uint32(DataPercent());
                uint32 const wanted = maxHealth > 0 ? uint32(maxHealth) * percent / 100 : 0;
                auto healed = [wanted](std::vector<uint32> const& ticks, std::vector<uint32> const& heals)
                {
                    bool good = ticks.size() >= 2 && heals.size() == ticks.size() && wanted > 0;
                    for (size_t i = 0; good && i < heals.size(); ++i)
                    {
                        good = heals[i] == wanted;
                    }
                    return good;
                };

                // Drain Soul: the ticks at full health, and at 20%.
                std::vector<uint32> const full = TickAmounts(kFull, kDrainSoul);
                std::vector<uint32> const low = TickAmounts(kLow, kDrainSoul);
                bool souls = full.size() >= 2 && low.size() >= 2 && full.front() > 0;
                for (size_t i = 0; souls && i < full.size(); ++i)
                {
                    souls = full[i] == full.front();
                }
                for (size_t i = 0; souls && i < low.size(); ++i)
                {
                    souls = Near(low[i], 2 * uint64(full.front()));
                }
                uint64 const ratio = !full.empty() && !low.empty() && full.front()
                                         ? (uint64(low.front()) * 100 + full.front() / 2) / full.front() : 0;

                // Drain Soul begun at 30%: its first two ticks are plain, and once the Camel has fallen to 20% the three after
                // are double, as the execute is read at each tick.
                std::vector<uint32> const before = TickAmounts(kCross, kDrainSoul);
                std::vector<uint32> const after = TickAmounts(kFall, kDrainSoul);
                bool crossed = before.size() == 2 && after.size() == 3 && Kept(st, kFall, "held") == 1 && !full.empty() && full.front() > 0;
                for (size_t i = 0; crossed && i < before.size(); ++i)
                {
                    crossed = before[i] == full.front();
                }
                for (size_t i = 0; crossed && i < after.size(); ++i)
                {
                    crossed = Near(after[i], 2 * uint64(full.front()));
                }

                bool const ok = ran && healed(lifeTicks, lifeHeals) && healed(burnTicks, burnHeals) && souls && crossed;
                std::string const value = "drains=life=" + U(uint32(lifeTicks.size())) + "/" + Joined(lifeHeals) + ",soulburn=" +
                                          U(uint32(burnTicks.size())) + "/" + Joined(burnHeals) + ",soul=" +
                                          (full.empty() ? std::string("none") : U(full.front())) + "/" +
                                          (low.empty() ? std::string("none") : U(low.front())) + "/" + U(ratio) + ",cross=" + U(uint32(before.size())) + ":" +
                                          (before.empty() ? std::string("none") : U(before.front())) + "/" + U(uint32(after.size())) + ":" +
                                          (after.empty() ? std::string("none") : U(after.front()));
                std::string const detail =
                    "each tick of Drain Life (" + U(kDrainLife) + ") and of its Soulburn twin (" + U(kBurnLife) + ") heals him through " + U(kHeal) +
                    " for " + U(percent) + "% of his maximum health (" + U(wanted) + ", the fraction cut off), and Drain Soul (" + U(kDrainSoul) +
                    ") at 20% of the Camel's health deals double each tick of Drain Soul at full health (ratio 200), and a channel begun at 30% deals "
                    "its plain tick until the Camel falls to 20% and double after, the execute being read at each tick; the 3.3.5 code heals nothing, "
                    "deals four times (ratio 400) and decides it once, at the channel's apply";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kDrainLife = 689;
            static constexpr uint32 kBurnLife = 89420;          ///< Drain Life under Soulburn
            static constexpr uint32 kHeal = 89653;              ///< the heal of each tick: 2% of his maximum health
            static constexpr uint32 kDrainSoul = 1120;
            static constexpr uint32 kSoulburn = 74434;
            static constexpr int32 kSpellPower = 1000;
            static constexpr uint32 kShards = 3;
            static constexpr uint32 kLowPercent = 20;           ///< under the 25% of Drain Soul's third effect
            static constexpr uint32 kCrossPercent = 30;         ///< over it: the channel begun here is plain until the Camel falls
            static constexpr uint32 kLifeMs = 4000;
            static constexpr uint32 kSoulburnMs = 2000;
            static constexpr uint32 kBurnMs = 2000;
            static constexpr uint32 kFullMs = 16000;
            static constexpr uint32 kLowMs = 16000;
            static constexpr uint32 kCrossMs = 8000;            ///< holds the ticks 1 and 2 of the channel begun at 30%
            static constexpr uint32 kFallMs = 10000;            ///< holds its ticks 3 to 5
            static constexpr uint32 kEndMs = 2000;
            static constexpr size_t kSteps = 8;
            static constexpr uint32 kLife = 0;
            static constexpr uint32 kSoulburnStep = 1;
            static constexpr uint32 kBurn = 2;
            static constexpr uint32 kFull = 3;
            static constexpr uint32 kLow = 4;
            static constexpr uint32 kCross = 5;
            static constexpr uint32 kFall = 6;

            /// The percent of his maximum health the heal's effect holds in the client's data.
            static int32 DataPercent()
            {
                SpellEntry const* info = sSpellStore.LookupEntry(kHeal);
                return info ? info->CalculateSimpleValue(EFFECT_INDEX_0) : 0;
            }
        };
    }

    void RegisterWarlockDrainLifeScenarios(Runner& r)
    {
        r.Register(new WarlockDrains());
    }
}
