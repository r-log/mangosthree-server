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
 * @file ScenariosShamanItemSpells.cpp
 * @brief The set spells of old shaman armor: Lightning Shield's (28820) and Totemic Mastery's (38443) ticks (1663) and the
 * Stormstrike set bonus's buff (1702).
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
                        p->RemoveAurasDueToSpell(kLightningShieldSet);
                        p->RemoveAurasDueToSpell(kLightningShield);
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
                        p->RemoveAurasDueToSpell(kTotemicMasterySet);
                        p->RemoveAurasDueToSpell(kTotemicMastery);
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
                    p->RemoveAurasDueToSpell(kSetBonus);
                    p->RemoveAurasDueToSpell(kStormpower);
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
    }

    void RegisterShamanItemSpellsScenarios(Runner& r)
    {
        r.Register(new ShamanItemSpells());
        r.Register(new ShamanStormstrikeSetBonus());
    }
}
