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

#include "Harness/scenarios/paladin/PaladinScenarioHelpers.h"
#include "Opcodes.h"
#include "data/dbc/DBCStores.h"

#include <algorithm>
#include <cstdlib>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPaladinExorcism.cpp
 * @brief The scenario of Exorcism (2050): the power share of its hit, the certain crit against an Undead and the damage
 * over time that only Glyph of Exorcism brings.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2050 casts, puts on him or reaches beyond the base prints: Exorcism (879),
        /// Glyph of Exorcism (54934, put on him by call) and the aura the Undead's template carries (33900), as
        /// prints.py writes them from the client data.
        std::vector<SpellPrint> const& ExorcismPrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
            {
// 879: 49 fields, fnv 828b158c
{ 879, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 95 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 15 }, { "eff0.EffectRealPointsPerLevel", 1067030938 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 3 }, { "eff1.EffectAuraPeriod", 2000 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 54934: 26 fields, fnv 4e7132ae
{ 54934, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 8589934592 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 33900: 26 fields, fnv ba87eed9
{ 33900, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /// The amount of a damage log as HitAmounts writes it (`<amount>`, `c` added for a crit).
        uint32 AmountOf(std::string const& log)
        {
            return uint32(std::strtoul(log.c_str(), NULL, 10));
        }

        /// Whether a damage log as HitAmounts writes it is a crit.
        bool CritOf(std::string const& log)
        {
            return !log.empty() && log[log.size() - 1] == 'c';
        }

        /**
         * S2050 `paladin-exorcism`: a level 85 human paladin with no talents, taught Exorcism (879), 6000 spell power
         * as an item adds it, and two creatures: the Camel (a Beast) three yards ahead and an Undead (Restless Infantry
         * 46823, hostile, spawned at level 85) four yards beyond it. Four steps, each acting at its start: his attack
         * power written to its field, his Holy spell power read back, his mana full and Exorcism ready, every magic
         * roll of the cast and of its ticks made a plain hit (a magic hit, no resist, no partial resist; four sets, for
         * the glyph step's hit and its three ticks, each of which asks the crit roll through UnitCombat::IsSpellCrit)
         * and, except at the Undead, the crit roll made a plain hit too (no crit), and the cast made as the cast
         * handler makes it (CastAsHandler); the hit lands 1.5 s later, in the step's own windows:
         *  - step 0: attack power 10040 above the spell power, the Camel, no glyph;
         *  - step 1: attack power 1000 below the spell power, the Camel, no glyph;
         *  - step 2: attack power 1000, the Undead, no glyph and no crit rolled (the crit is the spell's own);
         *  - step 3: attack power 10040, the Camel, Glyph of Exorcism (54934) put on him by call (the damage over time
         *    is its own: 9.5 s are left for its three ticks, 2 s apart, after the hit).
         * Each of steps 0 to 2 reads at the next act whether the target holds the damage over time (the holder of 879
         * the cast would leave), and takes it off.
         *
         * `exorcism`: `hits=<step 0>/<step 1>/<step 3>,crit=<yes or no>,dot=<steps 0 to 2>,glyph=<ticks>/<tick>`. OK at
         * `hits=exact/exact/exact,crit=yes,dot=no/no/no,glyph=3/exact` (one line): each hit of the Camel is one log, no
         * crit, of the base the client's scaling gives (the table's value times 2.663, a variance of 0.11 half either
         * way) plus 0.344 of the greater of his attack power and his Holy spell power, whole (879's text: "(m1 + M1) /
         * 2 + 0.344 x the greater of spell power and attack power"; his done percents are 1, his stage holds none); the
         * Undead's is one log and a crit (the certain crit is the hit's alone: the glyph's ticks roll their own chance,
         * which the Camel's no-crit answers settle); no cast without the glyph leaves the damage over time; and with it
         * the damage over time ticks three times, each tick a third of 20 percent of the hit (54934's text: "an
         * additional 20% of its damage over 6 sec") cut to a whole number. At the master (the W1 top with world
         * 22.16.046, which has taken the spell_bonus_data rows of 879 off) the hit holds the base alone
         * (`hits=<amount>of<band>/...`, BUG) and every cast leaves the damage over time (`dot=yes/yes/yes`, BUG); the
         * crit against the Undead holds there too. INVALID when the spellbook refuses a cast, a creature did not spawn
         * or the glyph did not stand.
         */
        class PaladinExorcism : public PaladinSealScenario
        {
        public:
            PaladinExorcism() : PaladinSealScenario("paladin-exorcism", 2050, "exorcism") {}

        protected:
            /// Exorcism: his stage teaches it.
            std::vector<uint32> KitSpells() const override { return { kExorcism }; }

            /// The spell power an item of that much adds, on top of what his intellect gives.
            int32 SpellPower() const override { return kStagedSpellPower; }

            /// The Undead, kUndeadAhead yards beyond the Camel, on his line.
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { kUndeadAhead, 0.0f } };
            }

            std::pair<uint32, uint32> ExtraTarget(size_t /*camel*/) const override
            {
                return std::make_pair(kUndead, uint32(85));
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kStepMs[k]));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return ExorcismPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p || !camel || st.targets.size() < 2)
                {
                    return;
                }
                Creature* undead = Get(st.targets[1]);
                if (!undead)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                // what the casts of the steps before left on their targets, read before this act changes anything: the
                // damage over time a cast without the glyph would leave, then taken off both creatures
                if (k > 0 && k <= kGlyphStep)
                {
                    Creature* before = k - 1 == kUndeadStep ? undead : camel;
                    reads["dot"] = Holds(before, kExorcism);
                }
                camel->Auras().RemoveAurasDueToSpell(kExorcism);
                undead->Auras().RemoveAurasDueToSpell(kExorcism);
                MakeHostile(*undead);

                Creature* target = k == kUndeadStep ? undead : camel;
                target->SetHealth(target->GetMaxHealth());
                p->Auras().RemoveAurasDueToSpell(kGlyph);
                if (k == kGlyphStep)
                {
                    PutAura(p, kGlyph, p);
                    reads["glyph"] = Holds(p, kGlyph);
                }
                StageAttackPower(*p, kAttackPowerAt[k], reads);
                ReadyCast(*p, kExorcism);
                ArmMagicRolls(*p, k != kUndeadStep);
                reads["cast"] = CastAsHandler(p, kExorcism, target, uint8(k + 1)) ? 1 : 0;
                m_rec.Note("step " + U(k + 1) + ": attack power " + U(uint32(reads["ap"])) + ", Holy spell power " +
                           U(uint32(reads["sp"])) + ", at the " + (k == kUndeadStep ? "Undead" : "Camel") +
                           (k == kGlyphStep ? ", Glyph of Exorcism on him" : "") + ", the cast " +
                           (reads["cast"] ? "was taken" : "was refused by the spellbook"));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (st.targets.size() < 2)
                {
                    return "INVALID(the Undead was not spawned; the notes name which)";
                }
                bool cast = true;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    cast = cast && Kept(st, k, "cast") == 1;
                }
                if (!cast)
                {
                    return "INVALID(the spellbook refused Exorcism)";
                }
                if (Kept(st, kGlyphStep, "glyph") != 1)
                {
                    return "INVALID(Glyph of Exorcism did not stand on him after it was put on)";
                }

                // the hits of the Camel (steps 0, 1 and 3) against the client's rule
                SpellEntry const* info = sSpellStore.LookupEntry(kExorcism);
                int32 low = 0;
                int32 high = 0;
                if (!info || !ScaledBand(*info, low, high))
                {
                    return "INVALID(no scaling row or gtSpellScaling value for Exorcism at level 85)";
                }
                std::string hits;
                bool hitsOk = true;
                std::string detail;
                for (uint32 k : { 0u, 1u, kGlyphStep })
                {
                    std::vector<std::string> const logs = HitAmounts(k, kExorcism);
                    int64 const share = Share(Kept(st, k, "ap"), Kept(st, k, "sp"));
                    std::string word = "none";
                    bool exact = false;
                    if (logs.size() == 1)
                    {
                        int64 const seen = int64(AmountOf(logs[0]));
                        exact = !CritOf(logs[0]) && seen + kSlack >= int64(low) + share &&
                                seen <= int64(high) + share + kSlack;
                        word = exact ? std::string("exact") : U(uint32(seen)) + (CritOf(logs[0]) ? "c" : "") + "of" +
                                                              std::to_string(int64(low) + share) + "-" +
                                                              std::to_string(int64(high) + share);
                        detail += "step " + U(k + 1) + ": " + U(uint32(seen)) + " against " +
                                  std::to_string(int64(low) + share) + " to " + std::to_string(int64(high) + share) +
                                  " (base " + std::to_string(low) + " to " + std::to_string(high) + ", power share " +
                                  std::to_string(share) + "); ";
                    }
                    else if (!logs.empty())
                    {
                        word = U(uint32(logs.size())) + "logs";
                    }
                    hits += (hits.empty() ? "" : "/") + word;
                    hitsOk = hitsOk && exact;
                }

                // the Undead's hit: one log, a crit
                std::vector<std::string> const undeadLogs = HitAmounts(kUndeadStep, kExorcism);
                bool const crit = undeadLogs.size() == 1 && CritOf(undeadLogs[0]);

                // the damage over time a cast without the glyph would leave
                std::string dot;
                bool dotNone = true;
                for (uint32 k = 1; k <= kGlyphStep; ++k)
                {
                    bool const left = Kept(st, k, "dot") == 1;
                    dot += (dot.empty() ? "" : "/") + std::string(left ? "yes" : "no");
                    dotNone = dotNone && !left;
                }

                // the glyph's cast: three ticks of a third of a fifth of the hit
                std::vector<std::string> const glyphHits = HitAmounts(kGlyphStep, kExorcism);
                std::vector<uint32> const ticks = TickAmounts(kGlyphStep, kExorcism);
                bool tickExact = false;
                if (glyphHits.size() == 1 && ticks.size() == 3)
                {
                    SpellDamageRead const total = TotalOf(kGlyphStep);
                    int64 const wanted = (total.total * kGlyphPercent / 100) / int64(kGlyphTicks);
                    tickExact = total.found && int64(ticks[0]) == wanted && int64(ticks[1]) == wanted &&
                                int64(ticks[2]) == wanted;
                    detail += "the glyph's hit " + std::to_string(total.total) + " (absorbed and resisted parts "
                              "included), its ticks " + U(ticks[0]) + "/" + U(ticks[1]) + "/" + U(ticks[2]) +
                              " against " + std::to_string(wanted) + "; ";
                }
                std::string const glyph = U(uint32(ticks.size())) + "/" + (tickExact ? "exact" : "off");

                std::string const value = "hits=" + hits + ",crit=" + Word(crit) + ",dot=" + dot + ",glyph=" + glyph;
                bool const ok = hitsOk && crit && dotNone && ticks.size() == 3 && tickExact;
                detail += std::string("the Undead's hit ") + (crit ? "crit" : "did not crit") + ", the damage over "
                          "time stood after a cast without the glyph: " + dot;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Exorcism deals its base and 0.344 of the greater of his attack power and spell power, crits "
                       "an Undead whatever the roll, and leaves its damage over time only with the glyph, whose "
                       "three ticks are 20 percent of the hit between them; " + detail + ")";
            }

        private:
            /// One damage log of Exorcism read whole: its damage, absorbed and resisted parts together.
            struct SpellDamageRead
            {
                bool found = false;
                int64 total = 0;
            };

            /// The damage log of Exorcism in step k's windows: the total of the first one (damage, absorbed and
            /// resisted), as the after-hit row of the glyph reckons the hit.
            SpellDamageRead TotalOf(uint32 k) const
            {
                SpellDamageRead read;
                std::vector<std::string> const windows = StepWindows(k);
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size() && !read.found; ++i)
                {
                    Recorder::Seen const& packet = packets[i];
                    Trace::SpellDamageLog log;
                    if (packet.opcode != SMSG_SPELLNONMELEEDAMAGELOG || packet.payload.empty() ||
                        std::find(windows.begin(), windows.end(), packet.window) == windows.end() ||
                        !Trace::ReadSpellDamageLog(&packet.payload[0], packet.payload.size(), log) ||
                        log.spell != kExorcism)
                    {
                        continue;
                    }
                    read.found = true;
                    read.total = int64(log.damage) + int64(log.absorb) + int64(log.resist);
                }
                return read;
            }

            /// Exorcism's base points at level 85 by the client's rule (Spell_C.cpp: the scaling coefficient times the
            /// gtSpellScaling value, its integer, then half the variance of that either side): false when the data
            /// holds no such row.
            static bool ScaledBand(SpellEntry const& info, int32& low, int32& high)
            {
                SpellScalingEntry const* scaling = info.GetSpellScaling();
                if (!scaling || !scaling->Coefficient[0])
                {
                    return false;
                }
                uint32 const level = 85;
                uint32 const row = scaling->Class == uint32(-1) ? uint32(MAX_CLASSES - 1) : scaling->Class - 1;
                GtSpellScalingEntry const* gt = sGtSpellScalingStore.LookupEntry(row * GT_MAX_LEVEL + level - 1);
                if (!gt)
                {
                    return false;
                }
                int32 const points = int32(scaling->Coefficient[0] * gt->value);
                int32 const half = int32(float(points) * scaling->Variance[0]) / 2;
                low = points - half;
                high = points + half;
                return true;
            }

            /// The power share of the hit: 0.344 of the greater of his attack power and spell power, cut (879's text).
            static int64 Share(int64 attackPower, int64 spellPower)
            {
                return int64(kPowerShare * float(std::max(attackPower, spellPower)));
            }

            /// What `reads` keeps of his powers: `ap` (the attack power, melee) and `sp` (his Holy spell power).
            static void ReadPowers(Player& p, std::map<std::string, int64>& reads)
            {
                reads["ap"] = int64(p.GetTotalAttackPowerValue(BASE_ATTACK));
                reads["sp"] = int64(std::max(p.Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_HOLY), 0));
            }

            /// His attack power written to its field as `power` and read back whole: the field the share reads, his
            /// multiplier and bonus taken off so that the total is the number.
            static void StageAttackPower(Player& p, int32 power, std::map<std::string, int64>& reads)
            {
                p.SetInt32Value(UNIT_FIELD_ATTACK_POWER, power);
                p.SetInt32Value(UNIT_FIELD_ATTACK_POWER_MOD_POS, 0);
                p.SetFloatValue(UNIT_FIELD_ATTACK_POWER_MULTIPLIER, 0.0f);
                ReadPowers(p, reads);
            }

            /// A creature of the stage made hostile and attackable: its non-attackable and non-selectable flags taken
            /// off (a template's would take it out of every target list) and its faction the monsters'.
            static void MakeHostile(Creature& creature)
            {
                creature.RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);
                creature.setFaction(kMonsterFaction);
            }

            /// A plain magic hit armed for each roll the next casts of his make: the magic hit, resist and
            /// partial-resist rolls of Exorcism (kMagicSets sets), whatever was armed before dropped, and, when
            /// `noCrit`, the crit roll a plain hit as well (no crit). The glyph's step makes four of each of the crit
            /// and partial-resist rolls: the hit's and one for each of the three ticks (a tick asks the crit roll
            /// through Aura::IsCritFromAbilityAura, which calls UnitCombat::IsSpellCrit as the hit does, and its resist
            /// through the partial-resist roll of UnitCombat::CalculateDamageAbsorbAndResist), so four sets are armed;
            /// the answers a cast does not take are dropped at the next arming. An Undead's crit is the spell's own:
            /// its crit roll is left to the engine.
            static void ArmMagicRolls(Player& p, bool noCrit)
            {
                DropForced();
                for (uint32 set = 0; set < kMagicSets; ++set)
                {
                    Force(p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::MagicResist, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::PartialResist, Combat::ForcedOutcome::Hit);
                    if (noCrit)
                    {
                        Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                    }
                }
            }

            static constexpr uint32 kExorcism = 879;
            static constexpr uint32 kGlyph = 54934;
            /// Restless Infantry: an Undead of level 85 class-level stats, hostile (faction 14), no AI and no script.
            static constexpr uint32 kUndead = 46823;
            static constexpr uint32 kMonsterFaction = 14;
            static constexpr float kUndeadAhead = 4.0f;
            static constexpr int32 kStagedSpellPower = 6000;
            static constexpr float kPowerShare = 0.344f;
            /// 54934's text: an additional 20 percent of the hit over 6 s, the three ticks of 2 s.
            static constexpr int64 kGlyphPercent = 20;
            static constexpr int64 kGlyphTicks = 3;
            static constexpr int64 kSlack = 2;
            static constexpr uint32 kMagicSets = 4;
            static constexpr size_t kSteps = 4;
            static constexpr uint32 kUndeadStep = 2;
            static constexpr uint32 kGlyphStep = 3;
            /// The time from each step to the next: the glyph's step waits for its three ticks.
            static constexpr uint32 kStepMs[kSteps] = { 2500, 2500, 2500, 9500 };
            /// The attack power each step writes: above his spell power (the Camel), below it (the Camel, the Undead),
            /// above it again (the glyph).
            static constexpr int32 kAttackPowerAt[kSteps] = { 10040, 1000, 1000, 10040 };
        };
    }

    void RegisterPaladinExorcismScenarios(Runner& r)
    {
        r.Register(new PaladinExorcism());
    }
}
