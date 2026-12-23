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
#include "entities/player/inventory/InventoryMgr.h"

#include <cmath>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanUnleashElements.cpp
 * @brief Unleash Elements (1650): the unleash spell of each weapon imbue, one for each distinct imbue of the two hands.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Unleash Elements (73680) and the five unleash spells (Wind 73681, Frost 73682, Flame 73683,
        /// Earth 73684, Life 73685), of the five imbues (Windfury Weapon 8232 with its equip spell 33757 and its two attacks
        /// 25504 and 33750, Flametongue Weapon 8024 with 10400 and 10444, Rockbiter Weapon 8017 with 36494, Earthliving
        /// Weapon 51730 with 52007 and 51945, Frostbrand Weapon 8033 with its attack 8034) and of Dual Wield (86629), as
        /// prints.py writes them from the client data.
        std::vector<SpellPrint> const& UnleashPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 73680: 26 fields, fnv ece5df3e
                { 73680, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 73681: 72 fields, fnv 692dddba
                { 73681, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 319 }, { "eff1.EffectBasePoints", 40 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 175 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                // 73682: 49 fields, fnv 3fe6201c
                { 73682, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 462 }, { "eff0.EffectBonusCoefficient", 1053139403 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 75 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 33 }, { "eff1.EffectBasePoints", -50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 11 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 73683: 72 fields, fnv 181fa482
                { 73683, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 457 }, { "eff0.EffectBonusCoefficient", 1054582243 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 85 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 1143492361322496 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 22 }, { "eff2.EffectSpellClassMask.Flags", 268435456 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 73684: 49 fields, fnv 9244741b
                { 73684, { { "eff0.present", 1 }, { "eff0.Effect", 63 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 11 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 73685: 72 fields, fnv bd8e64e0
                { 73685, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 479 }, { "eff0.EffectBonusCoefficient", 1045287666 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 41 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 448 }, { "eff1.EffectSpellClassMask.Flags2", 65552 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 22 }, { "eff2.EffectSpellClassMask.Flags2", 16 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 8232: 49 fields, fnv 9a9efdaf
                { 8232, { { "eff0.present", 1 }, { "eff0.Effect", 54 }, { "eff0.EffectBasePoints", 1800 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 283 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 46 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 33757: 26 fields, fnv 2441ab93
                { 33757, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 46 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1088841318 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 25504: 26 fields, fnv 7bac6bf5
                { 25504, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 33750: 26 fields, fnv 7bac6bf5
                { 33750, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 8024: 49 fields, fnv 16c92a72
                { 8024, { { "eff0.present", 1 }, { "eff0.Effect", 54 }, { "eff0.EffectBasePoints", 1800 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 10400: 72 fields, fnv 808ec768
                { 10400, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 326 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1100480512 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 79 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 57 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 10444: 26 fields, fnv 3284c579
                { 10444, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 8017: 26 fields, fnv d703d6b4
                { 8017, { { "eff0.present", 1 }, { "eff0.Effect", 54 }, { "eff0.EffectBasePoints", 1800 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3021 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 36494: 49 fields, fnv 2375e9e4
                { 36494, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 10 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 87 }, { "eff1.EffectBasePoints", -5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 51730: 49 fields, fnv d4d1ca2e
                { 51730, { { "eff0.present", 1 }, { "eff0.Effect", 54 }, { "eff0.EffectBasePoints", 1800 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3345 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 52007: 49 fields, fnv c895976c
                { 52007, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 780 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1088841318 }, { "eff0.EffectTriggerSpell", 51945 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 135 }, { "eff1.EffectBasePoints", 110 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 51945: 26 fields, fnv bfb00ac5
                { 51945, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 8 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 29 }, { "eff0.EffectBonusCoefficient", 1030590824 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 8033: 26 fields, fnv 8b4a4af2
                { 8033, { { "eff0.present", 1 }, { "eff0.Effect", 54 }, { "eff0.EffectBasePoints", 1800 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 8034: 72 fields, fnv 501b7afb
                { 8034, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 42 }, { "eff1.EffectBonusCoefficient", 1036831949 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1074161254 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 271 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMechanic", 11 }, { "eff2.EffectSpellClassMask.Flags", 71136444419 }, { "eff2.EffectSpellClassMask.Flags2", 4 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                // 86629: 72 fields, fnv f3622fae
                { 86629, { { "eff0.present", 1 }, { "eff0.Effect", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 54 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 22 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectDieSides", 6 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
            };
            return prints;
        }

        /// What one step of the scenario does: the imbue spell cast at each hand's weapon (0 for none, the hand keeping
        /// what it holds), the enchantment each leaves, and how many casts of each unleash spell (Wind, Frost, Flame, Earth,
        /// Life) the step makes.
        struct Row
        {
            char const* name;
            uint32 mainImbue;
            int64 mainEnchantment;
            uint32 offImbue;
            int64 offEnchantment;
            uint32 want[5];
        };

        Row const kRows[] =
        {
            { "wind", 8232, 283, 0, 0, { 1, 0, 0, 0, 0 } },
            { "frost", 8033, 2, 0, 0, { 0, 1, 0, 0, 0 } },
            { "flame", 8024, 5, 0, 0, { 0, 0, 1, 0, 0 } },
            { "earth", 8017, 3021, 0, 0, { 0, 0, 0, 1, 0 } },
            { "life", 51730, 3345, 0, 0, { 0, 0, 0, 0, 1 } },
            { "two", 8232, 283, 8024, 5, { 1, 0, 1, 0, 0 } },
            { "same", 8232, 283, 8232, 283, { 1, 0, 0, 0, 0 } },
        };

        /// The unleash spell `i` of Wind, Frost, Flame, Earth and Life.
        uint32 UnleashSpell(uint32 i)
        {
            static uint32 const spells[5] = { 73681, 73682, 73683, 73684, 73685 };
            return spells[i];
        }

        /// `unit`'s attack time of `attack` as the unit field the client shows holds it, in thousandths of a millisecond (the
        /// field is a float); -1 for no unit.
        int64 Milli(Unit const* unit, WeaponAttackType attack)
        {
            return unit ? int64(std::llround(double(unit->GetFloatValue(UNIT_FIELD_BASEATTACKTIME + attack)) * 1000.0)) : -1;
        }

        /// `milli` in whole milliseconds, as a trace prints it.
        std::string Whole(int64 milli)
        {
            return milli < 0 ? std::string("none") : std::to_string((milli + 500) / 1000);
        }

        /// Whether `got` is `before` x `num` / `den`, to within 5 thousandths of a millisecond (the field's float).
        bool Scaled(int64 got, int64 before, double num, double den)
        {
            return got >= 0 && before >= 0 && std::llabs(got - int64(std::llround(double(before) * num / den))) <= 5;
        }

        /**
         * S1650 `shaman-unleash-elements`: a level 85 dwarf shaman at 3000 spell power (the crit aura at -100) who knows Dual
         * Wield (86629), the mace of his start outfit in his main hand, a second one-handed mace (Mace, 852, delay 1900 ms)
         * given to him for his off hand, and a Camel 10 yards ahead. Each step is a wait whose act is named; the unleash is
         * Unleash Elements (73680) cast by him at the Camel, triggered, its cooldown taken off by call first, and each
         * imbue is cast at the weapon (a triggered cast with the item as its target) at the step's start:
         *  1. at 0.3 s: the staging: both weapons, the main hand's swing time. Whether the learnt Dual Wield lets him dual
         *     wield (Player::CanDualWield) is read and noted first; when it does not, the stage lets him by call
         *     (Player::SetCanDualWield). The start outfit's Worn Wooden Shield (2362) holds his off hand, so it goes before
         *     the second mace is given (a slot that is not free takes no new item); the steps with both hands then read the
         *     unleash, not the staging;
         *  2-6. Windfury, Frostbrand, Flametongue, Rockbiter and Earthliving Weapon on the main hand, one by one, each
         *       followed by the unleash;
         *  7. Windfury Weapon on the main hand and Flametongue Weapon on the off hand, then the unleash;
         *  8. Windfury Weapon on both hands, then the unleash.
         * Step 3 first reads what step 2's Unleash Wind left (the 12 s aura, and the main hand's swing time).
         *
         * `unleash`: `unleash=wind=<digits>,frost=<digits>,flame=<digits>,earth=<digits>,life=<digits>,two=<digits>,same=
         * <digits>,swing=<the main hand's swing time in ms before>/<with Unleash Wind>`, each of the digits the casts of Unleash
         * Wind, Frost, Flame, Earth and Life (73681-73685: their SPELL_GO packets, which a hit that missed still sends) in the
         * step's windows. OK when each step casts what its imbues unleash and nothing else (one spell for each distinct imbue:
         * `two` Wind and Flame, `same` Wind once), he holds Unleash Wind with the swing time of the 40 percent haste (the
         * time before divided by 1.40: aura 319, which the attack-speed handlers of the shaman's first wave read) and the
         * staging held (each imbue's enchantment on its weapon). The master's 73680 has no row: BUG at `wind=00000,...`. A
         * second weapon that the staging cannot hold (Dual Wield not learned, the item refused) reads BUG (staging) for the
         * steps with both hands, which says nothing of the engine.
         */
        class ShamanUnleashElements : public ShamanProofScenario
        {
        public:
            ShamanUnleashElements() : ShamanProofScenario("shaman-unleash-elements", 1650, "unleash") {}

        protected:
            std::vector<uint32> Spells() const override { return { kDualWield }; }

            /// Unleash Life (73685) heals him at the `life` step, and Earthliving's 51945 may follow it.
            bool Heals() const override { return true; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(kStageMs));
                for (uint32 k = kFirstImbue; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kUnleashMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = PrintsFor({});
                prints.insert(prints.end(), UnleashPrints().begin(), UnleashPrints().end());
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
                if (k == kStageStep)
                {
                    Item* main = MainHandWeapon(*p);
                    bool const learnt = p->CanDualWield();
                    m_rec.Note(std::string("the learnt Dual Wield (86629) ") + (learnt ? "lets him dual wield" : "does not let him dual wield; the stage lets him by call"));
                    if (!learnt)
                    {
                        p->SetCanDualWield(true);
                    }
                    if (Item* held = p->GetInventoryMgr().GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_OFFHAND))
                    {
                        m_rec.Note("his off hand holds " + U(held->GetEntry()) + ": it goes, so that the second mace takes the slot");
                        p->DestroyItem(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_OFFHAND, true);
                    }
                    GiveItem(p, kSecondMace);
                    Item* off = p->GetWeaponForAttack(OFF_ATTACK, true, true);
                    reads["main"] = main ? 1 : 0;
                    reads["off"] = off ? 1 : 0;
                    reads["time"] = Milli(p, BASE_ATTACK);
                    m_rec.Note(std::string("his main hand: ") + (main ? "a weapon" : "none") + ", swing time " + Whole(reads["time"]) +
                               " ms; his off hand: " + (off ? "a weapon" : "none (Dual Wield or the second mace did not hold)"));
                    return;
                }
                if (k == kWindReadStep)
                {
                    // What the Unleash Wind of the step before left.
                    reads["windHeld"] = Holds(p, kUnleashWind);
                    reads["time"] = Milli(p, BASE_ATTACK);
                    m_rec.Note(std::string("he ") + (reads["windHeld"] ? "holds " : "does not hold ") + U(kUnleashWind) +
                               "; his main-hand swing time " + Whole(reads["time"]) + " ms");
                }
                Row const& row = kRows[k - kFirstImbue];
                Item* main = p->GetWeaponForAttack(BASE_ATTACK, true, true);
                Item* off = p->GetWeaponForAttack(OFF_ATTACK, true, true);
                reads["castMain"] = Imbue(*p, main, row.mainImbue) ? 1 : 0;
                reads["enchMain"] = TemporaryEnchantOf(main);
                if (row.offImbue)
                {
                    reads["castOff"] = Imbue(*p, off, row.offImbue) ? 1 : 0;
                    reads["enchOff"] = TemporaryEnchantOf(off);
                }
                m_rec.Note(std::string("imbues ") + row.name + ": enchantments " + std::to_string(reads["enchMain"]) + " (main hand)" +
                           (row.offImbue ? " and " + std::to_string(reads["enchOff"]) + " (off hand)" : std::string()) + "; he unleashes");
                p->Casting().RemoveSpellCooldown(kUnleashElements, true);
                p->CastSpell(camel, kUnleashElements, true);
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                bool const mainStaged = Kept(st, kStageStep, "main") == 1;
                bool const offStaged = Kept(st, kStageStep, "off") == 1;
                bool imbued = mainStaged;
                bool unleashed = true;
                std::string value = "unleash=";
                for (uint32 k = kFirstImbue; k < kSteps; ++k)
                {
                    Row const& row = kRows[k - kFirstImbue];
                    bool const twoHands = row.offImbue != 0;
                    bool const heldHere = Kept(st, k, "castMain") == 1 && Kept(st, k, "enchMain") == row.mainEnchantment &&
                                          (!twoHands || (offStaged && Kept(st, k, "castOff") == 1 && Kept(st, k, "enchOff") == row.offEnchantment));
                    imbued = imbued && heldHere;
                    std::string digits;
                    for (uint32 i = 0; i < 5; ++i)
                    {
                        uint32 const casts = CountOf(st.seen[k].triggered, UnleashSpell(i));
                        digits += char('0' + (casts > 9 ? 9 : casts));
                        unleashed = unleashed && casts == row.want[i];
                    }
                    value += std::string(k > kFirstImbue ? "," : "") + row.name + "=" + digits;
                }
                int64 const before = Kept(st, kStageStep, "time");
                int64 const during = Kept(st, kWindReadStep, "time");
                bool const wind = Kept(st, kWindReadStep, "windHeld") == 1 && Scaled(during, before, 100.0, 140.0);
                value += ",swing=" + Whole(before) + "/" + Whole(during);
                bool const ok = imbued && unleashed && wind;
                std::string detail =
                    "Unleash Elements (73680) casts the unleash of each weapon's imbue, one for each distinct imbue and the main hand first: "
                    "Wind, Frost, Flame, Earth and Life for Windfury, Frostbrand, Flametongue, Rockbiter and Earthliving; Unleash Wind "
                    "holds the 40 percent haste";
                if (!mainStaged || !offStaged)
                {
                    detail += std::string("; staging: ") + (mainStaged ? "" : "no main-hand weapon") + (!mainStaged && !offStaged ? ", " : "") +
                              (offStaged ? "" : "no off-hand weapon, so the steps with both hands read the staging, not the engine");
                }
                else if (!imbued)
                {
                    detail += "; the staging did not hold (an imbue or its enchantment)";
                }
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kDualWield = 86629;
            static constexpr uint32 kSecondMace = 852;             ///< a one-handed mace, delay 1900 ms: INVTYPE_WEAPON, so it fits the off hand
            static constexpr uint32 kUnleashElements = 73680;
            static constexpr uint32 kUnleashWind = 73681;
            static constexpr uint32 kStageMs = 800;
            static constexpr uint32 kUnleashMs = 2500;
            static constexpr uint32 kStageStep = 0;
            static constexpr uint32 kFirstImbue = 1;
            static constexpr uint32 kWindReadStep = 2;             ///< the step that first reads what step 1's Unleash Wind left
            static constexpr uint32 kSteps = kFirstImbue + 7;
        };

        /// The fingerprints of the class-less spells and the shaman's two spells of 1717: Lightning Strike (16614, a harmful
        /// spell of no class), Heal (10577, a heal of no class), Flame Shock (8050) and Healing Surge (8004), as prints.py
        /// writes them from the client data. Unleash Flame (73683) and Unleash Life (73685) are in UnleashPrints.
        std::vector<SpellPrint> const& UnleashChargesPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 16614: 26 fields, fnv 3c35cdd3
                { 16614, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 10577: 26 fields, fnv f503242d
                { 10577, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 299 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 201 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 8050: 49 fields, fnv 82ea7a2a
                { 8050, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 21 }, { "eff0.EffectBonusCoefficient", 1046160081 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1061997773 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 3 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectBasePoints", 7 }, { "eff1.EffectBonusCoefficient", 1036831949 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 8004: 26 fields, fnv a93c29ef
                { 8004, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 161 }, { "eff0.EffectBonusCoefficient", 1056394183 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 25 }, { "eff0.EffectRealPointsPerLevel", 1071225242 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1717 `shaman-unleash-charges`: a level 85 dwarf shaman at 3000 spell power (the crit aura at -100) who knows Dual
         * Wield (86629), the mace of his start outfit in his main hand, and a Camel 10 yards ahead. Every act is a triggered
         * cast by call, the cooldown of the cast taken off him first; a charge is read from the holder (0 for none). Steps
         * (waits whose acts are named):
         *  1. at 0.3 s: the weapon read;
         *  2. Flametongue Weapon on the main hand and Unleash Elements (73680) at the Camel: Unleash Flame (73683) with 1 charge;
         *  3. Lightning Strike (16614: a harmful instant spell of no class, Nature) at the Camel: the charges read;
         *  4. Flame Shock (8050) at the Camel: the charges read;
         *  5. Earthliving Weapon on the main hand and Unleash Elements at the Camel: Unleash Life (73685) with 1 charge, put on
         *     him (an enemy target is no one to heal);
         *  6. Heal (10577: an instant heal of no class, Holy) cast at himself: the charges read;
         *  7. Healing Surge (8004) cast at himself: the charges read.
         *
         * `unleashCharges`: `unleashCharges=flame=<kept/gone|kept/held|spent>,life=<kept/gone|kept/held|spent>`: `spent` when
         * the class-less spell took the charge, `kept/gone` when it left it and the shaman's own spell then spent it,
         * `kept/held` when his own spell left it too. OK at `flame=kept/gone,life=kept/gone`: a charge of Unleash Flame or
         * Unleash Life is spent only by a spell of the buff's list (Flame Shock, Fire Nova, Lava Burst; Healing Wave, Chain
         * Heal, Healing Surge, Riptide, Greater Healing Wave): Unleash Flame's at the cast end, Unleash Life's at the heal's hit
         * (the engine takes a heal's cast end for no damage modifier). The master spends it on the first event of any spell of
         * no class: BUG at `flame=spent,life=spent`.
         */
        class ShamanUnleashCharges : public ShamanProofScenario
        {
        public:
            ShamanUnleashCharges() : ShamanProofScenario("shaman-unleash-charges", 1717, "unleashCharges") {}

        protected:
            std::vector<uint32> Spells() const override { return { kDualWield }; }

            /// The heals he casts at himself (and Unleash Life's), and Earthliving's follow-up.
            bool Heals() const override { return true; }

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
                std::vector<SpellPrint> prints = PrintsFor({});
                prints.insert(prints.end(), UnleashPrints().begin(), UnleashPrints().end());
                prints.insert(prints.end(), UnleashChargesPrints().begin(), UnleashChargesPrints().end());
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
                Item* main = p->GetWeaponForAttack(BASE_ATTACK, true, true);
                switch (k)
                {
                    case kStageStep:
                        main = MainHandWeapon(*p);
                        reads["weapon"] = main ? 1 : 0;
                        break;
                    case kFlameStep:
                        reads["imbue"] = Imbue(*p, main, kFlametongueWeapon) ? 1 : 0;
                        reads["enchant"] = TemporaryEnchantOf(main);
                        Unleash(*p, camel);
                        break;
                    case kFlameClassless:
                        p->CastSpell(camel, kLightningStrike, true);
                        break;
                    case kFlameShock:
                        p->Casting().RemoveSpellCooldown(kFlameShockSpell, true);
                        p->CastSpell(camel, kFlameShockSpell, true);
                        break;
                    case kLifeStep:
                        reads["imbue"] = Imbue(*p, main, kEarthlivingWeapon) ? 1 : 0;
                        reads["enchant"] = TemporaryEnchantOf(main);
                        Unleash(*p, camel);
                        break;
                    case kLifeClassless:
                        p->CastSpell(p, kHeal, true);
                        break;
                    default:
                        p->Casting().RemoveSpellCooldown(kHealingSurge, true);
                        p->CastSpell(p, kHealingSurge, true);
                        break;
                }
                reads["flame"] = ChargesOf(p, kUnleashFlame);
                reads["life"] = ChargesOf(p, kUnleashLife);
                m_rec.Note("his charges: Unleash Flame " + std::to_string(reads["flame"]) + ", Unleash Life " + std::to_string(reads["life"]));
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                bool const staged = Kept(st, kStageStep, "weapon") == 1 && Kept(st, kFlameStep, "imbue") == 1 &&
                                    Kept(st, kFlameStep, "enchant") == kFlametongueEnchantment && Kept(st, kFlameStep, "flame") == 1 &&
                                    Kept(st, kLifeStep, "imbue") == 1 && Kept(st, kLifeStep, "enchant") == kEarthlivingEnchantment &&
                                    Kept(st, kLifeStep, "life") == 1;
                std::string const flame = Spending(Kept(st, kFlameClassless, "flame"), Kept(st, kFlameShock, "flame"));
                std::string const life = Spending(Kept(st, kLifeClassless, "life"), Kept(st, kHealingSurgeStep, "life"));
                bool const ok = staged && flame == "kept/gone" && life == "kept/gone";
                std::string const value = "unleashCharges=flame=" + flame + ",life=" + life;
                std::string const detail =
                    "a charge of Unleash Flame (" + U(kUnleashFlame) + ") or Unleash Life (" + U(kUnleashLife) + ") is spent only by a spell of the buff's list (Flame at its "
                    "cast end, Life at the heal's hit) "
                    "(Flame Shock, Fire Nova, Lava Burst; Healing Wave, Chain Heal, Healing Surge, Riptide, Greater Healing Wave): a spell of no class (" +
                    U(kLightningStrike) + ", " + U(kHeal) + ") leaves it; the master spends it on the first event of any spell of no class" +
                    (staged ? std::string() : std::string("; the staging did not hold (the weapon, an imbue or a buff with its one charge)"));
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// `spent` when the charges after the class-less spell are 0; else `kept/gone` or `kept/held` by the charges after
            /// the shaman's own spell.
            static std::string Spending(int64 afterClassless, int64 afterOwn)
            {
                if (afterClassless <= 0)
                {
                    return "spent";
                }
                return afterOwn <= 0 ? "kept/gone" : "kept/held";
            }

            /// The charges of `unit`'s holder of `spell`; 0 for none.
            static int64 ChargesOf(Unit* unit, uint32 spell)
            {
                SpellAuraHolder* holder = unit ? unit->Auras().GetSpellAuraHolder(spell) : NULL;
                return holder ? int64(holder->GetAuraCharges()) : 0;
            }

            /// Unleash Elements cast by him at the Camel, triggered, its cooldown taken off him first.
            static void Unleash(Player& p, Creature* camel)
            {
                p.Casting().RemoveSpellCooldown(kUnleashElements, true);
                p.CastSpell(camel, kUnleashElements, true);
            }

            static constexpr uint32 kDualWield = 86629;
            static constexpr uint32 kFlametongueWeapon = 8024;
            static constexpr uint32 kEarthlivingWeapon = 51730;
            static constexpr uint32 kUnleashElements = 73680;
            static constexpr uint32 kUnleashFlame = 73683;
            static constexpr uint32 kUnleashLife = 73685;
            static constexpr uint32 kLightningStrike = 16614;          ///< Nature, instant, harmful, no class
            static constexpr uint32 kHeal = 10577;                     ///< Holy, instant, a heal, no class
            static constexpr uint32 kFlameShockSpell = 8050;
            static constexpr uint32 kHealingSurge = 8004;
            static constexpr int64 kFlametongueEnchantment = 5;
            static constexpr int64 kEarthlivingEnchantment = 3345;
            static constexpr uint32 kStepMs = 1200;
            static constexpr uint32 kStageStep = 0;
            static constexpr uint32 kFlameStep = 1;
            static constexpr uint32 kFlameClassless = 2;
            static constexpr uint32 kFlameShock = 3;
            static constexpr uint32 kLifeStep = 4;
            static constexpr uint32 kLifeClassless = 5;
            static constexpr uint32 kHealingSurgeStep = 6;
            static constexpr size_t kSteps = 7;
        };
    }

    void RegisterShamanUnleashElementsScenarios(Runner& r)
    {
        r.Register(new ShamanUnleashElements());
        r.Register(new ShamanUnleashCharges());
    }
}
