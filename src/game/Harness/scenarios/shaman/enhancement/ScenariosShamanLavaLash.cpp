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
#include "Opcodes.h"
#include "data/world/ObjectMgr.h"
#include "entities/player/inventory/InventoryMgr.h"
#include "spells/SpellCooldownMgr.h"
#include "spells/SpellScriptQueries.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosShamanLavaLash.cpp
 * @brief Lava Lash: the cast that needs an off-hand weapon, the 40 percent of a Flametongue off hand and Flametongue's 5
 * percent (1701), Improved Lava Lash's stacks and spread (1707) and the mastery's and Frozen Power's percents (1708).
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Lava Lash (60103), Flametongue Weapon (8024) with its equip spell (10400) and its hit (10444), as
        /// prints.py writes them from the client data; the stage's holders come with the stage.
        std::vector<SpellPrint> const& LavaLashPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 60103: 49 fields, fnv 3b044c7a
                { 60103, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 260 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 40 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 8024: 49 fields, fnv 16c92a72
                { 8024, { { "eff0.present", 1 }, { "eff0.Effect", 54 }, { "eff0.EffectBasePoints", 1800 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 10400: 72 fields, fnv 808ec768
                { 10400, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 326 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1100480512 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 79 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 57 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 10444: 26 fields, fnv 3284c579
                { 10444, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1701 `shaman-lava-lash`: the Enhancement stage (a level 85 dwarf shaman at 3000 spell power, the crit aura at -100,
         * 2000 attack power added as an item's stat adds it so that the weapons' own spread weighs little beside it), a mace in
         * each hand (the shield of his start outfit goes) and a Camel 3 yards ahead. Each step is one act of his, a triggered
         * Lava Lash at the Camel with its cooldown taken off him by call and the Camel's health set to its maximum first;
         * what it did is read in the step's windows (the damage logs of the hits that landed). Steps (2.4 s):
         *  1. the staging;
         *  2-6. five Lava Lashes (a plain off hand);
         *  7. Flametongue Weapon (8024) cast at the off-hand mace;
         *  8-12. five Lava Lashes;
         *  13. the off-hand mace swapped for a fresh one and the main-hand mace imbued with Flametongue instead;
         *  14-18. five Lava Lashes;
         *  19. the off-hand mace taken off and the shield put back, then Lava Lash cast as the client sends it (the cast
         *      handler's calls: range, cooldown and cost kept).
         *
         * `lavaLash`: `plain=<ok|bad>/<landed>,ft=<ok|bad>/<landed>,mainHand=<ok|bad>,noOffHand=<cast|refused(n)|none>`. Each
         * landed hit's amount is its damage log with what was absorbed and resisted; a crit is left out of the means. The
         * client's rule: Lava Lash strikes with the off-hand weapon for 260 percent of its damage (effect 0) and 40 percent
         * more (effect 1) when that weapon holds Flametongue; Flametongue Weapon's own 5 percent (10400's effect 1, all
         * non-physical damage: the 4.3.0 note names Lava Lash) is on his damage while either hand holds the imbue. So
         * `plain` is OK when a hit landed and no crit-free hit is 0, `ft` when the mean of the Flametongue off hand's hits
         * over the plain mean lies in 1.44 to 1.50 (1.40 x 1.05 = 1.47), `mainHand` when the mean of the main-hand imbue's
         * phase over the plain mean lies in 1.03 to 1.07 (1.05), and `noOffHand` is `refused(32)`
         * (SPELL_FAILED_EQUIPPED_ITEM_CLASS_OFFHAND) when he holds no off-hand weapon. The mastery's 20 percent is on every
         * phase and leaves the ratios alone. The windows: a hit is the off-hand weapon's roll plus his attack power over 14 a
         * second of the weapon's speed, so with his 2000 added attack power the weapon's spread is under 1 percent of a hit
         * (the W5 box: plain hits 439 to 447), and the mean of five clean hits sits within that of its expectation; a ratio of
         * two such means is within 2 percent of its want, inside the windows (their half-width is 2 percent of 1.47 and of
         * 1.05), while the master's ratios, 1.37 to 1.43 and 0.98 to 1.02 (the 5 percent skipped), are outside them. The
         * ratio of a phase and its spread are noted at the end. OK at `plain=ok/<n>,ft=ok/<n>,mainHand=ok,noOffHand=
         * refused(32)`; the master reads BUG at `ft=bad` and `mainHand=bad`.
         */
        class ShamanLavaLash : public EnhancementProofScenario
        {
        public:
            ShamanLavaLash() : EnhancementProofScenario("shaman-lava-lash", 1701, "lavaLash") {}

        protected:
            float TargetDistance() const override { return 3.0f; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kStepMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = EnhancementPrintsFor({});
                prints.insert(prints.end(), LavaLashPrints().begin(), LavaLashPrints().end());
                return prints;
            }

            /// 2000 attack power as an item's stat adds it (Scenario::StagePlayer's calls).
            void AfterStage(Player& p) override
            {
                EnhancementProofScenario::AfterStage(p);
                p.HandleStatModifier(UNIT_MOD_ATTACK_POWER, TOTAL_VALUE, float(kAttackPower), true);
                p.HandleStatModifier(UNIT_MOD_ATTACK_POWER_RANGED, TOTAL_VALUE, float(kAttackPower), true);
                m_rec.Note("his attack power " + std::to_string(int64(p.GetTotalAttackPowerValue(BASE_ATTACK))) + " with " + std::to_string(kAttackPower) + " added");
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
                camel->SetHealth(camel->GetMaxHealth());
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                if (k == kStageStep)
                {
                    Item* main = MainHandWeapon(*p);
                    uint32 shield = 0;
                    Item* off = OffHandWeapon(*p, shield);
                    reads["shieldEntry"] = int64(shield);
                    reads["main"] = main ? 1 : 0;
                    reads["off"] = off ? 1 : 0;
                    reads["shield"] = shield ? 1 : 0;
                    m_rec.Note(std::string("his main hand: ") + (main ? "a weapon" : "none") + "; his off hand: " + (off ? "a weapon" : "none") + "; the shield " +
                               (shield ? "taken off" : "none"));
                    return;
                }
                if (k == kImbueOffStep)
                {
                    Item* off = p->GetWeaponForAttack(OFF_ATTACK, true, true);
                    reads["cast"] = Imbue(*p, off, kFlametongueWeapon) ? 1 : 0;
                    reads["ench"] = TemporaryEnchantOf(off);
                    reads["holds"] = Holds(p, kFlametonguePassive);
                    m_rec.Note("Flametongue Weapon cast at the off-hand mace: enchantment " + std::to_string(reads["ench"]) + ", he " +
                               (reads["holds"] ? "holds " : "does not hold ") + U(kFlametonguePassive));
                    return;
                }
                if (k == kSwapStep)
                {
                    TakeOffHandOff(*p);
                    GiveItem(p, kOffHandMace);
                    Item* off = p->GetWeaponForAttack(OFF_ATTACK, true, true);
                    Item* main = p->GetWeaponForAttack(BASE_ATTACK, true, true);
                    reads["off"] = off ? 1 : 0;
                    reads["cast"] = Imbue(*p, main, kFlametongueWeapon) ? 1 : 0;
                    reads["ench"] = TemporaryEnchantOf(main);
                    reads["offEnch"] = TemporaryEnchantOf(off);
                    m_rec.Note("a fresh off-hand mace (enchantment " + std::to_string(reads["offEnch"]) + "); Flametongue Weapon cast at the main-hand mace: enchantment " +
                               std::to_string(reads["ench"]));
                    return;
                }
                ClearStrikeCooldowns(*p);
                if (k == kShieldStep)
                {
                    TakeOffHandOff(*p);
                    if (Kept(st, kStageStep, "shieldEntry") > 0)
                    {
                        GiveItem(p, uint32(Kept(st, kStageStep, "shieldEntry")));
                    }
                    Item* off = p->GetWeaponForAttack(OFF_ATTACK, true, true);
                    Item* held = p->GetInventoryMgr().GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_OFFHAND);
                    reads["offWeapon"] = off ? 1 : 0;
                    reads["held"] = held ? 1 : 0;
                    m_rec.Note(std::string("his off hand: ") + (held ? "an item" : "empty") + ", " + (off ? "a weapon" : "no weapon") +
                               "; Lava Lash cast as the client sends it");
                    CastAsHandler(p, kLavaLash, camel, uint8(k + 1));
                    return;
                }
                p->CastSpell(camel, kLavaLash, true);
                m_rec.Note("he casts " + U(kLavaLash) + " at the Camel, triggered");
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                bool const staged = Kept(st, kStageStep, "main") == 1 && Kept(st, kStageStep, "off") == 1 && Kept(st, kStageStep, "shield") == 1 &&
                                    Kept(st, kImbueOffStep, "cast") == 1 && Kept(st, kImbueOffStep, "ench") == kFlametongueEnchantment &&
                                    Kept(st, kImbueOffStep, "holds") == 1 && Kept(st, kSwapStep, "off") == 1 && Kept(st, kSwapStep, "cast") == 1 &&
                                    Kept(st, kSwapStep, "ench") == kFlametongueEnchantment && Kept(st, kSwapStep, "offEnch") == 0 &&
                                    Kept(st, kShieldStep, "offWeapon") == 0 && Kept(st, kShieldStep, "held") == 1;
                Phase const plain = PhaseOf(st, kPlainFirst, kImbueOffStep - 1);
                Phase const flametongue = PhaseOf(st, kFlametongueFirst, kSwapStep - 1);
                Phase const mainHand = PhaseOf(st, kMainFirst, kShieldStep - 1);
                double const plainMean = plain.Mean();
                bool const plainOk = plain.landed >= 1 && plain.clean >= 1 && plain.zero == 0;
                double const ftRatio = plainMean > 0 && flametongue.clean >= 1 ? flametongue.Mean() / plainMean : 0.0;
                double const mainRatio = plainMean > 0 && mainHand.clean >= 1 ? mainHand.Mean() / plainMean : 0.0;
                bool const ftOk = ftRatio >= 1.44 && ftRatio <= 1.50;
                bool const mainOk = mainRatio >= 1.03 && mainRatio <= 1.07;
                CastPath const path = CastPathOf(kShieldStep);
                std::string const cast = path.failed == kLavaLash ? "refused(" + std::to_string(path.result) + ")" : path.go == kLavaLash ? std::string("cast")
                                                                                                                                        : std::string("none");
                std::string const value = "plain=" + std::string(plainOk ? "ok" : "bad") + "/" + U(plain.landed) + ",ft=" + (ftOk ? "ok" : "bad") + "/" +
                                          U(flametongue.landed) + ",mainHand=" + (mainOk ? "ok" : "bad") + ",noOffHand=" + cast;
                bool const refused = path.failed == kLavaLash && path.result == int32(SPELL_FAILED_EQUIPPED_ITEM_CLASS_OFFHAND);
                bool const ok = staged && plainOk && ftOk && mainOk && refused;
                std::string const detail =
                    "Lava Lash (60103) strikes with the off-hand weapon for 260 percent of its damage and 40 percent more when that weapon holds Flametongue "
                    "and Flametongue Weapon's 5 percent on every hit while he holds the imbue, and is refused without an off-hand weapon (result " + U(uint32(SPELL_FAILED_EQUIPPED_ITEM_CLASS_OFFHAND)) +
                    "); the Flametongue off hand's mean over the plain mean was " + Hundredths(ftRatio) + " (want 1.47, within 1.44 to 1.50) and the main-hand imbue's " +
                    Hundredths(mainRatio) + " (want 1.05, within 1.03 to 1.07); the staging held: " + (staged ? "yes" : "no");
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// What one phase of the steps counted: the hits of Lava Lash that landed, the ones that did not crit and the sum of
            /// their amounts (the damage log with what was absorbed and resisted), and the hits of 0.
            struct Phase
            {
                uint32 landed = 0;
                uint32 clean = 0;
                uint32 zero = 0;
                int64 sum = 0;

                double Mean() const { return clean ? double(sum) / double(clean) : 0.0; }
            };

            Phase PhaseOf(St const& /*st*/, uint32 first, uint32 last) const
            {
                Phase phase;
                for (uint32 k = first; k <= last; ++k)
                {
                    std::vector<HitLog> const hits = HitLogsOf(k, kLavaLash);
                    for (size_t i = 0; i < hits.size(); ++i)
                    {
                        ++phase.landed;
                        int64 const total = int64(hits[i].damage) + int64(hits[i].absorbed) + int64(hits[i].resisted);
                        phase.zero += total == 0 ? 1 : 0;
                        if (!hits[i].crit)
                        {
                            ++phase.clean;
                            phase.sum += total;
                        }
                    }
                }
                return phase;
            }

            /// `ratio` in hundredths, as text ("1.40"); "none" for 0.
            static std::string Hundredths(double ratio)
            {
                if (ratio <= 0)
                {
                    return "none";
                }
                int64 const hundredths = int64(ratio * 100.0 + 0.5);
                return std::to_string(hundredths / 100) + "." + (hundredths % 100 < 10 ? "0" : "") + std::to_string(hundredths % 100);
            }

            static constexpr uint32 kFlametongueWeapon = 8024;
            static constexpr uint32 kFlametonguePassive = 10400;       ///< the imbue's equip spell: the proc holder
            static constexpr int64 kFlametongueEnchantment = 5;
            static constexpr int32 kAttackPower = 2000;
            static constexpr uint32 kStepMs = 2400;
            static constexpr uint32 kStageStep = 0;
            static constexpr uint32 kPlainFirst = 1;                   ///< five plain Lava Lashes
            static constexpr uint32 kImbueOffStep = 6;
            static constexpr uint32 kFlametongueFirst = 7;             ///< five Lava Lashes of a Flametongue off hand
            static constexpr uint32 kSwapStep = 12;
            static constexpr uint32 kMainFirst = 13;                   ///< five Lava Lashes of a Flametongue main hand
            static constexpr uint32 kShieldStep = 18;
            static constexpr uint32 kSteps = 19;
        };

        /// The fingerprints the two bonus scenarios add: Flame Shock (8050), Improved Lava Lash rank 2 (77701), Searing Flames
        /// rank 3 (77657) and its DoT (77661), Precision (13843), Hit Me (100446), Unleash Elements (73680) with Unleash Flame
        /// (73683), Frostbrand Weapon (8033) with its attack (8034), the Mastery passive (86478) and Frozen Power rank 2 (63374), as prints.py writes them
        /// from the client data. 60103, 8024, 10400 and 10444 are LavaLashPrints'.
        std::vector<SpellPrint> const& BonusPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 8050: 49 fields, fnv 82ea7a2a
                { 8050, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 21 }, { "eff0.EffectBonusCoefficient", 1046160081 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1061997773 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 3 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectBasePoints", 7 }, { "eff1.EffectBonusCoefficient", 1036831949 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 77701: 49 fields, fnv 3e42b255
                { 77701, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags2", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 77657: 26 fields, fnv c34c7034
                { 77657, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 77661: 26 fields, fnv 1b8a170a
                { 77661, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBonusCoefficient", 1023987312 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 13843: 49 fields, fnv c66a1548
                { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 100446: 72 fields, fnv d831e1e8
                { 100446, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 49 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 184 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 186 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 73680: 26 fields, fnv ece5df3e
                { 73680, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 73683: 72 fields, fnv 181fa482
                { 73683, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 457 }, { "eff0.EffectBonusCoefficient", 1054582243 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 85 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 1143492361322496 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 22 }, { "eff2.EffectSpellClassMask.Flags", 268435456 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 8033: 26 fields, fnv 8b4a4af2
                { 8033, { { "eff0.present", 1 }, { "eff0.Effect", 54 }, { "eff0.EffectBasePoints", 1800 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 8034: 72 fields, fnv 501b7afb
                { 8034, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 42 }, { "eff1.EffectBonusCoefficient", 1036831949 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1074161254 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 271 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMechanic", 11 }, { "eff2.EffectSpellClassMask.Flags", 71136444419 }, { "eff2.EffectSpellClassMask.Flags2", 4 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                // 86478: 26 fields, fnv d7de8265
                { 86478, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 318 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 63374: 49 fields, fnv 0a6026b2
                { 63374, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 23 }, { "eff0.EffectSpellClassMask.Flags", 16777216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 17179869184 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * What the two bonus scenarios (1707, 1708) share: the Enhancement stage with an off-hand Worn Mace and 2000 attack
         * power added (as 1701 adds it, so that the weapon's roll weighs about 1 percent of a hit), a Camel 3 yards ahead
         * with Hit Me (100446) and, each step, one act of his in ReadOwn: the cooldowns of his strikes taken off him, a
         * triggered Lava Lash, the Camel's health set to its maximum first; what the lash dealt is read in the step's
         * windows (the damage logs of the hits that landed). A phase's mean is that of its hits that landed and did not
         * crit, the damage log with what was absorbed and resisted.
         */
        class LavaLashBonusScenario : public EnhancementProofScenario
        {
        public:
            LavaLashBonusScenario(char const* name, int order, char const* ownCategory) : EnhancementProofScenario(name, order, ownCategory) {}

        protected:
            float TargetDistance() const override { return 3.0f; }
            uint32 TargetAura() const override { return kHitMe; }

            /// 2000 attack power as an item's stat adds it (Scenario::StagePlayer's calls), as 1701 adds it.
            void AfterStage(Player& p) override
            {
                EnhancementProofScenario::AfterStage(p);
                p.HandleStatModifier(UNIT_MOD_ATTACK_POWER, TOTAL_VALUE, float(kBonusAttackPower), true);
                p.HandleStatModifier(UNIT_MOD_ATTACK_POWER_RANGED, TOTAL_VALUE, float(kBonusAttackPower), true);
                m_rec.Note("his attack power " + std::to_string(int64(p.GetTotalAttackPowerValue(BASE_ATTACK))) + " with " + std::to_string(kBonusAttackPower) + " added");
            }

            /// What one phase of the steps counted: the hits of Lava Lash that landed, the ones that did not crit, the sum of
            /// the latter's amounts and the hits of 0.
            struct Phase
            {
                uint32 landed = 0;
                uint32 clean = 0;
                uint32 zero = 0;
                int64 sum = 0;

                double Mean() const { return clean ? double(sum) / double(clean) : 0.0; }
            };

            /// The hits of steps `first` to `last` (0-based, inclusive) that `pick` accepts (by step), or every one.
            Phase PhaseOf(uint32 first, uint32 last, std::function<bool(uint32)> pick = std::function<bool(uint32)>()) const
            {
                Phase phase;
                for (uint32 k = first; k <= last; ++k)
                {
                    if (pick && !pick(k))
                    {
                        continue;
                    }
                    std::vector<HitLog> const hits = HitLogsOf(k, kLavaLash);
                    for (size_t i = 0; i < hits.size(); ++i)
                    {
                        ++phase.landed;
                        int64 const total = int64(hits[i].damage) + int64(hits[i].absorbed) + int64(hits[i].resisted);
                        phase.zero += total == 0 ? 1 : 0;
                        if (!hits[i].crit)
                        {
                            ++phase.clean;
                            phase.sum += total;
                        }
                    }
                }
                return phase;
            }

            /// `value` with `decimals` decimals, as text ("1.386"); "none" for 0 or less.
            static std::string Fixed(double value, int decimals)
            {
                if (value <= 0)
                {
                    return "none";
                }
                char buf[32];
                snprintf(buf, sizeof(buf), "%.*f", decimals, value);
                return buf;
            }

            /// The relative half-spread of an off-hand hit, from the damage fields he holds (their minimum and maximum, whole
            /// numbers kept by a read): (maximum - minimum) / (maximum + minimum); 0 for none.
            static double Spread(int64 minimum, int64 maximum)
            {
                return minimum > 0 && maximum >= minimum ? double(maximum - minimum) / double(maximum + minimum) : 0.0;
            }

            static constexpr uint32 kHitMe = 100446;
            static constexpr uint32 kFlameShock = 8050;
            static constexpr uint32 kSearingFlamesDot = 77661;
            static constexpr uint32 kSearingFlamesRankThree = 77657;
            static constexpr uint32 kImprovedLavaLashRankTwo = 77701;
            static constexpr uint32 kMasteryEnhancedElements = 77223;
            static constexpr uint32 kMasteryPassive = 86478;           ///< the shaman's Mastery passive, which the stage does not teach
            static constexpr uint32 kFlametongueWeaponSpell = 8024;
            static constexpr uint32 kFlametongueEquip = 10400;
            static constexpr int64 kFlametongueEnchantmentId = 5;
            static constexpr uint32 kFrostbrandWeaponSpell = 8033;
            static constexpr uint32 kFrostbrandAttack = 8034;
            static constexpr int64 kFrostbrandEnchantmentId = 2;
            static constexpr uint32 kFrozenPowerRankTwo = 63374;
            static constexpr uint32 kUnleashElementsSpell = 73680;
            static constexpr uint32 kUnleashFlame = 73683;
            static constexpr int32 kBonusAttackPower = 2000;
            static constexpr uint32 kStepMs = 2400;
        };

        /**
         * S1707 `shaman-improved-lava-lash`: the Enhancement stage, an off-hand Worn Mace (Mace 852), Searing Flames rank 3
         * (77657) and Improved Lava Lash rank 2 (77701, 20 percent a stack) put on him by call, a mastery rating of 0, and a
         * Camel 3 yards ahead with six more within 12 yards of it and one 20 yards from it, each with Hit Me: Camels 1-4 at
         * 3, 4, 4 and 5.8 yards, Camel 5 at 20, Camel 6 at 2 under Hammer of Justice (853, a stun damage does not break) and
         * Camel 7 at 2 under Sap (6770, a stun damage breaks), both put by call at each try. Each step is one act of his
         * (steps of 2.4 s):
         *  1. the staging;
         *  2-6. five plain Lava Lashes (the plain want of 1701's rule: no stacks);
         *  7-11. five Lava Lashes each after his own holder of Searing Flames (77661) is put on the first Camel by call at 5
         *        stacks (his guid as its caster, read back: 5 stacks; the totem's own path is 1706's), each read at its read
         *        for the holder gone;
         *  12-15. the spread, up to four tries, each a try only while no earlier one landed with the Flame Shock held: every
         *        Flame Shock (8050) and the DoT taken off the Camels, Hammer of Justice and Sap put afresh on Camels 6 and 7
         *        (read held, and read by the engine as unbroken and broken by damage), a fresh Flame Shock cast at the first
         *        Camel (which starts his shock cooldowns), Lava Lash with his Flame, Earth and Frost Shock cooldowns read
         *        before and after it, and at the read each Camel's holder of his 8050 (its whole duration and its DoT amount);
         *  16. Flametongue Weapon on the main hand, a fresh Flame Shock at the first Camel, Unleash Elements (73680: Unleash
         *      Flame 73683 on him, which the first cast of a Flame Shock after it would spend), Lava Lash read as in 12-15;
         *      the copies' amounts are read at the read.
         *
         * `improved`: `stacks=<the stacks read back>,lash=<plain|x2.0|x<ratio>>,consumed=<0|1>,spread=<n>/4,fifth=<0|1>,
         * far=<0|1>,sapped=<0|1>,shocks=<kept|moved>,unleashed=<the copies' amounts over the plain copies', in percent, by
         * Camel 1, 2, 3 and 6>`. The client's rule: Improved Lava Lash adds 20 percent of Lava Lash's damage for each stack
         * of his Searing Flames on the target, in one sum with Flametongue's 40 (100 + 20 x 5 = 200 percent: a ratio of 2.0
         * over the plain want, the mastery's 20 percent in both), the hit ends the stacks, and spreads his Flame Shock from
         * the target to the four nearest enemies within 12 yards that hold none of his and are under no control that damage
         * breaks (the user's ruling of 2026-12-04: a control damage does not break, Hammer of Justice's, takes the spread), a
         * fresh Flame Shock at his current power (the first's whole duration and amount) and no direct hit, which neither
         * waits on nor starts his shock cooldowns. `lash` is the mean of the stacked hits over the mean of the plain hits
         * (crits left out): `plain` within 1 of the same by 5 percent and twice the weapon's spread, `x2.0` within 2.0 by the
         * same. `consumed` is 1 when four stacked lashes at least landed and the read of every one that landed finds no holder
         * (a lash that missed runs no after-hit). `spread` counts the four nearest Camels the spread may take (1, 2, 3 and 6)
         * that hold his 8050 at the spread's read with the first's whole duration and amount (within 1) and no 8050 damage
         * log; `fifth` is 1 when Camel 4 (the fifth nearest it may take) holds one, `far` when Camel 5 does, `sapped` when
         * Camel 7 does. A spread that skipped every stun reads `spread=3/4,fifth=1`; one that skipped no control reads
         * `sapped=1`. `shocks` is `kept` when every try's lash left his three shock cooldowns as they were before it (end,
         * item and lag). `unleashed` is printed, not judged; `-` for a Camel with no copy. The master has none of it: BUG at
         * `stacks=5,lash=plain,consumed=0,spread=0/4,fifth=0,far=0,sapped=0,shocks=kept,unleashed=-/-/-/-`; OK at
         * `stacks=5,lash=x2.0,consumed=1,spread=4/4,fifth=0,far=0,sapped=0,shocks=kept`.
         */
        class ShamanImprovedLavaLash : public LavaLashBonusScenario
        {
        public:
            ShamanImprovedLavaLash() : LavaLashBonusScenario("shaman-improved-lava-lash", 1707, "improved") {}

        protected:
            /// Four near Camels (ahead of the first and across), one far, and two 2 yards from the first under a control by
            /// call (Camel 6 under Hammer of Justice, Camel 7 under Sap): offsets from the first Camel, ahead then across.
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { 3.0f, 0.0f }, { 0.0f, 4.0f }, { 0.0f, -4.0f }, { 5.0f, 3.0f }, { 20.0f, 0.0f }, { 2.0f, 0.0f }, { 0.0f, 2.0f } };
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kStepMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = EnhancementPrintsFor({});
                prints.insert(prints.end(), LavaLashPrints().begin(), LavaLashPrints().end());
                prints.insert(prints.end(), BonusPrints().begin(), BonusPrints().end());
                return prints;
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
                    if (k >= kStackFirst && k < kSpreadFirst)
                    {
                        reads["gone"] = camel->Auras().GetSpellAuraHolder(kSearingFlamesDot, p->GetObjectGuid()) ? 0 : 1;
                    }
                    if (k >= kSpreadFirst && Kept(st, k, "attempt") == 1)
                    {
                        ReadCopies(st, k, *p);
                    }
                    return;
                }
                reads["ran"] = 1;
                camel->SetHealth(camel->GetMaxHealth());
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                PutPrecision(*p);
                if (k == kStageStep)
                {
                    uint32 shield = 0;
                    Item* off = OffHandWeapon(*p, shield);
                    PutAura(p, kSearingFlamesRankThree, p);
                    PutAura(p, kImprovedLavaLashRankTwo, p);
                    reads["off"] = off ? 1 : 0;
                    reads["talents"] = Holds(p, kSearingFlamesRankThree) && Holds(p, kImprovedLavaLashRankTwo) ? 1 : 0;
                    reads["camels"] = st.targets.size() == 8 ? 1 : 0;
                    reads["offMin"] = int64(p->GetFloatValue(UNIT_FIELD_MINOFFHANDDAMAGE));
                    reads["offMax"] = int64(p->GetFloatValue(UNIT_FIELD_MAXOFFHANDDAMAGE));
                    m_rec.Note(std::string("his off hand: ") + (off ? "a weapon" : "none") + "; he holds " + U(kSearingFlamesRankThree) + " and " +
                               U(kImprovedLavaLashRankTwo) + ": " + (reads["talents"] ? "yes" : "no") + "; " + std::to_string(st.targets.size()) + " Camels; his off-hand damage " +
                               std::to_string(reads["offMin"]) + " to " + std::to_string(reads["offMax"]));
                    return;
                }
                if (k >= kStackFirst && k < kSpreadFirst)
                {
                    camel->Auras().RemoveAurasDueToSpell(kSearingFlamesDot);
                    PutAura(camel, kSearingFlamesDot, p);
                    if (SpellAuraHolder* holder = camel->Auras().GetSpellAuraHolder(kSearingFlamesDot, p->GetObjectGuid()))
                    {
                        holder->ModStackAmount(4);
                    }
                    SpellAuraHolder* put = camel->Auras().GetSpellAuraHolder(kSearingFlamesDot, p->GetObjectGuid());
                    reads["stacks"] = put ? int64(put->GetStackAmount()) : 0;
                    m_rec.Note("his Searing Flames (" + U(kSearingFlamesDot) + ") put on the Camel by call: " + std::to_string(reads["stacks"]) + " stacks");
                }
                if (k >= kSpreadFirst)
                {
                    bool const doneBefore = k > kSpreadFirst && (Kept(st, k - 1, "done") == 1 || (Kept(st, k - 1, "attempt") == 1 && TryHolds(st, k - 1)));
                    reads["done"] = doneBefore ? 1 : 0;
                    if (doneBefore && k != kUnleashStep)
                    {
                        reads["attempt"] = 0;
                        m_rec.Note("the spread landed in an earlier try: nothing cast");
                        return;
                    }
                    reads["attempt"] = 1;
                    for (uint32 i = 0; i < st.targets.size(); ++i)
                    {
                        if (Creature* other = Get(st.targets[i]))
                        {
                            other->Auras().RemoveAurasDueToSpell(kFlameShock);
                            other->Auras().RemoveAurasDueToSpell(kSearingFlamesDot);
                        }
                    }
                    reads["controls"] = PutControls(st, *p) ? 1 : 0;
                    if (k == kUnleashStep)
                    {
                        Item* main = p->GetWeaponForAttack(BASE_ATTACK, true, true);
                        reads["imbue"] = Imbue(*p, main, kFlametongueWeaponSpell) ? 1 : 0;
                        reads["ench"] = TemporaryEnchantOf(main);
                        m_rec.Note("Flametongue Weapon cast at the main-hand mace: enchantment " + std::to_string(reads["ench"]));
                    }
                    p->Casting().RemoveSpellCooldown(kFlameShock, true);
                    p->CastSpell(camel, kFlameShock, true);
                    SpellAuraHolder* shock = camel->Auras().GetSpellAuraHolder(kFlameShock, p->GetObjectGuid());
                    reads["origHolds"] = shock ? 1 : 0;
                    reads["origWhole"] = shock ? int64(shock->GetAuraMaxDuration()) : 0;
                    reads["origAmount"] = AmountOf(camel, kFlameShock, EFFECT_INDEX_1);
                    m_rec.Note(std::string("his Flame Shock cast at the first Camel: ") + (shock ? "held" : "not held") + ", whole duration " +
                               std::to_string(reads["origWhole"]) + " ms, DoT amount " + std::to_string(reads["origAmount"]));
                    if (k == kUnleashStep)
                    {
                        p->Casting().RemoveSpellCooldown(kUnleashElementsSpell, true);
                        p->CastSpell(camel, kUnleashElementsSpell, true);
                        reads["unleash"] = Holds(p, kUnleashFlame);
                        m_rec.Note(std::string("Unleash Elements cast: he ") + (reads["unleash"] ? "holds " : "does not hold ") + U(kUnleashFlame));
                    }
                }
                std::vector<SpellCooldown> const shocksBefore = ShockCooldowns(*p);
                ClearStrikeCooldowns(*p);
                p->CastSpell(camel, kLavaLash, true);
                m_rec.Note("he casts " + U(kLavaLash) + " at the Camel, triggered");
                if (k >= kSpreadFirst)
                {
                    reads["shocksKept"] = SameCooldowns(ShockCooldowns(*p), shocksBefore) ? 1 : 0;
                    m_rec.Note(std::string("his shock cooldowns after the lash: ") + (reads["shocksKept"] ? "as before it" : "changed"));
                }
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                bool controlsHeld = true;
                for (uint32 k = kSpreadFirst; k < kSteps; ++k)
                {
                    controlsHeld = controlsHeld && (Kept(st, k, "attempt") != 1 || Kept(st, k, "controls") == 1);
                }
                bool const staged = Kept(st, kStageStep, "off") == 1 && Kept(st, kStageStep, "talents") == 1 && Kept(st, kStageStep, "camels") == 1 && controlsHeld;
                double const spread = Spread(Kept(st, kStageStep, "offMin"), Kept(st, kStageStep, "offMax"));
                double const tolerance = 0.05 + 2.0 * spread;

                // The stacks read back and the holders the lashes ended.
                int64 stacks = 5;
                uint32 stackedLanded = 0;
                uint32 stackedGone = 0;
                for (uint32 k = kStackFirst; k < kSpreadFirst; ++k)
                {
                    stacks = std::min(stacks, Kept(st, k, "stacks"));
                    // an after-hit runs for a lash that landed only, so a missed lash leaves the stacks
                    if (!HitLogsOf(k, kLavaLash).empty())
                    {
                        ++stackedLanded;
                        stackedGone += Kept(st, k, "gone") == 1 ? 1 : 0;
                    }
                }
                bool const consumed = stackedLanded >= 4 && stackedGone == stackedLanded;

                Phase const plain = PhaseOf(kPlainFirst, kStackFirst - 1);
                Phase const stacked = PhaseOf(kStackFirst, kSpreadFirst - 1);
                double const ratio = plain.Mean() > 0 && plain.clean >= 2 && stacked.clean >= 2 ? stacked.Mean() / plain.Mean() : 0.0;
                bool const isPlain = ratio > 0 && std::fabs(ratio - 1.0) <= tolerance;
                bool const isDouble = ratio > 0 && std::fabs(ratio - 2.0) <= 2.0 * tolerance;
                std::string const lash = ratio <= 0 ? "none" : isPlain ? "plain" : isDouble ? "x2.0" : "x" + Fixed(ratio, 2);

                // The spread: the first try that landed with the Flame Shock held.
                int64 nearCopies = 0;
                int64 fifthCopy = 0;
                int64 farCopy = 0;
                int64 sappedCopy = 0;
                bool copiesOk = true;
                std::string firstCopies;
                uint32 spreadStep = 0;
                for (uint32 k = kSpreadFirst; k < kUnleashStep && spreadStep == 0; ++k)
                {
                    if (Kept(st, k, "attempt") == 1 && TryHolds(st, k))
                    {
                        spreadStep = k;
                    }
                }
                if (spreadStep)
                {
                    int64 const whole = Kept(st, spreadStep, "origWhole");
                    int64 const amount = Kept(st, spreadStep, "origAmount");
                    for (uint32 i : kNearCamels)
                    {
                        std::string const camel = "has" + U(i);
                        if (Kept(st, spreadStep, camel.c_str()) == 1)
                        {
                            ++nearCopies;
                            copiesOk = copiesOk && Kept(st, spreadStep, ("whole" + U(i)).c_str()) == whole &&
                                       std::llabs(Kept(st, spreadStep, ("amount" + U(i)).c_str()) - amount) <= 1 &&
                                       ShockHitsOn(st, spreadStep, i) == 0;
                        }
                    }
                    fifthCopy = Kept(st, spreadStep, ("has" + U(kFifthCamel)).c_str()) == 1 ? 1 : 0;
                    farCopy = Kept(st, spreadStep, ("has" + U(kFarCamel)).c_str()) == 1 ? 1 : 0;
                    sappedCopy = Kept(st, spreadStep, ("has" + U(kSapCamel)).c_str()) == 1 ? 1 : 0;
                }

                // The Unleash try: the copies' amounts over the plain copies', printed.
                std::string unleashed = "none";
                if (spreadStep && Kept(st, kUnleashStep, "attempt") == 1 && TryHolds(st, kUnleashStep))
                {
                    unleashed.clear();
                    int64 const plainAmount = Kept(st, spreadStep, "origAmount");
                    for (uint32 i : kNearCamels)
                    {
                        int64 const amount = Kept(st, kUnleashStep, ("amount" + U(i)).c_str());
                        unleashed += (i != kNearCamels[0] ? "/" : "") + (Kept(st, kUnleashStep, ("has" + U(i)).c_str()) == 1 && plainAmount > 0 ? std::to_string(amount * 100 / plainAmount) : std::string("-"));
                    }
                }
                // His shock cooldowns: each try that cast a lash left them as they were before it.
                bool shocksKept = true;
                for (uint32 k = kSpreadFirst; k < kSteps; ++k)
                {
                    shocksKept = shocksKept && (Kept(st, k, "attempt") != 1 || Kept(st, k, "shocksKept") == 1);
                }
                bool const spreadOk = nearCopies == 4 && copiesOk;
                bool const ok = staged && stacks == 5 && isDouble && consumed && spreadOk && fifthCopy == 0 && farCopy == 0 && sappedCopy == 0 && shocksKept;
                std::string const value = "stacks=" + std::to_string(stacks) + ",lash=" + lash + ",consumed=" + (consumed ? "1" : "0") + ",spread=" + std::to_string(nearCopies) +
                                          "/4,fifth=" + std::to_string(fifthCopy) + ",far=" + std::to_string(farCopy) + ",sapped=" + std::to_string(sappedCopy) + ",shocks=" + (shocksKept ? "kept" : "moved") + ",unleashed=" + unleashed;
                std::string const detail =
                    "Improved Lava Lash (" + U(kImprovedLavaLashRankTwo) + ") adds its effect 1's 20 percent for each stack of his Searing Flames (" + U(kSearingFlamesDot) +
                    ") on the target to Lava Lash in one sum (100 + 20 x 5 = 200 percent), the hit ends the stacks and spreads his Flame Shock (" + U(kFlameShock) +
                    ") to the four nearest enemies within 12 yards that hold none of his, as a fresh Flame Shock with no direct hit; the stacked mean over the plain mean was " +
                    Fixed(ratio, 2) + " (want 2.0 within " + Fixed(2.0 * 2.0 * tolerance, 2) + ", the weapon's spread " + Fixed(spread * 100.0, 1) + " percent), the spread landed in step " +
                    (spreadStep ? U(spreadStep + 1) : std::string("none")) + ", the copies matched the first's duration, amount and no direct hit: " + (copiesOk ? "yes" : "no") +
                    "; stacked lashes landed " + U(stackedLanded) + " of " + U(kSpreadFirst - kStackFirst) + ", their stacks gone " + U(stackedGone) + "; the staging held: " + (staged ? "yes" : "no");
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// Whether try `k` of the spread (or the Unleash try) landed a Lava Lash with his Flame Shock held on the first
            /// Camel.
            bool TryHolds(St const& st, uint32 k) const
            {
                return Kept(st, k, "origHolds") == 1 && !HitLogsOf(k, kLavaLash).empty();
            }

            /// The Camels' holders of his Flame Shock at the read of try `k`: for each Camel 1 to 5, whether he holds one and its
            /// whole duration and its DoT amount.
            void ReadCopies(St& st, uint32 k, Player& p)
            {
                std::map<std::string, int64>& reads = st.seen[k].reads;
                for (uint32 i = 1; i <= kSapCamel; ++i)
                {
                    Creature* other = i < st.targets.size() ? Get(st.targets[i]) : NULL;
                    SpellAuraHolder* shock = other ? other->Auras().GetSpellAuraHolder(kFlameShock, p.GetObjectGuid()) : NULL;
                    reads["has" + U(i)] = shock ? 1 : 0;
                    reads["whole" + U(i)] = shock ? int64(shock->GetAuraMaxDuration()) : 0;
                    reads["amount" + U(i)] = shock ? AmountOf(other, kFlameShock, EFFECT_INDEX_1) : 0;
                }
                m_rec.Note("his Flame Shock on the other Camels: " + U(uint32(reads["has1"])) + U(uint32(reads["has2"])) + U(uint32(reads["has3"])) + U(uint32(reads["has4"])) +
                           " near, " + U(uint32(reads["has5"])) + " far, " + U(uint32(reads["has6"])) + " under Hammer of Justice, " + U(uint32(reads["has7"])) + " under Sap");
            }

            /// Hammer of Justice (853: a stun that damage does not break) on Camel 6 and Sap (6770: a stun whose aura interrupt
            /// flags hold AURA_INTERRUPT_FLAG_DAMAGE) on Camel 7, each put afresh by call with him as the caster; true when both
            /// are held and the engine reads 853 as unbroken by damage and 6770 as broken (Spells::BreaksOnDamage).
            bool PutControls(St const& st, Player& p)
            {
                Creature* hammered = kHammerCamel < st.targets.size() ? Get(st.targets[kHammerCamel]) : NULL;
                Creature* sapped = kSapCamel < st.targets.size() ? Get(st.targets[kSapCamel]) : NULL;
                SpellEntry const* hammer = sSpellStore.LookupEntry(kHammerOfJustice);
                SpellEntry const* sap = sSpellStore.LookupEntry(kSap);
                if (!hammered || !sapped || !hammer || !sap)
                {
                    m_rec.Note("the controlled Camels or their spells are missing");
                    return false;
                }
                hammered->Auras().RemoveAurasDueToSpell(kHammerOfJustice);
                sapped->Auras().RemoveAurasDueToSpell(kSap);
                PutAura(hammered, kHammerOfJustice, &p);
                PutAura(sapped, kSap, &p);
                bool const held = Holds(hammered, kHammerOfJustice) && Holds(sapped, kSap);
                bool const hammerBreaks = Spells::BreaksOnDamage(*hammer);
                bool const sapBreaks = Spells::BreaksOnDamage(*sap);
                m_rec.Note("Hammer of Justice (" + U(kHammerOfJustice) + ") on Camel 6 and Sap (" + U(kSap) + ") on Camel 7 put by call: " + (held ? "held" : "not held") +
                           "; damage breaks them: " + (hammerBreaks ? "yes" : "no") + " and " + (sapBreaks ? "yes" : "no"));
                return held && !hammerBreaks && sapBreaks;
            }

            /// His cooldown entries of the three shocks, one category (Flame, Earth and Frost Shock): each one's entry, an end of 0
            /// for none. Compared before and after a lash, never printed.
            static std::vector<SpellCooldown> ShockCooldowns(Player& p)
            {
                uint32 const shocks[] = { kFlameShock, kEarthShock, kFrostShock };
                SpellCooldowns const& held = p.Casting().GetSpellCooldownMgr().GetSpellCooldownMap();
                std::vector<SpellCooldown> entries;
                for (uint32 spellId : shocks)
                {
                    SpellCooldowns::const_iterator const entry = held.find(spellId);
                    SpellCooldown none;
                    none.end = 0;
                    none.itemid = 0;
                    none.lagMs = 0;
                    entries.push_back(entry == held.end() ? none : entry->second);
                }
                return entries;
            }

            /// Whether two reads of ShockCooldowns hold the same entries: end, item and lag.
            static bool SameCooldowns(std::vector<SpellCooldown> const& a, std::vector<SpellCooldown> const& b)
            {
                if (a.size() != b.size())
                {
                    return false;
                }
                for (size_t i = 0; i < a.size(); ++i)
                {
                    if (a[i].end != b[i].end || a[i].itemid != b[i].itemid || a[i].lagMs != b[i].lagMs)
                    {
                        return false;
                    }
                }
                return true;
            }

            /// How many damage logs of Flame Shock landed on the near Camel `i` in step k's windows (a copy's direct hit).
            uint32 ShockHitsOn(St const& st, uint32 k, uint32 i) const
            {
                uint32 hits = 0;
                std::vector<std::string> const windows = StepWindows(k);
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t n = 0; n < packets.size(); ++n)
                {
                    Trace::SpellDamageLog log;
                    if (packets[n].opcode == SMSG_SPELLNONMELEEDAMAGELOG && !packets[n].payload.empty() &&
                        std::find(windows.begin(), windows.end(), packets[n].window) != windows.end() &&
                        Trace::ReadSpellDamageLog(&packets[n].payload[0], packets[n].payload.size(), log) && log.spell == kFlameShock &&
                        i < st.targets.size() && log.target == st.targets[i].GetRawValue())
                    {
                        ++hits;
                    }
                }
                return hits;
            }

            static constexpr uint32 kStageStep = 0;
            static constexpr uint32 kPlainFirst = 1;                   ///< five plain Lava Lashes
            static constexpr uint32 kStackFirst = 6;                   ///< five Lava Lashes at five stacks
            static constexpr uint32 kSpreadFirst = 11;                 ///< up to four tries of the spread
            static constexpr uint32 kUnleashStep = 15;
            static constexpr uint32 kSteps = 16;
            static constexpr uint32 kEarthShock = 8042;
            static constexpr uint32 kFrostShock = 8056;
            static constexpr uint32 kHammerOfJustice = 853;
            static constexpr uint32 kSap = 6770;
            static constexpr uint32 kFifthCamel = 4;                   ///< 5.8 yards: the fifth nearest the spread may take
            static constexpr uint32 kFarCamel = 5;                     ///< 20 yards
            static constexpr uint32 kHammerCamel = 6;                  ///< 2 yards, under Hammer of Justice
            static constexpr uint32 kSapCamel = 7;                     ///< 2 yards, under Sap
            static constexpr uint32 kNearCamels[4] = { 1, 2, 3, kHammerCamel };  ///< the four the spread takes
        };

        /**
         * S1708 `shaman-lava-lash-bonuses`: the Enhancement stage, an off-hand Worn Mace (Mace 852), 2000 attack power added, a
         * mastery rating of 0 (his mastery 77223 at 20 percent: 8 points at 2.5 a point) and a Camel 3 yards ahead with Hit Me.
         * Each lash step is one act of his (steps of 2.4 s):
         *  1. the staging: the Mastery passive (86478) learned (the stage teaches none, so his mastery is 0 until then), his
         *     mastery 77223 read at 20 percent and taken off him by call;
         *  2-6. five Lava Lashes with the mastery read absent before each (the plain want: the weapon's damage and his attack
         *       power through the off hand's penalty, times 2.6, which the mastery has not touched);
         *  7. the mastery put back (77223) and his mastery reckoned again (Player::UpdateMasteryAuras), its effect 0 amount read
         *     from him;
         *  8-12. five Lava Lashes;
         *  13. Flametongue Weapon (8024) cast at the main-hand mace (10400's effect 1: 5 percent);
         *  14-18. five Lava Lashes;
         *  19. Frozen Power rank 2 (63374: +10 percent to Frostbrand's debuff 8034 effect 2) put on him by call, Frostbrand Weapon
         *      (8033) cast at the off-hand mace, and off-hand swings until the Camel holds his 8034 (read, at most 60);
         *  20-24. five Lava Lashes, each after off-hand swings until the Camel holds his 8034 (at most 60), so that the lash
         *         meets the debuff; a lash with no debuff held is left out of the judged phase.
         *
         * `bonuses`: `mastery=x<ratio>,ft=x<ratio>,frozen=x<ratio>`: each phase's mean over the plain mean (crits left out,
         * two clean hits at least). The client's rule: the mastery's 20 percent (77223's effect 0, an aura of all Fire, Frost
         * and Nature damage), Flametongue Weapon's 5 percent and Frozen Power's 10 percent (8034's effect 2, 5 / 10 percent
         * of its caster's Shock, bolt, Stormstrike and Lava Lash damage) each raise Lava Lash: 1.20, 1.20 x 1.05 = 1.26 and
         * 1.20 x 1.05 x 1.10 = 1.386, each judged within the weapon's roll range (the mean of five clean hits is within the
         * weapon's relative half-spread of its expectation: a ratio within twice it, at least 2 percent, of its want) and so
         * apart from the previous phase's want and from 1.00. The ratios print as `x1.00` when within the tolerance of 1,
         * as the want (`x1.20`, `x1.26`, `x1.386`) when within it of that, else as the measured ratio. The master skips the
         * mastery and the 5 percent for a weapon spell and has no taken-side read for Frostbrand's debuff: BUG at
         * `mastery=x1.00,ft=x1.00,frozen=x1.00`; OK at `mastery=x1.20,ft=x1.26,frozen=x1.386`.
         */
        class ShamanLavaLashBonuses : public LavaLashBonusScenario
        {
        public:
            ShamanLavaLashBonuses() : LavaLashBonusScenario("shaman-lava-lash-bonuses", 1708, "bonuses") {}

        protected:
            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kStepMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = EnhancementPrintsFor({});
                prints.insert(prints.end(), LavaLashPrints().begin(), LavaLashPrints().end());
                prints.insert(prints.end(), BonusPrints().begin(), BonusPrints().end());
                return prints;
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
                camel->SetHealth(camel->GetMaxHealth());
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                if (k == kStageStep)
                {
                    uint32 shield = 0;
                    Item* off = OffHandWeapon(*p, shield);
                    reads["off"] = off ? 1 : 0;
                    // The stage teaches no Mastery passive (86478), so his mastery is 0 until he learns it: 8 points, 2.5 a point.
                    p->learnSpell(kMasteryPassive, false);
                    p->UpdateMasteryAuras();
                    reads["had"] = Holds(p, kMasteryEnhancedElements);
                    reads["stagedAmount"] = AmountOf(p, kMasteryEnhancedElements, EFFECT_INDEX_0);
                    p->Auras().RemoveAurasDueToSpell(kMasteryEnhancedElements);
                    reads["gone"] = Holds(p, kMasteryEnhancedElements) ? 0 : 1;
                    reads["offMin"] = int64(p->GetFloatValue(UNIT_FIELD_MINOFFHANDDAMAGE));
                    reads["offMax"] = int64(p->GetFloatValue(UNIT_FIELD_MAXOFFHANDDAMAGE));
                    m_rec.Note(std::string("his off hand: ") + (off ? "a weapon" : "none") + "; his mastery " + U(kMasteryEnhancedElements) + ": " + (reads["had"] ? "held" : "not held") +
                               ", effect 0 amount " + std::to_string(reads["stagedAmount"]) + ", taken off: " + (reads["gone"] ? "yes" : "no") + "; his off-hand damage " + std::to_string(reads["offMin"]) + " to " + std::to_string(reads["offMax"]));
                    return;
                }
                if (k == kMasteryStep)
                {
                    PutAura(p, kMasteryEnhancedElements, p);
                    p->UpdateMasteryAuras();
                    reads["held"] = Holds(p, kMasteryEnhancedElements);
                    reads["amount"] = AmountOf(p, kMasteryEnhancedElements, EFFECT_INDEX_0);
                    m_rec.Note(std::string("his mastery ") + U(kMasteryEnhancedElements) + (reads["held"] ? " put back" : " not put back") + ", effect 0 amount " + std::to_string(reads["amount"]));
                    return;
                }
                if (k == kImbueStep)
                {
                    Item* main = p->GetWeaponForAttack(BASE_ATTACK, true, true);
                    reads["cast"] = Imbue(*p, main, kFlametongueWeaponSpell) ? 1 : 0;
                    reads["ench"] = TemporaryEnchantOf(main);
                    reads["holds"] = Holds(p, kFlametongueEquip);
                    m_rec.Note("Flametongue Weapon cast at the main-hand mace: enchantment " + std::to_string(reads["ench"]) + ", he " +
                               (reads["holds"] ? "holds " : "does not hold ") + U(kFlametongueEquip));
                    return;
                }
                if (k == kFrostStep)
                {
                    PutAura(p, kFrozenPowerRankTwo, p);
                    reads["frozenPower"] = Holds(p, kFrozenPowerRankTwo);
                    Item* off = p->GetWeaponForAttack(OFF_ATTACK, true, true);
                    reads["cast"] = Imbue(*p, off, kFrostbrandWeaponSpell) ? 1 : 0;
                    reads["ench"] = TemporaryEnchantOf(off);
                    camel->Auras().RemoveAurasDueToSpell(kFrostbrandAttack);
                    uint32 const swings = SwingUntilHeld(*p, *camel);
                    reads["swings"] = int64(swings);
                    reads["held"] = camel->Auras().GetSpellAuraHolder(kFrostbrandAttack, p->GetObjectGuid()) ? 1 : 0;
                    reads["amount"] = reads["held"] ? AmountOf(camel, kFrostbrandAttack, EFFECT_INDEX_2) : 0;
                    camel->SetHealth(camel->GetMaxHealth());
                    m_rec.Note("Frozen Power (" + U(kFrozenPowerRankTwo) + ") put on him: " + (reads["frozenPower"] ? "held" : "not held") + "; Frostbrand Weapon cast at the off-hand mace: enchantment " +
                               std::to_string(reads["ench"]) + "; " + std::to_string(reads["swings"]) + " off-hand swings, the Camel " + (reads["held"] ? "holds " : "does not hold ") +
                               U(kFrostbrandAttack) + ", its effect 2 amount " + std::to_string(reads["amount"]));
                    return;
                }
                if (k > kFrostStep)
                {
                    uint32 const swings = SwingUntilHeld(*p, *camel);
                    reads["swings"] = int64(swings);
                    reads["held"] = camel->Auras().GetSpellAuraHolder(kFrostbrandAttack, p->GetObjectGuid()) ? 1 : 0;
                    reads["amount"] = reads["held"] ? AmountOf(camel, kFrostbrandAttack, EFFECT_INDEX_2) : 0;
                    camel->SetHealth(camel->GetMaxHealth());
                    m_rec.Note(std::to_string(reads["swings"]) + " off-hand swings, the Camel " + (reads["held"] ? "holds " : "does not hold ") + U(kFrostbrandAttack) +
                               ", its effect 2 amount " + std::to_string(reads["amount"]));
                }
                else if (k < kMasteryStep)
                {
                    reads["mastery"] = Holds(p, kMasteryEnhancedElements);
                    if (reads["mastery"])
                    {
                        m_rec.Note("the engine put his mastery back: taken off again");
                        p->Auras().RemoveAurasDueToSpell(kMasteryEnhancedElements);
                    }
                }
                ClearStrikeCooldowns(*p);
                p->CastSpell(camel, kLavaLash, true);
                m_rec.Note("he casts " + U(kLavaLash) + " at the Camel, triggered");
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                bool plainMasteryAbsent = true;
                for (uint32 k = kPlainFirst; k < kMasteryStep; ++k)
                {
                    plainMasteryAbsent = plainMasteryAbsent && Kept(st, k, "mastery") == 0;
                }
                int64 const mastery = Kept(st, kMasteryStep, "amount");
                bool const staged = Kept(st, kStageStep, "off") == 1 && Kept(st, kStageStep, "had") == 1 && Kept(st, kStageStep, "stagedAmount") == 20 &&
                                    Kept(st, kStageStep, "gone") == 1 && plainMasteryAbsent && Kept(st, kMasteryStep, "held") == 1 &&
                                    mastery == 20 && Kept(st, kImbueStep, "cast") == 1 && Kept(st, kImbueStep, "ench") == kFlametongueEnchantmentId &&
                                    Kept(st, kImbueStep, "holds") == 1 && Kept(st, kFrostStep, "frozenPower") == 1 && Kept(st, kFrostStep, "cast") == 1 &&
                                    Kept(st, kFrostStep, "ench") == kFrostbrandEnchantmentId;
                double const spread = Spread(Kept(st, kStageStep, "offMin"), Kept(st, kStageStep, "offMax"));
                double const tolerance = std::max(0.02, 2.0 * spread);

                Phase const plain = PhaseOf(kPlainFirst, kMasteryStep - 1);
                Phase const masteryPhase = PhaseOf(kMasteryStep + 1, kImbueStep - 1);
                Phase const ftPhase = PhaseOf(kImbueStep + 1, kFrostStep - 1);
                Phase const frozenPhase = PhaseOf(kFrostStep + 1, kSteps - 1, [&st](uint32 k) { return Kept(st, k, "held") == 1; });
                double const base = plain.clean >= 2 ? plain.Mean() : 0.0;
                double const wantMastery = 1.0 + double(mastery) / 100.0;
                double const wantFt = wantMastery * 1.05;
                double const wantFrozen = wantFt * 1.10;
                double const r1 = base > 0 && masteryPhase.clean >= 2 ? masteryPhase.Mean() / base : 0.0;
                double const r2 = base > 0 && ftPhase.clean >= 2 ? ftPhase.Mean() / base : 0.0;
                double const r3 = base > 0 && frozenPhase.clean >= 2 ? frozenPhase.Mean() / base : 0.0;
                bool const ok1 = r1 > 0 && std::fabs(r1 - wantMastery) <= tolerance * wantMastery;
                bool const ok2 = r2 > 0 && std::fabs(r2 - wantFt) <= tolerance * wantFt;
                bool const ok3 = r3 > 0 && std::fabs(r3 - wantFrozen) <= tolerance * wantFrozen;
                std::string const value = "mastery=" + Name(r1, wantMastery, 2, tolerance) + ",ft=" + Name(r2, wantFt, 2, tolerance) + ",frozen=" + Name(r3, wantFrozen, 3, tolerance);
                bool const ok = staged && ok1 && ok2 && ok3;
                std::string const detail =
                    "the mastery (" + U(kMasteryEnhancedElements) + ", effect 0 read " + std::to_string(mastery) + " percent), Flametongue Weapon's 5 percent and Frozen Power's 10 percent "
                    "(" + U(kFrozenPowerRankTwo) + " on Frostbrand's debuff " + U(kFrostbrandAttack) + ") each raise Lava Lash; the means over the plain mean were " + Fixed(r1, 3) + " (want " +
                    Fixed(wantMastery, 3) + "), " + Fixed(r2, 3) + " (want " + Fixed(wantFt, 3) + ") and " + Fixed(r3, 3) + " (want " + Fixed(wantFrozen, 3) + "), within " +
                    Fixed(tolerance * 100.0, 1) + " percent (the weapon's spread " + Fixed(spread * 100.0, 1) + " percent); clean hits " + U(plain.clean) + "/" + U(masteryPhase.clean) + "/" +
                    U(ftPhase.clean) + "/" + U(frozenPhase.clean) + " of " + U(plain.landed) + "/" + U(masteryPhase.landed) + "/" + U(ftPhase.landed) + "/" + U(frozenPhase.landed) +
                    "; the staging held: " + (staged ? "yes" : "no");
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// A ratio as the line prints it: `x1.00` within `tolerance` of 1, `x<want>` within it of `want`, else the measured
            /// ratio; `none` for no ratio.
            static std::string Name(double ratio, double want, int decimals, double tolerance)
            {
                if (ratio <= 0)
                {
                    return "none";
                }
                if (std::fabs(ratio - 1.0) <= tolerance)
                {
                    return "x1.00";
                }
                if (std::fabs(ratio - want) <= tolerance * want)
                {
                    return "x" + Fixed(want, decimals);
                }
                return "x" + Fixed(ratio, 3);
            }

            /// Off-hand swings at the Camel, one at a time, until it holds his Frostbrand debuff (at most 60): the swings made.
            static uint32 SwingUntilHeld(Player& p, Creature& camel)
            {
                uint32 swings = 0;
                while (swings < kMostSwings && !camel.Auras().GetSpellAuraHolder(kFrostbrandAttack, p.GetObjectGuid()))
                {
                    p.Combat().AttackerStateUpdate(&camel, OFF_ATTACK);
                    ++swings;
                }
                return swings;
            }

            static constexpr uint32 kMostSwings = 60;
            static constexpr uint32 kStageStep = 0;
            static constexpr uint32 kPlainFirst = 1;                   ///< five plain Lava Lashes
            static constexpr uint32 kMasteryStep = 6;
            static constexpr uint32 kImbueStep = 12;
            static constexpr uint32 kFrostStep = 18;
            static constexpr uint32 kSteps = 24;
        };
    }

    void RegisterShamanLavaLashScenarios(Runner& r)
    {
        r.Register(new ShamanLavaLash());
        r.Register(new ShamanImprovedLavaLash());
        r.Register(new ShamanLavaLashBonuses());
    }
}
