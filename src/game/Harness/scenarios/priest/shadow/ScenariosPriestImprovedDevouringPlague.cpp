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

#include "Harness/StagedCasterScenario.h"
#include "Harness/scenarios/priest/PriestScenarioHelpers.h"
#include "data/dbc/DBCStores.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPriestImprovedDevouringPlague.cpp
 * @brief The Shadow priest's Improved Devouring Plague scenario, order 1245: the instant hit Improved Devouring Plague
 * gives a Devouring Plague, which counts his bonuses once and the plague's hasted ticks.
 * Also order 1449: the instant hit with a crit certain, in Shadowform.
 */

namespace Harness
{
    using namespace PriestScenarios;

    namespace
    {
        /**
         * S1245 `priest-devouring-plague`: Improved Devouring Plague's instant hit is 15 or 30 percent (the rank's effect
         * 0 in the client's data) of the plague's whole periodic effect, with the priest's damage bonuses counted once.
         * The talent's text reads "Your Devouring Plague instantly deals damage equal to $s1% of its total periodic
         * effect". The plague's tick holds his bonuses (Shadowform's 15% to Shadow damage, Shadow Power's 15% and his
         * spell power), and the hit (63675, a damage effect with a coefficient of 0) is cast for the share of it, so it
         * takes the bonus once, in the tick, and not a second time as damage he deals. The tick count is the plague's
         * 24 s at its hasted period, which the engine rounds to whole periods.
         * Staged: a level 85 human priest with Darkness 1 (talent 9032, 1% spell haste) as his first talent, which
         * makes Shadow his primary tree and teaches its mastery, Improved Devouring Plague 2 (63626), Shadowform 1 and
         * the tree's other points before them (thirteen: Darkness 1, Improved Shadow Word: Pain 2, Veiled Shadows 2,
         * Improved Psychic Scream 2, Improved Mind Blast 3), a spell power of kSpellPower and Devouring Plague
         * learned; a Camel ten yards ahead. Precision is put on him before each cast and the crit aura at -100.
         * Shadowform is cast at himself, triggered, so its Mind Quickening (49868, 5% spell haste) is on him for both
         * casts, beside Darkness's 1%: the periods round to 2829 and 2572 ms, 8 and 9 ticks (Darkness 3 would make 9
         * and 10).
         * Steps:
         *  1. a wait: the client's data read (the two ranks' effect 0, the plague's period);
         *  2. Shadowform at himself, read at its read: he holds it;
         *  3. Devouring Plague at the Camel, read kSpellsReadMs later: the plague's tick on the Camel, its whole duration
         *     over its period (the ticks), the damage logs of 63675 and whether he still holds the form;
         *  4. the plague taken off the Camel by call, and Spell Haste (44605, 10% spell haste) put on him as the GM aura
         *     command puts it: the plague's period is shorter and its duration holds one tick more;
         *  5. Devouring Plague again, read as step 3 is;
         *  6. a wait: every judgement made.
         * The hit is judged against what the engine's rule makes of the plague as its holder holds it, the amount cut as
         * the engine cuts it: the tick (its effect 0 amount) times the ticks (its whole duration over its period) times
         * the rank's percent over 100, an integer division.
         *
         * `devouringPlague`: `first=<the hit in thousandths of tick x ticks>/<ticks>,second=<the same under the
         * haste>,form=<he held Shadowform at the first read>/<at the second>,logs=<damage logs of 63675 in the first
         * cast's windows>/<in the second's>`. OK when each log is the one hit of the cast, not a crit, and its damage
         * is what is wanted, the first cast's plague has 8 ticks and the second's 9, and the form stood at both reads.
         * On master the legacy case casts the hit for the tick times the unhasted 8 ticks and the engine then adds his
         * bonuses to it: the first reads about 397/8 and the second about 353/9, which is BUG.
         */
        class PriestDevouringPlague : public PriestShadowSpellsScenario
        {
        public:
            PriestDevouringPlague() : PriestShadowSpellsScenario("priest-devouring-plague", 1245, "devouringPlague") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return PlagueTalents(); }
            std::vector<uint32> Spells() const override { return { kPlague }; }
            int32 SpellPower() const override { return kSpellPower; }
            /// The plague heals him for a share of each tick it deals (2944's own heal), and the second plague's first tick
            /// lands in the last step.
            bool Heals() const override { return true; }

