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

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanMentalQuickness.cpp
 * @brief Mental Quickness (1703): an Enhancement shaman's spell power and healing power are 55 percent of his attack power.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Healing Surge (8004), Lightning Shield (324) and its orb (26364), as prints.py writes them
        /// from the client data; the stage's holders (Mental Quickness 30814 among them) come with the stage.
        std::vector<SpellPrint> const& MentalQuicknessPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 8004: 26 fields, fnv a93c29ef
                { 8004, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 161 }, { "eff0.EffectBonusCoefficient", 1056394183 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 25 }, { "eff0.EffectRealPointsPerLevel", 1071225242 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 324: 26 fields, fnv 93c3c97a
                { 324, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 13 }, { "eff0.EffectBonusCoefficient", 1049146425 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 26364 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 26364: 26 fields, fnv f29e2e12
                { 26364, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 13 }, { "eff0.EffectBonusCoefficient", 1049146425 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1703 `shaman-mental-quickness`: the Enhancement stage (a level 85 dwarf shaman who knows Mental Quickness, 30814,
         * the crit aura at -100) and a Camel 10 yards ahead. Steps (2.4 s for a wait):
         *  1. the staging: his attack power, his Nature spell power (UnitCombat::SpellBaseDamageBonusDone) and his Nature healing
         *     power (UnitCombat::SpellBaseHealingBonusDone) read from him by call, and Lightning Shield cast at
         *     himself;
         *  2-5. the Camel swings at him, the proc's cooldown (26364, 324) taken off him by call after each swing: each orb
         *       (26364) that lands on the Camel is read from its damage log;
         *  6. his health set to half, Healing Surge (8004) cast at himself, triggered: the heal read from its heal log.
         *
         * `mentalQuickness`: `mentalQuickness=power=<spell power over attack power, in percent>%,heal=<healing power over
         * attack power, in percent>%,orbs=<orbs read>,surge=<heals read>`. The rule of the client's text ("your spell power
         * is equal to 55% of your attack power"): both powers are the aura's amount (read from his holder: 55) of his attack
         * power, cut toward zero, to within 1 (the percent of the line is rounded). Each orb is no crit and within 6 of the
         * orb at that spell power (26364's scaled base, the class table's level 85 value times the spell scaling row's
         * coefficient, through the done reckoning for the Camel, which adds his Nature spell power by the orb's own
         * coefficient), above the bare base; the heal is within 2 of the range of Healing Surge at his healing power (8004's
         * scaled base, the scaling row's coefficient 4.782 times the table's value, with the row's variance of 0.133 on it,
         * half each way, through the healing reckoning for himself). The Camel's swings may miss under the seeded RNG: at
         * least one orb is read over four swings. OK at `power=55%,heal=55%,...`; the master gives his spell power as the
         * attack power with the 55 added to it: BUG at `power=155%,heal=155%`.
         */
        class ShamanMentalQuickness : public EnhancementProofScenario
        {
        public:
            ShamanMentalQuickness() : EnhancementProofScenario("shaman-mental-quickness", 1703, "mentalQuickness") {}

        protected:
            bool Heals() const override { return true; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(kStepMs));
                for (uint32 k = 0; k < kSwings; ++k)
                {
                    steps.push_back(Swing());
                }
                steps.push_back(Wait(kStepMs));
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = EnhancementPrintsFor({});
                prints.insert(prints.end(), MentalQuicknessPrints().begin(), MentalQuicknessPrints().end());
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
                if (k == kStageStep)
                {
                    reads["held"] = Holds(p, kMentalQuickness);
                    reads["pct"] = AmountOf(p, kMentalQuickness, EFFECT_INDEX_0);
                    reads["ap"] = int64(p->GetTotalAttackPowerValue(BASE_ATTACK));
                    reads["power"] = p->Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_NATURE);
                    reads["heal"] = p->Combat().SpellBaseHealingBonusDone(SPELL_SCHOOL_MASK_NATURE);
                    reads["want"] = SpellPowerOf(p->GetTotalAttackPowerValue(BASE_ATTACK), reads["pct"]);
                    p->CastSpell(p, kLightningShield, true);
                    reads["charges"] = ChargesOf(p, kLightningShield);
                    KeepOrbWant(reads, *p, camel);
                    m_rec.Note(std::string("he ") + (reads["held"] ? "holds " : "does not hold ") + U(kMentalQuickness) + " (amount " +
                               std::to_string(reads["pct"]) + "); his attack power " + std::to_string(reads["ap"]) + ", Nature spell power " +
                               std::to_string(reads["power"]) + ", Nature healing power " + std::to_string(reads["heal"]) +
                               "; Lightning Shield holds " + std::to_string(reads["charges"]) + " charges");
                    return;
                }
                camel->SetHealth(camel->GetMaxHealth());
                if (k == kSurgeStep)
                {
                    p->SetHealth(p->GetMaxHealth() / 2);
                    KeepSurgeWant(reads, *p);
                    p->CastSpell(p, kHealingSurge, true);
                    m_rec.Note("he casts " + U(kHealingSurge) + " at himself, triggered, at half health");
                    return;
                }
                // A swing step: the proc's cooldown, kept on the orb and on the shield, taken off for the next swing.
                reads["shield"] = Holds(p, kLightningShield);
                p->Casting().RemoveSpellCooldown(kLightningShieldOrb, true);
                p->Casting().RemoveSpellCooldown(kLightningShield, true);
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                int64 const ap = Kept(st, kStageStep, "ap");
                int64 const power = Kept(st, kStageStep, "power");
                int64 const heal = Kept(st, kStageStep, "heal");
                int64 const want = Kept(st, kStageStep, "want");
                int64 const pct = Kept(st, kStageStep, "pct");
                bool const staged = Kept(st, kStageStep, "held") == 1 && pct == kMentalQuicknessPercent && ap > 0 &&
                                    Kept(st, kStageStep, "charges") == kShieldCharges && Kept(st, kStageStep, "wantKnown") == 1 &&
                                    Kept(st, kSurgeStep, "surgeKnown") == 1;
                bool const rule = Within(power, want, 1) && Within(heal, want, 1);
                // The orbs: each a no-crit hit of the wanted amount, above the bare base.
                int64 const orbWant = Kept(st, kStageStep, "orbWant");
                int64 const orbBase = Kept(st, kStageStep, "orbBase");
                uint32 orbs = 0;
                bool orbsOk = true;
                for (uint32 k = kFirstSwing; k < kSurgeStep; ++k)
                {
                    std::vector<HitLog> const logs = HitLogsOf(k, kLightningShieldOrb);
                    orbs += uint32(logs.size());
                    for (size_t i = 0; i < logs.size(); ++i)
                    {
                        int64 const total = int64(logs[i].damage) + int64(logs[i].absorbed) + int64(logs[i].resisted);
                        orbsOk = orbsOk && !logs[i].crit && Within(total, orbWant, kOrbSlack) && total > orbBase;
                    }
                }
                // The heal: one log, between the range's two ends.
                std::vector<uint32> const heals = HealsOn(kSurgeStep, kHealingSurge, st.player);
                int64 const low = Kept(st, kSurgeStep, "surgeLow");
                int64 const high = Kept(st, kSurgeStep, "surgeHigh");
                bool healOk = heals.size() == 1;
                for (size_t i = 0; i < heals.size(); ++i)
                {
                    healOk = healOk && int64(heals[i]) >= low - kHealSlack && int64(heals[i]) <= high + kHealSlack;
                }
                bool const ok = staged && rule && orbs >= 1 && orbsOk && healOk;
                std::string const value = "power=" + Percent(power, ap) + ",heal=" + Percent(heal, ap) + ",orbs=" + U(orbs) +
                                          ",surge=" + U(uint32(heals.size()));
                std::string const detail =
                    "his spell power and his healing power are the aura's " + std::to_string(pct) + " percent of his attack power " +
                    std::to_string(ap) + " cut toward zero (" + std::to_string(want) + "), each to within 1: " + (rule ? "yes" : "no") +
                    " (read " + std::to_string(power) + " and " + std::to_string(heal) + "); each orb a no-crit hit of " + std::to_string(orbWant) +
                    " to within " + std::to_string(kOrbSlack) + ", above its bare base " + std::to_string(orbBase) + ": " + (orbsOk ? "yes" : "no") +
                    "; the heal within " + std::to_string(low) + " to " + std::to_string(high) + " (to within " + std::to_string(kHealSlack) + "): " +
                    (healOk ? "yes" : "no") + "; the staging held: " + (staged ? "yes" : "no");
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The spell power an aura 366 holder of `percent` has at `attackPower`: the percent of it, cut toward zero.
            static int64 SpellPowerOf(float attackPower, int64 percent)
            {
                return int64(attackPower * float(percent) / 100.0f);
            }

            static bool Within(int64 value, int64 want, int64 slack)
            {
                int64 const gap = value > want ? value - want : want - value;
                return gap <= slack;
            }

            /// `part` as a percent of `whole`, rounded.
            static std::string Percent(int64 part, int64 whole)
            {
                return whole > 0 ? std::to_string((part * 100 + whole / 2) / whole) + "%" : std::string("n/a");
            }

            /// What the client's rule wants of an orb at the spell power he has now: 26364's scaled base through the done
            /// reckoning for the Camel. Keeps `orbBase`, `orbWant` and `wantKnown` (1 when it is read and above the base).
            static void KeepOrbWant(std::map<std::string, int64>& reads, Player& p, Creature* camel)
            {
                reads["wantKnown"] = 0;
                SpellEntry const* orb = sSpellStore.LookupEntry(kLightningShieldOrb);
                int32 base = 0;
                if (!orb || !camel || !ScaledBase(orb, p.getLevel(), base))
                {
                    return;
                }
                reads["orbBase"] = base;
                reads["orbWant"] = int64(p.Combat().SpellDamageBonusDone(camel, orb, uint32(base), SPELL_DIRECT_DAMAGE));
                reads["wantKnown"] = reads["orbWant"] > base ? 1 : 0;
            }

            /// What the client's rule wants of Healing Surge at the healing power he has now: 8004's scaled base, with the
            /// row's variance on it (half each way), through the healing reckoning for himself. Keeps `surgeLow`,
            /// `surgeHigh` and `surgeKnown` (1 when it is read and the range's top is above the base).
            static void KeepSurgeWant(std::map<std::string, int64>& reads, Player& p)
            {
                reads["surgeKnown"] = 0;
                SpellEntry const* surge = sSpellStore.LookupEntry(kHealingSurge);
                SpellScalingEntry const* scaling = surge ? surge->GetSpellScaling() : NULL;
                int32 base = 0;
                if (!scaling || !ScaledBase(surge, p.getLevel(), base))
                {
                    return;
                }
                uint32 const row = int32(scaling->Class) == -1 ? uint32(MAX_CLASSES - 1) : scaling->Class - 1;
                GtSpellScalingEntry const* gt = sGtSpellScalingStore.LookupEntry(row * GT_MAX_LEVEL + p.getLevel() - 1);
                int32 const dice = gt ? int32(scaling->Coefficient[0] * gt->value * scaling->Variance[0]) : 0;
                int32 const reach = dice / 2;
                reads["surgeLow"] = int64(p.Combat().SpellHealingBonusDone(&p, surge, base - reach, HEAL));
                reads["surgeHigh"] = int64(p.Combat().SpellHealingBonusDone(&p, surge, base + reach, HEAL));
                reads["surgeKnown"] = reads["surgeHigh"] > base ? 1 : 0;
            }

            /// `spell`'s effect 0 as UnitCombat::CalculateSpellDamage reckons a scaled effect at `level`: the scaling
            /// row's coefficient times the level's table value of the row's class, with no cast-time or nerf term (the
            /// level is past both). False when the spell has no scaling row or the level is not past them.
            static bool ScaledBase(SpellEntry const* spell, uint32 level, int32& base)
            {
                SpellScalingEntry const* scaling = spell->GetSpellScaling();
                if (!scaling || !scaling->Coefficient[0] || level < scaling->CastTimeMaxLevel || level < scaling->NerfMaxLevel)
                {
                    return false;
                }
                uint32 const row = int32(scaling->Class) == -1 ? uint32(MAX_CLASSES - 1) : scaling->Class - 1;
                GtSpellScalingEntry const* gt = sGtSpellScalingStore.LookupEntry(row * GT_MAX_LEVEL + level - 1);
                if (!gt)
                {
                    return false;
                }
                base = int32(scaling->Coefficient[0] * gt->value);
                return true;
            }

            static constexpr uint32 kMentalQuickness = 30814;
            static constexpr int64 kMentalQuicknessPercent = 55;       ///< 30814 effect 0
            static constexpr uint32 kHealingSurge = 8004;
            static constexpr int64 kShieldCharges = 3;
            static constexpr int64 kOrbSlack = 6;
            static constexpr int64 kHealSlack = 2;
            static constexpr uint32 kStepMs = 2400;
            static constexpr uint32 kSwings = 4;
            static constexpr uint32 kStageStep = 0;
            static constexpr uint32 kFirstSwing = 1;
            static constexpr uint32 kSurgeStep = 1 + kSwings;
            static constexpr uint32 kSteps = 2 + kSwings;
        };
    }

    void RegisterShamanMentalQuicknessScenarios(Runner& r)
    {
        r.Register(new ShamanMentalQuickness());
    }
}
