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

#include "Harness/scenarios/paladin/holy/HolyScenarioHelpers.h"
#include "entities/player/Player.h"
#include "entities/player/PlayerRegistry.h"
#include "spells/SpellModMgr.h"
#include "spells/auras/SpellAuras.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPaladinClassNoneHeals.cpp
 * @brief The scenario of the paladin heals whose damage class the client's data leaves at none: Protector of the
 * Innocent's (94286, 94288, 94289) and Enlightened Judgements' (87188, 87189). It names no Paladin:: leaf, so it builds
 * and runs on a tree without the fix.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        constexpr uint32 kProtectorHeal = 94289;                ///< Protector of the Innocent, rank 3 (0.0539)
        constexpr uint32 kJudgementsHeal = 87189;               ///< Enlightened Judgements, rank 2 (0.202)
        /// Spell power put on him for the later steps: its share of either heal (0.0539 and 0.202 of it) stands well
        /// clear of the roll of the heal's base.
        constexpr int32 kSpellPower = 20000;

        /// The fingerprints of the heals of Protector of the Innocent (94286, 94288, 94289), Enlightened Judgements
        /// (87188; 87189 is in HolyPrints) and Light of the Ancient Kings (86678), as prints.py writes them from the
        /// client data.
        std::vector<SpellPrint> ClassNonePrints()
        {
            return
            {
// 94286: 26 fields, fnv f6576212
{ 94286, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBonusCoefficient", 1016404011 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 94288: 26 fields, fnv a39d5469
{ 94288, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBonusCoefficient", 1024604714 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 94289: 26 fields, fnv 6d38068d
{ 94289, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBonusCoefficient", 1029490239 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 87188: 26 fields, fnv 74bc3f37
{ 87188, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBonusCoefficient", 1036966167 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 86678: 49 fields, fnv d3d9c6d0
{ 86678, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 10 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 13 }, { "eff1.ImplicitTarget_0", 31 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            };
        }

        /**
         * S2111 `paladin-class-none-heals`: a level 85 human paladin with no talent, his spell crit taken to none
         * (NoCrit) and a friend of his group 10 yards ahead at 50 percent of its health. Three steps of 4 s, in each
         * of which he casts Protector of the Innocent's heal (94289) at himself and Enlightened Judgements' heal
         * (87189) at the friend, both triggered:
         *  - 0: plain;
         *  - 1: 20000 spell power put on him;
         *  - 2: the spell power still on, and the next heal of each cast made a crit (NextHealCrits).
         * Each heal is judged against the band of `(mid +- half) x done x modifiers` from the data (ScaledBaseOf),
         * with the share of the spell power, the coefficient of the effect times it, within 1.5 percent and 4
         * points.
         *
         * `classNoneHeals`: `protector=<kind>/<kind>/<kind>,judgements=<kind>/<kind>/<kind>`, each kind `crit` for a
         * heal logged as a crit, `power` for an amount that holds the spell power share (and not without it), `base`
         * for one that holds the base alone (the intellect's own share is inside the roll), `none` for no heal or one
         * out of both bands. The base heals them as heals of no class: no spell power, no crit roll: BUG at
         * `protector=base/base/base,judgements=base/base/base`. The head takes them as spell heals: OK at
         * `protector=base/power/crit,judgements=base/power/crit`.
         */
        class PaladinClassNoneHeals : public PaladinHolyScenario
        {
        public:
            PaladinClassNoneHeals() : PaladinHolyScenario("paladin-class-none-heals", 2111, "classNoneHeals") {}

        protected:
            std::vector<SpellPrint> Prints() const override { return HolyPrints(ClassNonePrints()); }

            void AfterStage(Player& p) override
            {
                m_rec.Note(std::string("his spell crit taken to none: ") + (NoCrit(p) ? "held" : "not held"));
                m_friend = ObjectGuid();
                if (Player* mate = InjuredFriend(CLASS_MAGE, kYards, 0.0f, kStagedPercent))
                {
                    m_friend = mate->GetObjectGuid();
                }
                m_rec.Note(std::string("the friend ") + (m_friend ? "spawned" : "not spawned"));
            }

            std::vector<Step> Steps() const override { return { Wait(kStepMs), Wait(kStepMs), Wait(kStepMs) }; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    DropForced();
                    if (k == kSteps - 1 && p)
                    {
                        GroupBreak(*p);
                    }
                    return;
                }
                Player* mate = p ? sPlayerRegistry.Find(m_friend) : NULL;
                if (!mate)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                DropForced();
                HealthTo(*mate, kStagedPercent);
                HealthTo(*p, kStagedPercent);
                if (k == 1)
                {
                    p->ApplySpellPowerBonus(kSpellPower, true);
                }
                KeepTerms(*p, reads, kProtectorHeal, "p");
                KeepTerms(*p, reads, kJudgementsHeal, "j");
                if (k == 2)
                {
                    NextHealCrits(*p);
                }
                p->CastSpell(p, kProtectorHeal, true);
                DropForced();
                if (k == 2)
                {
                    NextHealCrits(*p);
                }
                p->CastSpell(mate, kJudgementsHeal, true);
                DropForced();
                m_rec.Note("step " + U(k) + ": his triggered heals " + U(kProtectorHeal) + " at himself and " +
                           U(kJudgementsHeal) + " at the friend");
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (!m_friend)
                {
                    return "INVALID(the friend was not staged)";
                }
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    if (Kept(st, k, "pterm") != 1 || Kept(st, k, "jterm") != 1)
                    {
                        return "INVALID(step " + U(k) + ": the data did not hold the scaled values)";
                    }
                }
                if (Kept(st, 1, "ppower") < kSpellPower)
                {
                    return "INVALID(the spell power did not reach his healing power: " +
                           std::to_string(Kept(st, 1, "ppower")) + ")";
                }
                std::string kinds[2];
                std::string amounts;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    HealSum const protector = HealsBy(k, st.player, st.player, kProtectorHeal);
                    HealSum const judgements = HealsBy(k, st.player, m_friend, kJudgementsHeal);
                    kinds[0] += (k ? "/" : "") + KindOf(st, k, "p", protector);
                    kinds[1] += (k ? "/" : "") + KindOf(st, k, "j", judgements);
                    amounts += (amounts.empty() ? "" : ",") + std::to_string(k) + ":" +
                               std::to_string(protector.whole) + "+" + std::to_string(judgements.whole);
                }
                std::string const value = "protector=" + kinds[0] + ",judgements=" + kinds[1];
                bool const ok = kinds[0] == "base/power/crit" && kinds[1] == "base/power/crit";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "cast plain, with spell power and with the next heal made a crit, Protector of the Innocent's "
                       "heal and Enlightened Judgements' heal hold the base alone, then the share of the spell power "
                       "at their coefficients, then a crit; the amounts by step (his heal + the friend's): " +
                       amounts + ")";
            }

        private:
            static constexpr uint32 kSteps = 3;
            static constexpr uint32 kStepMs = 4000;
            static constexpr float kYards = 10.0f;
            static constexpr float kStagedPercent = 50.0f;

            ObjectGuid m_friend;

            /// What the act reads of the terms of effect 0 of `spellId`, kept in `reads` under `prefix`: the mid and
            /// the half roll of its scaled base, his healing power, the share it gives (the effect's coefficient),
            /// the done percents (thousandths) and the percent the spell modifiers of the spell make of 100. `term`
            /// is 1 when the data held the scaled values.
            void KeepTerms(Player& p, std::map<std::string, int64>& reads, uint32 spellId, char const* prefix)
            {
                std::string const name(prefix);
                ScaledBase const base = ScaledBaseOf(spellId, EFFECT_INDEX_0, p.getLevel());
                reads[name + "term"] = base.ok ? 1 : 0;
                int32 const power = std::max(p.Combat().SpellBaseHealingBonusDone(SPELL_SCHOOL_MASK_HOLY), 0);
                float done = 1.0f;
                UnitAuras::AuraList const& percents = p.Auras().GetAurasByType(SPELL_AURA_MOD_HEALING_DONE_PERCENT);
                for (UnitAuras::AuraList::const_iterator i = percents.begin(); i != percents.end(); ++i)
                {
                    done *= (100.0f + float((*i)->GetModifier()->m_amount)) / 100.0f;
                }
                float mod = 100.0f;
                if (SpellModMgr* mods = p.GetSpellMods())
                {
                    mods->ApplySpellMod(spellId, SPELLMOD_DAMAGE, mod);
                }
                reads[name + "mid"] = base.mid;
                reads[name + "half"] = base.half;
                reads[name + "power"] = power;
                reads[name + "share"] = int64(int32(float(power) * base.coefficient));
                reads[name + "done"] = int64(std::lround(done * 1000.0f));
                reads[name + "mod"] = int64(std::lround(mod));
                m_rec.Note("heal " + U(spellId) + ": his healing power " + std::to_string(power) +
                           ", the scaled base " + std::to_string(base.mid) + " (a roll of " +
                           std::to_string(base.half) + " either way), the share " + std::to_string(reads[name + "share"]));
            }

            /// Whether `amount` lies in the band of the heal read under `prefix` in step `k`: `(mid +- half [+ the
            /// spell power share]) x the done percents x the modifiers' percent`, with a slack of 1.5 percent and 4
            /// points.
            static bool Fits(St const& st, uint32 k, char const* prefix, int64 amount, bool withShare)
            {
                std::string const name(prefix);
                double const factor = double(Kept(st, k, (name + "done").c_str())) / 1000.0 *
                                      double(Kept(st, k, (name + "mod").c_str())) / 100.0;
                double const centre = double(Kept(st, k, (name + "mid").c_str()) +
                                             (withShare ? Kept(st, k, (name + "share").c_str()) : 0)) * factor;
                double const reach = double(Kept(st, k, (name + "half").c_str())) * factor + 0.015 * centre + 4.0;
                return std::fabs(double(amount) - centre) <= reach;
            }

            /// The kind of the heal `sum` of step `k`: see the scenario's description.
            static std::string KindOf(St const& st, uint32 k, char const* prefix, HealSum const& sum)
            {
                if (sum.count != 1)
                {
                    return "none";
                }
                if (sum.crit)
                {
                    return "crit";
                }
                if (Fits(st, k, prefix, sum.whole, true) && !Fits(st, k, prefix, sum.whole, false))
                {
                    return "power";
                }
                return Fits(st, k, prefix, sum.whole, false) ? "base" : "none";
            }
        };
    }

    void RegisterPaladinClassNoneHealsScenarios(Runner& r)
    {
        r.Register(new PaladinClassNoneHeals());
    }
}
