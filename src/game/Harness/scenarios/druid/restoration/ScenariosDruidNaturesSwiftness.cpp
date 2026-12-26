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

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosDruidNaturesSwiftness.cpp
 * @brief Nature's Swiftness (2560): what spends its charge.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2560 `druid-natures-swiftness`: a level 85 night elf druid of the Restoration tree with 10000 spell power and
         * Harmony's 10 percent casts Nature's Swiftness (17116) as his client does, uses a trinket (58183, whose use
         * casts 91019), casts Rejuvenation (774) and then Healing Touch (5185) on himself. The trinket's aura and the
         * trinket are taken off him again before the Rejuvenation.
         *
         * `trinket=<held after the item use>,rejuv=<held after Rejuvenation>,cast=<Healing Touch's cast time>,
         * heal=<swift, plain or the number>`. The base is rolled (7211 to 8515, plus 8060 from spell power), so a heal
         * of 28251 to 30663 (x 1.85) reads `swift` and one of 20615 to 22376 (x 1.35) `plain`. OK at
         * `trinket=1,rejuv=1,cast=0,heal=swift`; BUG on a tree where any spell without a class mask spends the charge:
         * `trinket=0,rejuv=0,cast=3000,heal=plain`.
         */
        class DruidNaturesSwiftness : public DruidProofScenario
        {
        public:
            DruidNaturesSwiftness() : DruidProofScenario("druid-natures-swiftness", 2560, "druidNaturesSwiftness") {}

        protected:
            bool Heals() const override { return true; }

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kRestoration, { kSwiftness });
            }

            std::vector<uint32> KitSpells() const override { return { kRejuvenation, kHealingTouch }; }

            std::vector<Step> Steps() const override
            {
                return { WaitRead(kStepMs, kReadMs), WaitRead(kStepMs, kReadMs), WaitRead(kStepMs, kReadMs),
                         WaitRead(kLongStepMs, kLongReadMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 17116: 72 fields, fnv 0a932387
{ 17116, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 144115325783245409 }, { "eff0.EffectSpellClassMask.Flags2", 32768 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 144115188075855968 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", 50 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 22 }, { "eff2.EffectSpellClassMask.Flags", 64 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 91019: 49 fields, fnv bc04ab25
{ 91019, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectAura", 13 }, { "eff0.EffectBasePoints", 1926 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 917630 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 135 }, { "eff1.EffectBasePoints", 1926 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 774: 49 fields, fnv 4fb4315b
{ 774, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 8 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1040791372 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 189 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 4 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 5185: 26 fields, fnv 75b6df2a
{ 5185, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 36 }, { "eff0.EffectBonusCoefficient", 1062098436 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 15 }, { "eff0.EffectRealPointsPerLevel", 1061997773 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 339: 26 fields, fnv 73d36d68
{ 339, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 26 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 81097: 72 fields, fnv c1ec17d3
{ 81097, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 576 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 200 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 22 }, { "eff1.EffectSpellClassMask.Flags", 512 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", 30 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags", 1 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 16833: 49 fields, fnv 59b4dba3
{ 16833, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 527769339428864 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 3000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectSpellClassMask.Flags", 281474976710656 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 18562: 26 fields, fnv b2933cbe
{ 18562, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1057568588 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 85101: 26 fields, fnv 09f03e36
{ 85101, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 134 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 87305: 49 fields, fnv c86cfbce
{ 87305, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 432345572817502432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 22 }, { "eff1.EffectSpellClassMask.Flags", 288230444871188688 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 96429: 26 fields, fnv 05e31643
{ 96429, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 144115196665790688 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 77495: 49 fields, fnv a90c78e6
{ 77495, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBonusCoefficient", 1067450368 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 144115196665790560 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 125 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 100977: 49 fields, fnv 57682f0e
{ 100977, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 22 }, { "eff0.EffectSpellClassMask.Flags", 288230444871188688 }, { "eff0.EffectSpellClassMask.Flags2", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 128 }, { "eff1.EffectSpellClassMask.Flags2", 2 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (!Mark(st, k, atRead) || k >= kSteps || !p)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    reads["charge"] = Holds(p, kSwiftness);
                    if (k == 1)
                    {
                        p->Auras().RemoveAurasDueToSpell(kTrinketSpell);
                        if (Item* item = p->GetInventoryMgr().GetItemByEntry(kTrinket))
                        {
                            p->DestroyItem(item->GetBagSlot(), item->GetSlot(), true);
                        }
                    }
                    if (k == 2)
                    {
                        p->Auras().RemoveAurasDueToSpell(kRejuvenation);
                    }
                    if (k == 3)
                    {
                        std::vector<int64> const heals = HealsSince(m_rec, m_from, *p, kHealingTouch);
                        reads["heals"] = int64(heals.size());
                        reads["heal"] = heals.empty() ? 0 : heals.front();
                    }
                    return;
                }
                if (k == 0)
                {
                    reads["trinket"] = GiveItem(p, kTrinket) ? 1 : 0;
                    reads["staged"] = StageNumbers(*p) ? 1 : 0;
                    ReadyAgain(*p, kSwiftness);
                    CastAsClient(p, kSwiftness, p, 1);
                    return;
                }
                if (k == 1)
                {
                    ReadyAgain(*p, kTrinketSpell);
                    UseItemAsClient(p, kTrinket, kTrinketSpell, 2);
                    reads["used"] = Holds(p, kTrinketSpell);
                    return;
                }
                if (k == 2)
                {
                    ReadyAgain(*p, kRejuvenation);
                    CastAsClient(p, kRejuvenation, p, 3);
                    reads["went"] = Holds(p, kRejuvenation);
                    return;
                }
                reads["staged"] = StageNumbers(*p) ? 1 : 0;
                p->SetHealth(p->GetMaxHealth() / 10);
                ReadyAgain(*p, kHealingTouch);
                DropForced();
                Force(*p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                m_from = m_rec.Packets().size();
                CastAsClient(p, kHealingTouch, p, 4);
                Spell const* cast = p->Casting().GetCurrentSpell(CURRENT_GENERIC_SPELL);
                reads["cast"] = cast && cast->m_spellInfo->ID == kHealingTouch ? cast->GetCastTime() : 0;
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || Kept(st, 0, "trinket") != 1 || Kept(st, 0, "staged") != 1 ||
                    Kept(st, 0, "charge") != 1 || Kept(st, 1, "used") != 1 || Kept(st, 2, "went") != 1 ||
                    Kept(st, 3, "staged") != 1 || Kept(st, 3, "heals") != 1)
                {
                    return "INVALID(the trinket, the numbers, a cast or the heal did not hold)";
                }
                std::string const charges = "trinket=" + std::to_string(Kept(st, 1, "charge")) +
                                            ",rejuv=" + std::to_string(Kept(st, 2, "charge")) +
                                            ",cast=" + std::to_string(Kept(st, 3, "cast")) +
                                            ",heal=";
                int64 const heal = Kept(st, 3, "heal");
                std::string const size = heal >= 28251 && heal <= 30663 ? "swift"
                                         : heal >= 20615 && heal <= 22376 ? "plain" : std::to_string(heal);
                std::string const value = charges + size;
                return value + (value == "trinket=1,rejuv=1,cast=0,heal=swift" ? "(OK: " : "(BUG: ") +
                       "only a spell that Nature's Swiftness changes spends it)";
            }

        private:
            static constexpr uint32 kSwiftness = 17116;
            static constexpr uint32 kRejuvenation = 774;
            static constexpr uint32 kHealingTouch = 5185;
            static constexpr uint32 kTrinket = 58183;
            static constexpr uint32 kTrinketSpell = 91019;
            static constexpr uint32 kStepMs = 2500;
            static constexpr uint32 kReadMs = 1000;
            static constexpr uint32 kLongStepMs = 4500;
            static constexpr uint32 kLongReadMs = 4000;
            static constexpr size_t kSteps = 4;

            size_t m_from = 0;

            /// His spell power held to 10000 and Harmony's direct half (77495) held to 10 percent; false when either
            /// does not hold.
            static bool StageNumbers(Player& p)
            {
                SpellAuraHolder* harmony = p.Auras().GetSpellAuraHolder(77495);
                Aura* direct = harmony ? harmony->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
                if (!direct || !StageSpellPower(p, 10000))
                {
                    return false;
                }
                if (direct->GetModifier()->m_amount != 10)
                {
                    direct->SetModifierValue(10.0f);
                }
                return true;
            }
        };
    }

    void RegisterDruidNaturesSwiftnessScenarios(Runner& r)
    {
        r.Register(new DruidNaturesSwiftness());
    }
}
