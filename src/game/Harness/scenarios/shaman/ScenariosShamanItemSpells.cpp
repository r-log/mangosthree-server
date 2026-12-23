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

#include <cstdlib>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanItemSpells.cpp
 * @brief The set and item spells of old shaman gear: Lightning Shield's (28820) and Totemic Mastery's (38443) ticks (1663), the
 * Stormstrike set bonus's buff (1702), the proc rows of The Ten Storms, The Earthfury and The Earthshatterer on Healing Surge
 * (1739) and of the Tier 6 trinket and the T8, T9 Elemental and T10 Restoration bonuses (1740).
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of the two set spells (28820, 38443), what Totemic Mastery casts (38437), Lightning Shield (324) and
        /// its damage spell (26364), and of the four totems the scenario drops with what each casts or carries: Flametongue
        /// Totem (8227, 52109), Mana Spring Totem (5675, 5677), Wrath of Air Totem (3738, 2895) and Stoneclaw Totem (5730, 5728,
        /// 5729, 39796, 55328, 55277, with its glyph 63298), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& ItemSpellsPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 28820: 49 fields, fnv 695f012a
                { 28820, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectAura", 29 }, { "eff0.EffectBasePoints", 38 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 23 }, { "eff1.EffectAuraPeriod", 5000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 18350 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 38443: 26 fields, fnv 8fa22b99
                { 38443, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 23 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 68719476736 }, { "eff0.EffectTriggerSpell", 18350 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 38437: 72 fields, fnv 4ca1d875
                { 38437, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 29 }, { "eff0.EffectBasePoints", 38 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 189 }, { "eff1.EffectBasePoints", 35 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1792 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 29 }, { "eff2.EffectBasePoints", 45 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 3 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 324: 26 fields, fnv 93c3c97a
                { 324, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 13 }, { "eff0.EffectBonusCoefficient", 1049146425 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 26364 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 26364: 26 fields, fnv f29e2e12
                { 26364, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 13 }, { "eff0.EffectBonusCoefficient", 1049146425 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 8227: 26 fields, fnv 86f027a1
                { 8227, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5950 }, { "eff0.EffectMiscValue_1", 63 }, { "eff0.ImplicitTarget_0", 44 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 52109: 26 fields, fnv 76cd4814
                { 52109, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 317 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.EffectRadiusIndex_0", 23 }, { "eff0.EffectRadiusIndex_1", 23 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 5675: 26 fields, fnv ac229b37
                { 5675, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3573 }, { "eff0.EffectMiscValue_1", 82 }, { "eff0.ImplicitTarget_0", 42 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 5677: 26 fields, fnv 4c6e0e8a
                { 5677, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 85 }, { "eff0.EffectBasePoints", 16 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 23 }, { "eff0.EffectRadiusIndex_1", 23 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 3738: 26 fields, fnv f409b3b0
                { 3738, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 15447 }, { "eff0.EffectMiscValue_1", 83 }, { "eff0.ImplicitTarget_0", 43 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 2895: 26 fields, fnv 85ee716c
                { 2895, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 65 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 23 }, { "eff0.EffectRadiusIndex_1", 23 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 5730: 26 fields, fnv 56994541
                { 5730, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3579 }, { "eff0.EffectMiscValue_1", 81 }, { "eff0.EffectRealPointsPerLevel", 1077936128 }, { "eff0.ImplicitTarget_0", 41 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 5728: 49 fields, fnv 00fc4c1d
                { 5728, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 23 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 5729 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 42 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 39796 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 5729: 26 fields, fnv 7713b7c4
                { 5729, { { "eff0.present", 1 }, { "eff0.Effect", 63 }, { "eff0.EffectBasePoints", 22 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 39796: 26 fields, fnv 67da24d9
                { 39796, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 55328: 49 fields, fnv a57af896
                { 55328, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectBasePoints", 21 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 27 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 55277: 26 fields, fnv e2c2a20f
                { 55277, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 450 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 63298: 26 fields, fnv b20d45bb
                { 63298, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7801 }, { "eff0.EffectSpellClassMask.Flags", 140737488355328 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 18350: 28820's and 38443's trigger, absent from the 4.3.4 data
                { 18350, { { "absent", 1 } } },
            };
            return prints;
        }

        /**
         * S1663 `shaman-item-spells-moved`: a level 85 dwarf shaman (the crit aura at -100). Each step is a wait whose act reads
         * what the step before left and puts the next one on:
         *  1. 28820 put on him, as the GM aura command puts it, with no Lightning Shield (324);
         *  2. reads whether 28820 is still on him (its first tick, after 5 s, takes it off a unit that holds no Lightning
         *     Shield), then puts 324 and 28820 on him;
         *  3. reads 28820 again (kept by the second tick) and takes both off, then drops four totems (a fire, an earth, a water
         *     and an air totem) and puts 38443 on him;
         *  4. reads whether all four totem slots are used and whether 38437 is on him (cast at the first tick, after 3 s), and
         *     ends the totems.
         * The same rows of the 3.3.5 trigger-spell switch moved to the shaman's item-spell file unchanged: both trees record the
         * same line.
         *
         * `itemSpells`: `itemSpells=without=<28820 held after its tick without 324>,with=<held after it with 324>,slots=<all
         * four used>,mastery=<38437 held>`. OK at `without=0,with=1,slots=1,mastery=1`.
         */
        class ShamanItemSpells : public ShamanProofScenario
        {
        public:
            ShamanItemSpells() : ShamanProofScenario("shaman-item-spells-moved", 1663, "itemSpells") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kTickMs), Wait(kTickMs), Wait(kTickMs), Wait(kReadMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = PrintsFor({});
                prints.insert(prints.end(), ItemSpellsPrints().begin(), ItemSpellsPrints().end());
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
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
                switch (k)
                {
                    case 0:
                        PutAura(p, kLightningShieldSet, p);
                        reads["put"] = Holds(p, kLightningShieldSet);
                        m_rec.Note("28820 put on him with no Lightning Shield: " + HolderOf(p, kLightningShieldSet));
                        break;
                    case 1:
                        reads["without"] = Holds(p, kLightningShieldSet);
                        m_rec.Note("after its tick, 28820 on him: " + HolderOf(p, kLightningShieldSet));
                        PutAura(p, kLightningShield, p);
                        PutAura(p, kLightningShieldSet, p);
                        reads["put"] = Holds(p, kLightningShield) && Holds(p, kLightningShieldSet) ? 1 : 0;
                        m_rec.Note("324 and 28820 put on him: " + HolderOf(p, kLightningShield) + " and " + HolderOf(p, kLightningShieldSet));
                        break;
                    case 2:
                        reads["with"] = Holds(p, kLightningShieldSet);
                        reads["shield"] = Holds(p, kLightningShield);
                        m_rec.Note("after its tick, 28820 on him: " + HolderOf(p, kLightningShieldSet) + ", 324: " + HolderOf(p, kLightningShield));
                        p->Auras().RemoveAurasDueToSpell(kLightningShieldSet);
                        p->Auras().RemoveAurasDueToSpell(kLightningShield);
                        for (uint32 const summon : { kFlametongueTotemSpell, kManaSpringTotemSpell, kWrathOfAirTotemSpell,
                                                     kStoneclawTotemSpell })
                        {
                            DropTotem(*p, summon);
                        }
                        PutAura(p, kTotemicMasterySet, p);
                        reads["put"] = Holds(p, kTotemicMasterySet);
                        m_rec.Note("four totems dropped, 38443 put on him: all four slots " + std::string(p->IsAllTotemSlotsUsed() ? "used" : "not all used"));
                        break;
                    case 3:
                        reads["slots"] = p->IsAllTotemSlotsUsed() ? 1 : 0;
                        reads["mastery"] = Holds(p, kTotemicMastery);
                        m_rec.Note("after its tick: all four slots " + std::string(reads["slots"] ? "used" : "not all used") + ", 38437 on him: " +
                                   HolderOf(p, kTotemicMastery));
                        EndTotems(p);
                        p->Auras().RemoveAurasDueToSpell(kTotemicMasterySet);
                        p->Auras().RemoveAurasDueToSpell(kTotemicMastery);
                        break;
                    default:
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run)";
                }
                int64 const without = Kept(st, 1, "without");
                int64 const with = Kept(st, 2, "with");
                int64 const slots = Kept(st, 3, "slots");
                int64 const mastery = Kept(st, 3, "mastery");
                bool const staged = Kept(st, 0, "put") == 1 && Kept(st, 1, "put") == 1 && Kept(st, 2, "shield") == 1 && Kept(st, 2, "put") == 1;
                bool const ok = staged && without == 0 && with == 1 && slots == 1 && mastery == 1;
                std::string const line = "without=" + std::to_string(without) + ",with=" + std::to_string(with) + ",slots=" + std::to_string(slots) +
                                         ",mastery=" + std::to_string(mastery);
                std::string const detail =
                    "the set spell Lightning Shield (28820) takes itself off its holder at its tick when he holds no Lightning Shield (324) "
                    "and stays when he holds one; Totemic Mastery (38443) casts 38437 on its holder while all four of his totem slots are used" +
                    std::string(staged ? "" : "; the staging did not hold (an aura was not put on him)");
                return line + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kLightningShield = 324;
            static constexpr uint32 kLightningShieldSet = 28820;
            static constexpr uint32 kTotemicMasterySet = 38443;
            static constexpr uint32 kTotemicMastery = 38437;
            static constexpr uint32 kFlametongueTotemSpell = 8227;
            static constexpr uint32 kManaSpringTotemSpell = 5675;
            static constexpr uint32 kWrathOfAirTotemSpell = 3738;
            static constexpr uint32 kStoneclawTotemSpell = 5730;
            static constexpr uint32 kTickMs = 6500;                ///< 28820's tick comes every 5 s
            static constexpr uint32 kReadMs = 1000;
            static constexpr uint32 kSteps = 4;
        };

        /// The fingerprints of Stormstrike (17364) with its two weapon hits (32175, 32176), the old Skyshatter set's bonus (38432)
        /// and the Agility buff it gives (38430), as prints.py writes them from the client data; the stage's holders come with the
        /// stage.
        std::vector<SpellPrint> const& StormstrikeSetPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 17364: 72 fields, fnv 1dd9e448
                { 17364, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 308 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectSpellClassMask.Flags", 1049603 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 32175 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 32176 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                // 32175: 26 fields, fnv b4df0a15
                { 32175, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 225 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 32176: 26 fields, fnv b4df0a15
                { 32176, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 225 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 38432: 26 fields, fnv 4769f4de
                { 38432, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 112 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5634 }, { "eff0.EffectSpellClassMask.Flags", 68719476736 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 38430: 26 fields, fnv cf5ec2cf
                { 38430, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 29 }, { "eff0.EffectBasePoints", 35 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1702 `shaman-stormstrike-set-bonus`: the Enhancement stage (a level 85 dwarf shaman at 3000 spell power, the crit aura at
         * -100, Stormstrike known) and a Camel 3 yards ahead. Step 1 puts the set bonus (38432) on him by call with him as its caster
         * and casts Stormstrike (17364) at the Camel, triggered, with its cooldown taken off him by call; step 2 reads what that
         * left (his 38430 holder, its amount and its duration), takes 38432 and 38430 off him and casts Stormstrike again; its read
         * finds 38430 absent. Steps (2.4 s):
         *  1. the set bonus on him, a Stormstrike;
         *  2. the read of the buff, the set bonus off, a second Stormstrike.
         *
         * `stormstrikeSet`: `buff=<0 | 1/<amount of 38430's effect 0>>,plain=<38430 held after the second Stormstrike>`. The client's
         * rule: 38432 gives its holder 38430 (+35 Agility for 12 s) with each Stormstrike; with no 38432 a Stormstrike gives none.
         * OK at `buff=1/35,plain=0` with the buff's duration 12000 ms. The old arm of the effect handler sat on a Stormstrike
         * effect the spell 17364 no longer carries and never ran: BUG at `buff=0,plain=0`.
         */
        class ShamanStormstrikeSetBonus : public EnhancementProofScenario
        {
        public:
            ShamanStormstrikeSetBonus() : EnhancementProofScenario("shaman-stormstrike-set-bonus", 1702, "stormstrikeSet") {}

        protected:
            float TargetDistance() const override { return 3.0f; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kStepMs), Wait(kStepMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = EnhancementPrintsFor({});
                prints.insert(prints.end(), StormstrikeSetPrints().begin(), StormstrikeSetPrints().end());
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
                    reads["buff"] = Holds(p, kStormpower);
                    reads["amount"] = AmountOf(p, kStormpower, EFFECT_INDEX_0);
                    reads["duration"] = HolderDuration(p, kStormpower);
                    m_rec.Note("at the read: 38430 " + std::string(reads["buff"] ? "held" : "not held") + ", amount " + std::to_string(reads["amount"]) +
                               ", duration " + std::to_string(reads["duration"]) + " ms");
                    return;
                }
                reads["ran"] = 1;
                camel->SetHealth(camel->GetMaxHealth());
                if (k == 0)
                {
                    PutAura(p, kSetBonus, p);
                    reads["set"] = Holds(p, kSetBonus);
                    m_rec.Note("38432 put on him with him as its caster: " + HolderOf(p, kSetBonus));
                }
                else
                {
                    p->Auras().RemoveAurasDueToSpell(kSetBonus);
                    p->Auras().RemoveAurasDueToSpell(kStormpower);
                    reads["set"] = Holds(p, kSetBonus);
                    reads["cleared"] = Holds(p, kStormpower) ? 0 : 1;
                    m_rec.Note("38432 and 38430 taken off him: " + HolderOf(p, kSetBonus) + ", " + HolderOf(p, kStormpower));
                }
                ClearStrikeCooldowns(*p);
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                p->CastSpell(camel, kStormstrike, true);
                m_rec.Note("he casts " + U(kStormstrike) + " at the Camel, triggered");
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                bool const staged = Kept(st, 0, "set") == 1 && Kept(st, 1, "set") == 0 && Kept(st, 1, "cleared") == 1;
                int64 const buff = Kept(st, 0, "buff");
                int64 const plain = Kept(st, 1, "buff");
                bool const ok = staged && buff == 1 && Kept(st, 0, "amount") == kAgility && Kept(st, 0, "duration") == kDurationMs && plain == 0;
                std::string const value = "buff=" + (buff == 1 ? "1/" + std::to_string(Kept(st, 0, "amount")) : std::string("0")) + ",plain=" + std::to_string(plain);
                std::string const detail =
                    "a Stormstrike of a shaman who holds the old set's bonus (38432) gives him Stormpower (38430: +35 Agility for 12 s, here " +
                    std::to_string(Kept(st, 0, "duration")) + " ms) and one of a shaman without it gives none; the staging held: " + (staged ? "yes" : "no");
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kSetBonus = 38432;             ///< the set bonus: an override-class-scripts aura on Stormstrike
            static constexpr uint32 kStormpower = 38430;           ///< its buff: +35 Agility for 12 s
            static constexpr int64 kAgility = 35;
            static constexpr int64 kDurationMs = 12000;
            static constexpr uint32 kStepMs = 2400;
            static constexpr uint32 kSteps = 2;
        };

        /// The fingerprints of what the heal scenario (1739) reaches, as prints.py writes them from the client data: Healing
        /// Surge (8004), the set spells of The Ten Storms (23551, 23552 with its hit 27635), The Earthfury (23572 with the
        /// energize 23571) and The Earthshatterer (28823 with its four buffs 28824 to 28827), and the two triggers the 4.3.4 data
        /// lacks (18350, 26545), and Precision (13843), which he holds for the free shield's hit.
        std::vector<SpellPrint> const& SetBonusHealsPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 8004: 26 fields, fnv a93c29ef
                { 8004, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 161 }, { "eff0.EffectBonusCoefficient", 1056394183 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 25 }, { "eff0.EffectRealPointsPerLevel", 1071225242 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 23551: 26 fields, fnv b4bc121b
                { 23551, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 192 }, { "eff0.EffectTriggerSpell", 18350 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 13843: 49 fields, fnv c66a1548
                { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 18350: 23551's and 23572's trigger, absent from the 4.3.4 data
                { 18350, { { "absent", 1 } } },
                // 23552: 26 fields, fnv f73a1eac
                { 23552, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 26545 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 26545: 23552's trigger, absent from the 4.3.4 data
                { 26545, { { "absent", 1 } } },
                // 27635: 26 fields, fnv dbd3185b
                { 27635, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectBonusCoefficient", 1049146425 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 23572: 26 fields, fnv 94fcb7f7
                { 23572, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 128 }, { "eff0.EffectTriggerSpell", 18350 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 23571: 26 fields, fnv 183b2e3e
                { 23571, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 28823: 26 fields, fnv 29e07b28
                { 28823, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 4096 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 28824: 26 fields, fnv 86e9f468
                { 28824, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectAura", 85 }, { "eff0.EffectBasePoints", 35 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 28825: 49 fields, fnv 93aba2cc
                { 28825, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectAura", 13 }, { "eff0.EffectBasePoints", 80 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 135 }, { "eff1.EffectBasePoints", 80 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 28826: 49 fields, fnv 002085e2
                { 28826, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectAura", 99 }, { "eff0.EffectBasePoints", 140 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 124 }, { "eff1.EffectBasePoints", 140 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 28827: 26 fields, fnv 1347280f
                { 28827, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectAura", 22 }, { "eff0.EffectBasePoints", 700 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1739 `shaman-set-bonuses-heals`: a level 85 dwarf shaman at 3000 spell power (the crit aura at -100) who knows Healing
         * Surge (8004), a friend (a level 85 mage in his group, 4 yards to his side) and a Camel 3 yards ahead. Each of the first
         * 70 steps (0.5 s) takes the friend's two answers of the step before off him (the free shield 23552 and the buff 28825),
         * sets his health to half, and casts Healing Surge at him, triggered; the read of that step finds what the heal's procs
         * left. The first step puts the three set bonuses on the shaman (The Ten Storms' 23551, The Earthfury's 23572, The
         * Earthshatterer's 28823, with him as their caster). The 71st puts the free shield (23552) on him and takes the other three
         * off him; the 72nd is the Camel's swing at him. Steps:
         *  1-70. a Healing Surge at the friend, half-health first;
         *  71. 23552 on him with its three charges;
         *  72. the Camel's swing.
         *
         * `setHeals`: `shield=<heals after which the friend held 23552>/70,surge=<heals after which 23571 energized him>/70:<the
         * amount of the energize>,power=<heals after which the friend held 28825>/70,free=<27635 hits on the Camel>/<their
         * damage>,charges=<the charges 23552 holds after the swing>`. The client's rules: 23551 (25 percent) gives the healed
         * unit the free shield (23552); 23572 (25 percent) energizes him by 35 percent of the heal's base cost, the heal's
         * percent (Healing Surge 27) of his base mana; 28823 (10 percent) gives a mage the damage and healing buff (28825); the
         * free shield's hit on the one who strikes him is 27635 for 50 plus its coefficient (effect 0's, from the data) of his
         * nature spell power, the want read in the act from his own done reckoning as scenario 1688 reads its wants (within 1, no
         * crit), and drops one of its three charges. Precision (13843) is put
         * on him so that the hit cannot miss, and the Camel swings at him up to three times, 3.2 s apart (the shield's proc cooldown
         * is 3 s); the judge takes the first swing after which the shield holds fewer than three charges. OK at
         * `shield>=1,surge>=1 with the amount the rule gives,power>=1,free=1/<the wanted amount>,charges=2`. The master reads the
         * flat cost field of the heal, which is 0 for every 4.3.4 heal: BUG at `surge=<n>/70:0`. If no swing lands the line reads
         * BUG at `free=0/0,charges=3`, which proves nothing about the rows.
         */
        class ShamanSetBonusesHeals : public ShamanProofScenario
        {
        public:
            ShamanSetBonusesHeals() : ShamanProofScenario("shaman-set-bonuses-heals", 1739, "setHeals") {}

        protected:
            float TargetDistance() const override { return 3.0f; }
            std::vector<uint32> Spells() const override { return { kHealingSurge }; }
            bool Heals() const override { return true; }

            void AfterStage(Player& p) override
            {
                ShamanProofScenario::AfterStage(p);
                bool const here = StageFriend(p, kFriendYards);
                m_rec.Note(std::string("the friend ") + (here ? "spawned" : "not spawned") + ", in his group");
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kCasts + 1; ++k)
                {
                    steps.push_back(Wait(kBeatMs));
                }
                for (uint32 i = 0; i < kSwings; ++i)
                {
                    steps.push_back(SwingAt(1000, kSwingMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = PrintsFor({});
                prints.insert(prints.end(), SetBonusHealsPrints().begin(), SetBonusHealsPrints().end());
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
                    if (k < kCasts)
                    {
                        std::string const amounts = EnergizeAmounts(k, kManaSurgeEnergize);
                        reads["shield"] = Holds(Friend(), kFreeShield);
                        reads["power"] = Holds(Friend(), kPowerBuff);
                        reads["surge"] = amounts.empty() ? 0 : 1;
                        reads["amount"] = amounts.empty() ? -1 : int64(std::atoll(amounts.c_str()));
                    }
                    else if (k == kSteps - 1)
                    {
                        LeaveTheGroup(p);
                    }
                    return;
                }
                reads["ran"] = 1;
                if (k < kCasts)
                {
                    Player* friendPlayer = Friend();
                    reads["friend"] = friendPlayer ? 1 : 0;
                    if (!friendPlayer)
                    {
                        return;
                    }
                    if (k == 0)
                    {
                        PutAura(p, kTenStormsSet, p);
                        PutAura(p, kEarthfurySet, p);
                        PutAura(p, kEarthshattererSet, p);
                        reads["put"] = Holds(p, kTenStormsSet) && Holds(p, kEarthfurySet) && Holds(p, kEarthshattererSet) ? 1 : 0;
                        // 35 percent of the heal's percent of his base mana, as the client's text gives it
                        SpellEntry const* heal = sSpellStore.LookupEntry(kHealingSurge);
                        reads["percent"] = heal ? int64(heal->GetManaCostPercentage()) : 0;
                        reads["expect"] = int64(uint64(p->GetCreateMana()) * uint64(reads["percent"]) * 35 / 10000);
                        m_rec.Note("23551, 23572 and 28823 put on him with him as their caster: " + std::string(reads["put"] ? "held" : "not held"));
                    }
                    friendPlayer->Auras().RemoveAurasDueToSpell(kFreeShield);
                    friendPlayer->Auras().RemoveAurasDueToSpell(kPowerBuff);
                    HalveFriend();
                    p->CastSpell(friendPlayer, kHealingSurge, true);
                    return;
                }
                if (k == kPutStep)
                {
                    p->Auras().RemoveAurasDueToSpell(kTenStormsSet);
                    p->Auras().RemoveAurasDueToSpell(kEarthfurySet);
                    p->Auras().RemoveAurasDueToSpell(kEarthshattererSet);
                    if (!p->Auras().HasAura(kPrecision))
                    {
                        PutAura(p, kPrecision, p);
                    }
                    PutAura(p, kFreeShield, p);
                    // what his own done reckoning makes of 27635's 50 at the Camel (its coefficient times his nature spell power,
                    // truncated as the engine adds it), as scenario 1688 reads its wants
                    SpellEntry const* hit = sSpellStore.LookupEntry(kFreeShieldHit);
                    reads["want"] = hit && camel ? int64(p->Combat().SpellDamageBonusDone(camel, hit, kFreeShieldBase, SPELL_DIRECT_DAMAGE)) : 0;
                    reads["charges"] = ChargesOf(p);
                    m_rec.Note("the three set bonuses off him, 23552 put on him: " + std::to_string(reads["charges"]) + " charges");
                    return;
                }
                reads["charges"] = ChargesOf(p);
                reads["dropped"] = reads["charges"] > 0 && reads["charges"] < kShieldCharges ? 1 : 0;
                m_rec.Note("the Camel's swing: 23552 holds " + std::to_string(reads["charges"]) + " charges");
                bool const earlier = DroppedStep(st, k) != kSteps;
                if (reads["dropped"] || earlier || k == kSteps - 1)
                {
                    p->Auras().RemoveAurasDueToSpell(kFreeShield);
                }
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                uint32 shield = 0, surge = 0, power = 0;
                bool sameAmount = true;
                int64 amount = -1;
                for (uint32 k = 0; k < kCasts; ++k)
                {
                    shield += Kept(st, k, "shield") == 1 ? 1 : 0;
                    power += Kept(st, k, "power") == 1 ? 1 : 0;
                    if (Kept(st, k, "surge") == 1)
                    {
                        ++surge;
                        int64 const seen = Kept(st, k, "amount");
                        sameAmount = sameAmount && (amount < 0 || seen == amount);
                        amount = seen;
                    }
                }
                uint32 const dropStep = DroppedStep(st, kSteps);
                uint32 const freeStep = dropStep < kSteps ? dropStep : kSteps - 1;
                std::vector<HitLog> const hits = HitLogsOf(freeStep, kFreeShieldHit);
                int64 const want = Kept(st, kPutStep, "want");
                int64 const expect = Kept(st, 0, "expect");
                bool const staged = Kept(st, 0, "put") == 1 && Kept(st, 0, "friend") == 1 && Kept(st, kPutStep, "charges") == kShieldCharges &&
                                    expect > 0;
                bool const surgeOk = surge >= 1 && sameAmount && amount > 0 && InBand(uint32(amount), uint32(expect), uint32(expect));
                bool const freeOk = dropStep < kSteps && hits.size() == 1 && want > 0 && !hits[0].crit &&
                                    InBand(hits[0].damage, uint32(want) - 1, uint32(want) + 1) &&
                                    Kept(st, dropStep, "charges") == kShieldCharges - 1;
                bool const ok = staged && shield >= 1 && surgeOk && power >= 1 && freeOk;
                std::string const line = "shield=" + U(shield) + "/" + U(kCasts) + ",surge=" + U(surge) + "/" + U(kCasts) + ":" +
                                         std::to_string(amount < 0 ? 0 : amount) + ",power=" + U(power) + "/" + U(kCasts) + ",free=" +
                                         U(uint32(hits.size())) + "/" + (hits.empty() ? std::string("0") : U(hits[0].damage)) + ",charges=" +
                                         std::to_string(Kept(st, freeStep, "charges"));
                std::string const detail =
                    "a Healing Surge (8004) of a shaman who holds The Ten Storms' bonus (23551) gives the healed unit the free Lightning Shield (23552), "
                    "one of a holder of The Earthfury's (23572) energizes him by 35 percent of the heal's base cost (here " + std::to_string(expect) +
                    ", 35 percent of " + std::to_string(Kept(st, 0, "percent")) + " percent of his base mana), one of a holder of The Earthshatterer's (28823) "
                    "gives a mage 28825, and the free shield hits the one who strikes its holder for " + std::to_string(want) +
                    " (27635: " + U(uint32(kFreeShieldBase)) + " and its share of his nature spell power) and drops a charge; the staging held: " + (staged ? "yes" : "no");
                return line + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kHealingSurge = 8004;
            static constexpr uint32 kTenStormsSet = 23551;
            static constexpr uint32 kFreeShield = 23552;
            static constexpr uint32 kFreeShieldHit = 27635;
            static constexpr uint32 kEarthfurySet = 23572;
            static constexpr uint32 kManaSurgeEnergize = 23571;
            static constexpr uint32 kEarthshattererSet = 28823;
            static constexpr uint32 kPowerBuff = 28825;                ///< the buff of a mage or a warlock
            static constexpr uint32 kFreeShieldBase = 50;
            static constexpr uint32 kPrecision = 13843;                ///< +6 percent spell hit: the free shield's hit cannot miss
            static constexpr uint32 kSwings = 3;
            static constexpr uint32 kSwingMs = 3200;                   ///< clears the free shield's 3000 ms proc cooldown
            static constexpr int64 kShieldCharges = 3;
            static constexpr uint32 kCasts = 70;
            static constexpr uint32 kPutStep = kCasts;
            static constexpr uint32 kSteps = kCasts + 1 + kSwings;
            static constexpr uint32 kBeatMs = 500;
            static constexpr float kFriendYards = 4.0f;

            /// The first swing step before step `before` after which the shield held fewer than three charges; kSteps for none.
            static uint32 DroppedStep(St const& st, uint32 before)
            {
                for (uint32 k = kPutStep + 1; k < before && k < kSteps; ++k)
                {
                    if (Kept(st, k, "dropped") == 1)
                    {
                        return k;
                    }
                }
                return kSteps;
            }

            /// The charges of the holder of the free shield he holds; 0 for no holder.
            static int64 ChargesOf(Player* p)
            {
                SpellAuraHolder* holder = p->Auras().GetSpellAuraHolder(kFreeShield);
                return holder ? int64(holder->GetAuraCharges()) : 0;
            }
        };

        /// The fingerprints of what the nuke scenario (1740) reaches, as prints.py writes them from the client data: Lightning
        /// Bolt (403), Lava Burst (51505), Flame Shock (8050), Chain Heal (1064), what the Elemental stage puts on him (Precision
        /// 13843, the tree's primary spells 60188 and 62099, and the overload mastery 77222 its first talent teaches, at a
        /// chance of 0 without the Mastery passive), the Tier 6 trinket (40463 with 40465 and 40466) and the T8 and T9
        /// Elemental and T10 Restoration bonuses (64928, 67228, 70808) with what they cast (64930, 71824, 70809).
        std::vector<SpellPrint> const& SetBonusNukesPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 403: 26 fields, fnv f4bb39fb
                { 403, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectBonusCoefficient", 1060554932 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.EffectRealPointsPerLevel", 1053609165 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 51505: 26 fields, fnv a7771e5a
                { 51505, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1011 }, { "eff0.EffectBonusCoefficient", 1059112092 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 279 }, { "eff0.EffectRealPointsPerLevel", 1084647014 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 8050: 49 fields, fnv 82ea7a2a
                { 8050, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 21 }, { "eff0.EffectBonusCoefficient", 1046160081 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1061997773 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 3 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectBasePoints", 7 }, { "eff1.EffectBonusCoefficient", 1036831949 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 1064: 26 fields, fnv 49ad2047
                { 1064, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 319 }, { "eff0.EffectBonusCoefficient", 1051931443 }, { "eff0.EffectChainAmplitude", 1060320051 }, { "eff0.EffectChainTargets", 4 }, { "eff0.EffectDieSides", 49 }, { "eff0.EffectRealPointsPerLevel", 1075838976 }, { "eff0.ImplicitTarget_0", 45 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 13843: 49 fields, fnv c66a1548
                { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 60188: 49 fields, fnv 480072b3
                { 60188, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 15 }, { "eff0.EffectSpellClassMask.Flags", 1178679974560771 }, { "eff0.EffectSpellClassMask.Flags2", 2654208 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -3000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 11 }, { "eff1.EffectSpellClassMask.Flags", 2 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 62099: 72 fields, fnv 6ebbb652
                { 62099, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 24 }, { "eff0.EffectSpellClassMask.Flags", 17592186044419 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 27 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 24 }, { "eff1.EffectSpellClassMask.Flags2", 32768 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 107 }, { "eff2.EffectBasePoints", -500 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 10 }, { "eff2.EffectSpellClassMask.Flags", 17592186044419 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 77222: 49 fields, fnv ee333e33
                { 77222, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1073741824 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 18 }, { "eff0.EffectSpellClassMask.Flags2", 32768 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 200 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 40463: 26 fields, fnv 6533e3c7
                { 40463, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 64 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 40465: 26 fields, fnv acf8b7b2
                { 40465, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 170 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 40466: 26 fields, fnv 023f1495
                { 40466, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 99 }, { "eff0.EffectBasePoints", 275 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 64928: 26 fields, fnv c62becfa
                { 64928, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 22 }, { "eff0.EffectSpellClassMask.Flags", 268435456 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 64930: 26 fields, fnv ec5a2be1
                { 64930, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 67228: 26 fields, fnv 7d89e9a2
                { 67228, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 17592186044416 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 71824: 26 fields, fnv ec5a2be1
                { 71824, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 70808: 26 fields, fnv 54f2d9cc
                { 70808, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 70809: 26 fields, fnv 56a7aaf5
                { 70809, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 8 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1740 `shaman-set-bonuses-nukes`: the Elemental stage (a level 85 dwarf shaman at 3000 spell power with one point in the
         * Elemental tree and Precision, his crit at -100 unless a step sets it to certain, no mastery rating staged), a friend (a
         * level 85 mage in his group, 4 yards to his side, at half health) and a Camel ten yards ahead. Every act is his
         * triggered cast, the Camel's health set to its maximum first. Steps:
         *  1-50 (0.6 s). 40463 on him (the first step), a Lightning Bolt at the Camel, no crit each;
         *  51-53 (2.2 s). 40463 off him, 64928 on him, a Lightning Bolt that crits; its two ticks of 64930 are read in these three;
         *  54-58. 64928 off him, 67228 on him, Flame Shock (8050, put on the Camel by call) and a Lava Burst; the three ticks of
         *         71824 are read in these five;
         *  59-63. 67228 off him, the two of them out of the group (which widens the jump set; the chain stays on the friend because
         *         he is the only one hurt, the shaman being at full health), the friend at half health, 70808 on him, a Chain Heal at
         *         the friend that crits, his crit then taken off him again so that the heal over time's ticks do not crit; the three
         *         ticks of 70809 are read in these five;
         *  64. the read.
         * The Stormstrike branch of 40463: the leaf is unit-tested; no scenario reaches it (the stage has no Stormstrike).
         *
         * `setNukes`: `energy=<heals of 40465 on him>/50,electrified=<ticks of 64930 at the rule>/2:<ok|off>,burn=<ticks of
         * 71824 at the rule>/3:<ok|off>,chained=<ticks of 70809 at the rule>/3:<ok|off>`. The rules: 40463 gives 170 mana (40465)
         * on 15 percent of his Lightning Bolts; 64928 casts 64930 for 8 percent of a crit's damage over its two ticks; 67228
         * casts 71824 for 10 percent of a Lava Burst's damage over its three; 70808 casts 70809 on the healed unit for 25
         * percent of a crit Chain Heal over its three, each tick `int32(percent * amount / 100) / ticks`. OK on both trees (moved
         * unchanged).
         */
        class ShamanSetBonusesNukes : public ElementalProofScenario
        {
        public:
            ShamanSetBonusesNukes() : ElementalProofScenario("shaman-set-bonuses-nukes", 1740, "setNukes") {}

        protected:
            std::vector<uint32> Spells() const override { return { kLightningBolt, kLavaBurstSpell, kFlameShock, kChainHeal }; }
            bool Heals() const override { return true; }

            void AfterStage(Player& p) override
            {
                ElementalProofScenario::AfterStage(p);
                bool const here = StageFriend(p, kFriendYards);
                m_rec.Note(std::string("the friend ") + (here ? "spawned" : "not spawned") + ", in his group");
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(k < kBolts ? kBeatMs : kPhaseMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = PrintsFor({});
                prints.insert(prints.end(), SetBonusNukesPrints().begin(), SetBonusNukesPrints().end());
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
                    if (k == kSteps - 1)
                    {
                        p->Auras().RemoveAurasDueToSpell(kChainedBonus);
                        LeaveTheGroup(p);
                    }
                    return;
                }
                reads["ran"] = 1;
                if (k == kSteps - 1)
                {
                    return;
                }
                if (!camel)
                {
                    reads["camel"] = 0;
                    return;
                }
                reads["camel"] = 1;
                camel->SetHealth(camel->GetMaxHealth());
                HalfMana(*p);
                if (k < kBolts)
                {
                    if (k == 0)
                    {
                        PutPrecision(*p);
                        PutAura(p, kTrinket, p);
                        SetCrit(*p, false);
                        reads["put"] = Holds(p, kTrinket);
                        m_rec.Note("40463 put on him with him as its caster: " + std::string(reads["put"] ? "held" : "not held") + "; no crit");
                    }
                    p->CastSpell(camel, kLightningBolt, true);
                    return;
                }
                if (k == kElectrifiedStep)
                {
                    p->Auras().RemoveAurasDueToSpell(kTrinket);
                    PutAura(p, kElectrifiedBonus, p);
                    SetCrit(*p, true);
                    reads["percent"] = AmountOf(p, kElectrifiedBonus, EFFECT_INDEX_0);
                    m_rec.Note("64928 put on him, his crit certain: its percent " + std::to_string(reads["percent"]));
                    p->CastSpell(camel, kLightningBolt, true);
                }
                else if (k == kBurnStep)
                {
                    p->Auras().RemoveAurasDueToSpell(kElectrifiedBonus);
                    PutAura(p, kBurnBonus, p);
                    reads["percent"] = AmountOf(p, kBurnBonus, EFFECT_INDEX_0);
                    PutAura(camel, kFlameShock, p);
                    p->Casting().RemoveSpellCooldown(kLavaBurstSpell, true);
                    m_rec.Note("67228 put on him: its percent " + std::to_string(reads["percent"]) + "; Flame Shock put on the Camel, Lava Burst cast");
                    p->CastSpell(camel, kLavaBurstSpell, true);
                }
                else if (k == kChainedStep)
                {
                    p->Auras().RemoveAurasDueToSpell(kBurnBonus);
                    LeaveTheGroup(p);
                    Player* friendPlayer = Friend();
                    reads["friend"] = friendPlayer ? 1 : 0;
                    if (!friendPlayer)
                    {
                        return;
                    }
                    PutAura(p, kChainedBonus, p);
                    reads["percent"] = AmountOf(p, kChainedBonus, EFFECT_INDEX_0);
                    friendPlayer->SetHealth(friendPlayer->GetMaxHealth() / 2);
                    p->Casting().RemoveSpellCooldown(kChainHeal, true);
                    m_rec.Note("70808 put on him: its percent " + std::to_string(reads["percent"]) + "; the pair out of the group, Chain Heal cast at the friend, his crit taken off after it");
                    p->CastSpell(friendPlayer, kChainHeal, true);
                    SetCrit(*p, false);
                }
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                bool const staged = Kept(st, 0, "put") == 1 && Kept(st, kElectrifiedStep, "percent") == 8 && Kept(st, kBurnStep, "percent") == 10 &&
                                    Kept(st, kChainedStep, "percent") == 25 && Kept(st, kChainedStep, "friend") == 1;
                uint32 const energy = EnergizesIn(0, kBolts - 1, kTrinketEnergize);

                std::vector<HitLog> const bolts = HitLogsOf(kElectrifiedStep, kLightningBolt);
                std::string const electrified = Judge(bolts.size() == 1 && bolts[0].crit, bolts.empty() ? 0 : bolts[0].damage, 8, 2,
                                                      TicksOver(kElectrifiedStep, kBurnStep, kElectrified));
                std::vector<HitLog> const bursts = HitLogsOf(kBurnStep, kLavaBurstSpell);
                std::string const burn = Judge(bursts.size() == 1, bursts.empty() ? 0 : bursts[0].damage, 10, 3,
                                               TicksOver(kBurnStep, kChainedStep, kBurn));
                std::vector<uint32> heals;
                if (Player* friendPlayer = Friend())
                {
                    heals = HealsOn(kChainedStep, kChainHeal, friendPlayer->GetObjectGuid());
                }
                std::string const chained = Judge(heals.size() == 1, heals.empty() ? 0 : heals[0], 25, 3,
                                                  TicksOver(kChainedStep, kSteps - 1, kChainedHeal));

                bool const ok = staged && energy >= 1 && energy <= kBolts - 1 && Ok(electrified) && Ok(burn) && Ok(chained);
                std::string const line = "energy=" + U(energy) + "/" + U(kBolts) + ",electrified=" + electrified + ",burn=" + burn +
                                         ",chained=" + chained;
                std::string const detail =
                    "the Tier 6 trinket (40463) gives its holder 170 mana (40465) on some of his Lightning Bolts, and the T8 and T9 Elemental and T10 "
                    "Restoration bonuses (64928, 67228, 70808) cast their periodic spell (64930, 71824, 70809) for 8, 10 and 25 percent of the "
                    "crit Lightning Bolt, the Lava Burst and the crit Chain Heal, split over its two and three ticks; the staging held: " +
                    std::string(staged ? "yes" : "no");
                return line + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kLightningBolt = 403;
            static constexpr uint32 kFlameShock = 8050;
            static constexpr uint32 kChainHeal = 1064;
            static constexpr uint32 kTrinket = 40463;
            static constexpr uint32 kTrinketEnergize = 40465;
            static constexpr uint32 kElectrifiedBonus = 64928;
            static constexpr uint32 kElectrified = 64930;
            static constexpr uint32 kBurnBonus = 67228;
            static constexpr uint32 kBurn = 71824;
            static constexpr uint32 kChainedBonus = 70808;
            static constexpr uint32 kChainedHeal = 70809;
            static constexpr uint32 kBolts = 50;
            static constexpr uint32 kElectrifiedStep = kBolts;
            static constexpr uint32 kBurnStep = kElectrifiedStep + 3;
            static constexpr uint32 kChainedStep = kBurnStep + 5;
            static constexpr uint32 kSteps = kChainedStep + 5 + 1;
            static constexpr uint32 kBeatMs = 600;
            static constexpr uint32 kPhaseMs = 2200;
            static constexpr float kFriendYards = 4.0f;

            /// The ticks of `spell` he dealt or healed in the windows of steps `from` up to `to`.
            std::vector<uint32> TicksOver(uint32 from, uint32 to, uint32 spell) const
            {
                std::vector<uint32> all;
                for (uint32 k = from; k < to; ++k)
                {
                    std::vector<uint32> const ticks = TickAmounts(k, spell);
                    all.insert(all.end(), ticks.begin(), ticks.end());
                }
                return all;
            }

            /// `<ticks at the rule>/<count wanted>:<ok|off>` for a bonus of `percent` of an event of `amount` split over `count`
            /// ticks: ok when the event was one and every one of the `count` ticks is at the rule's amount.
            static std::string Judge(bool oneEvent, uint32 amount, int32 percent, uint32 count, std::vector<uint32> const& ticks)
            {
                uint32 const want = uint32(int32(percent * amount / 100) / int32(count));
                uint32 right = 0;
                for (size_t i = 0; i < ticks.size(); ++i)
                {
                    right += InBand(ticks[i], want, want) ? 1 : 0;
                }
                return U(right) + "/" + U(count) + ":" + (oneEvent && right == count && ticks.size() == count ? "ok" : "off");
            }

            static bool Ok(std::string const& judged)
            {
                return judged.size() >= 2 && judged.compare(judged.size() - 2, 2, "ok") == 0;
            }
        };
    }

    void RegisterShamanItemSpellsScenarios(Runner& r)
    {
        r.Register(new ShamanItemSpells());
        r.Register(new ShamanStormstrikeSetBonus());
        r.Register(new ShamanSetBonusesHeals());
        r.Register(new ShamanSetBonusesNukes());
    }
}
