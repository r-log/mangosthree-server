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

#include "Harness/scenarios/druid/DruidScenarioHelpers.h"
#include "spells/SpellCooldownMgr.h"
#include "Utilities/WorldClock.h"

#include <ctime>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosDruidBerserkBear.cpp
 * @brief Berserk's Bear Form part: Lacerate's ticks reset Mangle (Bear) (2514), and the second casts that go with
 * Faerie Fire (Feral), Berserk and Clearcasting (2515).
 */

namespace Harness
{
    namespace
    {
        std::vector<SpellPrint> const& BerserkBearPrints()
        {
            static std::vector<SpellPrint> const prints = DruidPrints(
            {
// 5487: 72 fields, fnv 0ad8ba6e
{ 5487, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 142 }, { "eff2.EffectBasePoints", 120 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 1 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 1178: 26 fields, fnv 708e0e18
{ 1178, { { "eff0.present", 0 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 137 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 2 }, { "eff1.EffectMiscValue_1", 4 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 21178: 49 fields, fnv 6307d4e3
{ 21178, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 10 }, { "eff0.EffectBasePoints", 400 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 49 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 84840: 26 fields, fnv 2a1aaa36
{ 84840, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 17184063488 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 17002: 49 fields, fnv 3b176d67
{ 17002, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 31 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 84735: 26 fields, fnv 378feae0
{ 84735, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 166 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 9 }, { "eff0.EffectSpellClassMask.Flags", 54465425174699648 }, { "eff0.EffectSpellClassMask.Flags2", 128 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 33917: 49 fields, fnv a54d713d
{ 33917, { { "eff0.present", 1 }, { "eff0.Effect", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 33878 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 36 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 33876 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 87335: 26 fields, fnv cbaba6e5
{ 87335, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 154 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 54465425174699648 }, { "eff0.EffectSpellClassMask.Flags2", 128 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 768: 72 fields, fnv 1e7e342b
{ 768, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 23 }, { "eff2.EffectAuraPeriod", 5000 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 3025: 26 fields, fnv 1b2f1172
{ 3025, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 33745: 49 fields, fnv e0eb6603
{ 33745, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 31 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 31 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 15 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 33878: 72 fields, fnv 86178738
{ 33878, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBasePoints", 75 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 255 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 15 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 50 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1073741824 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 93622: 26 fields, fnv a39f6560
{ 93622, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 274877906944 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 50334: 49 fields, fnv 1b1c19f1
{ 50334, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 3458769461631488000 }, { "eff0.EffectSpellClassMask.Flags2", 277087264 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", -100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 11 }, { "eff1.EffectSpellClassMask.Flags", 274877906944 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 58923: 26 fields, fnv 4dfffbab
{ 58923, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 17 }, { "eff0.EffectSpellClassMask.Flags", 274877906944 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 16857: 26 fields, fnv c80073e3
{ 16857, { { "eff0.present", 1 }, { "eff0.Effect", 64 }, { "eff0.EffectBasePoints", -4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 91565 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 91565: 49 fields, fnv f0db3011
{ 91565, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 101 }, { "eff0.EffectBasePoints", -4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 25 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 60089: 26 fields, fnv 99be4f0b
{ 60089, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1108082688 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 16870: 26 fields, fnv 0f08cd48
{ 16870, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 4512125146085997 }, { "eff0.EffectSpellClassMask.Flags2", 465830912 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 70718: 26 fields, fnv 7dbf6633
{ 70718, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 288230376151711744 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 70721: 26 fields, fnv 6c0582be
{ 70721, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 72 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 33876: 72 fields, fnv 1ec77a41
{ 33876, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBasePoints", 99 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 255 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 15 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 285 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1080633065 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
            });
            return prints;
        }

        /**
         * S2514 `druid-lacerate-reset`: a level 85 night elf druid of the Feral tree who knows Berserk (50334) is in
         * Bear Form and puts Lacerate (33745) on the Camel; the roll for 93622 at its ticks is forced to land.
         *  0. A landed Mangle (Bear) (33878), its cooldown of 6 s running, then Lacerate. After one tick: `reset` (the
         *     cooldown gone before the 6 s passed) and `free` (93622 held).
         *  1. His rage at 0, Mangle by call: `spent` (it went off and 93622 is gone).
         *  2. Berserk, then Lacerate again: `beside` (50334, 58923 and 93622 held together).
         *  3. A second druid who does not know 50334 puts his Lacerate on, his roll forced too: `unknown` (he holds
         *     93622 after a tick).
         *
         * OK at `reset=yes,free=yes,spent=yes,beside=yes,unknown=no`. A tree without the rule reads
         * `reset=no,free=no,spent=no,beside=no,unknown=no`.
         */
        class DruidLacerateReset : public DruidProofScenario
        {
        public:
            DruidLacerateReset() : DruidProofScenario("druid-lacerate-reset", 2514, "druidLacerateReset") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kLacerate, kBerserk }; }
            std::vector<std::pair<uint32, uint32> > Talents() const override { return TreeTalents(kFeral); }
            bool TakesDamage() const override { return true; }
            std::vector<SpellPrint> Prints() const override { return BerserkBearPrints(); }

            std::vector<Step> Steps() const override
            {
                return { WaitRead(kTickStepMs, kTickReadMs), Wait(kActMs), WaitRead(kTickStepMs, kTickReadMs),
                         WaitRead(kTickStepMs, kTickReadMs) };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!p || !camel || !Mark(st, k, atRead))
                {
                    return;
                }
                if (k == 0 && !atRead)
                {
                    m_staged = EnterForm(*p, kBear);
                    HoldInCombat(*p, *camel);
                    DropForcedProcs();
                    m_cast = WorldClock::NowUnix();
                    Strike(*p, *camel, kMangle);
                    m_cooled = Cooling(*p);
                    m_from = m_rec.Packets().size();
                    Strike(*p, *camel, kLacerate);
                    ForceProcs(*p, kReset, true);
                }
                else if (k == 0)
                {
                    m_ticked = !TicksSince(m_rec, m_from, *p, kLacerate).empty();
                    m_inTime = WorldClock::NowUnix() < m_cast + kMangleCooldownSeconds;
                    m_reset = m_cooled && !Cooling(*p);
                    m_free = Holds(p, kReset) != 0;
                    m_rec.Note(std::string("after the tick: Mangle on cooldown ") + Word(Cooling(*p)) + ", 93622 " +
                               Word(m_free));
                }
                else if (k == 1 && !atRead)
                {
                    DropForcedProcs();
                    ForceProcs(*p, kReset, false);
                    bool const held = Holds(p, kReset) != 0;
                    SetRage(*p, 0);
                    if (SpellEntry const* mangle = sSpellStore.LookupEntry(kMangle))
                    {
                        p->GetGlobalCooldownMgr().CancelGlobalCooldown(mangle);
                    }
                    size_t const from = m_rec.Packets().size();
                    ArmStrike(*p, Combat::ForcedOutcome::Hit);
                    p->CastSpell(camel, kMangle, false);
                    DropForced();
                    p->Combat().AttackStop();
                    uint32 const casts = CastsSince(m_rec, from, *p, kMangle);
                    m_spent = held && casts == 1 && !Holds(p, kReset);
                    m_rec.Note("Mangle at no rage: " + U(casts) + " cast, 93622 held before " + Word(held) +
                               ", after " + Word(Holds(p, kReset) != 0));
                }
                else if (k == 2 && !atRead)
                {
                    DropForcedProcs();
                    p->Auras().RemoveAurasDueToSpell(kReset);
                    ReadyAgain(*p, kBerserk);
                    p->CastSpell(p, kBerserk, true);
                    Strike(*p, *camel, kLacerate);
                    ForceProcs(*p, kReset, true);
                }
                else if (k == 2)
                {
                    m_beside = Holds(p, kBerserk) && Holds(p, kBerserkMangle) && Holds(p, kReset);
                    m_rec.Note(std::string("under Berserk: 50334 ") + Word(Holds(p, kBerserk) != 0) + ", 58923 " +
                               Word(Holds(p, kBerserkMangle) != 0) + ", 93622 " + Word(Holds(p, kReset) != 0));
                }
                else if (k == 3 && !atRead)
                {
                    DropForcedProcs();
                    ForceProcs(*p, kReset, false);
                    Player* mate = FriendCaster(CLASS_DRUID);
                    if (!mate || !EnterForm(*mate, kBear) || mate->HasSpell(kBerserk))
                    {
                        return;
                    }
                    m_mate = mate;
                    HoldInCombat(*mate, *camel);
                    m_from = m_rec.Packets().size();
                    ArmStrike(*mate, Combat::ForcedOutcome::Hit);
                    mate->CastSpell(camel, kLacerate, true);
                    DropForced();
                    mate->Combat().AttackStop();
                    ForceProcs(*mate, kReset, true);
                }
                else if (k == 3 && m_mate)
                {
                    m_mateTicked = !TicksSince(m_rec, m_from, *m_mate, kLacerate).empty();
                    m_unknown = Holds(m_mate, kReset) != 0;
                    DropForcedProcs();
                    GroupBreak(*p);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 4))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_staged || !m_cooled || !m_ticked || !m_inTime || !m_mateTicked)
                {
                    return "INVALID(Bear Form, Mangle's cooldown, a Lacerate tick or the second druid did not hold)";
                }
                std::string const value = std::string("reset=") + Word(m_reset) + ",free=" + Word(m_free) +
                                          ",spent=" + Word(m_spent) + ",beside=" + Word(m_beside) +
                                          ",unknown=" + Word(m_unknown);
                bool const ok = value == "reset=yes,free=yes,spent=yes,beside=yes,unknown=no";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Lacerate's ticks reset Mangle and make it free for a druid who knows Berserk)";
            }

        private:
            static constexpr uint32 kLacerate = 33745;
            static constexpr uint32 kMangle = 33878;
            static constexpr uint32 kBerserk = 50334;
            static constexpr uint32 kBerserkMangle = 58923;
            static constexpr uint32 kReset = 93622;
            static constexpr uint32 kActMs = 2500;
            static constexpr uint32 kTickStepMs = 4500;
            static constexpr uint32 kTickReadMs = 3500;         ///< one tick of Lacerate, 3 s apart
            static constexpr time_t kMangleCooldownSeconds = 6;

            /// Mangle (Bear) holds a cooldown.
            static bool Cooling(Player& p)
            {
                return p.Casting().GetSpellCooldownMgr().HasSpellCooldown(kMangle, WorldClock::NowUnixMs());
            }

            /// `spell` cast at the Camel as his own, not triggered, with full rage and a plain hit forced.
            static void Strike(Player& p, Creature& camel, uint32 spell)
            {
                ReadyCast(p, spell);
                ArmStrike(p, Combat::ForcedOutcome::Hit);
                p.CastSpell(&camel, spell, false);
                DropForced();
                p.Combat().AttackStop();
            }

            Player* m_mate = NULL;
            time_t m_cast = 0;
            size_t m_from = 0;
            bool m_staged = false;
            bool m_cooled = false;
            bool m_ticked = false;
            bool m_inTime = false;
            bool m_mateTicked = false;
            bool m_reset = false;
            bool m_free = false;
            bool m_spent = false;
            bool m_beside = false;
            bool m_unknown = false;
        };

        /**
         * S2515 `druid-companion-casts`: the casts that go with three druid casts, read on a level 85 night elf druid
         * of the Feral tree.
         *  - Faerie Fire (Feral) (16857) at the Camel in Bear Form and in Cat Form, every magic hit forced to land: the
         *    damage lines of 60089 after each (`bear`, `cat`).
         *  - Berserk (50334): whether he holds 58923 (`berserk`).
         *  - Clearcasting (16870) with and without the tier 10 Balance two-piece bonus (70718): whether he holds Omen
         *    of Doom (70721), with / without (`omen`).
         *
         * OK at `bear=1,cat=0,berserk=yes,omen=yes/no`, the same before and after the rules left the engine.
         */
        class DruidCompanionCasts : public DruidProofScenario
        {
        public:
            DruidCompanionCasts() : DruidProofScenario("druid-companion-casts", 2515, "druidCompanionCasts") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kFaerieFireFeral, kBerserk }; }
            std::vector<std::pair<uint32, uint32> > Talents() const override { return TreeTalents(kFeral); }
            bool TakesDamage() const override { return true; }
            std::vector<SpellPrint> Prints() const override { return BerserkBearPrints(); }
            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k != 0 || !Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                m_staged = EnterForm(*p, kBear);
                m_bear = Fire(*p, *camel);
                m_staged = EnterForm(*p, kCat) && m_staged;
                m_cat = Fire(*p, *camel);

                m_staged = EnterForm(*p, kBear) && m_staged;
                ReadyAgain(*p, kBerserk);
                p->CastSpell(p, kBerserk, true);
                m_staged = p->Auras().HasAura(kBerserk) && m_staged;
                m_berserk = p->Auras().HasAura(kBerserkMangle);
                p->Auras().RemoveAurasDueToSpell(kBerserk);
                p->Auras().RemoveAurasDueToSpell(kBerserkMangle);

                m_without = Clearcast(*p);
                p->learnSpell(kTier10, false);
                m_staged = p->Auras().HasAura(kTier10) && m_staged;
                m_with = Clearcast(*p);
                m_done = true;
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1) || !m_done)
                {
                    return "BUG(the step did not run)";
                }
                if (!m_staged || m_bear < 0 || m_cat < 0)
                {
                    return "INVALID(a form, Berserk, Faerie Fire, Clearcasting or the bonus did not hold)";
                }
                std::string const value = "bear=" + std::to_string(m_bear) + ",cat=" + std::to_string(m_cat) +
                                          ",berserk=" + Word(m_berserk) + ",omen=" + Word(m_with) + "/" +
                                          Word(m_without);
                bool const ok = value == "bear=1,cat=0,berserk=yes,omen=yes/no";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "the casts that go with Faerie Fire (Feral), Berserk and Clearcasting)";
            }

        private:
            static constexpr uint32 kFaerieFireFeral = 16857;
            static constexpr uint32 kFaerieFire = 91565;
            static constexpr uint32 kFaerieFireDamage = 60089;
            static constexpr uint32 kBerserk = 50334;
            static constexpr uint32 kBerserkMangle = 58923;
            static constexpr uint32 kClearcasting = 16870;
            static constexpr uint32 kTier10 = 70718;
            static constexpr uint32 kOmenOfDoom = 70721;
            static constexpr uint32 kActMs = 1500;

            /// One Faerie Fire (Feral) at the Camel; the damage lines of 60089, -1 when Faerie Fire did not land.
            int64 Fire(Player& p, Creature& camel)
            {
                camel.Auras().RemoveAurasDueToSpell(kFaerieFire);
                ReadyAgain(p, kFaerieFireFeral);
                DropForced();
                Force(p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                Force(p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                size_t const from = m_rec.Packets().size();
                p.CastSpell(&camel, kFaerieFireFeral, true);
                DropForced();
                p.Combat().AttackStop();
                return camel.Auras().HasAura(kFaerieFire) ? int64(HitsSince(m_rec, from, kFaerieFireDamage)) : -1;
            }

            /// Clearcasting gained anew; whether Omen of Doom came with it. Unstages the run when it did not land.
            bool Clearcast(Player& p)
            {
                p.Auras().RemoveAurasDueToSpell(kClearcasting);
                p.Auras().RemoveAurasDueToSpell(kOmenOfDoom);
                p.CastSpell(&p, kClearcasting, true);
                m_staged = p.Auras().HasAura(kClearcasting) && m_staged;
                return p.Auras().HasAura(kOmenOfDoom);
            }

            int64 m_bear = -1;
            int64 m_cat = -1;
            bool m_berserk = false;
            bool m_with = false;
            bool m_without = false;
            bool m_staged = false;
            bool m_done = false;
        };
    }

    void RegisterDruidBerserkBearScenarios(Runner& r)
    {
        r.Register(new DruidLacerateReset());
        r.Register(new DruidCompanionCasts());
    }
}
