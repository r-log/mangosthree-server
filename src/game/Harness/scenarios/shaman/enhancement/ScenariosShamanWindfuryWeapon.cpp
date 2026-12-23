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

#include <cmath>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanWindfuryWeapon.cpp
 * @brief Windfury Weapon's proc (1641): the extra attacks of each proc, three of them, each with the bonus attack power.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Windfury Weapon (8232: the enchantment at effect 0, the bonus attack power at effect 1), its
        /// equip spell (33757: the proc holder), the two Windfury Attacks (25504 main hand, 33750 off hand) and Glyph of
        /// Windfury Weapon (55445), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& WindfuryPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 8232: 49 fields, fnv 9a9efdaf
                { 8232, { { "eff0.present", 1 }, { "eff0.Effect", 54 }, { "eff0.EffectBasePoints", 1800 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 283 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 46 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 33757: 26 fields, fnv 2441ab93
                { 33757, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 46 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1088841318 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 25504: 26 fields, fnv 7bac6bf5
                { 25504, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 33750: 26 fields, fnv 7bac6bf5
                { 33750, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 55445: 49 fields, fnv 88afa515
                { 55445, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 18 }, { "eff0.EffectSpellClassMask.Flags2", 256 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 16384 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1641 `shaman-windfury-weapon`: a level 85 dwarf shaman at 3000 spell power (the crit aura at -100) with the
         * one-hand mace of his start outfit in his main hand and 2000 attack power put on him as an item's attack power
         * stat adds it, and a Camel 10 yards ahead whose armor is taken to 0 by call. Windfury Weapon (8232) is cast at
         * the weapon (a triggered cast with the item as its target); the weapon holds enchantment 283 and he holds its equip
         * spell 33757. Then he swings at the Camel forty times, one swing for each step, the proc's cooldown (3 s, kept on
         * the attack spells; the stepped clock never runs it out) taken off him by call before each swing, so that every
         * hit that lands may proc.
         *
         * `windfury`: `windfury=procs=<n>,attacks=<the casts of 25504 of each proc, joined by +>,bad=<n>,hits=<n>,floor=
         * <n>,bonus=<the bonus damage of one attack>,weapon=<its speed in ms>`. A proc is a swing step whose windows hold
         * casts of 25504; the count of procs is printed and not judged beyond one (the 20 percent chance and the swing's own
         * miss, dodge and parry are rolled under the seeded RNG). OK when the weapon holds enchantment 283, he holds 33757,
         * at least one proc came, every proc cast 25504 three times (`bad=0`; the casts are the SPELL_GO packets, so a hit
         * that missed or was dodged still counts as an attack), and every landed non-crit hit of 25504 dealt at least
         * the bonus damage of the 4430 bonus attack power (8232 effect 1: 10.0 x 443, over 14, times the swing time in
         * seconds: 601 for the mace's 1.9 s swing without haste), the Camel's armor being 0 and the hit's own weapon damage
         * only adding to it. The master's handler casts 25504 twice for each proc: BUG at `attacks=2+2+...,bad=<every proc>`.
         */
        class ShamanWindfuryWeapon : public ShamanProofScenario
        {
        public:
            ShamanWindfuryWeapon() : ShamanProofScenario("shaman-windfury-weapon", 1641, "windfury") {}

        protected:
            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(kImbueMs));
                for (uint32 i = 0; i < kSwings; ++i)
                {
                    steps.push_back(Wait(kSwingMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = PrintsFor({});
                prints.insert(prints.end(), WindfuryPrints().begin(), WindfuryPrints().end());
                return prints;
            }

            /// 2000 attack power as an item's stat adds it (Scenario::StagePlayer's calls).
            void AfterStage(Player& p) override
            {
                ShamanProofScenario::AfterStage(p);
                p.HandleStatModifier(UNIT_MOD_ATTACK_POWER, TOTAL_VALUE, float(kAttackPower), true);
                p.HandleStatModifier(UNIT_MOD_ATTACK_POWER_RANGED, TOTAL_VALUE, float(kAttackPower), true);
                m_rec.Note("his attack power " + std::to_string(int64(p.GetTotalAttackPowerValue(BASE_ATTACK))) + " with " +
                           std::to_string(kAttackPower) + " added");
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
                if (k == kImbueStep)
                {
                    camel->SetArmor(0);
                    Item* weapon = MainHandWeapon(*p);
                    reads["weapon"] = weapon ? 1 : 0;
                    reads["delay"] = weapon ? int64(weapon->GetProto()->Delay) : 0;
                    reads["cast"] = Imbue(*p, weapon, kWindfuryWeapon) ? 1 : 0;
                    reads["enchant"] = TemporaryEnchantOf(weapon);
                    reads["holds"] = Holds(p, kWindfuryPassive);
                    m_rec.Note("his main-hand weapon " + std::string(weapon ? U(weapon->GetEntry()) + ", speed " + U(weapon->GetProto()->Delay) + " ms"
                                                                            : std::string("none")) +
                               "; the Camel's armor " + U(camel->GetArmor()) + "; Windfury Weapon cast at it: enchantment " +
                               std::to_string(reads["enchant"]) + ", he " + (reads["holds"] ? "holds " : "does not hold ") + U(kWindfuryPassive));
                    return;
                }
                // The proc's cooldown, kept on the attack spells and on the passive, taken off by call; the swing's own
                // attack time as the bonus reads it.
                p->Casting().RemoveSpellCooldown(kWindfuryAttackMainHand, true);
                p->Casting().RemoveSpellCooldown(kWindfuryAttackOffHand, true);
                p->Casting().RemoveSpellCooldown(kWindfuryPassive, true);
                reads["time"] = int64(p->GetAttackTime(BASE_ATTACK));
                p->Combat().AttackerStateUpdate(camel);
                m_rec.Note("he swings; his main-hand swing time " + std::to_string(reads["time"]) + " ms");
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                int64 const delay = Kept(st, kImbueStep, "delay");
                bool const staged = Kept(st, kImbueStep, "weapon") == 1 && delay > 0 && Kept(st, kImbueStep, "cast") == 1 &&
                                    Kept(st, kImbueStep, "enchant") == kWindfuryEnchantment && Kept(st, kImbueStep, "holds") == 1;
                uint32 procs = 0, bad = 0, hits = 0, belowFloor = 0;
                int64 bonus = 0;
                std::string attacks;
                for (uint32 k = kImbueStep + 1; k < kSteps; ++k)
                {
                    uint32 const casts = CountOf(st.seen[k].triggered, kWindfuryAttackMainHand);
                    if (casts == 0)
                    {
                        continue;
                    }
                    ++procs;
                    attacks += (attacks.empty() ? "" : "+") + U(casts);
                    bad += casts == kAttacksOfAProc ? 0 : 1;
                    bonus = BonusOf(Kept(st, k, "time"));
                    std::vector<HitLog> const logs = HitLogsOf(k, kWindfuryAttackMainHand);
                    for (size_t i = 0; i < logs.size(); ++i)
                    {
                        if (logs[i].crit)
                        {
                            continue;
                        }
                        ++hits;
                        belowFloor += int64(logs[i].damage) + int64(logs[i].absorbed) + int64(logs[i].resisted) < bonus ? 1 : 0;
                    }
                }
                bool const ok = staged && procs >= 1 && bad == 0 && hits >= 1 && belowFloor == 0;
                std::string const value = "windfury=procs=" + U(procs) + ",attacks=" + (attacks.empty() ? std::string("none") : attacks) + ",bad=" + U(bad) +
                                          ",hits=" + U(hits) + ",floor=" + U(belowFloor) + ",bonus=" + std::to_string(bonus) +
                                          ",weapon=" + std::to_string(delay);
                std::string const detail =
                    std::string("each proc of 33757 casts Windfury Attack (") + U(kWindfuryAttackMainHand) + ") three times (8232's text; the master's handler casts it "
                    "twice), each with the bonus damage of 4430 bonus attack power over the swing time" +
                    (staged ? std::string() : std::string("; the staging did not hold (the weapon or the imbue)"));
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The bonus damage of one extra attack of a swing of `timeMs`: the 4430 bonus attack power over 14 times the
            /// swing time in seconds, rounded down (the handler's own formula, which the master shares).
            static int64 BonusOf(int64 timeMs)
            {
                return int64(float(kBonusAttackPower) / 14.0f * float(timeMs) / 1000.0f);
            }

            static constexpr uint32 kWindfuryWeapon = 8232;
            static constexpr uint32 kWindfuryPassive = 33757;
            static constexpr uint32 kWindfuryAttackMainHand = 25504;
            static constexpr uint32 kWindfuryAttackOffHand = 33750;
            static constexpr int64 kWindfuryEnchantment = 283;     ///< 8232 effect 0's enchantment
            static constexpr int32 kBonusAttackPower = 4430;       ///< 8232 effect 1: 10.0 x 443 at level 85
            static constexpr uint32 kAttacksOfAProc = 3;           ///< 8232's text
            static constexpr int32 kAttackPower = 2000;
            static constexpr uint32 kSwings = 40;
            static constexpr uint32 kImbueMs = 1000;
            static constexpr uint32 kSwingMs = 700;
            static constexpr uint32 kImbueStep = 0;
            static constexpr uint32 kSteps = 1 + kSwings;
        };
    }

    void RegisterShamanWindfuryWeaponScenarios(Runner& r)
    {
        r.Register(new ShamanWindfuryWeapon());
    }
}
