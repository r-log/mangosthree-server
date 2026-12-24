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
#include "data/dbc/DBCStores.h"
#include "spells/SpellCooldownMgr.h"

#include <cmath>
#include <ctime>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPaladinProtectionPassives.cpp
 * @brief The works proof of the Protection passives (2202): Shield of the Templar, Improved Hammer of Justice,
 * Toughness and Divinity do what the client data says, so that nothing a unit of the Protection round changes breaks
 * them.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2202 stages beyond the base prints: Divine Plea (54428), the three ranks
        /// of Shield of the Templar (31848, 31849, 84854), Guardian of Ancient Kings (86150), Avenging Wrath (31884),
        /// Hammer of Justice (853), Improved Hammer of Justice rank 2 (20488), Toughness rank 3 (20145), Divinity rank
        /// 3 (63648), the Protection form of the Guardian (86659) and Sanctuary rank 3 (84629) with its energize
        /// (84627), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& PassivesPrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
            {
// 54428: 72 fields, fnv b7571dee
{ 54428, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 21 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", -50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 281478197936128 }, { "eff1.EffectSpellClassMask.Flags2", 280064 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 30 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 9 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 31848: 72 fields, fnv 0d91cb5c
{ 31848, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -40000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags2", 131072 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 23 }, { "eff1.EffectSpellClassMask.Flags2", 1 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 107 }, { "eff2.EffectBasePoints", -20000 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 11 }, { "eff2.EffectSpellClassMask.Flags", 35184372088832 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 31849: 72 fields, fnv 59b5c8b9
{ 31849, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -80000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags2", 131072 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 2 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 23 }, { "eff1.EffectSpellClassMask.Flags2", 1 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 107 }, { "eff2.EffectBasePoints", -40000 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 11 }, { "eff2.EffectSpellClassMask.Flags", 35184372088832 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 84854: 72 fields, fnv a2d34225
{ 84854, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -120000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags2", 131072 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 23 }, { "eff1.EffectSpellClassMask.Flags2", 1 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 107 }, { "eff2.EffectBasePoints", -60000 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 11 }, { "eff2.EffectSpellClassMask.Flags", 35184372088832 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 86150: 26 fields, fnv 0eb4e195
{ 86150, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 31884: 72 fields, fnv 24166043
{ 31884, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 136 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 11 }, { "eff2.EffectSpellClassMask.Flags", 549755813888 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 853: 26 fields, fnv 67da24d9
{ 853, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 20488: 26 fields, fnv 6868a292
{ 20488, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -20000 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 2048 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 20145: 26 fields, fnv d35965c6
{ 20145, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 142 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 63648: 49 fields, fnv 7ada8d89
{ 63648, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 118 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 136 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 86659: 72 fields, fnv 2b3af90f
{ 86659, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 46490 }, { "eff0.EffectMiscValue_1", 3158 }, { "eff0.EffectRadiusIndex_0", 7 }, { "eff0.ImplicitTarget_0", 64 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 87 }, { "eff2.EffectBasePoints", -50 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 84629: 72 fields, fnv 97dcd7e4
{ 84629, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 42 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 84627 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 187 }, { "eff2.EffectBasePoints", -6 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 84627: 26 fields, fnv ef2c783d
{ 84627, { { "eff0.present", 1 }, { "eff0.Effect", 137 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S2202 `paladin-protection-passives`: a level 85 human paladin staged as a Protection paladin (ProtPath(),
         * which holds Improved Hammer of Justice rank 2, Toughness rank 3 and Divinity rank 3), Divine Plea, Guardian
         * of Ancient Kings, Avenging Wrath and Hammer of Justice in his kit, the Camel three yards ahead. Four steps,
         * each acting at its start with every cooldown and his mana made ready:
         *  - 0, 1 and 2: Shield of the Templar rank 1, 2 and 3 (31848, 31849, 84854: the passive cast at himself by
         *    call, the other ranks taken off), then Divine Plea (the Holy Power it gave, from none), Guardian of
         *    Ancient Kings and Avenging Wrath, each with the cooldown the cast stored, in seconds;
         *  - 3: Hammer of Justice at the Camel and its stored cooldown; his armor percent from items with Toughness
         *    (the base-percent modifier of the armor, in percent) and the armor it gives; the done and the taken
         *    healing of a heal of 100000 with Divinity and, the passive taken off, without it.
         * Every number is the client's: Shield of the Templar's effect 1 (+1, +2, +3 Holy Power on Divine Plea's third
         * effect) and its cooldown modifiers (Guardian of Ancient Kings 300 s less 40, 80, 120; Avenging Wrath 180 s
         * less 20, 40, 60), Improved Hammer of Justice rank 2 (60 s less 20), Toughness rank 3 (10 percent) and
         * Divinity rank 3 (6 percent done and taken).
         *
         * `protectionPassives`: `plea=<1/2/3 ranks>,guardian=<cooldowns>,wrath=<cooldowns>,hammer=<cooldown>,
         * toughness=<armor percent>,divinity=<done>/<taken>`. OK at `plea=1/2/3,guardian=260/220/180,
         * wrath=160/140/120,hammer=40,toughness=110,divinity=6/6`: a works proof, the same before and after the
         * round. INVALID when a cast was refused or a rank did not stand.
         */
        class PaladinProtectionPassives : public PaladinProofScenario
        {
        public:
            PaladinProtectionPassives()
                : PaladinProofScenario("paladin-protection-passives", 2202, "protectionPassives") {}

        protected:
            bool TakesDamage() const override { return true; }

            bool Heals() const override { return true; }

            std::vector<std::pair<uint32, uint32> > Talents() const override { return PaladinTalents(ProtPath()); }

            std::vector<uint32> KitSpells() const override
            {
                return { kDivinePlea, kGuardian, kAvengingWrath, kHammerOfJustice };
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kStepMs), Wait(kStepMs), Wait(kStepMs), Wait(kStepMs) };
            }

            std::vector<SpellPrint> Prints() const override { return PassivesPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (k < kRanks)
                {
                    TemplarRank(k, *p, reads);
                }
                else
                {
                    HammerAndTheRest(k, *p, *camel, reads);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                std::string plea;
                std::string guardian;
                std::string wrath;
                bool valid = true;
                for (uint32 k = 0; k < kRanks; ++k)
                {
                    plea += (k ? "/" : "") + std::to_string(Kept(st, k, "plea"));
                    guardian += (k ? "/" : "") + std::to_string(Kept(st, k, "guardian"));
                    wrath += (k ? "/" : "") + std::to_string(Kept(st, k, "wrath"));
                    valid = valid && Kept(st, k, "rank") == 1 && Kept(st, k, "refused") == 0;
                }
                valid = valid && Kept(st, kRestStep, "refused") == 0 && Kept(st, kRestStep, "gear") == 1 &&
                        Kept(st, kRestStep, "divinity") == 1;
                std::string const value =
                    "plea=" + plea + ",guardian=" + guardian + ",wrath=" + wrath + ",hammer=" +
                    std::to_string(Kept(st, kRestStep, "hammer")) + ",toughness=" +
                    std::to_string(Kept(st, kRestStep, "toughness")) + ",divinity=" +
                    std::to_string(Kept(st, kRestStep, "done")) + "/" + std::to_string(Kept(st, kRestStep, "taken"));
                if (!valid)
                {
                    return value + "(INVALID: a rank of Shield of the Templar did not stand, a cast was refused, or "
                           "his gear or Divinity did not read as the act needs; the notes name which)";
                }
                std::string const detail =
                    "Shield of the Templar gives Divine Plea 1, 2 and 3 Holy Power and takes 40, 80 and 120 seconds "
                    "off Guardian of Ancient Kings and 20, 40 and 60 off Avenging Wrath; Improved Hammer of Justice "
                    "takes 20 seconds off Hammer of Justice; Toughness gives 10 percent armor from items and "
                    "Divinity 6 percent done and taken healing";
                bool const armorGiven = Kept(st, kRestStep, "armor") > 0;
                return value + (value == kWanted && armorGiven ? "(OK: " : "(BUG: ") + detail +
                       (armorGiven ? "" : "; Toughness gave no armor") + ")";
            }

        private:
            /// Shield of the Templar rank `k` + 1 on him by itself (the other ranks off), then Divine Plea's Holy Power
            /// and the cooldowns Guardian of Ancient Kings and Avenging Wrath stored.
            void TemplarRank(uint32 k, Player& p, std::map<std::string, int64>& reads)
            {
                for (uint32 rank : kRankSpells)
                {
                    p.Auras().RemoveAurasDueToSpell(rank);
                }
                p.CastSpell(&p, kRankSpells[k], true);
                reads["rank"] = Holds(&p, kRankSpells[k]);

                uint8 const count = uint8(k * 3 + 1);
                ReadyAgain(p, kDivinePlea);
                SetMana(p, p.GetMaxPower(POWER_MANA));
                SetHolyPower(p, 0);
                CastAsHandler(&p, kDivinePlea, &p, count);
                reads["plea"] = int64(HolyPower(p));
                p.Auras().RemoveAurasDueToSpell(kDivinePlea);

                reads["guardian"] = CastStored(p, kGuardian, uint8(count + 1), kGuardianSeconds - 40 * int64(k + 1));
                p.Auras().RemoveAurasDueToSpell(kGuardianForm);
                reads["wrath"] = CastStored(p, kAvengingWrath, uint8(count + 2), kWrathSeconds - 20 * int64(k + 1));
                p.Auras().RemoveAurasDueToSpell(kAvengingWrath);

                reads["refused"] = CastFailedResult(k, kDivinePlea) != -1 || CastFailedResult(k, kGuardian) != -1 ||
                                           CastFailedResult(k, kAvengingWrath) != -1
                                       ? 1
                                       : 0;
                m_rec.Note("step " + U(k) + ": rank " + U(kRankSpells[k]) + " " +
                           (reads["rank"] ? "stands" : "does not stand") + "; Divine Plea gave " +
                           std::to_string(reads["plea"]) + " Holy Power, Guardian of Ancient Kings stored " +
                           std::to_string(reads["guardian"]) + " s, Avenging Wrath " + std::to_string(reads["wrath"]) +
                           " s");
            }

            /// Hammer of Justice at the Camel and the cooldown it stored; the armor with and without Toughness; the
            /// healing with and without Divinity.
            void HammerAndTheRest(uint32 k, Player& p, Creature& camel, std::map<std::string, int64>& reads)
            {
                p.Auras().RemoveAurasDueToSpell(kRankSpells[kRanks - 1]);
                reads["gear"] = GiveOneHandAndShield(p) ? 1 : 0;
                reads["hammer"] = CastStored(p, kHammerOfJustice, uint8(k * 3 + 1), kHammerSeconds, &camel);
                reads["refused"] = CastFailedResult(k, kHammerOfJustice) != -1 ? 1 : 0;

                double const armorPercent = double(p.GetModifierValue(UNIT_MOD_ARMOR, BASE_PCT));
                reads["toughness"] = int64(std::llround(armorPercent * 100.0));
                int64 const armorWith = int64(p.GetArmor());
                p.Auras().RemoveAurasDueToSpell(kToughness);
                int64 const armorWithout = int64(p.GetArmor());
                reads["armor"] = armorWith - armorWithout;

                SpellEntry const* heal = sSpellStore.LookupEntry(kFlashOfLight);
                reads["divinity"] = heal ? 1 : 0;
                if (heal)
                {
                    int64 const doneWith = Done(p, *heal);
                    int64 const takenWith = Taken(p, *heal);
                    p.Auras().RemoveAurasDueToSpell(kDivinity);
                    int64 const doneWithout = Done(p, *heal);
                    int64 const takenWithout = Taken(p, *heal);
                    reads["done"] = Percent(doneWith, doneWithout);
                    reads["taken"] = Percent(takenWith, takenWithout);
                }
                m_rec.Note("Hammer of Justice stored " + std::to_string(reads["hammer"]) +
                           " s; Toughness: armor percent " +
                           std::to_string(reads["toughness"]) + ", " + std::to_string(reads["armor"]) +
                           " armor; Divinity: " + std::to_string(reads["done"]) + " percent done, " +
                           std::to_string(reads["taken"]) + " taken");
            }

            /// `spell` cast at `target` (himself when NULL) as the cast handler makes it, its cooldown, its category's
            /// and the global cooldown off and his mana full first; the cooldown the cast stored, in seconds: `want`
            /// when the entry's end lies within the clock's window of the cast, else its end less the clock before
            /// the cast (0 for none).
            int64 CastStored(Player& p, uint32 spell, uint8 count, int64 want, Unit* target = NULL)
            {
                ReadyAgain(p, spell);
                SetMana(p, p.GetMaxPower(POWER_MANA));
                time_t const before = time(NULL);
                CastAsHandler(&p, spell, target ? target : &p, count);
                time_t const after = time(NULL);
                auto const& stored = p.Casting().GetSpellCooldownMgr().GetSpellCooldownMap();
                auto const entry = stored.find(spell);
                if (entry == stored.end())
                {
                    return 0;
                }
                int64 const upTo = int64(entry->second.end) - int64(before);
                int64 const from = int64(entry->second.end) - int64(after);
                return (from <= want && want <= upTo) ? want : upTo;
            }

            /// The heal of kHeal by `p` at himself, the done bonus and the taken bonus of Flash of Light's spell.
            static int64 Done(Player& p, SpellEntry const& heal)
            {
                return int64(p.Combat().SpellHealingBonusDone(&p, &heal, kHeal, HEAL));
            }

            static int64 Taken(Player& p, SpellEntry const& heal)
            {
                return int64(p.Combat().SpellHealingBonusTaken(&p, &heal, kHeal, HEAL));
            }

            /// `with` over `without`, less one, in whole percent.
            static int64 Percent(int64 with, int64 without)
            {
                return without > 0 ? int64(std::llround((double(with) / double(without) - 1.0) * 100.0)) : -1;
            }

            static constexpr uint32 kDivinePlea = 54428;
            static constexpr uint32 kGuardian = 86150;
            static constexpr uint32 kGuardianForm = 86659;
            static constexpr uint32 kAvengingWrath = 31884;
            static constexpr uint32 kHammerOfJustice = 853;
            static constexpr uint32 kToughness = 20145;
            static constexpr uint32 kDivinity = 63648;
            static constexpr uint32 kFlashOfLight = 19750;
            /// Shield of the Templar ranks 1 to 3 (Talent.dbc).
            static constexpr uint32 kRankSpells[3] = { 31848, 31849, 84854 };
            /// The spells' own cooldowns in seconds: Guardian of Ancient Kings 300, Avenging Wrath 180, Hammer of
            /// Justice 60 less Improved Hammer of Justice rank 2's 20.
            static constexpr int64 kGuardianSeconds = 300;
            static constexpr int64 kWrathSeconds = 180;
            static constexpr int64 kHammerSeconds = 40;
            static constexpr int32 kHeal = 100000;
            static constexpr uint32 kStepMs = 2500;
            static constexpr uint32 kRanks = 3;
            static constexpr uint32 kRestStep = 3;
            static constexpr size_t kSteps = 4;
            static constexpr char const* kWanted =
                "plea=1/2/3,guardian=260/220/180,wrath=160/140/120,hammer=40,toughness=110,divinity=6/6";
        };
    }

    void RegisterPaladinProtectionPassivesScenarios(Runner& r)
    {
        r.Register(new PaladinProtectionPassives());
    }
}
