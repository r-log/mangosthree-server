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

#include "Harness/scenarios/warrior/WarriorScenarioHelpers.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarriorEnragedRegeneration.cpp
 * @brief The scenario of Enraged Regeneration (1923): its heal, and that no new Enrage effect of his own is gained
 * while it heals.
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of the Enrage talent's three ranks (12317, 13045, 13046) and their buffs (12880, 14201,
        /// 14202), Berserker Rage (18499) and Enraged Regeneration (55694), as prints.py writes them from the client
        /// data, besides the Fury path's (FuryPathPrints): Death Wish (12292) is on the path.
        std::vector<SpellPrint> const& EnragedRegenerationPrints()
        {
            static std::vector<SpellPrint> const prints = FuryPathPrints(
            {
// 12317: 26 fields, fnv 4154ca46
{ 12317, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 12880 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12880: 26 fields, fnv a7d8d29b
{ 12880, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 13045: 26 fields, fnv 09901d89
{ 13045, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 14201 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 14201: 26 fields, fnv c5b1c467
{ 14201, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 7 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 13046: 26 fields, fnv 69d31500
{ 13046, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 14202 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 14202: 26 fields, fnv 3ba14c2b
{ 14202, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 18499: 72 fields, fnv 567c54a1
{ 18499, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 77 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 14 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 77 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 30 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 55694: 26 fields, fnv 7bcdccb5
{ 55694, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 20 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1923 `warrior-enraged-regeneration`: a level 85 human warrior in Battle Stance with a one-hander in each
         * hand and maximum health 150000, staged as a Fury warrior with the Enrage talent's third rank (13046),
         * Berserker Rage and Enraged Regeneration (55694) in his kit, a Camel three yards ahead, held in combat. Every
         * swing is made by call with its outcome and the answer of the talent's chance armed (the fixture's seams). In
         * four steps:
         *  1. the stage (no swing);
         *  2. Berserker Rage by call (the Enrage state), his health at 50000, rage 50, and Enraged Regeneration cast as
         *     the client casts it: ten ticks of 3 percent of his maximum health (4500 of 150000; the data's aura 20
         *     holds 3, every 1000 ms, 10000 ms), read at the ticks of the heal logs of this step and the next;
         *  3. 2.5 s into the heal, Berserker Rage taken off, then he casts Death Wish (12292) and Berserker Rage
         *     (18499) as the client casts them (cooldowns and the global cooldown off first), and a main-hand swing
         *     that hits with the chance of the Enrage talent answered as landed, 14202 taken off first: what the casts
         *     and the swing leave on him;
         *  4. 700 ms after the heal ended: the three again in the order the talent, Death Wish, Berserker Rage, each
         *     read in the act that makes it (Death Wish's cast takes the talent's buff off him, so the talent comes
         *     first).
         * While Enraged Regeneration heals him no new Enrage effect of his own is gained: Death Wish and Berserker Rage
         * are refused (SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW, 176: no cooldown is spent), the Enrage talent's landed
         * chance starts nothing; enrages already running stay. The client's text: "Can only be used while Enraged, and
         * new Enrage effects may not be gained while active."
         *
         * `enragedRegeneration`: `regen=<ticks>x<a tick>,during=<Death Wish>/<Berserker Rage>/<the talent's 14202>,
         * after=<14202>/<Death Wish>/<Berserker Rage>`, each cast's end as the line prints it: the number of its
         * refusal, or `lands` when its aura stands, `none` when it does not. OK at
         * `regen=10x4500,during=176/176/none,after=lands/lands/lands` (head). Master refuses nothing, so
         * `during=lands/lands/lands` (BUG; the heal and the three after the end read the same on both trees, on the
         * world 22.16.041 for the talent).
         */
        class WarriorEnragedRegeneration : public WarriorEnrageScenario
        {
        public:
            WarriorEnragedRegeneration() : WarriorEnrageScenario("warrior-enraged-regeneration", 1923, "enragedRegeneration") {}

        protected:
            bool StagesEnrage() const override { return true; }

            std::vector<uint32> KitSpells() const override { return { kEnragedRegeneration, kBerserkerRage }; }

            void AfterStage(Player& p) override
            {
                m_dual = GiveDualWield(p);
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
                StageMaxHealth(p, kEnrageHealth);
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps(kSteps);
                steps[kStage] = Wait(kShortMs);
                steps[kHeal] = Wait(kStepMs);
                steps[kDuring] = Wait(kDuringMs);
                steps[kAfter] = Wait(kStepMs);
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return EnragedRegenerationPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["unforced"] = 0;
                HoldInCombat(*p, *camel);
                switch (k)
                {
                    case kStage:
                        reads["held"] = Holds(p, kEnrageTalent);
                        m_rec.Note("his Enrage talent " + U(kEnrageTalent) + ": " + HolderOf(p, kEnrageTalent) + "; his maximum health " + U(p->GetMaxHealth()));
                        break;
                    case kHeal:
                        ReadHeal(*p, k, reads);
                        break;
                    case kDuring:
                        ReadDuring(*p, *camel, k, reads);
                        break;
                    default:
                        ReadAfter(*p, *camel, k, reads);
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(kSteps) + ")";
                }
                // the ticks of the heal in the windows of the two steps that run it, each against 3 percent of the
                // maximum health the cast read
                std::vector<PeriodicTickRead> ticks = PeriodicTicksOf(kHeal, kEnragedRegeneration);
                std::vector<PeriodicTickRead> const later = PeriodicTicksOf(kDuring, kEnragedRegeneration);
                ticks.insert(ticks.end(), later.begin(), later.end());
                int64 const want = Kept(st, kHeal, "maxHealth") * kPercent / 100;
                bool everyTick = !ticks.empty();
                bool crit = false;
                for (PeriodicTickRead const& tick : ticks)
                {
                    everyTick = everyTick && tick.amount == want;
                    crit = crit || tick.crit;
                }
                std::string const regen = std::to_string(ticks.size()) + "x" + std::to_string(ticks.empty() ? -1 : ticks[0].amount);
                std::string const during = EndWord(CastFailedResult(kDuring, kDeathWish), Kept(st, kDuring, "dw") == 1) + "/" +
                                           EndWord(CastFailedResult(kDuring, kBerserkerRage), Kept(st, kDuring, "br") == 1) + "/" +
                                           (Kept(st, kDuring, "talent") == 1 ? "lands" : "none");
                std::string const after = std::string(Kept(st, kAfter, "talent") == 1 ? "lands" : "none") + "/" +
                                          EndWord(CastFailedResult(kAfter, kDeathWish), Kept(st, kAfter, "dw") == 1) + "/" +
                                          EndWord(CastFailedResult(kAfter, kBerserkerRage), Kept(st, kAfter, "br") == 1);
                std::string const value = "regen=" + regen + ",during=" + during + ",after=" + after;
                int64 unforced = 0;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    unforced += Kept(st, k, "unforced") > 0 ? 1 : 0;
                }
                bool const staged = m_dual && Kept(st, kStage, "held") == 1 && unforced == 0 && Kept(st, kHeal, "state") == 1 &&
                                    Kept(st, kHeal, "maxHealth") == int64(kEnrageHealth) && Kept(st, kHeal, "regen") == 1 &&
                                    Kept(st, kHeal, "ms") == int64(kRegenMs) && CastFailedResult(kHeal, kEnragedRegeneration) < 0 &&
                                    Kept(st, kDuring, "maxHealth") == int64(kEnrageHealth) && Kept(st, kAfter, "regenGone") == 1 && !crit;
                if (!staged)
                {
                    return "INVALID(the one-hander in each hand or the Enrage talent was not as the scenario needs, a swing was not given its armed outcome, "
                           "Berserker Rage did not set the state, Enraged Regeneration was refused, did not run its 10000 ms or was still on him at the "
                           "last step, his maximum health was not 150000, or a tick crit: " + value + ")";
                }
                bool const ok = everyTick && ticks.size() == kTicks && during == "176/176/none" && after == "lands/lands/lands";
                std::string const detail =
                    "Enraged Regeneration heals 3 percent of his maximum health a second for ten ticks; while it heals Death Wish and Berserker Rage are "
                    "refused with 176 (SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW) and the Enrage talent's landed chance starts no 14202; after it ends the "
                    "talent, Death Wish and Berserker Rage all land; master refuses neither cast and gives the buff";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The steps, in order.
            enum : uint32
            {
                kStage, kHeal, kDuring, kAfter,
                kSteps
            };

            /// From 2.5 s into the heal to 700 ms after its 10000 ms.
            static constexpr uint32 kDuringMs = 8200;
            /// His health when it is cast: ten ticks of 4500 never reach the maximum.
            static constexpr uint32 kHurtHealth = 50000;
            /// The heal's aura amount: 3 percent of the maximum health a tick.
            static constexpr int64 kPercent = 3;
            static constexpr size_t kTicks = 10;                ///< 10000 ms over 1000 ms

            bool m_dual = false;                                ///< the one-hander in each hand held

            /// One white swing of the main hand that hits, the chance of the talent answered as landed, into the reads
            /// under `key` (the buff's holder, 1 or 0); a swing the fixture did not give its outcome counts in
            /// `unforced`.
            static void LandedHit(Player& p, Creature& camel, std::map<std::string, int64>& reads, char const* key)
            {
                p.Auras().RemoveAurasDueToSpell(kEnrageBuff);
                uint32 asked = 0;
                SwingRead const swing = EnrageSwing(p, camel, BASE_ATTACK, Combat::ForcedOutcome::Hit, true, asked);
                if (!swing.answered || swing.forced != Combat::ForcedOutcome::Hit)
                {
                    reads["unforced"] = reads["unforced"] + 1;
                }
                reads[key] = Holds(&p, kEnrageBuff);
            }

            /// A cast of `spell` as the client casts it, with its cooldown and the global cooldown off and his rage at
            /// the most; the holder of `spell` after it (1 or 0) into the reads under `key`.
            void CastReading(Player& p, uint32 spell, uint32 k, std::map<std::string, int64>& reads, char const* key)
            {
                ReadyAgain(p, spell);
                SetRage(p, 1000);
                CastAsHandler(&p, spell, &p, uint8(k + 1));
                reads[key] = Holds(&p, spell);
            }

            /// Berserker Rage by call (the state), his health at 50000, rage 50 and Enraged Regeneration cast.
            void ReadHeal(Player& p, uint32 k, std::map<std::string, int64>& reads)
            {
                reads["state"] = EnrageBy(p, kBerserkerRage) ? 1 : 0;
                p.SetHealth(kHurtHealth);
                ReadyAgain(p, kEnragedRegeneration);
                SetRage(p, kRegenRage);
                reads["maxHealth"] = int64(p.GetMaxHealth());
                CastAsHandler(&p, kEnragedRegeneration, &p, uint8(k + 1));
                reads["regen"] = Holds(&p, kEnragedRegeneration);
                reads["ms"] = HolderMsOf(&p, kEnragedRegeneration);
                m_rec.Note("Berserker Rage by call: the state " + std::string(reads["state"] ? "set" : "clear") + "; Enraged Regeneration cast: " +
                           HolderOf(&p, kEnragedRegeneration) + ", " + std::to_string(reads["ms"]) + " ms, his health " + U(p.GetHealth()) + " of " +
                           U(p.GetMaxHealth()));
            }

            /// During the heal: Berserker Rage off, Death Wish and Berserker Rage cast, a landed chance on a main-hand
            /// hit.
            void ReadDuring(Player& p, Creature& camel, uint32 k, std::map<std::string, int64>& reads)
            {
                reads["maxHealth"] = int64(p.GetMaxHealth());
                p.Auras().RemoveAurasDueToSpell(kBerserkerRage);
                p.Auras().RemoveAurasDueToSpell(kDeathWish);
                CastReading(p, kDeathWish, k, reads, "dw");
                CastReading(p, kBerserkerRage, k, reads, "br");
                LandedHit(p, camel, reads, "talent");
                m_rec.Note("during Enraged Regeneration " + HolderOf(&p, kEnragedRegeneration) + ": Death Wish " + HolderOf(&p, kDeathWish) + ", Berserker Rage " +
                           HolderOf(&p, kBerserkerRage) + ", the talent's buff " + HolderOf(&p, kEnrageBuff));
            }

            /// After the heal: every Enrage taken off, then the talent's landed chance on a hit (its buff then taken
            /// off), Death Wish cast and Berserker Rage cast.
            void ReadAfter(Player& p, Creature& camel, uint32 k, std::map<std::string, int64>& reads)
            {
                reads["regenGone"] = Holds(&p, kEnragedRegeneration) ? 0 : 1;
                p.Auras().RemoveAurasDueToSpell(kDeathWish);
                p.Auras().RemoveAurasDueToSpell(kBerserkerRage);
                LandedHit(p, camel, reads, "talent");
                p.Auras().RemoveAurasDueToSpell(kEnrageBuff);
                CastReading(p, kDeathWish, k, reads, "dw");
                CastReading(p, kBerserkerRage, k, reads, "br");
                m_rec.Note("after the heal: the talent's buff landed " + std::string(reads["talent"] ? "yes" : "no") + "; Death Wish " + HolderOf(&p, kDeathWish) +
                           ", Berserker Rage " + HolderOf(&p, kBerserkerRage));
            }
        };
    }

    void RegisterWarriorEnragedRegenerationScenarios(Runner& r)
    {
        r.Register(new WarriorEnragedRegeneration());
    }
}
