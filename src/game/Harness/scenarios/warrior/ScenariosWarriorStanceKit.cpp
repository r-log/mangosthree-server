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

#include "scenarios/warrior/WarriorScenarioHelpers.h"

#include <string>
#include <vector>

/**
 * @file ScenariosWarriorStanceKit.cpp
 * @brief The scenario of the warrior's stances (1801): the stance spells, their passives and shared cooldown, and the spells
 * a stance gates.
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of the three stances (2457, 71, 2458) and their passives (21156, 7376, 7381), Defensive State
        /// (5301, 5302 is absent), Victorious State (32215) and Victorious (32216), which a level 85 warrior holds or
        /// casts, and of the spells the scenario casts: Rend (772) and its tick (94009), Thunder Clap (6343), Hamstring
        /// (1715), Taunt (355), Whirlwind (1680) and its off-hand hit (44949), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& StancePrints()
        {
            static std::vector<SpellPrint> const prints =
            {
// 2457: 26 fields, fnv 3a66c6fa
{ 2457, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 17 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 71: 26 fields, fnv 2f549369
{ 71, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 18 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 2458: 26 fields, fnv aeb2da00
{ 2458, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 19 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 21156: 49 fields, fnv 545afa07
{ 21156, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 87 }, { "eff1.EffectBasePoints", -5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 7376: 49 fields, fnv c382d6bf
{ 7376, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 10 }, { "eff2.EffectBasePoints", 400 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 7381: 26 fields, fnv 806468e6
{ 7381, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5301: 49 fields, fnv de636d32
{ 5301, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 5302 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 49 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 32215: 26 fields, fnv 661fa801
{ 32215, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 32216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 32216: 26 fields, fnv ba87eed9
{ 32216, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 772: 26 fields, fnv c2ae2765
{ 772, { { "eff0.present", 1 }, { "eff0.Effect", 64 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 94009 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 94009: 26 fields, fnv f803906b
{ 94009, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 6343: 49 fields, fnv 5dd9ed53
{ 6343, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 14 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 342 }, { "eff1.EffectBasePoints", -20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 8 }, { "eff1.EffectRadiusIndex_1", 14 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 1715: 26 fields, fnv 5ca4e43e
{ 1715, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 355: 49 fields, fnv f85d673f
{ 355, { { "eff0.present", 1 }, { "eff0.Effect", 114 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 11 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 1680: 72 fields, fnv a49cb74a
{ 1680, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 46 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_1", 14 }, { "eff1.EffectRealPointsPerLevel", 1054682907 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectBasePoints", 6 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 44949 }, { "eff2.ImplicitTarget_0", 22 }, { "eff2.EffectIndex", 2 } } },
// 44949: 49 fields, fnv cde1b4d1
{ 44949, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 46 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_1", 14 }, { "eff1.EffectRealPointsPerLevel", 1054682907 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 5302: absent from the spell store
{ 5302, { { "absent", 1 } } },
            };
            return prints;
        }

        /**
         * S1801 `warrior-stance-kit`: a level 85 human warrior, taught the three stances and the five spells below, with
         * a Camel three yards ahead. He has no stance at the stage. His steps run in two parts, a step every 2.5 s:
         *  - the stance chain, each stance cast as the client casts it (the cast handler), the cooldown of the three stance
         *    spells taken off him by call before each, his rage set by call after the last: Battle, Defensive, Berserker, Battle,
         *    Berserker, Defensive, Battle, each of the three from each of the other two. At each read: his form, the passives
         *    he holds (21156 Battle, 7376 Defensive, 7381 Berserker), and whether the other two stance spells are on cooldown
         *    (the shared category, 1000 ms); the gated part adds two more stance casts, Defensive and Berserker, so the chain
         *    reads nine times;
         *  - the gated spells, each cast in each stance with a forced plain hit armed (no miss, block or crit) and his rage set
         *    by call: Rend (772) and Thunder Clap (6343) Battle and Defensive, Hamstring (1715) Battle and Berserker, Taunt (355)
         *    Defensive, Whirlwind (1680) Berserker, as the client data's SpellShapeshift masks of the five hold them (0x30000,
         *    0x30000, 0x50000, 0x20000, 0x40000: 0x10000 Battle, 0x20000 Defensive, 0x40000 Berserker). A cast in a stance
         *    that is not one of its stances is refused with the shapeshift error; a cast in one of its stances is not
         *    refused with it.
         *
         * `stance`: `stances=<form and passives at each of the nine stance reads>,cooldown=<reads where both other stance
         * spells were on cooldown>/9,preset=<spells he gained across the chain>,gated=<casts that read as the data says>/15`.
         * OK at `stances=B100/D010/Z001/B100/Z001/D010/B100/D010/Z001,cooldown=9/9,preset=0,gated=15/15`, on both trees: the passive is
         * on him and the old one gone, the category is shared, no preset spell is added, and the gate is the data's.
         */
        class WarriorStanceKit : public WarriorProofScenario
        {
        public:
            WarriorStanceKit() : WarriorProofScenario("warrior-stance-kit", 1801, "stance") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kRend, kThunderClap, kHamstring, kTaunt, kWhirlwind }; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (Item const& item : Plan())
                {
                    if (item.kind == kPrep)
                    {
                        steps.push_back(Wait(kPrepMs));
                        continue;
                    }
                    Step step = item.kind == kStanceCast ? AuraCast(item.spell, 0) : Cast(item.spell, false);
                    step.clearCooldown = true;
                    step.refusal = item.kind == kGatedCast;
                    steps.push_back(step);
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return StancePrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                std::vector<Item> const plan = Plan();
                if (k >= plan.size() || !p)
                {
                    return;
                }
                Mark(st, k, atRead);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (!atRead)
                {
                    if (k == 0)
                    {
                        m_spellsBefore = uint32(p->GetSpellMap().size());
                    }
                    return;
                }
                if (plan[k].kind == kStanceCast)
                {
                    reads["form"] = int64(p->GetShapeshiftForm());
                    reads["battle"] = Holds(p, kBattlePassive);
                    reads["defensive"] = Holds(p, kDefensivePassive);
                    reads["berserker"] = Holds(p, kBerserkerPassive);
                    int64 others = 0;
                    for (uint32 stance : kStances)
                    {
                        others += stance != plan[k].spell && p->HasSpellCooldown(stance) ? 1 : 0;
                    }
                    reads["cooldowns"] = others;
                    m_spellsAfter = uint32(p->GetSpellMap().size());
                    m_rec.Note("stance " + StanceName(p->GetShapeshiftForm()) + ": passives " + U(uint32(reads["battle"])) + U(uint32(reads["defensive"])) +
                               U(uint32(reads["berserker"])) + ", the other stance spells on cooldown " + U(uint32(others)) + "; rage " + U(p->GetPower(POWER_RAGE)));
                }
                // what the next step needs, set after this one's read
                if (k + 1 < plan.size())
                {
                    Item const& next = plan[k + 1];
                    if (next.kind == kStanceCast)
                    {
                        DropForced();
                        for (uint32 stance : kStances)
                        {
                            p->RemoveSpellCooldown(stance, true);
                        }
                        SetRage(*p, kRage);
                    }
                    else if (next.kind == kGatedCast)
                    {
                        ForceCleanHit(*p);
                        SetRage(*p, kRage);
                    }
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                std::vector<Item> const plan = Plan();
                if (!AllStepsRan(st, plan.size()))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(plan.size())) + ")";
                }
                std::string stances;
                std::string gatedWords;
                int64 stanceReads = 0;
                int64 shared = 0;
                int64 gatedOk = 0;
                int64 gated = 0;
                for (uint32 k = 0; k < plan.size(); ++k)
                {
                    if (plan[k].kind == kStanceCast)
                    {
                        ++stanceReads;
                        stances += (stances.empty() ? "" : "/") + FormLetter(Kept(st, k, "form")) + U(uint32(Kept(st, k, "battle"))) +
                                   U(uint32(Kept(st, k, "defensive"))) + U(uint32(Kept(st, k, "berserker")));
                        shared += Kept(st, k, "cooldowns") == 2 ? 1 : 0;
                    }
                    else if (plan[k].kind == kGatedCast)
                    {
                        ++gated;
                        int32 const result = CastFailedResult(k, plan[k].spell);
                        bool const refused = IsShapeshiftError(result);
                        bool const allowed = (AllowedMask(plan[k].spell) & StanceBit(plan[k].stance)) != 0;
                        gatedOk += refused == !allowed ? 1 : 0;
                        gatedWords += (gatedWords.empty() ? "" : " ") + U(plan[k].spell) + StanceLetter(plan[k].stance) + "=" + CastWord(st, k, plan[k].spell);
                    }
                }
                int64 const preset = int64(m_spellsAfter) - int64(m_spellsBefore);
                std::string const value = "stances=" + stances + ",cooldown=" + std::to_string(shared) + "/" + std::to_string(stanceReads) +
                                          ",preset=" + std::to_string(preset) + ",gated=" + std::to_string(gatedOk) + "/" + std::to_string(gated);
                bool const ok = stances == "B100/D010/Z001/B100/Z001/D010/B100/D010/Z001" && shared == stanceReads && preset == 0 &&
                                gatedOk == gated && gated == kGated;
                std::string const detail =
                    "each stance's passive (21156, 7376, 7381) is on him and the old one gone, the three stance spells share one cooldown, "
                    "no preset spell is added, and a gated spell is refused with the shapeshift error in a stance outside its mask and not in "
                    "one inside it; the casts: " + gatedWords;
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// What a step is: a wait that only prepares, a stance cast, a gated spell cast.
            enum Kind { kPrep, kStanceCast, kGatedCast };

            /// One step of the plan: its kind, the spell cast (a stance or a gated spell) and, for a gated cast, the stance
            /// he is in (its spell).
            struct Item
            {
                Kind kind = kPrep;
                uint32 spell = 0;
                uint32 stance = 0;
            };

            /// The plan: a prep wait, the stance chain, then each of the three stances with its five gated casts.
            static std::vector<Item> const& Plan()
            {
                static std::vector<Item> const plan = []
                {
                    std::vector<Item> items;
                    Item prep;
                    items.push_back(prep);
                    uint32 const chain[] = { kBattleStance, kDefensiveStance, kBerserkerStance, kBattleStance, kBerserkerStance,
                                             kDefensiveStance, kBattleStance };
                    for (uint32 stance : chain)
                    {
                        Item item;
                        item.kind = kStanceCast;
                        item.spell = stance;
                        items.push_back(item);
                    }
                    // he stands in Battle Stance; then Defensive, then Berserker
                    uint32 const order[] = { kBattleStance, kDefensiveStance, kBerserkerStance };
                    uint32 const gated[] = { kRend, kThunderClap, kHamstring, kTaunt, kWhirlwind };
                    for (uint32 stance : order)
                    {
                        if (stance != kBattleStance)
                        {
                            Item item;
                            item.kind = kStanceCast;
                            item.spell = stance;
                            items.push_back(item);
                        }
                        for (uint32 spell : gated)
                        {
                            Item item;
                            item.kind = kGatedCast;
                            item.spell = spell;
                            item.stance = stance;
                            items.push_back(item);
                        }
                    }
                    return items;
                }();
                return plan;
            }

            /// The stances a gated spell is cast in, as the client data's SpellShapeshift mask holds them (bit 16 Battle,
            /// 17 Defensive, 18 Berserker).
            static uint32 AllowedMask(uint32 spell)
            {
                switch (spell)
                {
                    case kRend:         return 0x30000;
                    case kThunderClap:  return 0x30000;
                    case kHamstring:    return 0x50000;
                    case kTaunt:        return 0x20000;
                    case kWhirlwind:    return 0x40000;
                    default:            return 0;
                }
            }

            /// The mask bit of a stance spell's form.
            static uint32 StanceBit(uint32 stanceSpell)
            {
                return 1u << (uint32(FormOf(stanceSpell)) - 1);
            }

            /// A form read as a letter: B, D or Z; n for none.
            static std::string FormLetter(int64 form)
            {
                switch (form)
                {
                    case FORM_BATTLESTANCE:     return "B";
                    case FORM_DEFENSIVESTANCE:  return "D";
                    case FORM_BERSERKERSTANCE:  return "Z";
                    default:                    return "n";
                }
            }

            /// The letter of a stance spell's form.
            static std::string StanceLetter(uint32 stanceSpell)
            {
                return FormLetter(int64(FormOf(stanceSpell)));
            }

            static constexpr uint32 kRend = 772;
            static constexpr uint32 kThunderClap = 6343;
            static constexpr uint32 kHamstring = 1715;
            static constexpr uint32 kTaunt = 355;
            static constexpr uint32 kWhirlwind = 1680;
            static constexpr uint32 kStances[3] = { kBattleStance, kDefensiveStance, kBerserkerStance };
            static constexpr uint32 kPrepMs = 500;
            static constexpr uint32 kRage = 900;        ///< 90 rage, in the engine's tenths
            static constexpr int64 kGated = 15;

            uint32 m_spellsBefore = 0;
            uint32 m_spellsAfter = 0;
        };
    }

    void RegisterWarriorStanceKitScenarios(Runner& r)
    {
        r.Register(new WarriorStanceKit());
    }
}
