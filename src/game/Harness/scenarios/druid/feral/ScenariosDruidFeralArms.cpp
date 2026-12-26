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
#include "spells/data/SpellMgr.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosDruidFeralArms.cpp
 * @brief King of the Jungle (2491); Savage Roar, the two items that answer by form and Maim Interrupt (2492).
 */

namespace Harness
{
    namespace
    {
        /**
         * S2491 `druid-king-of-the-jungle`: a Feral druid with King of the Jungle (48495). In Cat Form at 10 energy he
         * casts Tiger's Fury; in Bear Form he casts Enrage and then loses it.
         *
         * OK at `energy=70,damage=15,after=0`: the rank's 60 energy, its 15 percent damage (51185) while Enrage is
         * held, and none of it after. The proc comes from the world database's row.
         */
        class DruidKingOfTheJungle : public DruidProofScenario
        {
        public:
            DruidKingOfTheJungle() : DruidProofScenario("druid-king-of-the-jungle", 2491, "druidKingOfTheJungle") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kCat, kBear, kTigersFury, kEnrage }; }

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kFeral, { kTalent });
            }

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 768: 72 fields, fnv 1e7e342b
{ 768, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 23 }, { "eff2.EffectAuraPeriod", 5000 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 5487: 72 fields, fnv 0ad8ba6e
{ 5487, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 142 }, { "eff2.EffectBasePoints", 120 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 1 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 3025: 26 fields, fnv 1b2f1172
{ 3025, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1178: 26 fields, fnv 708e0e18
{ 1178, { { "eff0.present", 0 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 137 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 2 }, { "eff1.EffectMiscValue_1", 4 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 21178: 49 fields, fnv 6307d4e3
{ 21178, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 10 }, { "eff0.EffectBasePoints", 400 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 49 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 5217: 26 fields, fnv 14a3c88a
{ 5217, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5229: 72 fields, fnv 918b6699
{ 5229, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 24 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 30 }, { "eff1.EffectBasePoints", 200 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 94 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 48495: 49 fields, fnv 4fc82a92
{ 48495, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 60 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 51185: 26 fields, fnv 80dfdaad
{ 51185, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 51178: 26 fields, fnv bae63bbe
{ 51178, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 84840: 26 fields, fnv 2a1aaa36
{ 84840, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 17184063488 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (!Mark(st, k, atRead) || atRead || !p)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["cat"] = EnterForm(*p, kCat) ? 1 : 0;
                ReadyAgain(*p, kTigersFury);
                SetEnergy(*p, 10);
                p->CastSpell(p, kTigersFury, false);
                reads["fury"] = Holds(p, kTigersFury);
                reads["energy"] = p->GetPower(POWER_ENERGY);
                reads["bear"] = EnterForm(*p, kBear) ? 1 : 0;
                ReadyAgain(*p, kEnrage);
                p->CastSpell(p, kEnrage, false);
                reads["enraged"] = Holds(p, kEnrage);
                reads["damage"] = AmountOf(*p, kDamageBuff, EFFECT_INDEX_0);
                p->Auras().RemoveAurasDueToSpell(kEnrage);
                reads["after"] = Holds(p, kDamageBuff);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1) || Kept(st, 0, "cat") != 1 || Kept(st, 0, "bear") != 1 ||
                    Kept(st, 0, "fury") != 1 || Kept(st, 0, "enraged") != 1)
                {
                    return "INVALID(a form, Tiger's Fury or Enrage did not hold)";
                }
                std::string const value = "energy=" + std::to_string(Kept(st, 0, "energy")) +
                                          ",damage=" + std::to_string(Kept(st, 0, "damage")) +
                                          ",after=" + std::to_string(Kept(st, 0, "after"));
                bool const ok = value == "energy=70,damage=15,after=0";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "King of the Jungle adds energy to Tiger's Fury and damage to Enrage while it lasts)";
            }

        private:
            static constexpr uint32 kTalent = 48495;
            static constexpr uint32 kTigersFury = 5217;
            static constexpr uint32 kEnrage = 5229;
            static constexpr uint32 kDamageBuff = 51185;
            static constexpr uint32 kActMs = 1500;
        };

        /**
         * S2492 `druid-savage-roar-and-items`: a level 85 druid with no talents. Savage Roar (52610) cast in Cat Form,
         * Cat Form left and entered again, the Roar taken off: whether he holds its buff 62071 after each. Then the
         * Druid Forms Trinket (37336) put on him and its proc forced by a positive spell of his in Cat, Bear and caster
         * form, and the tier 9 Feral relic (67353) by a Shred in Cat and Bear Form: the buff each gave. Then Maim
         * Interrupt (44835) procs on a Maim at the Camel as it casts Shadow Bolt: whether the cast is broken. The
         * client gives 44835 no chance and the world database's row none, so the row's chance is 100 for that one proc.
         *
         * OK at `roar=1/0/1/0,trinket=37341/37340/37344,relic=67355/67354,maim=broken`.
         */
        class DruidSavageRoarAndItems : public DruidProofScenario
        {
        public:
            DruidSavageRoarAndItems()
                : DruidProofScenario("druid-savage-roar-and-items", 2492, "druidSavageRoarAndItems") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kCat, kBear, kRoar }; }

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 768: 72 fields, fnv 1e7e342b
{ 768, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 23 }, { "eff2.EffectAuraPeriod", 5000 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 5487: 72 fields, fnv 0ad8ba6e
{ 5487, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 142 }, { "eff2.EffectBasePoints", 120 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 1 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 3025: 26 fields, fnv 1b2f1172
{ 3025, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1178: 26 fields, fnv 708e0e18
{ 1178, { { "eff0.present", 0 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 137 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 2 }, { "eff1.EffectMiscValue_1", 4 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 21178: 49 fields, fnv 6307d4e3
{ 21178, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 10 }, { "eff0.EffectBasePoints", 400 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 49 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 52610: 49 fields, fnv 2225fcf2
{ 52610, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 80 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 62071: 26 fields, fnv 9a670387
{ 62071, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 344 }, { "eff0.EffectBasePoints", 80 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 31 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 37336: 26 fields, fnv 27bb8072
{ 37336, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 17592186044416 }, { "eff0.EffectTriggerSpell", 18350 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 18350: 1 fields, absent from the client data (the trigger of 37336, never cast)
{ 18350, { { "absent", 1 } } },
// 37340: 26 fields, fnv 5a721d87
{ 37340, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 22 }, { "eff0.EffectBasePoints", 4070 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 17592186044416 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 37341: 26 fields, fnv ac505c06
{ 37341, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 29 }, { "eff0.EffectBasePoints", 64 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 17592186044416 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 37342: 49 fields, fnv 5c82459e
{ 37342, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 135 }, { "eff0.EffectBasePoints", 173 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.EffectSpellClassMask.Flags", 17592186044416 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 13 }, { "eff1.EffectBasePoints", 173 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 37343: 49 fields, fnv 0d74f1d0
{ 37343, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 13 }, { "eff0.EffectBasePoints", 209 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.EffectSpellClassMask.Flags", 17592186044416 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 135 }, { "eff1.EffectBasePoints", 209 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 37344: 49 fields, fnv 0b33f704
{ 37344, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 13 }, { "eff0.EffectBasePoints", 175 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.EffectSpellClassMask.Flags", 17592186044416 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 135 }, { "eff1.EffectBasePoints", 175 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 67353: 26 fields, fnv 4161750c
{ 67353, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 68719476736 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 67354: 26 fields, fnv 72fa208f
{ 67354, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 189 }, { "eff0.EffectBasePoints", 200 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 67355: 26 fields, fnv d32e85d1
{ 67355, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 29 }, { "eff0.EffectBasePoints", 200 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 29166: 26 fields, fnv 97a95752
{ 29166, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 24 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5221: 72 fields, fnv 199fab74
{ 5221, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBasePoints", 24 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 80 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 425 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1079542546 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 44835: 26 fields, fnv a1233880
{ 44835, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 137438953472 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 32747: 26 fields, fnv ea673d74
{ 32747, { { "eff0.present", 1 }, { "eff0.Effect", 68 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 22570: 72 fields, fnv b0b5d25a
{ 22570, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBasePoints", 45 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectPointsPerResource", 1118306304 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 12 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 12 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 155 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 686: 26 fields, fnv 6ec63164
{ 686, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1061226021 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["cat"] = EnterForm(*p, kCat) ? 1 : 0;
                ReadyCast(*p, kRoar);
                p->CastSpell(p, kRoar, true);
                reads["roared"] = Holds(p, kRoar);
                reads["roar0"] = Holds(p, kRoarBuff);
                CancelForm(*p);
                reads["kept"] = Holds(p, kRoar);
                reads["roar1"] = Holds(p, kRoarBuff);
                reads["again"] = EnterForm(*p, kCat) ? 1 : 0;
                reads["roar2"] = Holds(p, kRoarBuff);
                p->Auras().RemoveAurasDueToSpell(kRoar);
                reads["roar3"] = Holds(p, kRoarBuff);

                p->CastSpell(p, kTrinket, true);
                reads["trinket"] = Holds(p, kTrinket);
                uint32 const forms[] = { kCat, kBear, 0 };
                for (uint32 n = 0; n < 3; ++n)
                {
                    EnterForm(*p, forms[n]);
                    Force(*p, *p, kTrinket, PROC_FLAG_SUCCESSFUL_POSITIVE_SPELL, kPositiveSpell);
                    reads["trinket" + std::to_string(n)] = Gained(*p, { 37340, 37341, 37342, 37343, 37344 });
                }
                p->Auras().RemoveAurasDueToSpell(kTrinket);

                p->CastSpell(p, kRelic, true);
                reads["relic"] = Holds(p, kRelic);
                for (uint32 n = 0; n < 2; ++n)
                {
                    EnterForm(*p, forms[n]);
                    Force(*p, *camel, kRelic, PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT, kShred);
                    reads["relic" + std::to_string(n)] = Gained(*p, { 67354, 67355 });
                }
                p->Auras().RemoveAurasDueToSpell(kRelic);

                p->CastSpell(p, kMaimInterrupt, true);
                reads["maim"] = Holds(p, kMaimInterrupt);
                SpellProcEventEntry* const row =
                    const_cast<SpellProcEventEntry*>(sSpellMgr.GetSpellProcEvent(kMaimInterrupt));
                reads["casting"] = row && EnemyStartsCast(*camel, *p, kShadowBolt) ? 1 : 0;
                if (reads["casting"] == 1)
                {
                    float const chance = row->customChance;
                    row->customChance = 100.0f;
                    p->Auras().ProcDamageAndSpell(camel, PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT, PROC_FLAG_NONE,
                                                  PROC_EX_NORMAL_HIT, kDamage, BASE_ATTACK,
                                                  sSpellStore.LookupEntry(kMaim));
                    row->customChance = chance;
                    Spell const* cast = camel->Casting().GetCurrentSpell(CURRENT_GENERIC_SPELL);
                    reads["broken"] = cast && cast->m_spellInfo->ID == kShadowBolt ? 0 : 1;
                    camel->Casting().InterruptNonMeleeSpells(false);
                }
                EnemyCastDone(*camel);
                p->Auras().RemoveAurasDueToSpell(kMaimInterrupt);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1) || Kept(st, 0, "cat") != 1 || Kept(st, 0, "again") != 1 ||
                    Kept(st, 0, "roared") != 1 || Kept(st, 0, "kept") != 1 || Kept(st, 0, "trinket") != 1 ||
                    Kept(st, 0, "relic") != 1 || Kept(st, 0, "maim") != 1 || Kept(st, 0, "casting") != 1)
                {
                    return "INVALID(a form or an aura did not hold, or the Camel did not start its cast)";
                }
                std::string const value =
                    "roar=" + Slashed({ Kept(st, 0, "roar0"), Kept(st, 0, "roar1"), Kept(st, 0, "roar2"),
                                        Kept(st, 0, "roar3") }) +
                    ",trinket=" + Slashed({ Kept(st, 0, "trinket0"), Kept(st, 0, "trinket1"),
                                            Kept(st, 0, "trinket2") }) +
                    ",relic=" + Slashed({ Kept(st, 0, "relic0"), Kept(st, 0, "relic1") }) +
                    ",maim=" + (Kept(st, 0, "broken") == 1 ? "broken" : "running");
                bool const ok =
                    value == "roar=1/0/1/0,trinket=37341/37340/37344,relic=67355/67354,maim=broken";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Savage Roar's buff follows Cat Form, each item answers by the form and Maim breaks the cast)";
            }

        private:
            static constexpr uint32 kRoar = 52610;
            static constexpr uint32 kRoarBuff = 62071;
            static constexpr uint32 kTrinket = 37336;
            static constexpr uint32 kRelic = 67353;
            static constexpr uint32 kPositiveSpell = 29166;     ///< Innervate, in the trinket's class mask
            static constexpr uint32 kShred = 5221;
            static constexpr uint32 kMaimInterrupt = 44835;
            static constexpr uint32 kMaim = 22570;
            static constexpr uint32 kShadowBolt = 686;
            static constexpr uint32 kDamage = 100;
            static constexpr uint32 kActMs = 1500;

            /// One normal hit of `spell` on `victim` given to his procs, the chance of `aura` forced to land.
            static void Force(Player& p, Unit& victim, uint32 aura, uint32 procFlag, uint32 spell)
            {
                DropForcedProcs();
                ForceProc(p, aura, true);
                p.Auras().ProcDamageAndSpell(&victim, procFlag, PROC_FLAG_NONE, PROC_EX_NORMAL_HIT, kDamage,
                                             BASE_ATTACK, sSpellStore.LookupEntry(spell));
                DropForcedProcs();
            }

            /// The first of `buffs` he holds, then taken off; 0 when he holds none.
            static int64 Gained(Player& p, std::vector<uint32> const& buffs)
            {
                int64 gained = 0;
                for (uint32 buff : buffs)
                {
                    if (!gained && p.Auras().HasAura(buff))
                    {
                        gained = buff;
                    }
                    p.Auras().RemoveAurasDueToSpell(buff);
                }
                return gained;
            }
        };
    }

    void RegisterDruidFeralArmsScenarios(Runner& r)
    {
        r.Register(new DruidKingOfTheJungle());
        r.Register(new DruidSavageRoarAndItems());
    }
}
