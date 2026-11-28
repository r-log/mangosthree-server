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

#ifndef MANGOS_HARNESS_STAGEDWARLOCKSCENARIO_H
#define MANGOS_HARNESS_STAGEDWARLOCKSCENARIO_H

#include "StagedCasterScenario.h"

#include <algorithm>
#include <string>
#include <vector>

/**
 * @file StagedWarlockScenario.h
 * @brief StagedWarlockScenario, the base of every warlock scenario: a StagedCasterScenario that stages a human warlock
 * (CLASS_WARLOCK), with his Soul Shards, the demons' creature entries and the fingerprints of what a demon casts or
 * carries. Harness/ScenariosWarlock<Topic>.cpp derives from it; the demon waves extend it.
 */

namespace Harness
{
    /**
     * What every warlock scenario shares: a level 85 human warlock staged as StagedCasterScenario stages him, with
     *  - his Soul Shards (UNIT_FIELD_POWER2 on the client; Powers POWER_SOUL_SHARDS): staged by call (StageShards) and
     *    read (Shards), the server's create value being 0 and the cap 3;
     *  - the demons' creature entries (the five Pet entries a scenario returns from PetEntry(), which
     *    Scenario::BuildOwnedPet builds as the owner's pet) and, for each, the fingerprints of the spells it casts or
     *    carries (DemonPrints, AppendDemonPrints): a scenario that builds or summons a demon appends them to its
     *    Prints(), since RunStep refuses every step while a holder that can proc on the warlock, his demon or the
     *    Camel is not fingerprinted. The warlock's own spells are the scenario's to print.
     */
    class StagedWarlockScenario : public StagedCasterScenario
    {
    public:
        StagedWarlockScenario(char const* name, int order, char const* ownCategory)
            : StagedCasterScenario(name, order, ownCategory, CLASS_WARLOCK) {}

    protected:
        /// The warlock's demons.
        enum Demon
        {
            DEMON_IMP,
            DEMON_VOIDWALKER,
            DEMON_SUCCUBUS,
            DEMON_FELHUNTER,
            DEMON_FELGUARD
        };

        /// The creature entries of the demons, as PetEntry() returns them.
        static constexpr uint32 kImpEntry = 416;
        static constexpr uint32 kVoidwalkerEntry = 1860;
        static constexpr uint32 kSuccubusEntry = 1863;
        static constexpr uint32 kFelhunterEntry = 417;
        static constexpr uint32 kFelguardEntry = 17252;

        /// The creature entry of `demon`.
        static uint32 DemonEntry(Demon demon)
        {
            switch (demon)
            {
                case DEMON_IMP:         return kImpEntry;
                case DEMON_VOIDWALKER:  return kVoidwalkerEntry;
                case DEMON_SUCCUBUS:    return kSuccubusEntry;
                case DEMON_FELHUNTER:   return kFelhunterEntry;
                case DEMON_FELGUARD:    return kFelguardEntry;
            }
            return 0;
        }

        /// His Soul Shards set to `shards` by call (Unit::SetPower holds them to the cap).
        static void StageShards(Player& p, uint32 shards)
        {
            p.SetPower(POWER_SOUL_SHARDS, int32(shards));
        }

        /// His Soul Shards, as his client's UNIT_FIELD_POWER2 holds them.
        static uint32 Shards(Player const& p)
        {
            return p.GetPower(POWER_SOUL_SHARDS);
        }

        /// The spells `demon` casts or carries before the scaling passives, as the retail 4.3.4 client data holds them:
        /// its three family spells, the two it shares with every demon (35695, 35697), the aura of 91702 and the spell
        /// it triggers (91706), and for the Imp 54278 and the spell it triggers (47283); the Felhunter also 19007.
        static std::vector<uint32> DemonSpellIds(Demon demon)
        {
            switch (demon)
            {
                case DEMON_IMP:         return { 18728, 18737, 18740, 35695, 35697, 54278, 47283, 91702, 91706 };
                case DEMON_VOIDWALKER:  return { 18727, 18735, 18742, 35695, 35697, 91702, 91706 };
                case DEMON_SUCCUBUS:    return { 18729, 18736, 18741, 35695, 35697, 91702, 91706 };
                case DEMON_FELHUNTER:   return { 18730, 18738, 18739, 19007, 35695, 35697, 91702, 91706 };
                case DEMON_FELGUARD:    return { 30147, 30148, 30149, 35695, 35697, 91702, 91706 };
            }
            return std::vector<uint32>();
        }

