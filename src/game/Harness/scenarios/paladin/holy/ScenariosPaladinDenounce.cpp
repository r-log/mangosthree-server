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
#include "entities/unit/UnitCombat.h"
#include "spells/hooks/AuraHandle.h"

#include <cstdio>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPaladinDenounce.cpp
 * @brief The scenarios of Denounce: the effect Exorcism leaves on its target (2141), and what it does beside the damage
 * over time of Glyph of Exorcism (2142).
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what the Denounce scenarios cast or reach beyond the Holy prints: Exorcism (879),
        /// Glyph of Exorcism (54934), both ranks of the talent (31825, 85510) and the effect (85509), as prints.py
        /// writes them from the client data.
        std::vector<SpellPrint> const& DenouncePrints()
        {
            static std::vector<SpellPrint> const prints = HolyPrints(
            {
// 879: 49 fields, fnv 828b158c
{ 879, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 95 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 15 }, { "eff0.EffectRealPointsPerLevel", 1067030938 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 3 }, { "eff1.EffectAuraPeriod", 2000 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 85510: 49 fields, fnv 354af3ba
{ 85510, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 4128 }, { "eff0.EffectTriggerSpell", 85509 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", -75 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 14 }, { "eff1.EffectSpellClassMask.Flags", 8589934592 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 85509: 26 fields, fnv bc976202
{ 85509, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 290 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 8589934592 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 31825: 49 fields, fnv 503474c9
{ 31825, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 4128 }, { "eff0.EffectTriggerSpell", 85509 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", -38 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 14 }, { "eff1.EffectSpellClassMask.Flags", 8589934592 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 54934: 26 fields, fnv 4e7132ae
{ 54934, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 8589934592 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /// A crit chance read in hundredths of a percent, as `5.00`.
        std::string ChanceText(int64 hundredths)
        {
            char text[32];
            std::snprintf(text, sizeof(text), "%lld.%02lld", static_cast<long long>(hundredths / 100),
                          static_cast<long long>(hundredths % 100));
            return text;
        }

        /// What the two Denounce scenarios share: the Holy path (Denounce's second rank among it), Exorcism taught and
        /// every roll of its cast made a plain magic hit or a miss (the hit lands 1.5 s after the cast).
        class PaladinDenounceBase : public PaladinHolyScenario
        {
        public:
            PaladinDenounceBase(char const* name, int order, char const* category)
                : PaladinHolyScenario(name, order, category) {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return PaladinTalents(HolyPath()); }

            std::vector<uint32> KitSpells() const override { return { kExorcism }; }

            std::vector<SpellPrint> Prints() const override { return DenouncePrints(); }

            /// His mana full and Exorcism ready, every roll of the next cast a plain hit with no crit (`miss` false) or
            /// the hit roll a miss (`miss` true), and the cast made as the cast handler makes it. True when the
            /// spellbook took the cast.
            bool CastExorcism(Player& p, Creature& camel, uint32 k, bool miss)
            {
                ReadyAgain(p, kExorcism);
                SetMana(p, p.GetMaxPower(POWER_MANA));
                DropForced();
                if (miss)
                {
                    Force(p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Miss);
                }
                else
                {
                    for (uint32 set = 0; set < kMagicSets; ++set)
                    {
                        Force(p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                        Force(p, Combat::ForcedRoll::MagicResist, Combat::ForcedOutcome::Hit);
                        Force(p, Combat::ForcedRoll::PartialResist, Combat::ForcedOutcome::Hit);
                        Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                    }
                }
                return CastAsHandler(&p, kExorcism, &camel, uint8(k + 1)) != 0;
            }

            /// The Camel's melee crit chance at him, in hundredths of a percent.
            static int64 CritHundredths(Creature& camel, Player& p)
            {
                return int64(camel.Combat().GetUnitCriticalChance(BASE_ATTACK, &p) * 100.0f + 0.5f);
            }

            static constexpr uint32 kExorcism = 879;
            static constexpr uint32 kDenounceEffect = 85509;
            static constexpr uint32 kGlyph = 54934;
            static constexpr uint32 kMagicSets = 4;
        };

        /**
         * S2141 `paladin-denounce`: a level 85 human paladin with the Holy path (HolyPath: Denounce 2/2 among it, the
         * second rank, 85510: 100 percent), taught Exorcism (879), and the Camel three yards ahead, whose melee crit
         * chance at him is 5 percent (a creature's own, the number the effect can move). Two steps, 4 s apart,
         * each acting at its start with the Camel at full health, the effect (85509) off it and
         * its crit chance at him read, and read 3 s after:
         *  - 0: Exorcism with every roll a plain hit, no crit;
         *  - 1: Exorcism with the hit roll forced to a miss (a missed spell shows only in the miss list of
         *    SMSG_SPELL_GO).
         *
         * `denounce`: `85509 <yes|no>, crit chance <unchanged|n>, missed: <none|85509 yes>` (one line). OK at `85509
         * yes, crit chance 0.00, missed: none`: the hit of Exorcism leaves the effect (aura 290 at -100 on the crit
         * roll of everything it does, 6 s), which takes the Camel's crit chance to 0 (the chance is never below zero),
         * and a missed Exorcism leaves none. On a tree without this change the talent's class mask does not fit
         * Exorcism's, so
         * no hit gives the effect: `85509 no, crit chance unchanged, missed: none` (BUG). INVALID when a cast was
         * refused by the spellbook.
         */
        class PaladinDenounce : public PaladinDenounceBase
        {
        public:
            PaladinDenounce() : PaladinDenounceBase("paladin-denounce", 2141, "denounce") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { WaitRead(kStepMs, kReadMs), WaitRead(kStepMs, kReadMs) };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (!p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    reads["has"] = Holds(camel, kDenounceEffect);
                    reads["after"] = CritHundredths(*camel, *p);
                    reads["lost"] = Kept(st, k, "health") - int64(camel->GetHealth());
                    DropForced();
                    return;
                }
                camel->Auras().RemoveAurasDueToSpell(kDenounceEffect);
                camel->SetHealth(camel->GetMaxHealth());
                reads["health"] = int64(camel->GetHealth());
                reads["before"] = CritHundredths(*camel, *p);
                reads["cast"] = CastExorcism(*p, *camel, k, k == kMissStep) ? 1 : 0;
                m_rec.Note("step " + U(k + 1) + ": Exorcism" + (k == kMissStep ? " with the hit roll a miss" : "") +
                           ", the Camel's melee crit chance at him before: " + ChanceText(reads["before"]));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "INVALID(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    if (Kept(st, k, "cast") != 1 || CastFailedResult(k, kExorcism) != -1)
                    {
                        return "INVALID(the spellbook or the cast refused Exorcism at step " + U(k + 1) + ")";
                    }
                }
                // the hit must have landed on the Camel and the missed cast must have left it untouched
                if (Kept(st, kHitStep, "lost") <= 0 || Kept(st, kMissStep, "lost") != 0)
                {
                    return "INVALID(the hit of step 1 took no health off the Camel, or the missed cast of step 2 did)";
                }
                bool const has = Kept(st, kHitStep, "has") == 1;
                int64 const before = Kept(st, kHitStep, "before");
                int64 const after = Kept(st, kHitStep, "after");
                bool const missHas = Kept(st, kMissStep, "has") == 1;
                std::string const chance = after == before ? std::string("unchanged") : ChanceText(after);
                std::string const value = std::string("85509 ") + Word(has) + ", crit chance " + chance +
                                          ", missed: " + (missHas ? "85509 yes" : "none");
                bool const ok = has && after == 0 && before > 0 && !missHas;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "a hit of Exorcism leaves the effect that takes the Camel's melee crit chance from " +
                       ChanceText(before) + " to " + ChanceText(after) + ", and a missed Exorcism leaves none)";
            }

        private:
            static constexpr size_t kSteps = 2;
            static constexpr uint32 kHitStep = 0;
            static constexpr uint32 kMissStep = 1;
            static constexpr uint32 kStepMs = 4000;
            static constexpr uint32 kReadMs = 3000;
        };

        /**
         * S2142 `paladin-denounce-glyph`: scenario 2141's paladin with Glyph of Exorcism (54934) put on him by call.
         * Exorcism's second effect is the glyph's damage over time (6 s, a tick each 2 s), and its holder (879) and
         * the effect (85509) share icon 292: the one-icon rule would take one off when the other lands. Two steps:
         *  - 0 (acts, reads 3.6 s later): Exorcism at the Camel, every roll a plain hit; the reads: whether the damage
         *    over time (879) and the effect (85509) stand, and the time the effect has left;
         *  - 1 (6 s after the cast, the damage over time's two ticks done): the time the effect has left again.
         *
         * `denounceGlyph`: `879 dot <yes|no>, 85509 <yes|no>, renewed <yes|no>` (one line). OK at `879 dot yes, 85509
         * yes, renewed no`: both stand (the pair of Exorcism and the effect is in PaladinSpellsStack), and the ticks of
         * the damage over time do not start the talent again, so the effect's time is less than at the first read. At
         * a tree without this change the effect is never cast: `879 dot yes, 85509 no, renewed no` (BUG). Without the
         * stack
         * pair (the table row left out) the line reads `879 dot no` or `85509 no`. INVALID when the
         * cast was refused or the glyph did not stand.
         */
        class PaladinDenounceGlyph : public PaladinDenounceBase
        {
        public:
            PaladinDenounceGlyph() : PaladinDenounceBase("paladin-denounce-glyph", 2142, "denounceGlyph") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { WaitRead(kTicksMs, kReadMs), Wait(kTailMs) };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (!p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    if (k == 0)
                    {
                        reads["dot"] = Holds(camel, kExorcism);
                        reads["has"] = Holds(camel, kDenounceEffect);
                        reads["left"] = LeftOf(*camel, kDenounceEffect);
                        reads["lost"] = Kept(st, k, "health") - int64(camel->GetHealth());
                    }
                    DropForced();
                    return;
                }
                if (k == 1)
                {
                    reads["leftLater"] = LeftOf(*camel, kDenounceEffect);
                    reads["hasLater"] = Holds(camel, kDenounceEffect);
                    m_rec.Note("two ticks later: the effect has " + std::to_string(reads["leftLater"]) + " ms left");
                    return;
                }
                camel->Auras().RemoveAurasDueToSpell(kDenounceEffect);
                camel->Auras().RemoveAurasDueToSpell(kExorcism);
                camel->SetHealth(camel->GetMaxHealth());
                reads["health"] = int64(camel->GetHealth());
                p->Auras().RemoveAurasDueToSpell(kGlyph);
                PutAura(p, kGlyph, p);
                reads["glyph"] = Holds(p, kGlyph);
                reads["cast"] = CastExorcism(*p, *camel, k, false) ? 1 : 0;
                m_rec.Note("step 1: Exorcism with Glyph of Exorcism on him");
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "INVALID(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (Kept(st, 0, "cast") != 1 || CastFailedResult(0, kExorcism) != -1 || Kept(st, 0, "glyph") != 1)
                {
                    return "INVALID(the spellbook or the cast refused Exorcism or the glyph did not stand on him)";
                }
                if (Kept(st, 0, "lost") <= 0)
                {
                    return "INVALID(the hit of Exorcism took no health off the Camel)";
                }
                bool const dot = Kept(st, 0, "dot") == 1;
                bool const has = Kept(st, 0, "has") == 1;
                int64 const left = Kept(st, 0, "left");
                int64 const later = Kept(st, 1, "leftLater");
                // 85509 stood at the first read: it must stand at the second, two ticks and 2.4 s later, with that much
                // less time left; a renewal by a tick would leave it with about 2 s more
                if (has && (Kept(st, 1, "hasLater") != 1 || later < 0))
                {
                    return "INVALID(the effect stood at the first read and was gone at the second, 1.5 s before it ends)";
                }
                int64 const spent = left - later;
                if (has && spent > kSpentHigh)
                {
                    return "INVALID(the effect lost " + std::to_string(spent) + " ms between the reads, not about 2400)";
                }
                bool const renewed = has && spent < kSpentLow;
                std::string const value = std::string("879 dot ") + Word(dot) + ", 85509 " + Word(has) +
                                          ", renewed " + Word(renewed);
                bool const ok = dot && has && !renewed;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "the glyph's damage over time and the effect stand together on the Camel (the effect had " +
                       std::to_string(left) + " ms left at the first read and " + std::to_string(later) +
                       " ms two ticks later: the ticks do not start the talent again))";
            }

        private:
            /// The milliseconds the holder of `spell` on `unit` has left; -1 when none stands.
            static int64 LeftOf(Unit& unit, uint32 spell)
            {
                SpellAuraHolder* holder = unit.Auras().GetSpellAuraHolder(spell);
                return holder ? int64(AuraHandle(*holder).Duration()) : -1;
            }

            static constexpr size_t kSteps = 2;
            /// The second read: the hit lands 1.5 s after the cast, its two ticks (2 s apart) are done 5.5 s after.
            static constexpr uint32 kTicksMs = 6000;
            static constexpr uint32 kReadMs = 3600;
            static constexpr uint32 kTailMs = 2000;
            /// The time between the two reads (6000 - 3600 ms) is what the effect loses when nothing renews it; the
            /// band holds the clock's step.
            static constexpr int64 kSpentLow = 1800;
            static constexpr int64 kSpentHigh = 3000;
        };
    }

    void RegisterPaladinDenounceScenarios(Runner& r)
    {
        r.Register(new PaladinDenounce());
        r.Register(new PaladinDenounceGlyph());
    }
}
