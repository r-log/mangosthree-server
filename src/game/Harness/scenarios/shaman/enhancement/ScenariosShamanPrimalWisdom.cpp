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

#include <algorithm>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanPrimalWisdom.cpp
 * @brief Primal Wisdom (1704): the mana a melee attack gives, rolled on each of Stormstrike's two hits, on Lava Lash and
 * on Primal Strike, as on a white swing.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Stormstrike (17364) with its two weapon hits (32175, 32176), Primal Strike (73899), Lava Lash
        /// (60103) and Precision (13843), as prints.py writes them from the client data; the stage's holders (Primal Wisdom
        /// 51522 with its energize 63375 among them) come with the stage.
        std::vector<SpellPrint> const& PrimalWisdomPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 17364: 72 fields, fnv 1dd9e448
                { 17364, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 308 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectSpellClassMask.Flags", 1049603 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 32175 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 32176 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                // 32175: 26 fields, fnv b4df0a15
                { 32175, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 225 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 32176: 26 fields, fnv b4df0a15
                { 32176, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 225 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 73899: 26 fields, fnv 2194ba6e
                { 73899, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 60103: 49 fields, fnv 3b044c7a
                { 60103, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 260 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 40 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 13843: 49 fields, fnv c66a1548
                { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1704 `shaman-primal-wisdom`: the Enhancement stage (a level 85 dwarf shaman who knows Primal Wisdom, 51522; the
         * crit aura at -100), the outfit's Worn Mace (36) in the main hand and a Mace (852) in the off hand, Precision
         * (13843), and a Camel 3 yards ahead. Each step is one use of an ability at the Camel: a triggered cast with the
         * strikes' cooldowns taken off him by call, his mana set to half (so that no restore is held back by a full bar) and
         * the Camel's health set to its maximum first, or one white swing (UnitCombat::AttackerStateUpdate); what it did is read in
         * the step's windows (the damage logs of the hits that landed and the energizes of 63375, the talent's trigger).
         * Steps (1.5 s):
         *  1. the staging;
         *  2-21. twenty Stormstrikes (17364);
         *  22-41. twenty Lava Lashes (60103);
         *  42-61. twenty Primal Strikes (73899);
         *  62-81. twenty casts of Stormstrike's main-hand hit alone (32175);
         *  82-101. twenty casts of its off-hand hit alone (32176);
         *  102-121. twenty white swings.
         *
         * `primalWisdom`: `primalWisdom=storm=<energizes>/<landed hits of 32175 and 32176>,lash=<energizes>,strike=<energizes>,
         * main=<energizes>/<landed>,off=<energizes>/<landed>,swings=<energizes>`. The client's rule: each melee attack of his
         * has the talent's 40 percent to restore 5 percent of his base mana, a Stormstrike's two hits, a Lava Lash and a
         * Primal Strike each as a white swing does. The rolls are the seeded RNG's: the counts are printed, and judged as
         * `n >= 1` over the casts (the chance of none over about forty landed hits is under 0.0001 percent, over twenty Lava
         * Lashes, Primal Strikes or hits alone about 0.004 percent), never one roll. OK when `lash`, `strike`, `main` and
         * `off` are each at least 1, no energize is above its landed hits (a Stormstrike energizes at most once for each of
         * its two hits that landed, never three times in a step: a third roll could only be Stormstrike's own cast; the
         * others at most once each), and every energize is 5 percent of his base mana (63375's 5 through the engine's
         * base-mana rule), to within 1. The master's mask (`[0, 0x10, 0]`) fits Stormstrike's own cast alone: its `storm`
         * is about four in ten casts (printed, not judged), and it reads BUG at `lash=0,strike=0,main=0/20,off=0/20`.
         */
        class ShamanPrimalWisdom : public EnhancementProofScenario
        {
        public:
            ShamanPrimalWisdom() : EnhancementProofScenario("shaman-primal-wisdom", 1704, "primalWisdom") {}

        protected:
            float TargetDistance() const override { return 3.0f; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kStepMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = EnhancementPrintsFor({});
                prints.insert(prints.end(), PrimalWisdomPrints().begin(), PrimalWisdomPrints().end());
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    reads["read"] = 1;
                    return;
                }
                reads["ran"] = 1;
                camel->SetHealth(camel->GetMaxHealth());
                if (k == kStageStep)
                {
                    uint32 shield = 0;
                    Item* off = OffHandWeapon(*p, shield);
                    reads["off"] = off ? 1 : 0;
                    reads["talent"] = Holds(p, kPrimalWisdom);
                    reads["base"] = int64(p->GetCreateMana());
                    PutPrecision(*p);
                    m_rec.Note(std::string("his off hand: ") + (off ? "a weapon" : "none") + "; he " + (reads["talent"] ? "holds " : "does not hold ") +
                               U(kPrimalWisdom) + "; his base mana " + std::to_string(reads["base"]));
                    return;
                }
                PutPrecision(*p);
                ClearStrikeCooldowns(*p);
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA) / 2);
                if (k >= kSwingFirst)
                {
                    p->Combat().AttackerStateUpdate(camel);
                    m_rec.Note("he swings at the Camel");
                    return;
                }
                uint32 const spell = SpellOf(k);
                p->CastSpell(camel, spell, true);
                m_rec.Note("he uses " + U(spell) + " at the Camel, triggered, at half mana");
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                bool const staged = Kept(st, kStageStep, "off") == 1 && Kept(st, kStageStep, "talent") == 1 && Kept(st, kStageStep, "base") > 0;
                int64 const each = Kept(st, kStageStep, "base") * kEnergizePercent / 100;
                Tally const storm = TallyOf(st, kStormFirst, kLashFirst - 1, each);
                Tally const lash = TallyOf(st, kLashFirst, kStrikeFirst - 1, each);
                Tally const strike = TallyOf(st, kStrikeFirst, kMainFirst - 1, each);
                Tally const main = TallyOf(st, kMainFirst, kOffFirst - 1, each);
                Tally const off = TallyOf(st, kOffFirst, kSwingFirst - 1, each);
                Tally const swings = TallyOf(st, kSwingFirst, kSteps - 1, each);
                // A Stormstrike's two hits land together, so its steps count both hits; the others one hit each. No
                // Stormstrike step energizes three times: a third roll could only be Stormstrike's own cast.
                uint32 hits = 0;
                uint32 mostInAStep = 0;
                for (uint32 k = kStormFirst; k < kLashFirst; ++k)
                {
                    hits += uint32(HitLogsOf(k, kStormstrikeMainHit).size() + HitLogsOf(k, kStormstrikeOffHit).size());
                    mostInAStep = std::max(mostInAStep, TallyOf(st, k, k, each).energizes);
                }
                bool const counted = lash.energizes >= 1 && strike.energizes >= 1 && main.energizes >= 1 && off.energizes >= 1 &&
                                     storm.energizes <= hits && mostInAStep <= 2 && lash.energizes <= lash.landed &&
                                     strike.energizes <= strike.landed && main.energizes <= main.landed && off.energizes <= off.landed;
                bool const amountsOk = storm.amountsOk && lash.amountsOk && strike.amountsOk && main.amountsOk && off.amountsOk && swings.amountsOk;
                bool const ok = staged && counted && amountsOk;
                std::string const value = "storm=" + U(storm.energizes) + "/" + U(hits) + ",lash=" + U(lash.energizes) + ",strike=" + U(strike.energizes) +
                                          ",main=" + U(main.energizes) + "/" + U(main.landed) + ",off=" + U(off.energizes) + "/" + U(off.landed) +
                                          ",swings=" + U(swings.energizes);
                std::string const detail =
                    "a Stormstrike's main-hand and off-hand hits, a Lava Lash and a Primal Strike each roll Primal Wisdom's 40 percent as a white swing does: "
                    "at least one energize of Lava Lash, Primal Strike and each hit alone over the casts, none above its landed hits (Lava Lash " +
                    U(lash.landed) + " landed, Primal Strike " + U(strike.landed) + "), at most two in a Stormstrike step (" + U(mostInAStep) + "), each " +
                    std::to_string(each) + " (5 percent of his base mana " + std::to_string(Kept(st, kStageStep, "base")) + ") to within " +
                    std::to_string(kSlack) + ": " + (amountsOk ? "yes" : "no") + "; the staging held: " + (staged ? "yes" : "no");
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// What one phase of the steps counted: the hits of its ability that landed, the energizes of 63375 and whether
            /// each was the wanted amount.
            struct Tally
            {
                uint32 landed = 0;
                uint32 energizes = 0;
                bool amountsOk = true;
            };

            Tally TallyOf(St const& st, uint32 first, uint32 last, int64 each) const
            {
                Tally tally;
                (void)st;
                for (uint32 k = first; k <= last; ++k)
                {
                    tally.landed += uint32(HitLogsOf(k, HitSpellOf(k)).size());
                    std::string const amounts = EnergizeAmounts(k, kPrimalWisdomEnergize);
                    size_t at = 0;
                    while (at < amounts.size())
                    {
                        size_t const end = amounts.find('+', at);
                        int64 const amount = std::stoll(amounts.substr(at, end == std::string::npos ? std::string::npos : end - at));
                        tally.energizes += 1;
                        int64 const gap = amount > each ? amount - each : each - amount;
                        tally.amountsOk = tally.amountsOk && gap <= kSlack;
                        at = end == std::string::npos ? amounts.size() : end + 1;
                    }
                }
                return tally;
            }

            /// The spell step k uses: Stormstrike, Lava Lash, Primal Strike, then Stormstrike's main-hand and off-hand hits alone.
            static uint32 SpellOf(uint32 k)
            {
                return k < kLashFirst ? kStormstrike : k < kStrikeFirst ? kLavaLash : k < kMainFirst ? kPrimalStrike :
                       k < kOffFirst ? kStormstrikeMainHit : kStormstrikeOffHit;
            }

            /// The hit whose landing a step counts: Stormstrike's main-hand hit, Lava Lash, Primal Strike, each hit alone; 0 (no
            /// hit) for a swing.
            static uint32 HitSpellOf(uint32 k)
            {
                return k < kSwingFirst ? (k < kLashFirst ? kStormstrikeMainHit : SpellOf(k)) : 0;
            }

            static constexpr uint32 kPrimalWisdom = 51522;
            static constexpr uint32 kPrimalWisdomEnergize = 63375;
            static constexpr int64 kEnergizePercent = 5;               ///< 63375 effect 0, percent of his base mana
            static constexpr int64 kSlack = 1;
            static constexpr uint32 kStepMs = 1500;
            static constexpr uint32 kStageStep = 0;
            static constexpr uint32 kStormFirst = 1;                   ///< twenty Stormstrikes
            static constexpr uint32 kLashFirst = 21;                   ///< twenty Lava Lashes
            static constexpr uint32 kStrikeFirst = 41;                 ///< twenty Primal Strikes
            static constexpr uint32 kMainFirst = 61;                   ///< twenty main-hand hits alone (32175)
            static constexpr uint32 kOffFirst = 81;                    ///< twenty off-hand hits alone (32176)
            static constexpr uint32 kSwingFirst = 101;                 ///< twenty white swings
            static constexpr uint32 kSteps = 121;
        };
    }

    void RegisterShamanPrimalWisdomScenarios(Runner& r)
    {
        r.Register(new ShamanPrimalWisdom());
    }
}
