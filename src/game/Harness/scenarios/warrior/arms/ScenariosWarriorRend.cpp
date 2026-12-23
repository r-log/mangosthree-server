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
#include "Opcodes.h"
#include "data/dbc/DBCStores.h"

#include <cmath>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarriorRend.cpp
 * @brief The scenario of Rend's bleed: its weapon term and its crit (1838).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of Rend (772) and of its bleed (94009), as prints.py writes them from the client data; the base
        /// prints (the stances, Defensive State, Victorious State and Victorious) come from WarriorPrints.
        std::vector<SpellPrint> const& RendPrints()
        {
            static std::vector<SpellPrint> const prints = WarriorPrints(
            {
// 772: 26 fields, fnv c2ae2765
{ 772, { { "eff0.present", 1 }, { "eff0.Effect", 64 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 94009 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 94009: 26 fields, fnv f803906b
{ 94009, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1838 `warrior-rend`: a level 85 human warrior in Battle Stance with a two-hander in his main hand and a Camel three
         * yards ahead. He casts Rend (772) twice at it, each cast with a plain hit forced and rage set to its maximum:
         *  1. at the attack power he is staged with: Rend's bleed (94009) is read over its six ticks (the first at the
         *     application, then one every 3 s), the fourth tick of the cast (at 9 s) forced to crit (the crit roll of a tick is
         *     the seam's special crit: the cast itself asks no such roll, so the fourth roll armed is the fourth tick's, and a
         *     plain tick is armed a no-crit outcome, so no tick rolls freely);
         *  2. after kAddedAttackPower more attack power is added as an item's attack power stat adds it, the bleed taken off
         *     the Camel first: the first tick, the one at the application.
         *
         * The client's text of the bleed reads "bleed for $o1 damage plus an additional ${0.25*6*(($MWB+$mwb)/2+$AP/14*$MWS)}
         * over $d": a quarter of the weapon term on each of six ticks, $o1 the bleed's own base a tick. That base is scaled:
         * 94009 holds scaling 753 (class 1, coefficient 0.094), so at level 85 it is 0.094 x 1125.23 = 105.77,
         * which the engine rounds to 106 a tick (a scaled aura amount, CW16; the client's $o1 truncates and reads
         * 525 at 85: 105 over the five periods of its 15 s; the sixth tick, at the application, comes from the
         * apply tick, so six ticks deal the base each). The bleed is not reduced by armor (its mechanic is bleed),
         * and Battle Stance's passive (21156, +5% damage done) multiplies a bleed tick, so a tick is (106 + a
         * quarter of (the mean of his main hand's damage + his attack power x his main hand's base attack time
         * over 14000), the fraction cut off) x 1.05, the fraction cut off; his weapon and attack power are read at
         * the cast, the base and the stance's percent as the engine gives them. A crit tick is twice it.
         *
         * `rend`: `ticks=<n>,crits=<n>,tick=<first plain tick>/<wanted>,crit=<the crit tick>/<twice the wanted>,second=
         * <first tick of the second cast>/<wanted>`. OK at six ticks, one crit, and each amount within 1% (or 2 points) of its
         * wanted one. The master's Rend adds a fifth of the term a tick in place of a quarter (BUG: the first tick falls short
         * by a twentieth of the term); the head's is the text's (OK). The crit works on both trees (Aura::IsCritFromAbilityAura rolls
         * UnitCombat::IsSpellCrit for every periodic damage tick, and the bleed's defense type is the melee one).
         */
        class WarriorRend : public WarriorStrikeScenario
        {
        public:
            WarriorRend() : WarriorStrikeScenario("warrior-rend", 1838, "rend") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kRend }; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(600));
                steps.push_back(RendCast());
                for (uint32 tick = 0; tick < kWaits; ++tick)
                {
                    steps.push_back(Wait(kTickWaitMs));
                }
                steps.push_back(RendCast());
                steps.push_back(Wait(kTickWaitMs));
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return RendPrints(); }

            void AfterStage(Player& p) override
            {
                m_weapon = GiveTwoHander(p) != NULL;
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
                m_rec.Note(std::string("his two-hander: ") + (m_weapon ? "equipped" : "not equipped"));
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (!atRead)
                {
                    if (k == kFirstCast || k == kSecondCast)
                    {
                        // the term the client's text gives at the weapon and the attack power he casts at, in hundredths
                        double const mean = (double(p->GetWeaponDamageRange(BASE_ATTACK, MINDAMAGE)) +
                                             double(p->GetWeaponDamageRange(BASE_ATTACK, MAXDAMAGE))) / 2.0;
                        double const term = mean + double(p->GetTotalAttackPowerValue(BASE_ATTACK)) *
                                                   double(p->GetAttackTime(BASE_ATTACK)) / 14000.0;
                        reads["term"] = int64(std::llround(term * 100.0));
                        reads["ap"] = AttackPowerOf(*p);
                        reads["mws"] = int64(p->GetAttackTime(BASE_ATTACK));
                        // the bleed's scaled base at his level and Battle Stance's done percent, as the engine gives them
                        SpellEntry const* bleed = sSpellStore.LookupEntry(kBleed);
                        SpellEntry const* stance = sSpellStore.LookupEntry(kBattleStancePassive);
                        reads["base"] = bleed ? int64(p->Combat().CalculateSpellDamage(camel, bleed, EFFECT_INDEX_0)) : 0;
                        reads["stance"] = stance ? int64(stance->CalculateSimpleValue(EFFECT_INDEX_0)) : 0;
                        m_rec.Note("main hand " + U(uint32(p->GetWeaponDamageRange(BASE_ATTACK, MINDAMAGE))) + " to " +
                                   U(uint32(p->GetWeaponDamageRange(BASE_ATTACK, MAXDAMAGE))) + ", attack time " +
                                   U(p->GetAttackTime(BASE_ATTACK)) + " ms, attack power " + U(uint32(AttackPowerOf(*p))));
                    }
                    return;
                }
                if (k == kBeforeFirst)
                {
                    Arm(*p, true);
                }
                else if (k == kBeforeSecond)
                {
                    // the second cast: the bleed off the Camel, more attack power on him, no crit armed
                    camel->Auras().RemoveAurasDueToSpell(kBleed);
                    AddAttackPower(*p, kAddedAttackPower);
                    m_rec.Note("the bleed taken off the Camel: " + HolderOf(camel, kBleed) + "; his attack power raised by " +
                               U(uint32(kAddedAttackPower)) + " to " + U(uint32(AttackPowerOf(*p))));
                    Arm(*p, false);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!m_weapon)
                {
                    return "INVALID(his two-hander did not hold in his main hand; the gear notes name what he holds)";
                }
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(kSteps) + ")";
                }
                std::vector<TickRead> first;
                for (uint32 k = kFirstCast; k < kSecondCast; ++k)
                {
                    std::vector<TickRead> const ticks = TickLogsOf(k, kBleed);
                    first.insert(first.end(), ticks.begin(), ticks.end());
                }
                std::vector<TickRead> second = TickLogsOf(kSecondCast, kBleed);
                std::vector<TickRead> const later = TickLogsOf(kSecondCast + 1, kBleed);
                second.insert(second.end(), later.begin(), later.end());

                double const wanted = Wanted(Kept(st, kFirstCast, "term"), Kept(st, kFirstCast, "base"), Kept(st, kFirstCast, "stance"));
                double const wantedSecond = Wanted(Kept(st, kSecondCast, "term"), Kept(st, kSecondCast, "base"),
                                                   Kept(st, kSecondCast, "stance"));
                uint32 crits = 0;
                int64 plain = 0;
                int64 crit = 0;
                bool plainOk = true;
                bool critOk = true;
                for (size_t i = 0; i < first.size(); ++i)
                {
                    if (first[i].crit)
                    {
                        ++crits;
                        crit = first[i].amount;
                        critOk = critOk && NearTo(double(first[i].amount), 2.0 * wanted, 1.0, 3.0);
                    }
                    else
                    {
                        plain = plain ? plain : int64(first[i].amount);
                        plainOk = plainOk && NearTo(double(first[i].amount), wanted, 1.0, 2.0);
                    }
                }
                int64 const secondTick = second.empty() ? 0 : int64(second[0].amount);
                bool const secondOk = !second.empty() && !second[0].crit && NearTo(double(secondTick), wantedSecond, 1.0, 2.0);
                std::string const value = "ticks=" + U(uint32(first.size())) + ",crits=" + U(crits) + ",tick=" +
                                          std::to_string(plain) + "/" + std::to_string(std::lround(wanted)) + ",crit=" +
                                          std::to_string(crit) + "/" + std::to_string(std::lround(2.0 * wanted)) + ",second=" +
                                          std::to_string(secondTick) + "/" + std::to_string(std::lround(wantedSecond));
                bool const ok = first.size() == 6 && crits == 1 && plainOk && critOk && secondOk &&
                                Kept(st, kSecondCast, "ap") > Kept(st, kFirstCast, "ap");
                std::string const detail =
                    "Rend's bleed (94009) ticks six times, the first at the application, each for its own scaled base (105.77 held as 106 at "
                    "level 85) and a quarter of the weapon term as the client's text reads (the mean of his main hand's damage and his "
                    "attack power over 14 of his main hand's base attack time), times Battle Stance's 5%, one tick forced to crit "
                    "for twice that; the second cast, made at " +
                    std::to_string(kAddedAttackPower) + " more attack power, ticks for the quarter of its own term";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kRend = 772;
            static constexpr uint32 kBleed = 94009;
            static constexpr int32 kAddedAttackPower = 1000;
            static constexpr uint32 kTickWaitMs = 3000;
            static constexpr uint32 kWaits = 6;
            static constexpr uint32 kFirstCast = 1;
            static constexpr uint32 kBeforeFirst = 0;
            static constexpr uint32 kBeforeSecond = kFirstCast + kWaits;        // the last wait of the first cast's ticks
            static constexpr uint32 kSecondCast = kFirstCast + kWaits + 1;
            static constexpr uint32 kSteps = kSecondCast + 2;
            /// Battle Stance's passive (21156): +5% damage done, which a bleed tick takes.
            static constexpr uint32 kBattleStancePassive = 21156;

            /// One periodic tick of his, as the log reader gives it.
            struct TickRead
            {
                int64 amount = 0;
                bool crit = false;
            };

            /// A cast of Rend, its cooldown taken off first; the aura it puts has no damage log of its own (its ticks do).
            static Step RendCast()
            {
                Step rend = Cast(kRend, false);
                rend.aura = true;
                rend.clearCooldown = true;
                return rend;
            }

            /// Rage to the most, a hit armed for the cast and, for `withCrit`, the crit rolls of the ticks after it: every
            /// tick armed a no-crit outcome but the fourth roll, which is a crit (neither Rend nor its bleed asks a special
            /// crit roll of its own, so the fourth roll is the fourth tick's, at 9 s; the first cast judges that exactly one
            /// crit fell). More outcomes than ticks are armed, so no tick rolls freely.
            static void Arm(Player& p, bool withCrit)
            {
                SetRage(p, 1000);
                DropForced();
                Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                for (uint32 roll = 0; roll < 9; ++roll)
                {
                    Force(p, Combat::ForcedRoll::SpecialCrit,
                          withCrit && roll == 3 ? Combat::ForcedOutcome::Crit : Combat::ForcedOutcome::Hit);
                }
            }

            /// The bleed's tick the term gives: its scaled base and a quarter of `termHundredths` hundredths (the fraction cut
            /// off), times (100 + `stancePercent`) over 100, the fraction cut off.
            static double Wanted(int64 termHundredths, int64 base, int64 stancePercent)
            {
                double const amount = double(base) + std::floor(0.25 * double(termHundredths) / 100.0);
                return std::floor(amount * double(100 + stancePercent) / 100.0);
            }

            /// The ticks of `spell` he dealt in step k's windows, in order, with their crit flags.
            std::vector<TickRead> TickLogsOf(uint32 k, uint32 spell) const
            {
                std::vector<TickRead> ticks;
                std::string const head = "tick self.tick." + U(spell) + "=";
                std::vector<std::string> const windows = StepWindows(k);
                for (size_t w = 0; w < windows.size(); ++w)
                {
                    std::vector<Recorder::Seen const*> logs = m_rec.SeenIn(windows[w], SMSG_PERIODICAURALOG);
                    for (size_t i = 0; i < logs.size(); ++i)
                    {
                        if (logs[i]->payload.empty())
                        {
                            continue;
                        }
                        std::vector<std::string> const fields = Trace::CombatLogFields(SMSG_PERIODICAURALOG, &logs[i]->payload[0],
                                                                                       logs[i]->payload.size(), m_rec.Roles());
                        for (size_t f = 0; f < fields.size(); ++f)
                        {
                            unsigned amount = 0, crit = 0;
                            if (fields[f].compare(0, head.size(), head) == 0 &&
                                sscanf(fields[f].c_str() + head.size(), "%u/%u", &amount, &crit) == 2)
                            {
                                TickRead tick;
                                tick.amount = amount;
                                tick.crit = crit != 0;
                                ticks.push_back(tick);
                            }
                        }
                    }
                }
                return ticks;
            }

            bool m_weapon = false;
        };
    }

    void RegisterWarriorRendScenarios(Runner& r)
    {
        r.Register(new WarriorRend());
    }
}
