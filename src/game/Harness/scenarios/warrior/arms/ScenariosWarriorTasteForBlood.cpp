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
 * @file ScenariosWarriorTasteForBlood.cpp
 * @brief The scenario of Taste for Blood: the window of Overpower a tick of Rend opens, its limiter and its rule (1874).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of what the Arms staging puts on him and of what the scenario casts or reads: Mortal Strike
        /// (12294), Anger Management (12296), Two-Handed Weapon Specialization (12712), Strikes of Opportunity (76838),
        /// War Academy rank 3 (84572), Blitz rank 2 (80977), Field Dressing rank 2 (84580), Deep Wounds' three ranks (12834,
        /// 12849, 12867) and what they trigger (12162, 12850, 12868), Taste for Blood's three ranks (56636, 56637, 56638) and
        /// its window (60503), Rend (772) and its bleed (94009), Overpower (7384) and Power Word: Shield (17), as prints.py
        /// writes them from the client data; the base prints (the stances, Defensive State, Victorious State and Victorious)
        /// come from WarriorPrints.
        std::vector<SpellPrint> const& TasteForBloodPrints()
        {
            static std::vector<SpellPrint> const prints = WarriorPrints(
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
// 80977: 49 fields, fnv 9d454427
{ 80977, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 17 }, { "eff0.EffectSpellClassMask.Flags", 16777216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 12 }, { "eff1.EffectSpellClassMask.Flags", 1 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 84580: 72 fields, fnv 7ce72c5f
{ 84580, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 118 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 576460752303423488 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 22 }, { "eff2.EffectSpellClassMask.Flags", 576460752303423488 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 12834: 26 fields, fnv 512292a5
{ 12834, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 12162 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12162: 26 fields, fnv 486cb2c3
{ 12162, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12849: 26 fields, fnv c0d12ec3
{ 12849, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 12850 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12850: 26 fields, fnv 486cb2c3
{ 12850, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12867: 26 fields, fnv c3b1a970
{ 12867, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 12868 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12868: 26 fields, fnv 486cb2c3
{ 12868, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 56636: 49 fields, fnv 706f7b82
{ 56636, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 33554432 }, { "eff0.EffectTriggerSpell", 60503 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 7 }, { "eff1.EffectSpellClassMask.Flags", 4 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 56637: 49 fields, fnv 2cb65338
{ 56637, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 33554432 }, { "eff0.EffectTriggerSpell", 60503 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 40 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 7 }, { "eff1.EffectSpellClassMask.Flags", 4 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 56638: 49 fields, fnv 099a660e
{ 56638, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 33554432 }, { "eff0.EffectTriggerSpell", 60503 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 60 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 7 }, { "eff1.EffectSpellClassMask.Flags", 4 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 60503: 26 fields, fnv c745316f
{ 60503, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 262 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 772: 26 fields, fnv c2ae2765
{ 772, { { "eff0.present", 1 }, { "eff0.Effect", 64 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 94009 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 94009: 26 fields, fnv f803906b
{ 94009, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 7384: 49 fields, fnv 3d0de64e
{ 7384, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1062467535 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 17: 26 fields, fnv bff13de9
{ 17, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1874 `warrior-taste-for-blood`: a level 85 human warrior in Battle Stance with a two-hander, Taste for Blood rank 2
         * (56637: a chance of 66 on each tick of Rend, 9000 ms and one charge of Overpower's window 60503), staged by its
         * talents (War Academy rank 3, Blitz rank 2 and Field Dressing rank 2 are tier 0's seven points, Deep Wounds rank 3
         * the three of tier 1: the ten points tier 2 asks for), and a Camel three yards ahead. The chance of each tick is
         * answered by the fixture's proc seam (ForceProc), in the order the ticks ask it:
         *  1. Rend (772), its apply tick answered as landed: 60503 is on him with one charge and most of its 9000 ms;
         *  2. the next tick (3 s on) answered as failed: the window is not renewed (its time left is what the first leaves);
         *  3. the first Rend taken off the Camel (by caster) and Rend cast again 5.5 s after the first: a fresh holder, so
         *     its apply tick asks about 5.5 s after the first proc (a Rend that replaced the running one would carry the old
         *     tick schedule, CarryPeriodicTimers, and tick at 6.0 s, one frame from a 6000 ms limiter), and it lands: the
         *     window is renewed. The data's limiter is 5000 ms (the retail sniff's shortest gap is 5.210 s); world 22.16.038
         *     held 6000 and refuses this proc, about 500 ms from either limit;
         *  4. Overpower (7384) with no dodge: it is castable through the window (aura 262) and hits, and the window is spent
         *     (its charge) when the cast is read;
         *  5. Rend cast again more than six seconds after the last proc, with a Power Word: Shield (17) on the Camel whose
         *     absorb is set to a million, so that every tick is absorbed whole (a tick that dealt nothing opens no window):
         *     the apply tick and the one before it asked, one answered as landed, and no window follows.
         * Taste for Blood's own mask holds Mortal Strike's and the database row's holds Rend's, which is what lets Rend's ticks
         * through (DB-WR2 changes only the row's limiter).
         *
         * `tasteForBlood`: `first=<y/n>/<charges>,fail=<kept/renewed>,second=<y/n>,overpower=<cast word>/<spent>,
         * absorbed=<none/window>(<absorb spent y/n>)`. OK at `first=y/1,fail=kept,second=y,overpower=hit/spent,
         * absorbed=none(y)` on both trees on world 22.16.039 (on 22.16.038 the 6000 ms row refuses the second proc: BUG).
         */
        class WarriorTasteForBlood : public WarriorStrikeScenario
        {
        public:
            WarriorTasteForBlood() : WarriorStrikeScenario("warrior-taste-for-blood", 1874, "tasteForBlood") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return ArmsTalents({ kWarAcademyRank3, kBlitzRank2, kFieldDressingRank2, kDeepWoundsRank3, kTasteForBloodRank2 });
            }

            std::vector<uint32> KitSpells() const override { return { kRend, kOverpower }; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(600));                 // k0: its read arms the first answer
                steps.push_back(RendCast(3300));            // k1: T0; the first tick is the apply tick
                steps.push_back(Wait(2200));                // k2: T0 + 3.3 s, its read at 3.6 s, after the tick at 3.0 s
                steps.push_back(RendCast(2500));            // k3: T0 + 5.5 s
                Step overpower = Cast(kOverpower, false);   // k4: T0 + 8.0 s, no dodge
                overpower.clearCooldown = true;
                overpower.critAllowed = true;
                overpower.everyMs = 4000;
                steps.push_back(overpower);
                steps.push_back(RendCast(2500));            // k5: T0 + 12.0 s, the Camel's shield taking every tick
                steps.push_back(Wait(2500));                // k6
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return TasteForBloodPrints(); }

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
                    return;
                }
                SpellAuraHolder* const window = p->Auras().GetSpellAuraHolder(kWindow);
                reads["window"] = window ? 1 : 0;
                reads["charges"] = window ? int64(window->GetAuraCharges()) : -1;
                reads["left"] = window ? int64(window->GetAuraDuration()) : -1;
                reads["asks"] = int64(ForcedProcs::LogSize());
                m_rec.Note("after step " + U(k) + ": Taste for Blood's window " + HolderOf(p, kWindow) + ", " + std::to_string(reads["left"]) +
                           " ms left, " + U(ForcedProcs::LogSize()) + " ask(s) of its chance");
                if (k == 0)
                {
                    // the first Rend: a hit, and the first tick's chance answered as landed
                    PrepareRend(*p, true);
                }
                else if (k == 1)
                {
                    // the tick at 3 s answered as failed
                    ForceProc(*p, kTasteForBlood, false);
                }
                else if (k == 2)
                {
                    // the first Rend off the Camel, so that the second is a fresh holder whose apply tick asks at its cast
                    // (a replaced Rend would keep the first one's tick schedule); its apply tick answered as landed
                    camel->Auras().RemoveAurasByCasterSpell(kRendBleed, p->GetObjectGuid());
                    PrepareRend(*p, true);
                }
                else if (k == 3)
                {
                    // Overpower with no dodge: a plain hit
                    SetRage(*p, 1000);
                    ForceCleanHit(*p);
                }
                else if (k == 4)
                {
                    // the Camel's shield, its absorb a million: no tick of the next Rend deals anything; the next Rend's
                    // first answer lands, the tick that asks it deals nothing
                    PutAura(camel, kShield, camel);
                    SpellAuraHolder* const shield = camel->Auras().GetSpellAuraHolder(kShield);
                    Aura* const absorb = shield ? shield->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
                    if (absorb)
                    {
                        absorb->GetModifier()->m_amount = kAbsorb;
                    }
                    m_shieldHeld = absorb != NULL;
                    m_rec.Note(std::string("the Camel's Power Word: Shield put on by call, its absorb set to ") + U(uint32(kAbsorb)) + ": " +
                               (absorb ? "held" : "not held"));
                    PrepareRend(*p, true);
                }
                else if (k == 5)
                {
                    SpellAuraHolder* const shield = camel->Auras().GetSpellAuraHolder(kShield);
                    Aura* const absorb = shield ? shield->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
                    reads["absorbed"] = absorb ? int64(kAbsorb - absorb->GetModifier()->m_amount) : -1;
                    m_rec.Note("the absorb the Camel's shield spent: " + std::to_string(reads["absorbed"]));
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
                // the first proc: the window on him with its one charge and most of its 9000 ms at 1.8 s
                bool const first = Kept(st, 1, "window") == 1 && Kept(st, 1, "left") > 6500 && Kept(st, 1, "left") <= 9000;
                int64 const charges = Kept(st, 1, "charges");
                // the answer of failure: asked and answered as failed, and the window is the first one still (3.6 s left
                // is under 6000 ms, which a renewed window would not be)
                bool const failAsked = Kept(st, 2, "asks") >= 2;
                bool const kept = failAsked && Kept(st, 2, "window") == 1 && Kept(st, 2, "left") > 0 && Kept(st, 2, "left") <= 6000;
                // the second proc 5.5 s on: the window renewed, most of its 9000 ms left at 1.8 s
                bool const second = Kept(st, 3, "window") == 1 && Kept(st, 3, "left") > 6000 && Kept(st, 3, "left") <= 9000;
                // Overpower: a cast made and its window spent when it is read
                std::string const word = CastWord(st, 4, kOverpower);
                bool const spent = Kept(st, 4, "window") == 0;
                // the tick that dealt nothing: no window after Rend over the shield, the shield having taken the ticks
                bool const none = Kept(st, 5, "window") == 0;
                bool const shielded = m_shieldHeld && Kept(st, 5, "absorbed") > 0;
                std::string const value = std::string("first=") + (first ? "y" : "n") + "/" + std::to_string(charges) + ",fail=" +
                                          (kept ? "kept" : "renewed") + ",second=" + (second ? "y" : "n") + ",overpower=" + word + "/" +
                                          (spent ? "spent" : "kept") + ",absorbed=" + (none ? "none" : "window") + "(" + (shielded ? "y" : "n") + ")";
                bool const ok = first && charges == 1 && kept && second && word == "hit" && spent && none && shielded;
                std::string const detail =
                    "Taste for Blood rank 2 puts its window (60503, 9000 ms, one charge) on him from a tick of Rend whose chance lands, "
                    "not from one whose chance fails, again 5.5 s after the first (the limiter is the text's 5 s), Overpower is "
                    "castable through it with no dodge and spends it, and a tick an absorb took whole opens none";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kRend = 772;
            static constexpr uint32 kRendBleed = 94009;                 ///< Rend's bleed: aura 3, period 3000
            static constexpr uint32 kOverpower = 7384;
            static constexpr uint32 kWindow = 60503;                    ///< aura 262, 9000 ms, one charge
            static constexpr uint32 kTasteForBlood = 56637;             ///< rank 2: chance 66 (aura 42, trigger 60503)
            static constexpr uint32 kShield = 17;                       ///< Power Word: Shield: aura 69, absorb all schools
            static constexpr uint32 kWarAcademyRank3 = 84572;           ///< War Academy (10134), rank 3
            static constexpr uint32 kBlitzRank2 = 80977;                ///< Blitz (9664), rank 2
            static constexpr uint32 kFieldDressingRank2 = 84580;        ///< Field Dressing (11163), rank 2
            static constexpr uint32 kDeepWoundsRank3 = 12867;           ///< Deep Wounds (8176), rank 3: tier 1's three points
            static constexpr uint32 kTasteForBloodRank2 = 56637;        ///< Taste for Blood (10138), rank 2, tier 2
            static constexpr int32 kAbsorb = 1000000;
            static constexpr size_t kSteps = 7;

            /// A cast of Rend, its cooldown taken off first, `everyMs` before the next step; its bleed has no damage log of
            /// its own (its ticks do).
            static Step RendCast(uint32 everyMs)
            {
                Step rend = Cast(kRend, false);
                rend.aura = true;
                rend.clearCooldown = true;
                rend.everyMs = everyMs;
                return rend;
            }

            /// Rage to the most, a hit armed for Rend's cast and, for `lands`, the answer of the first tick's chance.
            static void PrepareRend(Player& p, bool lands)
            {
                SetRage(p, 1000);
                DropForced();
                Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                DropForcedProcs();
                ForceProc(p, kTasteForBlood, lands);
            }

            bool m_weapon = false;
            bool m_shieldHeld = false;
        };
    }

    void RegisterWarriorTasteForBloodScenarios(Runner& r)
    {
        r.Register(new WarriorTasteForBlood());
    }
}
