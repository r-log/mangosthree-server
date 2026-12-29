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
#include "spells/SpellCooldownMgr.h"
#include "Utilities/WorldClock.h"

#include <ctime>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarriorSuddenDeath.cpp
 * @brief The scenario of Sudden Death: the proc a white swing, an ability and a Bladestorm tick start, its end to
 * Colossus Smash's cooldown, the Item - Warrior T10 Melee 4P Bonus piece's Extra Charge! and the rage Execute leaves
 * (1902).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of 1902: Colossus Smash (86346), Sudden Death ranks 1 and 2 (29723, 29725) and the buff
        /// they cast (52437), Execute (5308), Item - Warrior T10 Melee 4P Bonus (70847) and Extra Charge! (70849), the
        /// Arms staging's Mortal Strike (12294), Anger Management (12296), Two-Handed Weapon Specialization (12712),
        /// Strikes of Opportunity (76838) and War Academy rank 3 (84572), Bladestorm (46924) with its whirlwind (50622)
        /// and the off-hand's (95738), as prints.py writes them from the client data; the base prints (the stances,
        /// Defensive State, Victorious State and Victorious) come from WarriorPrints.
        std::vector<SpellPrint> const& SuddenDeathPrints()
        {
            static std::vector<SpellPrint> const prints = WarriorPrints(
            {
// 86346: 72 fields, fnv 6a817714
{ 86346, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 120 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 345 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 150 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 29723: 49 fields, fnv 438339b9
{ 29723, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 34359746576 }, { "eff0.EffectTriggerSpell", 52437 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 34359746576 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 29725: 49 fields, fnv 3fee29ef
{ 29725, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 34359746576 }, { "eff0.EffectTriggerSpell", 52437 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 7 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 34359746576 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 52437: 26 fields, fnv 52b7dd8c
{ 52437, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 4611686018427387904 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5308: 49 fields, fnv 83719c47
{ 5308, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 57 }, { "eff0.EffectChainAmplitude", 1050253722 }, { "eff0.EffectRealPointsPerLevel", 1059850289 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 70847: 72 fields, fnv 020693ba
{ 70847, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectSpellClassMask.Flags", 1099511627776 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", -500 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 70849: 49 fields, fnv 1f0abaeb
{ 70849, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 4 }, { "eff0.EffectSpellClassMask.Flags", 216172782113783808 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectSpellClassMask.Flags", 216172782113783808 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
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
// 46924: 72 fields, fnv c2b35dea
{ 46924, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 23 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 50622 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 147 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1733 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 263 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags", 17179869184 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 50622: 72 fields, fnv bc58aaac
{ 50622, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 150 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_1", 14 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 95738 }, { "eff2.ImplicitTarget_0", 22 }, { "eff2.EffectIndex", 2 } } },
// 95738: 49 fields, fnv 9e31d5d1
{ 95738, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 75 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_1", 14 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1902 `warrior-sudden-death`: a level 85 human warrior in Battle Stance with a two-hander and a Camel three
         * yards ahead, the Arms staging (War Academy rank 3, which names the Arms tree), Colossus Smash, Mortal Strike,
         * Execute and Bladestorm taught, Sudden Death rank 2 (29725, a tier-4 talent) put on him by call with he its
         * caster, he and the Camel held in combat. Every proc roll of Sudden Death is answered by the proc seam
         * (ForceProc): a cast made to leave it alone has every roll armed to fail, one made to start it every roll
         * armed to land. Steps (each act is a call of his, the read comes after the update that follows):
         *  0. the aura put on him;
         *  1. Colossus Smash (86346), its rolls failed: its stored cooldown (20 s, from its own cooldown);
         *  2. a white swing, a plain hit, its roll landed: Sudden Death's buff (52437, 2000 ms) and whether Smash's
         *     cooldown ended;
         *  3. a second Smash, rolls failed, to put the cooldown back;
         *  4. Mortal Strike (12294), a plain hit, its rolls landed: the buff and whether Smash's cooldown ended;
         *  5. a third Smash, rolls failed;
         *  6. Bladestorm (46924), rolls landed: its first tick, at the apply, starts the proc: the buff and Smash's
         *     cooldown;
         *  7. the Item - Warrior T10 Melee 4P Bonus (70847) put on him by call with its chance made 100, a white swing
         *     with its roll landed: the buff, and Extra Charge! (70849) it makes the buff cast;
         *  8, 9, 10. Execute at the Camel at 15% of its health (its 20 percent state set by call with the
         *            health) with 30, 50 and 30 rage held before the cast (rank 1, 29723, for the third): the rage left
         *            after the cast.
         *
         * The client's text of Sudden Death reads "Your melee hits have a 3% / 6% chance of resetting the cooldown on
         * your Colossus Smash, and you keep 5 / 10 rage after using Execute" (effect 0 of each rank holds 5 / 10 and
         * the trigger 52437). The buff's class mask lets only a white swing through on the master, and nothing ends
         * Smash's cooldown there; the retail 4.3.4 sniff (build 15595, 2012-05-28) shows every melee hit starts it,
         * Bladestorm's ticks included. Execute costs 10 rage and takes up to 20 more: 30 rage leaves 0 (so 10 with rank
         * 2, 5 with rank 1), 50 leaves 20.
         *
         * `suddenDeath`: `smash=<stored cooldown in ms>,swing=<buff ms>/<cooldown ended y/n>,
         * ability=<buff y/n>/<ended>,tick=<buff y/n>/<ended>,t10=<buff y/n>/<Extra Charge! y/n>,
         * execute=<rage left, tenths>/<second>/<third>`.
         * OK at `smash=20000,swing=2000/y,ability=y/y,tick=y/y,t10=y/y,execute=100/200/50`. The master's:
         * `smash=20000,swing=2000/n,ability=n/n,tick=n/n,t10=y/y,execute=0/200/0` (BUG).
         */
        class WarriorSuddenDeath : public WarriorStrikeScenario
        {
        public:
            WarriorSuddenDeath() : WarriorStrikeScenario("warrior-sudden-death", 1902, "suddenDeath") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return ArmsTalents({ kWarAcademyRank3 }); }

            std::vector<uint32> KitSpells() const override { return { kColossusSmash, kMortalStrike, kExecute, kBladestorm }; }

            void AfterStage(Player& p) override
            {
                m_weapon = GiveTwoHander(p) != NULL;
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
                m_rec.Note(std::string("his two-hander: ") + (m_weapon ? "equipped" : "not equipped"));
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(600));                 // k0: Sudden Death on him
                steps.push_back(Wait(2200));                // k1: Smash, rolls failed
                steps.push_back(Wait(1500));                // k2: the white swing, roll landed
                steps.push_back(Wait(2200));                // k3: a second Smash
                steps.push_back(Wait(2200));                // k4: Mortal Strike, rolls landed
                steps.push_back(Wait(2200));                // k5: a third Smash
                steps.push_back(Wait(600));                 // k6: Bladestorm, rolls landed; the first tick is read
                steps.push_back(Wait(2200));                // k7: the T10 piece and a white swing
                steps.push_back(Wait(2200));                // k8: Execute, 30 rage
                steps.push_back(Wait(2200));                // k9: Execute, 50 rage
                steps.push_back(Wait(2200));                // k10: Execute, 30 rage, rank 1
                steps.push_back(Wait(600));                 // k11
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return SuddenDeathPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    ReadStep(st, k, *p, reads);
                    return;
                }
                switch (k)
                {
                    case 0:
                        PutAura(p, kSuddenDeathRank2, p);
                        m_rec.Note("Sudden Death rank 2 put on him by call, he its caster: " + HolderOf(p, kSuddenDeathRank2));
                        break;
                    case 1:
                    case 3:
                    case 5:
                        CastSmash(k, *p, *camel, reads);
                        break;
                    case 2:
                    case 7:
                        if (k == 7)
                        {
                            PutT10Piece(*p);
                        }
                        Ready(*p, *camel);
                        ForceProc(*p, kSuddenDeathRank2, true);
                        Force(*p, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Hit);
                        StrikeAt(*p, camel);
                        break;
                    case 4:
                        Ready(*p, *camel);
                        p->Casting().RemoveSpellCooldown(kMortalStrike, true);
                        SetRage(*p, 1000);
                        ForceCleanHits(*p, 1);
                        ForceProc(*p, kSuddenDeathRank2, true);
                        ForceProc(*p, kSuddenDeathRank2, true);
                        ForceProc(*p, kSuddenDeathRank2, true);
                        reads["cast"] = int64(CastAsHandler(p, kMortalStrike, camel, uint8(k + 1)));
                        m_rec.Note("his Mortal Strike at the Camel: cast " + std::to_string(reads["cast"]));
                        break;
                    case 6:
                        Ready(*p, *camel);
                        SetRage(*p, 600);
                        ForceCleanHits(*p, 4);
                        for (uint32 roll = 0; roll < 3; ++roll)
                        {
                            ForceProc(*p, kSuddenDeathRank2, true);
                        }
                        reads["cast"] = int64(CastAsHandler(p, kBladestorm, camel, uint8(k + 1)));
                        m_rec.Note("his Bladestorm: cast " + std::to_string(reads["cast"]));
                        break;
                    case 8:
                    case 9:
                    case 10:
                        if (k == 10)
                        {
                            p->Auras().RemoveAurasDueToSpell(kSuddenDeathRank2);
                            PutAura(p, kSuddenDeathRank1, p);
                            m_rec.Note("Sudden Death rank 1 put on him by call in its place, he its caster: " +
                                       HolderOf(p, kSuddenDeathRank1));
                        }
                        Ready(*p, *camel);
                        p->Casting().RemoveSpellCooldown(kExecute, true);
                        camel->SetHealth(camel->GetMaxHealth() * 15 / 100);
                        // the state its next update would set
                        camel->Auras().ModifyAuraState(AURA_STATE_HEALTHLESS_20_PERCENT, true);
                        SetRage(*p, k == 9 ? 500 : 300);
                        ForceCleanHit(*p);
                        reads["cast"] = int64(CastAsHandler(p, kExecute, camel, uint8(k + 1)));
                        // read in the act, where the cast has just ended: a later read lets Anger Management's tick in
                        reads["after"] = int64(p->GetPower(POWER_RAGE));
                        m_rec.Note("his Execute at the Camel at " + U(uint32(uint64(camel->GetHealth()) * 100 / camel->GetMaxHealth())) +
                                   "% with " + (k == 9 ? "50" : "30") + " rage: cast " + std::to_string(reads["cast"]));
                        m_rec.Note("his rage after the Execute: " + U(uint32(reads["after"])));
                        break;
                    default:
                        break;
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
                int64 const smash = Kept(st, 1, "cooldown");
                int64 const swingMs = Kept(st, 2, "buffMs");
                int64 const swingEnded = Kept(st, 2, "ended");
                int64 const abilityBuff = Kept(st, 4, "buff");
                int64 const abilityEnded = Kept(st, 4, "ended");
                int64 const tickBuff = Kept(st, 6, "buff");
                int64 const tickEnded = Kept(st, 6, "ended");
                int64 const t10Buff = Kept(st, 7, "buff");
                int64 const t10Charge = Kept(st, 7, "charge");
                int64 const rage[3] = { Kept(st, 8, "after"), Kept(st, 9, "after"), Kept(st, 10, "after") };
                auto yes = [](int64 value) { return value == 1 ? "y" : "n"; };
                std::string const value = "smash=" + std::to_string(smash) + ",swing=" + std::to_string(swingMs) + "/" + yes(swingEnded) +
                                          ",ability=" + yes(abilityBuff) + "/" + yes(abilityEnded) + ",tick=" + yes(tickBuff) + "/" +
                                          yes(tickEnded) + ",t10=" + yes(t10Buff) + "/" + yes(t10Charge) + ",execute=" + std::to_string(rage[0]) +
                                          "/" + std::to_string(rage[1]) + "/" + std::to_string(rage[2]);
                bool const ok = smash == 20000 && swingMs == 2000 && swingEnded == 1 && abilityBuff == 1 && abilityEnded == 1 &&
                                tickBuff == 1 && tickEnded == 1 && t10Buff == 1 && t10Charge == 1 && rage[0] == 100 && rage[1] == 200 &&
                                rage[2] == 50;
                std::string const detail =
                    "Sudden Death (29723, 29725) starts from every melee hit of the warrior, a white swing, an ability and a Bladestorm tick "
                    "alike, puts its 2 s buff (52437) on him, ends Colossus Smash's 20 s cooldown, makes the buff cast Extra Charge! (70849) "
                    "with the T10 piece's chance, and leaves him 10 (rank 1: 5) rage after Execute; the master's buff comes only from a white "
                    "swing, ends no cooldown and Execute takes all the rage";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kColossusSmash = 86346;
            static constexpr uint32 kMortalStrike = 12294;
            static constexpr uint32 kExecute = 5308;
            static constexpr uint32 kBladestorm = 46924;
            static constexpr uint32 kSuddenDeathRank1 = 29723;
            static constexpr uint32 kSuddenDeathRank2 = 29725;
            static constexpr uint32 kSuddenDeathBuff = 52437;
            static constexpr uint32 kT10Piece = 70847;
            static constexpr uint32 kExtraCharge = 70849;
            static constexpr uint32 kWarAcademyRank3 = 84572;           ///< the Arms tab's first talent (10134), rank 3
            static constexpr int64 kSmashCooldownSeconds = 20;          ///< 86346's recovery time, 20000 ms
            static constexpr size_t kSteps = 12;

            bool m_weapon = false;

            /// He and the Camel held in combat with each other (out of combat a decay tick could take his rage before a
            /// cast), and every armed outcome and proc answer dropped.
            static void Ready(Player& p, Creature& camel)
            {
                camel.Combat().AddThreat(&p, 100.0f);
                p.Combat().SetInCombatWith(&camel);
                camel.Combat().SetInCombatWith(&p);
                DropForced();
                DropForcedProcs();
            }

            /// Whether his Colossus Smash is still on cooldown in his store.
            static bool SmashOnCooldown(Player& p)
            {
                return p.Casting().GetSpellCooldownMgr().HasSpellCooldown(kColossusSmash, WorldClock::NowUnixMs());
            }

            /// The cooldown of Colossus Smash in milliseconds, from the stored entry's end and the clock read before
            /// and after the cast (the cast takes no second): the whole 20 s when it fits both, else the longer of the
            /// two; -1 for none. No wall-clock value is kept or printed.
            static int64 StoredCooldownMs(Player& p, int64 before, int64 after)
            {
                auto const& stored = p.Casting().GetSpellCooldownMgr().GetSpellCooldownMap();
                auto const entry = stored.find(kColossusSmash);
                if (entry == stored.end())
                {
                    return -1;
                }
                int64 const upTo = (entry->second.endMs - before) / 1000;
                int64 const from = (entry->second.endMs - after) / 1000;
                return (from <= kSmashCooldownSeconds && kSmashCooldownSeconds <= upTo) ? kSmashCooldownSeconds * 1000 : upTo * 1000;
            }

            /// His cast of Colossus Smash at `camel` as the cast handler takes it: the cooldown off first, rage full, a
            /// plain hit forced and every Sudden Death roll armed to fail, so that the cast starts nothing; its stored
            /// cooldown kept.
            void CastSmash(uint32 k, Player& p, Creature& camel, std::map<std::string, int64>& reads)
            {
                Ready(p, camel);
                p.Casting().RemoveSpellCooldown(kColossusSmash, true);
                SetRage(p, 1000);
                ForceCleanHits(p, 1);
                for (uint32 roll = 0; roll < 4; ++roll)
                {
                    ForceProc(p, kSuddenDeathRank2, false);
                }
                int64 const before = WorldClock::NowUnixMs();
                uint32 const cast = CastAsHandler(&p, kColossusSmash, &camel, uint8(k + 1));
                int64 const after = WorldClock::NowUnixMs();
                reads["cast"] = int64(cast);
                reads["cooldown"] = StoredCooldownMs(p, before, after);
                DropForcedProcs();
                m_rec.Note("his Colossus Smash at the Camel: cast " + std::to_string(cast) + ", stored cooldown " +
                           std::to_string(reads["cooldown"]) + " ms, Sudden Death's buff " + (p.Auras().HasAura(kSuddenDeathBuff) ? "on him" : "not on him"));
            }

            /// The Item - Warrior T10 Melee 4P Bonus (70847) put on him by call, he its caster, its first effect's
            /// amount, the percent chance the buff casts Extra Charge! with, made 100: a chance below 100 is rolled
            /// through the proc seam on the head and by the master's own draw, which a scenario cannot force.
            void PutT10Piece(Player& p)
            {
                PutAura(&p, kT10Piece, &p);
                Aura* const piece = p.Auras().GetAura(kT10Piece, EFFECT_INDEX_0);
                int32 const held = piece ? piece->GetModifier()->m_amount : -1;
                if (piece)
                {
                    piece->GetModifier()->m_amount = 100;
                }
                p.Auras().RemoveAurasDueToSpell(kExtraCharge);
                m_rec.Note("the T10 piece put on him by call, its chance " + std::to_string(held) + " made 100: " + HolderOf(&p, kT10Piece));
            }

            /// The reads of step k, after the update that follows its act: the buff, whether Smash's cooldown ended,
            /// and for the T10 step Extra Charge!; the buff, Bladestorm and Extra Charge! taken off him again for the
            /// next step.
            void ReadStep(St const&, uint32 k, Player& p, std::map<std::string, int64>& reads)
            {
                if (k == 2 || k == 4 || k == 6 || k == 7)
                {
                    reads["buff"] = Holds(&p, kSuddenDeathBuff);
                    reads["buffMs"] = HolderDuration(&p, kSuddenDeathBuff);
                    reads["ended"] = SmashOnCooldown(p) ? 0 : 1;
                    reads["charge"] = Holds(&p, kExtraCharge);
                    m_rec.Note("Sudden Death's buff " + std::string(reads["buff"] ? "on him" : "not on him") + ", Smash's cooldown " +
                               (reads["ended"] ? "ended" : "kept") + ", Extra Charge! " + (reads["charge"] ? "on him" : "not on him"));
                    p.Auras().RemoveAurasDueToSpell(kSuddenDeathBuff);
                    p.Auras().RemoveAurasDueToSpell(kExtraCharge);
                    if (k == 6)
                    {
                        p.Auras().RemoveAurasDueToSpell(kBladestorm);
                    }
                    ClearForced();
                }
            }
        };
    }

    void RegisterWarriorSuddenDeathScenarios(Runner& r)
    {
        r.Register(new WarriorSuddenDeath());
    }
}
