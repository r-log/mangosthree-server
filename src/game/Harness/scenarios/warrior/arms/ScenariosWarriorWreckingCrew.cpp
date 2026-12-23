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
#include <utility>
#include <vector>

/**
 * @file ScenariosWarriorWreckingCrew.cpp
 * @brief The scenarios of Wrecking Crew: the Enrage a Mortal Strike critical strike starts (1896), and that it does not
 * start while Enraged Regeneration heals him (1924).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of what the Arms staging puts on him (Mortal Strike 12294, Anger Management 12296,
        /// Two-Handed Weapon Specialization 12712, Strikes of Opportunity 76838, War Academy rank 3 84572), of Wrecking
        /// Crew's two ranks (46867, 56611) and the Enrages they trigger (57518, 57519) and of Heroic Strike (78), as
        /// prints.py writes them from the client data; the base prints come from WarriorPrints.
        std::vector<SpellPrint> WreckingCrewExtras()
        {
            return std::vector<SpellPrint>
            {
// 12294: 72 fields, fnv eec36ce5
{ 12294, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 118 }, { "eff0.EffectBasePoints", -25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 121 }, { "eff1.EffectBasePoints", 94 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 80 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 12296: 49 fields, fnv 619c298e
{ 12296, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 85 }, { "eff0.EffectBasePoints", 17 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 213 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 12712: 26 fields, fnv c15687bd
{ 12712, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 76838: 49 fields, fnv d9a90c41
{ 76838, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1074580685 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 68988035072 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 220 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 84572: 26 fields, fnv a0631a91
{ 84572, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 35459285647360 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 46867: 26 fields, fnv 1e0784a9
{ 46867, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 1073741825 }, { "eff0.EffectTriggerSpell", 57518 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 56611: 26 fields, fnv d32969be
{ 56611, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 1073741825 }, { "eff0.EffectTriggerSpell", 57519 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 57518: 26 fields, fnv f17ec829
{ 57518, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 57519: 26 fields, fnv 3ba14c2b
{ 57519, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 78: 49 fields, fnv 9ebf1251
{ 78, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 60 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1056964608 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            };
        }

        /// 1896's fingerprints besides the base ones and the two Enrages' of 1924: Berserker Rage (18499) and Enraged
        /// Regeneration (55694).
        std::vector<SpellPrint> WreckingCrewRegenerationExtras()
        {
            std::vector<SpellPrint> extras = WreckingCrewExtras();
            std::vector<SpellPrint> const own =
            {
// 18499: 72 fields, fnv 567c54a1
{ 18499, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 77 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 14 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 77 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 30 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 55694: 26 fields, fnv 7bcdccb5
{ 55694, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 20 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
            extras.insert(extras.end(), own.begin(), own.end());
            return extras;
        }

        /// The base prints and WreckingCrewExtras: the fingerprints of 1896.
        std::vector<SpellPrint> const& WreckingCrewPrints()
        {
            static std::vector<SpellPrint> const prints = WarriorPrints(WreckingCrewExtras());
            return prints;
        }

        /// The fingerprints of 1924: those of 1896 and Berserker Rage (18499) and Enraged Regeneration (55694), as
        /// prints.py writes them from the client data.
        std::vector<SpellPrint> const& WreckingCrewRegenerationPrints()
        {
            static std::vector<SpellPrint> const prints = WarriorPrints(WreckingCrewRegenerationExtras());
            return prints;
        }

        /**
         * S1896 `warrior-wrecking-crew`: a level 85 human warrior in Battle Stance with a two-hander, staged by War
         * Academy rank 3 (the first Arms talent), Wrecking Crew rank 2 (56611: chance 100, a trigger of 57519, +10%
         * damage for 12000 ms) put on him by call with him its caster (a deep talent is never taught), and a Camel.
         * Every strike is armed to crit in the act of the step before it:
         *  1. a Mortal Strike (12294): the Enrage 57519 is on him with most of its 12000 ms;
         *  2. a second Mortal Strike 2.5 s on: the Enrage's time left is back close to 12000 ms (a renewed Enrage, not
         *     the first one 4.3 s on, which would have under 8000 ms);
         *  3. the Enrage taken off him and a Heroic Strike (78) that crits: no Enrage (DB-WR2 gives the rows Mortal
         *     Strike's mask; the data's own mask holds Charge's and Intercept's bits);
         *  4. rank 2 taken off and rank 1 (46867: chance 50, a trigger of 57518) put on him by call: a Mortal Strike
         *     crit with the chance's roll answered as failed (no Enrage), then one answered as landed (the Enrage
         *     57518, rank 1's own).
         *
         * `wreckingCrew`:
         * `rank2=<y/n>/<left>,renewed=<left>,heroic=<none/enrage>,rank1fail=<none/enrage>,rank1land=<y/n>`. OK at
         * `rank2=y` with the time left in (8000, 12000], `renewed` above 9500, `heroic=none`, `rank1fail=none` and
         * `rank1land=y`, on both trees on world 22.16.039 (on 22.16.038 rank 2 starts an Enrage from the Heroic Strike
         * crit: the master row is first-rank-wide and mask-free).
         */
        class WarriorWreckingCrew : public WarriorStrikeScenario
        {
        public:
            WarriorWreckingCrew() : WarriorStrikeScenario("warrior-wrecking-crew", 1896, "wreckingCrew") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return ArmsTalents({ kWarAcademyRank3 }); }

            std::vector<uint32> KitSpells() const override { return { kMortalStrike, kHeroicStrike }; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(600));                     // k0: rank 2 put on him; its read arms the first crit
                steps.push_back(Strike(kMortalStrike));         // k1
                steps.push_back(Strike(kMortalStrike));         // k2: 2.5 s after the first
                steps.push_back(Strike(kHeroicStrike));         // k3
                steps.push_back(Strike(kMortalStrike));         // k4: rank 1, its chance answered as failed
                steps.push_back(Strike(kMortalStrike));         // k5: rank 1, its chance answered as landed
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return WreckingCrewPrints(); }

            void AfterStage(Player& p) override
            {
                m_weapon = GiveTwoHander(p) != NULL;
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
                m_rec.Note(std::string("his two-hander: ") + (m_weapon ? "equipped" : "not equipped"));
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps || !p)
                {
                    return;
                }
                Mark(st, k, atRead);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (!atRead)
                {
                    if (k == 0)
                    {
                        PutAura(p, kRank2, p);
                        m_rec.Note("Wrecking Crew rank 2's " + U(kRank2) + " put on him by call, he the caster: " + HolderOf(p, kRank2));
                    }
                    return;
                }
                if (k == 0)
                {
                    ArmCrit(*p);
                    return;
                }
                SpellAuraHolder* const rank2Enrage = p->Auras().GetSpellAuraHolder(kRank2Enrage);
                SpellAuraHolder* const rank1Enrage = p->Auras().GetSpellAuraHolder(kRank1Enrage);
                reads["rank2"] = rank2Enrage ? 1 : 0;
                reads["left"] = rank2Enrage ? int64(rank2Enrage->GetAuraDuration()) : -1;
                reads["rank1"] = rank1Enrage ? 1 : 0;
                m_rec.Note("after step " + U(k) + ": the Enrage 57519 " + HolderOf(p, kRank2Enrage) + " (" + std::to_string(reads["left"]) +
                           " ms left), the Enrage 57518 " + HolderOf(p, kRank1Enrage));
                if (k == 2)
                {
                    // the Enrage off him, so that a Heroic Strike crit's Enrage would be seen
                    p->Auras().RemoveAurasDueToSpell(kRank2Enrage);
                }
                else if (k == 3)
                {
                    // rank 2 off, rank 1 on: the next chance answered as failed
                    p->Auras().RemoveAurasDueToSpell(kRank2);
                    PutAura(p, kRank1, p);
                    DropForcedProcs();
                    ForceProc(*p, kRank1, false);
                    m_rec.Note("rank 2 off him and Wrecking Crew rank 1's " + U(kRank1) + " put on him by call: " + HolderOf(p, kRank1) +
                               "; its next chance answered as failed");
                }
                else if (k == 4)
                {
                    DropForcedProcs();
                    ForceProc(*p, kRank1, true);
                    m_rec.Note("rank 1's next chance answered as landed");
                }
                if (k + 1 < kSteps)
                {
                    ArmCrit(*p);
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
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                bool const first = Kept(st, 1, "rank2") == 1;
                int64 const left = Kept(st, 1, "left");
                int64 const renewed = Kept(st, 2, "left");
                bool const heroic = Kept(st, 3, "rank2") == 1;
                bool const failed = Kept(st, 4, "rank1") == 1;
                bool const landed = Kept(st, 5, "rank1") == 1;
                std::string const value = std::string("rank2=") + (first ? "y" : "n") + "/" + std::to_string(left) + ",renewed=" +
                                          std::to_string(renewed) + ",heroic=" + (heroic ? "enrage" : "none") + ",rank1fail=" +
                                          (failed ? "enrage" : "none") + ",rank1land=" + (landed ? "y" : "n");
                bool const ok = first && left > 8000 && left <= 12000 && renewed > 9500 && !heroic && !failed && landed;
                std::string const detail =
                    "a Mortal Strike (12294) critical strike starts Wrecking Crew's Enrage (57519, 12000 ms) at rank 2's 100% and a "
                    "second one renews it, a Heroic Strike (78) critical strike starts none, and rank 1 (46867) rolls its 50%: no "
                    "Enrage on a failed roll, 57518 on a landed one";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kMortalStrike = 12294;
            static constexpr uint32 kHeroicStrike = 78;
            static constexpr uint32 kRank1 = 46867;             ///< Wrecking Crew rank 1: aura 42 -> 57518, chance 50
            static constexpr uint32 kRank2 = 56611;             ///< rank 2: aura 42 -> 57519, chance 100
            static constexpr uint32 kRank1Enrage = 57518;
            static constexpr uint32 kRank2Enrage = 57519;       ///< +10% damage, 12000 ms
            static constexpr uint32 kWarAcademyRank3 = 84572;   ///< War Academy (10134), rank 3: tier 0
            static constexpr size_t kSteps = 6;

            /// A strike of `spell` that crits, its cooldown taken off first. The crit is forced (ArmCrit in the act of
            /// the step before), and a step built with `Cast(spell, false)` would read the forced crit as a BUG in the
            /// steps category of the record.
            static Step Strike(uint32 spell)
            {
                Step strike = Cast(spell, true);
                strike.clearCooldown = true;
                return strike;
            }

            /// All the rage and a hit, no block and a critical strike armed for the next strike.
            static void ArmCrit(Player& p)
            {
                SetRage(p, 1000);
                DropForced();
                Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                Force(p, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
                Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Crit);
            }

            bool m_weapon = false;
        };

        /**
         * S1924 `warrior-wrecking-crew-regeneration`: a level 85 human warrior in Battle Stance with a two-hander,
         * staged as in 1896 (War Academy rank 3 names the Arms tree; Wrecking Crew rank 2, 56611, put on him by call
         * with him its caster), Enraged Regeneration (55694) in his kit, his health at half, a Camel three yards ahead,
         * held in combat. Berserker Rage is put on him by call (the Enrage state, which Enraged Regeneration's cast
         * needs) and Enraged Regeneration cast as the client casts it, in the first step. Every strike is armed to crit
         * in the read of the step before it:
         *  1. the stage, the Enrages and Enraged Regeneration (10000 ms from the act);
         *  2. a Mortal Strike (12294) that crits while Enraged Regeneration heals him: Wrecking Crew's Enrage (57519)
         *     is refused (no new Enrage effect of his own is gained while it heals);
         *  3. a wait, its act taking the Enrage off him by call; the next step comes 600 ms after the heal's 10000 ms;
         *  4. a second Mortal Strike that crits, after the heal ended: 57519 on him.
         * The client's text of Enraged Regeneration: "new Enrage effects may not be gained while active"; rank 2's proc
         * is the data's (56611: chance 100, a trigger of 57519, +10 percent physical damage for 12000 ms) with DB-WR2's
         * rows (a Mortal Strike critical hit starts it).
         *
         * `wreckingCrewRegeneration`: `first=<none/enrage>,second=<none/enrage>,regen=<held at the first strike's
         * read y/n>/<held at the second's>`. OK at `first=none,second=enrage,regen=y/n` (head, on world 22.16.039 or
         * later). Master gives the Enrage both times, `first=enrage,second=enrage,regen=y/n` (BUG).
         */
        class WarriorWreckingCrewRegeneration : public WarriorStrikeScenario
        {
        public:
            WarriorWreckingCrewRegeneration()
                : WarriorStrikeScenario("warrior-wrecking-crew-regeneration", 1924, "wreckingCrewRegeneration") {}

        protected:
            bool Heals() const override { return true; }

            std::vector<std::pair<uint32, uint32> > Talents() const override { return ArmsTalents({ kWarAcademyRank3 }); }

            std::vector<uint32> KitSpells() const override { return { kMortalStrike, kEnragedRegeneration }; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                // k0: the Enrages and Enraged Regeneration; its read arms the first crit
                steps.push_back(Wait(600));
                steps.push_back(Strike(kMortalStrike));         // k1: during the heal
                steps.push_back(Wait(kEndMs));                  // k2: the Enrage off him; its read arms the second crit
                steps.push_back(Strike(kMortalStrike));         // k3: after the heal
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return WreckingCrewRegenerationPrints(); }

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
                    if (k == 0)
                    {
                        PutAura(p, kRank2, p);
                        HoldInCombat(*p, *camel);
                        p->SetHealth(p->GetMaxHealth() / 2);
                        reads["rank2Held"] = Holds(p, kRank2);
                        reads["state"] = EnrageBy(*p, kBerserkerRage) ? 1 : 0;
                        ReadyAgain(*p, kEnragedRegeneration);
                        SetRage(*p, kRegenRage);
                        CastAsHandler(p, kEnragedRegeneration, p, uint8(k + 1));
                        reads["regen"] = Holds(p, kEnragedRegeneration);
                        // its global cooldown (1500 ms) would refuse the Mortal Strike 600 ms on: cancelled,
                        // the heal stays
                        ReadyAgain(*p, kEnragedRegeneration);
                        m_rec.Note("Wrecking Crew rank 2's " + U(kRank2) + " put on him by call, he the caster: " + HolderOf(p, kRank2) + "; Berserker Rage by call: the state " +
                                   (reads["state"] ? "set" : "clear") + "; Enraged Regeneration cast: " + HolderOf(p, kEnragedRegeneration));
                    }
                    else if (k == 2)
                    {
                        // the Enrage off him, so that the second strike's would be seen
                        p->Auras().RemoveAurasDueToSpell(kRank2Enrage);
                        reads["regen"] = Holds(p, kEnragedRegeneration);
                        m_rec.Note("after the first strike's Enrage taken off by call; Enraged Regeneration " + HolderOf(p, kEnragedRegeneration));
                    }
                    return;
                }
                if (k == 1 || k == 3)
                {
                    reads["enrage"] = Holds(p, kRank2Enrage);
                    reads["regen"] = Holds(p, kEnragedRegeneration);
                    m_rec.Note("after step " + U(k) + ": the Enrage 57519 " + HolderOf(p, kRank2Enrage) + ", Enraged Regeneration " + HolderOf(p, kEnragedRegeneration));
                }
                if (k == 0 || k == 2)
                {
                    ArmCrit(*p);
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
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                bool const first = Kept(st, 1, "enrage") == 1;
                bool const second = Kept(st, 3, "enrage") == 1;
                bool const regenFirst = Kept(st, 1, "regen") == 1;
                bool const regenSecond = Kept(st, 3, "regen") == 1;
                std::string const value = std::string("first=") + (first ? "enrage" : "none") + ",second=" + (second ? "enrage" : "none") + ",regen=" +
                                          (regenFirst ? "y" : "n") + "/" + (regenSecond ? "y" : "n");
                std::vector<std::string> const firstHits = HitAmounts(1, kMortalStrike);
                std::vector<std::string> const secondHits = HitAmounts(3, kMortalStrike);
                bool const crits = !firstHits.empty() && firstHits[0].back() == 'c' && !secondHits.empty() && secondHits[0].back() == 'c';
                bool const staged = Kept(st, 0, "rank2Held") == 1 && Kept(st, 0, "state") == 1 && Kept(st, 0, "regen") == 1 && crits &&
                                    CastFailedResult(1, kMortalStrike) < 0 && CastFailedResult(3, kMortalStrike) < 0;
                if (!staged)
                {
                    return "INVALID(Wrecking Crew was not on him, Berserker Rage did not set the state, Enraged Regeneration was refused, or a Mortal Strike was "
                           "refused or did not crit: " + value + ")";
                }
                bool const ok = !first && second && regenFirst && !regenSecond;
                std::string const detail =
                    "a Mortal Strike critical hit starts Wrecking Crew's Enrage (57519) when no Enraged Regeneration heals him, and not while it heals (no new "
                    "Enrage effect of his own may be gained); master gives the Enrage both times";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kMortalStrike = 12294;
            static constexpr uint32 kBerserkerRage = 18499;
            /// 15 rage, caster aura state 17 (Enrage), 10000 ms.
            static constexpr uint32 kEnragedRegeneration = 55694;
            /// Wrecking Crew rank 2: aura 42 -> 57519, chance 100.
            static constexpr uint32 kRank2 = 56611;
            static constexpr uint32 kRank2Enrage = 57519;           ///< +10% damage, 12000 ms
            static constexpr uint32 kWarAcademyRank3 = 84572;       ///< War Academy (10134), rank 3: tier 0
            static constexpr uint32 kRegenRage = 500;               ///< his rage for Enraged Regeneration's 150
            /// From the first strike's step to the second's: the heal is over.
            static constexpr uint32 kEndMs = 7500;
            static constexpr size_t kSteps = 4;

            /// A strike of `spell` that crits, its cooldown taken off first (the crit is armed in the read of the step
            /// before it).
            static Step Strike(uint32 spell)
            {
                Step strike = Cast(spell, true);
                strike.clearCooldown = true;
                return strike;
            }

            /// All the rage and a hit, no block and a critical strike armed for the next strike.
            static void ArmCrit(Player& p)
            {
                SetRage(p, 1000);
                DropForced();
                Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                Force(p, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
                Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Crit);
            }

            bool m_weapon = false;
        };
    }

    void RegisterWarriorWreckingCrewScenarios(Runner& r)
    {
        r.Register(new WarriorWreckingCrew());
        r.Register(new WarriorWreckingCrewRegeneration());
    }
}
