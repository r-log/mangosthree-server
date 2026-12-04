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

#include "scenarios/shaman/ShamanScenarioHelpers.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanLavaLash.cpp
 * @brief Lava Lash (1701): the cast that needs an off-hand weapon and the 40 percent of a Flametongue off hand.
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
         * more (effect 1) when that weapon holds Flametongue; a Flametongue main hand adds nothing. So `plain` is OK when a
         * hit landed and no crit-free hit is 0, `ft` when the mean of the Flametongue off hand's hits over the plain mean
         * lies in 1.30 to 1.50 (1.40), `mainHand` when the mean of the main-hand imbue's phase over the plain mean lies in
         * 0.85 to 1.15 (1.00), and `noOffHand` is `refused(32)` (SPELL_FAILED_EQUIPPED_ITEM_CLASS_OFFHAND) when he holds no
         * off-hand weapon. The ratios are read on both trees (the master's arm gives the 40 percent, the head's row too);
         * the refusal is the BUG and OK key. The master casts it with a shield: BUG at `noOffHand=cast`. OK at
         * `plain=ok/<n>,ft=ok/<n>,mainHand=ok,noOffHand=refused(32)`.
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
                bool const ftOk = ftRatio >= 1.30 && ftRatio <= 1.50;
                bool const mainOk = mainRatio >= 0.85 && mainRatio <= 1.15;
                CastPath const path = CastPathOf(kShieldStep);
                std::string const cast = path.failed == kLavaLash ? "refused(" + std::to_string(path.result) + ")" : path.go == kLavaLash ? std::string("cast")
                                                                                                                                        : std::string("none");
                std::string const value = "plain=" + std::string(plainOk ? "ok" : "bad") + "/" + U(plain.landed) + ",ft=" + (ftOk ? "ok" : "bad") + "/" +
                                          U(flametongue.landed) + ",mainHand=" + (mainOk ? "ok" : "bad") + ",noOffHand=" + cast;
                bool const refused = path.failed == kLavaLash && path.result == int32(SPELL_FAILED_EQUIPPED_ITEM_CLASS_OFFHAND);
                bool const ok = staged && plainOk && ftOk && mainOk && refused;
                std::string const detail =
                    "Lava Lash (60103) strikes with the off-hand weapon for 260 percent of its damage and 40 percent more when that weapon holds Flametongue "
                    "(a main-hand Flametongue adds nothing), and is refused without an off-hand weapon (result " + U(uint32(SPELL_FAILED_EQUIPPED_ITEM_CLASS_OFFHAND)) +
                    "); the Flametongue off hand's mean over the plain mean was " + Hundredths(ftRatio) + " (want 1.40, within 1.30 to 1.50) and the main-hand imbue's " +
                    Hundredths(mainRatio) + " (want 1.00, within 0.85 to 1.15); the staging held: " + (staged ? "yes" : "no");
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
    }

    void RegisterShamanLavaLashScenarios(Runner& r)
    {
        r.Register(new ShamanLavaLash());
    }
}