            std::vector<Step> Steps() const override
            {
                Step again = AuraCast(kPlague, kCastMs);
                again.clearCooldown = true;
                return { Wait(kSetupMs), SelfAura(kShadowform, kFormMs), AuraCast(kPlague, kCastMs),
                         Removal(kPlague, AURA_REMOVE_BY_DEFAULT, kHasteMs), again, Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = CommonPrints();
                std::vector<SpellPrint> own = {
                    // 63626: 26 fields, fnv 59879582
                    { 63626, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 27 }, { "eff0.EffectSpellClassMask.Flags", 33554432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 2944: 26 fields, fnv f7e8f5ff
                    { 2944, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAmplitude", 1041865114 }, { "eff0.EffectAura", 53 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1042737529 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 63675: 26 fields, fnv 35fff313
                    { 63675, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 15473: 72 fields, fnv a3081c6d
                    { 15473, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 28 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 79 }, { "eff1.EffectBasePoints", 15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 32 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 87 }, { "eff2.EffectBasePoints", -15 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                    // 49868: 26 fields, fnv f53b5ad7
                    { 49868, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 65 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 44605: 26 fields, fnv 203c7b77
                    { 44605, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 65 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 107903: 26 fields, fnv adf591f1
                    { 107903, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 28 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
                prints.insert(prints.end(), own.begin(), own.end());
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (!atRead && k == kSetup)
                {
                    reads["rank1"] = DataValue(kRank1, EFFECT_INDEX_0);
                    reads["rank2"] = DataValue(kRank2, EFFECT_INDEX_0);
                    SpellEntry const* plague = sSpellStore.LookupEntry(kPlague);
                    SpellEffectEntry const* effect = plague ? plague->GetSpellEffect(EFFECT_INDEX_0) : NULL;
                    reads["period"] = effect ? int64(effect->EffectAuraPeriod) : 0;
                    m_rec.Note("the talent's ranks in the client's data " + Shown(reads["rank1"]) + " and " + Shown(reads["rank2"]) +
                               ", the plague's period " + Shown(reads["period"]) + " ms; his spell power staged " + U(kSpellPower));
                }
                else if (!atRead && k == kHasteStep)
                {
                    PutAura(p, kHasteAura, p);
                    reads["hasteMicro"] = int64(p->GetFloatValue(UNIT_MOD_CAST_HASTE) * 1000000.0f + 0.5f);
                    m_rec.Note(U(kHasteAura) + " put on him: his cast haste " + std::to_string(p->GetFloatValue(UNIT_MOD_CAST_HASTE)) +
                               "; the plague taken off the Camel by call");
                }
                else if (atRead && k == kFormStep)
                {
                    reads["form"] = p->Auras().HasAura(kShadowform) ? 1 : 0;
                    m_rec.Note("he holds Shadowform: " + Shown(reads["form"]));
                }
                else if (atRead && (k == kFirst || k == kSecond))
                {
                    ReadPlague(reads, k, p, target);
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                const int64 rank1 = Kept(st, kSetup, "rank1");
                const int64 rank2 = Kept(st, kSetup, "rank2");
                const int64 period = Kept(st, kSetup, "period");
                const int64 formStep = Kept(st, kFormStep, "form");

                const uint32 casts[2] = { kFirst, kSecond };
                const int64 ticksWanted[2] = { kUnhastedTicks, kHastedTicks };
                bool ok = rank1 == 15 && rank2 == 30 && period == 3000 && formStep == 1;
                std::string value;
                std::string detail;
                for (size_t c = 0; c < 2; ++c)
                {
                    const uint32 k = casts[c];
                    const int64 tick = Kept(st, k, "tick");
                    const int64 ticks = Kept(st, k, "ticks");
                    const int64 hit = Kept(st, k, "hit");
                    const int64 want = Kept(st, k, "want");
                    const int64 logs = Kept(st, k, "logs");
                    const int64 crit = Kept(st, k, "crit");
                    const int64 form = Kept(st, k, "form");
                    ok = ok && tick > 0 && ticks == ticksWanted[c] && logs == 1 && crit == 0 && want > 0 && hit == want && form == 1;
                    value += std::string(c ? ",second=" : "first=") + Shown(Ratio(hit, tick * ticks, 1000)) + "/" + Shown(ticks);
                    detail += std::string(c ? "; the second cast: " : "the first cast: ") + "tick " + Shown(tick) + " x " + Shown(ticks) +
                              " ticks x the rank's " + Shown(rank2) + "% wanted " + Shown(want) + ", the hit " + Shown(hit) + " in " +
                              Shown(logs) + " log(s), crit " + Shown(crit);
                }
                value += ",form=" + Shown(Kept(st, kFirst, "form")) + "/" + Shown(Kept(st, kSecond, "form")) + ",logs=" +
                         Shown(Kept(st, kFirst, "logs")) + "/" + Shown(Kept(st, kSecond, "logs"));
                detail = "the ranks' effect 0 " + Shown(rank1) + " and " + Shown(rank2) + ", the plague's period " + Shown(period) +
                         " ms, his cast haste at the second cast " + Shown(Kept(st, kHasteStep, "hasteMicro")) + "/1000000; " + detail +
                         "; wanted 8 ticks, then 9 under the haste, each hit the one the plague's tick, ticks and rank's percent make, " +
                         "and the form held at both reads";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kPlague = 2944;
            static constexpr uint32 kPlagueHit = 63675;
            static constexpr uint32 kRank1 = 63625;
            static constexpr uint32 kRank2 = 63626;
            static constexpr uint32 kShadowform = 15473;
            static constexpr uint32 kHasteAura = 44605;
            static constexpr int32 kSpellPower = 1500;
            static constexpr int64 kUnhastedTicks = 8;
            static constexpr int64 kHastedTicks = 9;
            static constexpr uint32 kSetupMs = 900;
            static constexpr uint32 kFormMs = 2000;
            static constexpr uint32 kCastMs = 2400;
            static constexpr uint32 kHasteMs = 900;
            static constexpr uint32 kEndMs = 600;

            static constexpr uint32 kSetup = 0;
            static constexpr uint32 kFormStep = 1;
            static constexpr uint32 kFirst = 2;
            static constexpr uint32 kHasteStep = 3;
            static constexpr uint32 kSecond = 4;
            static constexpr uint32 kEnd = 5;
            static constexpr size_t kSteps = kEnd + 1;

            /// What the cast of step k left on the Camel: the plague's tick and ticks as its holder holds them, the damage
            /// logs of the hit in the step's windows, and what the engine's rule makes of them.
            void ReadPlague(std::map<std::string, int64>& reads, uint32 k, Player* p, Creature* target)
            {
                int32 period = 0, timer = 0, duration = 0, maxDuration = 0;
                const bool ticking = PeriodicOf(target, kPlague, period, timer, duration, maxDuration);
                SpellAuraHolder* holder = target->Auras().GetSpellAuraHolder(kPlague, p->GetObjectGuid());
                Aura const* aura = holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
                const int64 tick = aura ? int64(aura->GetModifier()->m_amount) : -1;
                const int64 ticks = ticking && period > 0 && maxDuration > 0 ? int64((maxDuration + period - 1) / period) : 0;
                const int64 percent = DataValue(kRank2, EFFECT_INDEX_0);
                std::vector<HitLog> const hits = HitLogsOf(k, kPlagueHit, p->GetObjectGuid().GetRawValue());
                const int64 whole = hits.empty() ? -1 : hits[0].whole;
                reads["tick"] = tick;
                reads["ticks"] = ticks;
                reads["want"] = tick > 0 && ticks > 0 && percent > 0 ? tick * ticks * percent / 100 : -1;
                reads["logs"] = int64(hits.size());
                reads["hit"] = whole;
                reads["crit"] = hits.empty() ? -1 : hits[0].crit ? 1 : 0;
                reads["form"] = p->Auras().HasAura(kShadowform) ? 1 : 0;
                m_rec.Note("the plague on the Camel: tick " + Shown(tick) + ", period " + Shown(period) + " ms, whole duration " +
                           Shown(maxDuration) + " ms, " + Shown(ticks) + " ticks; the logs of " + U(kPlagueHit) + " in the step's windows " +
                           Shown(reads["logs"]) + ", the first for " + Shown(whole) + "; wanted " + Shown(reads["want"]));
            }
        };

        /**
         * S1449 `priest-devouring-plague-crit`: Improved Devouring Plague's instant hit may crit while he is in
         * Shadowform. Claim (#912, and #904's close comment, "an Improved Devouring Plague hit in Shadowform"): the hit
         * is the rank's share of the plague's whole periodic damage, the priest's bonuses counted once, and it may crit
         * as a cast of his. 1245 proves the share with no crit; this one proves the hit with a crit certain. Staged as
         * PriestDevouringPlague (1245) stages him: Darkness 1 first, Improved Devouring Plague 2 (63626), Shadowform 1
         * and the tree's other points before them, kSpellPower spell power, Devouring Plague learned, Precision before
         * each cast. Steps:
         *  1. a wait; 2. Shadowform at himself, triggered, read at its read;
         *  3. Devouring Plague at the Camel with the crit aura (23434) at +100, read kSpellsReadMs later: the plague's
         *     tick on the Camel, its ticks, and the damage logs of the hit (63675);
         *  4. a wait: every judgement made.
         *
         * `plagueCrit`: `hit=<the hit in thousandths of tick x ticks x the rank's percent over 100>@<crit 1 or 0>/<logs
         * of the hit>,form=<he held Shadowform at the read>`. With W the share the engine's rule wants (tick x ticks x
         * the rank's percent / 100, the amount cut as the engine cuts it, as 1245 reads it) OK when the plague's one
         * hit log came, it is a crit, its amount is more than W and at most twice W, and he held the form. A crit adds
         * the critical multiple to the same base; the exact multiple is the engine's, so the line gives the ratio and
         * the judge bounds it. Master reads the same share before its second bonus, which 1245 shows: this scenario
         * judges no value master's legacy case moves.
         */
        class PriestDevouringPlagueCrit : public PriestShadowSpellsScenario
        {
        public:
            PriestDevouringPlagueCrit() : PriestShadowSpellsScenario("priest-devouring-plague-crit", 1449, "plagueCrit") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return PlagueTalents(); }
            std::vector<uint32> Spells() const override { return { kPlague }; }
            int32 SpellPower() const override { return kSpellPower; }
            bool Heals() const override { return true; }

            std::vector<Step> Steps() const override
            {
                Step plague = AuraCast(kPlague, kCastMs);
                plague.crit = true;
                return { Wait(kSetupMs), SelfAura(kShadowform, kFormMs), plague, Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = CommonPrints();
                std::vector<SpellPrint> own = {
// 63626: 26 fields, fnv 59879582
{ 63626, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 27 }, { "eff0.EffectSpellClassMask.Flags", 33554432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 2944: 26 fields, fnv f7e8f5ff
{ 2944, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAmplitude", 1041865114 }, { "eff0.EffectAura", 53 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1042737529 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 63675: 26 fields, fnv 35fff313
{ 63675, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 15473: 72 fields, fnv a3081c6d
{ 15473, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 28 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 79 }, { "eff1.EffectBasePoints", 15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 32 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 87 }, { "eff2.EffectBasePoints", -15 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 49868: 26 fields, fnv f53b5ad7
{ 49868, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 65 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 107903: 26 fields, fnv adf591f1
{ 107903, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 28 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
                prints.insert(prints.end(), own.begin(), own.end());
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
            {
                if (!atRead || k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (k == kFormStep)
                {
                    reads["form"] = p->Auras().HasAura(kShadowform) ? 1 : 0;
                    return;
                }
                if (k != kCast)
                {
                    return;
                }
                int32 period = 0, timer = 0, duration = 0, maxDuration = 0;
                const bool ticking = PeriodicOf(target, kPlague, period, timer, duration, maxDuration);
                SpellAuraHolder* holder = target->Auras().GetSpellAuraHolder(kPlague, p->GetObjectGuid());
                Aura const* aura = holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
                const int64 tick = aura ? int64(aura->GetModifier()->m_amount) : -1;
                const int64 ticks = ticking && period > 0 && maxDuration > 0 ? int64((maxDuration + period - 1) / period) : 0;
                const int64 percent = DataValue(kRank2, EFFECT_INDEX_0);
                std::vector<HitLog> const hits = HitLogsOf(k, kPlagueHit, p->GetObjectGuid().GetRawValue());
                reads["want"] = tick > 0 && ticks > 0 && percent > 0 ? tick * ticks * percent / 100 : -1;
                reads["logs"] = int64(hits.size());
                reads["hit"] = hits.empty() ? -1 : hits[0].whole;
                reads["crit"] = hits.empty() ? -1 : hits[0].crit ? 1 : 0;
                reads["form"] = p->Auras().HasAura(kShadowform) ? 1 : 0;
                m_rec.Note("the plague on the Camel: tick " + Shown(tick) + " x " + Shown(ticks) + " ticks, the rank's " +
                           Shown(percent) + "%: wanted " + Shown(reads["want"]) + "; the logs of " + U(kPlagueHit) + " " +
                           Shown(reads["logs"]) + ", the first for " + Shown(reads["hit"]) + ", crit " + Shown(reads["crit"]));
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                const int64 want = Kept(st, kCast, "want");
                const int64 hit = Kept(st, kCast, "hit");
                const int64 logs = Kept(st, kCast, "logs");
                const int64 crit = Kept(st, kCast, "crit");
                const int64 form = Kept(st, kCast, "form");
                const bool ok = want > 0 && logs == 1 && crit == 1 && hit > want && hit <= 2 * want && form == 1 &&
                                Kept(st, kFormStep, "form") == 1;
                const std::string value = "hit=" + Shown(Ratio(hit, want, 1000)) + "@" + Shown(crit) + "/" + Shown(logs) +
                                          ",form=" + Shown(form);
                return value + (ok ? "(OK: " : "(BUG: ") + "the plague's one hit log, a crit, over the share " + Shown(want) +
                       " (the tick x its ticks x the rank's percent) and at most twice it, read " + Shown(hit) +
                       ", with Shadowform held)";
            }

        private:
            static constexpr uint32 kPlague = 2944;
            static constexpr uint32 kPlagueHit = 63675;
            static constexpr uint32 kRank2 = 63626;
            static constexpr uint32 kShadowform = 15473;
            static constexpr int32 kSpellPower = 1500;
            static constexpr uint32 kSetupMs = 900;
            static constexpr uint32 kFormMs = 2000;
            static constexpr uint32 kCastMs = 2400;
            static constexpr uint32 kEndMs = 600;
            static constexpr uint32 kFormStep = 1;
            static constexpr uint32 kCast = 2;
            static constexpr uint32 kEnd = 3;
            static constexpr size_t kSteps = kEnd + 1;
        };
    }

    void RegisterPriestImprovedDevouringPlagueScenarios(Runner& r)
    {
        r.Register(new PriestDevouringPlague());
        r.Register(new PriestDevouringPlagueCrit());
    }
}