        /// The fingerprints of DemonSpellIds(demon), each as prints.py writes it from the client data.
        static std::vector<SpellPrint> DemonPrints(Demon demon)
        {
            std::vector<uint32> const ids = DemonSpellIds(demon);
            std::vector<SpellPrint> prints;
            for (SpellPrint const& print : AllDemonPrints())
            {
                if (std::find(ids.begin(), ids.end(), print.spell) != ids.end())
                {
                    prints.push_back(print);
                }
            }
            return prints;
        }

        /// DemonPrints(demon) appended to `prints`, the spells `prints` already holds left out.
        static void AppendDemonPrints(std::vector<SpellPrint>& prints, Demon demon)
        {
            for (SpellPrint const& print : DemonPrints(demon))
            {
                bool held = false;
                for (SpellPrint const& have : prints)
                {
                    held = held || have.spell == print.spell;
                }
                if (!held)
                {
                    prints.push_back(print);
                }
            }
        }

    private:
        /// Every demon spell, once: the Felhunter's, Imp's, Voidwalker's, Succubus' and Felguard's family spells, the
        /// spells they share, and what 91702 and 54278 trigger.
        static std::vector<SpellPrint> const& AllDemonPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 18730: 49 fields, fnv 26ba47f1
                { 18730, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 79 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 18738: 26 fields, fnv aeac15f4
                { 18738, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 137 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectMiscValue_1", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 18739: 26 fields, fnv 303c2981
                { 18739, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 137 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.EffectMiscValue_1", 8 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 19007: 26 fields, fnv b2375fb9
                { 19007, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 22 }, { "eff0.EffectBasePoints", 60 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.EffectRealPointsPerLevel", 1073741824 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 35695: 49 fields, fnv 5b847ed4
                { 35695, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 52 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 35697: 26 fields, fnv 62f97c9c
                { 35697, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 91702: 26 fields, fnv 04f68726
                { 91702, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 91706 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 91706: 26 fields, fnv a55f391b
                { 91706, { { "eff0.present", 1 }, { "eff0.Effect", 137 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 27 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 18728: 49 fields, fnv 26ba47f1
                { 18728, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 79 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 18737: 26 fields, fnv aeac15f4
                { 18737, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 137 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectMiscValue_1", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 18740: 26 fields, fnv 303c2981
                { 18740, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 137 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.EffectMiscValue_1", 8 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 54278: 26 fields, fnv 023ee9a0
                { 54278, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectSpellClassMask.Flags", 67108864 }, { "eff0.EffectTriggerSpell", 47283 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 47283: 26 fields, fnv 227578b4
                { 47283, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 549755813888 }, { "eff0.ImplicitTarget_0", 27 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 18727: 49 fields, fnv 26ba47f1
                { 18727, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 79 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 18735: 26 fields, fnv aeac15f4
                { 18735, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 137 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectMiscValue_1", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 18742: 26 fields, fnv 303c2981
                { 18742, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 137 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.EffectMiscValue_1", 8 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 18729: 49 fields, fnv 26ba47f1
                { 18729, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 79 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 18736: 26 fields, fnv aeac15f4
                { 18736, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 137 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectMiscValue_1", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 18741: 26 fields, fnv 303c2981
                { 18741, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 137 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.EffectMiscValue_1", 8 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 30147: 49 fields, fnv 26ba47f1
                { 30147, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 79 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 30148: 26 fields, fnv 351fe0bb
                { 30148, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectMiscValue_1", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 30149: 26 fields, fnv 303c2981
                { 30149, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 137 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.EffectMiscValue_1", 8 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
            return prints;
        }
    };
}

#endif
