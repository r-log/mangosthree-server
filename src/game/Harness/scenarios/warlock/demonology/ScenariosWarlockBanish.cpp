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
#include "entities/creature/Pet.h"
#include "entities/player/PlayerRegistry.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarlockBanish.cpp
 * @brief Banish's scenario: Banish (710) cast twice at a demon, then Health Funnel (755) at the warlock's Felhunter.
 * Order 1317.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1317 `warlock-banish-health-funnel`: Banish (710) cast twice at a Felflame Infernal (1) (35262, a demon of
         * level 82 of the world database that runs no AI, which Banish takes: "Only works on Demons and Elementals"), then
         * Health Funnel (755) at his Felhunter, by a level 85 human warlock with no talents, Precision (13843, by call) and
         * his spell crit taken to none by Increased Critical Spell (23434, at -100, by call), so that no tick crits. His
         * mana is set to its maximum before each cast, which is the cast handler's (CastAsHandler). Steps, each a wait
         * whose act is named:
         *  1. at 0.3 s: Banish at the Infernal, a cast of 1.5 s; the step lasts 2.5 s;
         *  2. at 2.8 s: whether the Infernal holds his Banish is read, then Banish at it again; the step lasts 2.5 s;
         *  3. at 5.3 s: whether the Infernal holds his Banish is read again; then the Felhunter's health is set to half of
         *     its maximum and his own to his maximum, and Health Funnel is cast at the Felhunter, a channel of 3 s with a
         *     tick every second (a channel is cast at the next update, so its ticks are read in the step's windows, and his
         *     health 1.5 s and 2.5 s after the act, after the first and second ticks and before the third, while the funnel's
         *     second effect holds his health regeneration at -100 percent); the step lasts 5.0 s;
         *  4. at 10.3 s: nothing done; the step marks the end.
         *
         * `banish`: `banish=held=<1 when the Infernal held his Banish after the first cast>/<after the second>,whole=<the
         * first holder's whole duration, ms>,funnel=ticks=<his Health Funnel's heal ticks on the Felhunter in step 3>,heal=<each
         * tick's amount joined by +>/<6 percent of its maximum health, the fraction cut off>,paid=<health he lost by 1.5 s>/<by
         * 2.5 s>/<1 percent of his maximum health, the fraction cut off>`. OK when the Infernal held the Banish after the
         * first cast and none after the second (the text: "Casting Banish on a banished target will cancel the spell"), the
         * funnel healed twice or more and every tick is 6 percent of the Felhunter's maximum health (the first effect of the
         * client's data: "restore $s1% of your summoned Demon's total health every $t1 sec"), and he had lost one and then
         * two costs of 1 percent of his maximum health (the third effect: "Sacrifices $s3% of your total health"). The
         * master has the second Banish refresh the first (held after both) and the funnel cost him nothing (paid 0/0): BUG.
         */
        class WarlockBanishHealthFunnel : public WarlockControlScenario
        {
        public:
            WarlockBanishHealthFunnel() : WarlockControlScenario("warlock-banish-health-funnel", 1317, "banish") {}

            void Prepare() override
            {
                m_player = ObjectGuid();
                m_health[0] = -1;
                m_health[1] = -1;
                WarlockControlScenario::Prepare();
                uint32 const act = kFirstAtMs + kBanishMs + kAgainMs;
                At(act + kFirstReadMs, [this]() { ReadHealth(0); });
                At(act + kSecondReadMs, [this]() { ReadHealth(1); });
            }

        protected:
            std::vector<uint32> Spells() const override { return { kBanish, kHealthFunnel }; }
            uint32 PetEntry() const override { return kFelhunterEntry; }
            uint32 TargetEntry() const override { return kInfernal; }
            uint32 TargetLevel() const override { return kInfernalLevel; }
            bool Heals() const override { return true; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kBanishMs), Wait(kAgainMs), Wait(kFunnelMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = {
                    // 710: 72 fields, fnv 33b62755
                    { 710, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 39 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 118 }, { "eff2.EffectBasePoints", -100 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                    // 755: 72 fields, fnv f2adae12
                    { 755, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAmplitude", 1074580685 }, { "eff0.EffectAura", 20 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 5 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 88 }, { "eff1.EffectBasePoints", -100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
                    // 13843: 49 fields, fnv c66a1548
                    { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 23434: 26 fields, fnv 6bb46cc2
                    { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
                AppendDemonPrints(prints, DEMON_FELHUNTER);
                return prints;
            }

            void AfterStage(Player& p) override
            {
                PutAura(&p, kPrecision);
                int32 points = -kCritAuraPoints;
                p.CastCustomSpell(&p, kCritAura, &points, NULL, NULL, true);
                m_player = p.GetObjectGuid();
                m_rec.Note("Precision (" + U(kPrecision) + ") put on him by call: " + (p.Auras().HasAura(kPrecision) ? "held" : "not held") +
                           "; his spell crit taken to none by " + U(kCritAura) + " at -100: " + (p.Auras().HasAura(kCritAura) ? "held" : "not held"));
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* infernal) override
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
                if (k == kEnd)
                {
                    return;
                }
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                if (k == kFirst)
                {
                    reads["cast"] = int64(CastAsHandler(p, kBanish, infernal, uint8(k + 1)));
                    m_rec.Note("his Banish at the Infernal: cast " + U(uint32(reads["cast"])));
                    return;
                }
                if (k == kSecond)
                {
                    ReadBanish(reads, p, infernal, "after the first cast");
                    reads["cast"] = int64(CastAsHandler(p, kBanish, infernal, uint8(k + 1)));
                    m_rec.Note("his Banish at the Infernal again: cast " + U(uint32(reads["cast"])));
                    return;
                }
                ReadBanish(reads, p, infernal, "after the second cast");
                Pet* demon = p->GetPet();
                reads["pet"] = demon ? 1 : 0;
                if (!demon)
                {
                    m_rec.Note("he has no demon");
                    return;
                }
                demon->SetHealth(demon->GetMaxHealth() / 2);
                p->SetHealth(p->GetMaxHealth());
                reads["petMax"] = int64(demon->GetMaxHealth());
                reads["full"] = int64(p->GetMaxHealth());
                reads["cast"] = int64(CastAsHandler(p, kHealthFunnel, demon, uint8(k + 1)));
                m_rec.Note("the Felhunter's health set to half of " + std::to_string(reads["petMax"]) + ", his own to " + std::to_string(reads["full"]) +
                           "; his Health Funnel at the Felhunter: cast " + U(uint32(reads["cast"])));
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
                ran = ran && Kept(st, kFirst, "cast") == int64(kBanish) && Kept(st, kSecond, "cast") == int64(kBanish) &&
                      Kept(st, kFunnel, "cast") == int64(kHealthFunnel) && Kept(st, kFunnel, "pet") == 1;
                int64 const petMax = Kept(st, kFunnel, "petMax");
                int64 const full = Kept(st, kFunnel, "full");
                int64 const heal = petMax > 0 ? petMax * kHealPercent / 100 : 0;
                int64 const cost = full > 0 ? full * kCostPercent / 100 : 0;
                std::vector<uint32> const ticks = TickAmounts(kFunnel, kHealthFunnel);
                bool every = !ticks.empty() && heal > 0;
                for (size_t i = 0; i < ticks.size(); ++i)
                {
                    every = every && int64(ticks[i]) == heal;
                }
                int64 const paidFirst = m_health[0] >= 0 && full > 0 ? full - m_health[0] : -1;
                int64 const paidSecond = m_health[1] >= 0 && full > 0 ? full - m_health[1] : -1;
                std::string const value = std::string("banish=held=") + std::to_string(Kept(st, kSecond, "held")) + "/" +
                                          std::to_string(Kept(st, kFunnel, "held")) + ",whole=" + std::to_string(Kept(st, kSecond, "whole")) +
                                          ",funnel=ticks=" + U(uint32(ticks.size())) + ",heal=" + Joined(ticks) + "/" + std::to_string(heal) +
                                          ",paid=" + std::to_string(paidFirst) + "/" + std::to_string(paidSecond) + "/" + std::to_string(cost);
                bool const ok = ran && Kept(st, kSecond, "held") == 1 && Kept(st, kFunnel, "held") == 0 && ticks.size() >= 2 && every &&
                                cost > 0 && paidFirst == cost && paidSecond == 2 * cost;
                std::string const detail =
                    "a second Banish (" + U(kBanish) + ") of the warlock's at a target that holds his Banish ends it (the text: \"Casting Banish on a "
                    "banished target will cancel the spell\"), and each tick of Health Funnel (" + U(kHealthFunnel) + ") heals the Felhunter for 6 percent of its "
                    "maximum health and costs him 1 percent of his own; the master has the second Banish refresh the first and the funnel cost him nothing";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kBanish = 710;
            static constexpr uint32 kHealthFunnel = 755;
            static constexpr uint32 kInfernal = 35262;          ///< Felflame Infernal (1): a demon at its template's level 82 that runs no AI
            static constexpr uint32 kInfernalLevel = 82;
            static constexpr int64 kHealPercent = 6;            ///< the first effect of Health Funnel: the share of the demon's maximum health a tick heals
            static constexpr int64 kCostPercent = 1;            ///< its third effect: the share of his maximum health a tick costs him
            static constexpr uint32 kBanishMs = 2500;           ///< Banish's 1.5 s and the time to its read
            static constexpr uint32 kAgainMs = 2500;
            static constexpr uint32 kFunnelMs = 5000;           ///< a channel of 3 s, started at the next update, and the time to its ticks
            static constexpr uint32 kEndMs = 1000;
            static constexpr uint32 kFirstReadMs = 1500;        ///< after the funnel's act: after its first tick and before its second
            static constexpr uint32 kSecondReadMs = 2500;       ///< after its second tick and before its third
            static constexpr uint32 kFirst = 0;
            static constexpr uint32 kSecond = 1;
            static constexpr uint32 kFunnel = 2;
            static constexpr uint32 kEnd = 3;
            static constexpr size_t kSteps = 4;

            ObjectGuid m_player;                                ///< the warlock
            int64 m_health[2];                                  ///< his health at the two reads after the funnel's act; -1 not read

            /// Whether `infernal` holds the Banish `p` cast, kept in `reads`, with the whole duration of the holder.
            void ReadBanish(std::map<std::string, int64>& reads, Player* p, Creature* infernal, char const* when)
            {
                reads["held"] = infernal->Auras().GetSpellAuraHolder(kBanish, p->GetObjectGuid()) ? 1 : 0;
                reads["whole"] = HolderDuration(infernal, kBanish);
                m_rec.Note(std::string("the Infernal ") + (reads["held"] ? "holds" : "does not hold") + " his Banish " + when + ", whole duration " +
                           std::to_string(reads["whole"]) + " ms");
            }

            /// His health, read `which` (0 or 1) of the two times after the funnel's act.
            void ReadHealth(uint32 which)
            {
                Player* p = sPlayerRegistry.Find(m_player);
                if (!p)
                {
                    return;
                }
                m_health[which] = int64(p->GetHealth());
                m_rec.Note("his health after the funnel's tick " + U(which + 1) + ": " + std::to_string(m_health[which]));
            }
        };
    }

    void RegisterWarlockBanishScenarios(Runner& r)
    {
        r.Register(new WarlockBanishHealthFunnel());
    }
}
