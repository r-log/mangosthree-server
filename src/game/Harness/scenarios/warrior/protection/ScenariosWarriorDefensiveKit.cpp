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

#include "Harness/scenarios/warrior/WarriorScenarioHelpers.h"
#include "data/dbc/DBCStores.h"
#include "spells/pipeline/Spell.h"

#include <cstdlib>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarriorDefensiveKit.cpp
 * @brief The scenario of the warrior's defensive cooldowns that work today: Shield Wall, Spell Reflection, Inner Rage and
 * Recklessness (1855).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of Shield Wall (871) and its glyph (63329), Spell Reflection (23920) and its glyph (63328), Inner
        /// Rage (1134), Recklessness (1719), Disciplines Excluded (98836), Heroic Strike (78), Cleave (845) and the Camel's bolt
        /// (Frostbolt, 116), as prints.py writes them from the client data; the base prints (the stances, Defensive State,
        /// Victorious State and Victorious) come from WarriorPrints.
        std::vector<SpellPrint> const& DefensiveKitPrints()
        {
            static std::vector<SpellPrint> const prints = WarriorPrints(
            {
// 871: 26 fields, fnv 97c2b77b
{ 871, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 63329: 49 fields, fnv 59abd3c4
{ 63329, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 120000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 8192 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 3 }, { "eff1.EffectSpellClassMask.Flags", 8192 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 23920: 26 fields, fnv 77d199e0
{ 23920, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectAura", 28 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 63328: 26 fields, fnv 5210fea9
{ 63328, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -5000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 8589934592 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1134: 26 fields, fnv bdc55b95
{ 1134, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectMiscValue_1", 2 }, { "eff0.EffectSpellClassMask.Flags", 4194368 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1719: 72 fields, fnv 143c83cc
{ 1719, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 6935797710467368132 }, { "eff0.EffectSpellClassMask.Flags2", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 87 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 77 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 5 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 98836: 26 fields, fnv ba87eed9
{ 98836, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 78: 49 fields, fnv 9ebf1251
{ 78, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 60 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1056964608 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 845: 49 fields, fnv ed261d3c
{ 845, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectChainTargets", 2 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 116: 72 fields, fnv e7ba11a7
{ 116, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 17 }, { "eff1.EffectBonusCoefficient", 1064396915 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 3 }, { "eff1.EffectRealPointsPerLevel", 1056964608 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 118 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
            });
            return prints;
        }

        /**
         * S1855 `warrior-defensive-kit`: a level 85 human warrior in Defensive Stance, taught Shield Wall (871), Spell
         * Reflection (23920), Heroic Strike (78) and Recklessness (1719), with a Camel three yards ahead. What works the same on
         * both trees, read as the engine gives it (the stage gives him the one-hander and shield first, which Shield Wall and Spell
         * Reflection need, and sets his rage to the cost of Spell Reflection and 300 tenths over before each of its casts, against the out-of-combat decay):
         *  - Shield Wall cast (cooldown taken off by call): its damage taken amount (effect 0), its duration and its cooldown
         *    left; then Glyph of Shield Wall (63329) put on him by call, the aura and the exclusion off him, and cast again:
         *    the amount and the cooldown with the glyph (the client's text: an additional 20 percent, 2 minutes more);
         *  - Spell Reflection cast, its cooldown left, and the Camel's Frostbolt (116) cast at him by call: the reflection
         *    spends its one charge (read in the next step's act); then Glyph of Spell Reflection (63328) put on him by call and
         *    the cast again: its cooldown left (the glyph's 5 seconds off);
         *  - Inner Rage (1134) put on him by call: the cooldown Heroic Strike and Cleave keep of their 3000 ms (the client data's
         *    category cooldown), through his spell modifiers;
         *  - Recklessness (1719) put on him by call: the critical chance it adds to Heroic Strike and the damage it makes him take.
         * Cooldowns are read in the second they are made, in seconds, a second off allowed (the store runs on the wall clock).
         *
         * `kit`: `wall=<amount>/<with glyph>,wallCd=<s>/<s>,dur=<ms>,reflect=spent:<0 or 1>,cd:<s>/<s>,innerRage=<ms>/<ms>,
         * reckless=<crit>/<taken>`. OK at `wall=-40/-60,wallCd=300/420,dur=12000,reflect=spent:1,cd:25/20,
         * innerRage=1500/1500,reckless=50/20` on both trees: nothing this PR changes moves these.
         */
        class WarriorDefensiveKit : public WarriorProofScenario
        {
        public:
            WarriorDefensiveKit() : WarriorProofScenario("warrior-defensive-kit", 1855, "defensiveKit") {}

        protected:
            bool TakesDamage() const override { return true; }

            std::vector<uint32> KitSpells() const override { return { kShieldWall, kSpellReflection, kHeroicStrike, kRecklessness }; }

            void AfterStage(Player& p) override
            {
                m_shield = GiveOneHandAndShield(p);
                m_rec.Note(std::string("his one-hander and shield: ") + (m_shield ? "equipped" : "not equipped"));
                EnterStance(p, kDefensiveStance);
                SetRage(p, 0);
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps(kSteps);
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps[k] = Wait(k == kPrep || k == kEnd ? kShortMs : kStepMs);
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return DefensiveKitPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                switch (k)
                {
                    case kWall:
                    case kWallGlyph:
                        if (k == kWallGlyph)
                        {
                            PutAura(p, kGlyphOfShieldWall, p);
                            m_rec.Note("Glyph of Shield Wall put on him by call: " + U(uint32(Holds(p, kGlyphOfShieldWall))));
                        }
                        p->Auras().RemoveAurasDueToSpell(kShieldWall);
                        p->Auras().RemoveAurasDueToSpell(kExcluded);
                        CastKept(*p, kShieldWall, k, reads);
                        reads["amount"] = AmountOf(*p, kShieldWall, EFFECT_INDEX_0);
                        reads["dur"] = DurationOf(*p, kShieldWall);
                        m_rec.Note("Shield Wall: amount " + std::to_string(reads["amount"]) + ", maximum duration " + std::to_string(reads["dur"]) +
                                   " ms, cooldown left in seconds " + std::to_string(reads["cd"]));
                        break;
                    case kReflect:
                        p->Auras().RemoveAurasDueToSpell(kShieldWall);
                        p->Auras().RemoveAurasDueToSpell(kExcluded);
                        CastKept(*p, kSpellReflection, k, reads);
                        reads["held"] = Holds(p, kSpellReflection);
                        camel->CastSpell(p, kBolt, true);
                        m_rec.Note("the Camel's Frostbolt cast at him by call, Spell Reflection held " + U(uint32(reads["held"])) +
                                   ", cooldown left in seconds " + std::to_string(reads["cd"]));
                        break;
                    case kReflectGlyph:
                        reads["spent"] = Holds(p, kSpellReflection) ? 0 : 1;
                        m_rec.Note("Spell Reflection spent by the Camel's bolt: " + U(uint32(reads["spent"])));
                        p->Auras().RemoveAurasDueToSpell(kSpellReflection);
                        PutAura(p, kGlyphOfSpellReflection, p);
                        m_rec.Note("Glyph of Spell Reflection put on him by call: " + U(uint32(Holds(p, kGlyphOfSpellReflection))));
                        CastKept(*p, kSpellReflection, k, reads);
                        break;
                    case kInnerRage:
                        PutAura(p, kInnerRageSpell, p);
                        reads["held"] = Holds(p, kInnerRageSpell);
                        reads["strike"] = ModifiedMs(*p, kHeroicStrike, SPELLMOD_COOLDOWN, kStrikeCooldownMs);
                        reads["cleave"] = ModifiedMs(*p, kCleave, SPELLMOD_COOLDOWN, kStrikeCooldownMs);
                        m_rec.Note("Inner Rage put on him by call: " + U(uint32(reads["held"])) + "; Heroic Strike's cooldown " +
                                   std::to_string(reads["strike"]) + " ms, Cleave's " + std::to_string(reads["cleave"]) + " ms");
                        break;
                    case kReckless:
                        PutAura(p, kRecklessness, p);
                        reads["held"] = Holds(p, kRecklessness);
                        reads["crit"] = ModifiedMs(*p, kHeroicStrike, SPELLMOD_CRITICAL_CHANCE, 0);
                        reads["taken"] = AmountOf(*p, kRecklessness, EFFECT_INDEX_1);
                        m_rec.Note("Recklessness put on him by call: " + U(uint32(reads["held"])) + "; Heroic Strike's added critical chance " +
                                   std::to_string(reads["crit"]) + ", damage taken amount " + std::to_string(reads["taken"]));
                        break;
                    default:
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(kSteps) + ")";
                }
                bool const staged = m_shield && Kept(st, kWall, "held") == 1 && Kept(st, kWallGlyph, "held") == 1 && Kept(st, kReflect, "held") == 1 &&
                                    Kept(st, kReflectGlyph, "held") == 1 && Kept(st, kInnerRage, "held") == 1 && Kept(st, kReckless, "held") == 1;
                std::string const value = "wall=" + std::to_string(Kept(st, kWall, "amount")) + "/" + std::to_string(Kept(st, kWallGlyph, "amount")) +
                                          ",wallCd=" + std::to_string(Kept(st, kWall, "cd")) + "/" + std::to_string(Kept(st, kWallGlyph, "cd")) +
                                          ",dur=" + std::to_string(Kept(st, kWall, "dur")) + ",reflect=spent:" + std::to_string(Kept(st, kReflectGlyph, "spent")) +
                                          ",cd:" + std::to_string(Kept(st, kReflect, "cd")) + "/" + std::to_string(Kept(st, kReflectGlyph, "cd")) +
                                          ",innerRage=" + std::to_string(Kept(st, kInnerRage, "strike")) + "/" + std::to_string(Kept(st, kInnerRage, "cleave")) +
                                          ",reckless=" + std::to_string(Kept(st, kReckless, "crit")) + "/" + std::to_string(Kept(st, kReckless, "taken"));
                if (!staged)
                {
                    return "INVALID(a cast or an aura put by call did not hold: " + value + ")";
                }
                bool const ok = value == "wall=-40/-60,wallCd=300/420,dur=12000,reflect=spent:1,cd:25/20,innerRage=1500/1500,reckless=50/20";
                std::string const detail =
                    "Shield Wall (871) takes 40 percent off the damage he takes for 12 s and its glyph (63329) 20 more and two minutes onto its "
                    "5 minute cooldown, Spell Reflection (23920) reflects the Camel's bolt, its 25 s cooldown a glyph (63328) cuts by 5, Inner Rage "
                    "(1134) halves the cooldown of Heroic Strike and Cleave and Recklessness (1719) adds 50 to their critical chance and 20 to the "
                    "damage taken; the same on both trees";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The steps, in order.
            enum : uint32
            {
                kPrep, kWall, kWallGlyph, kReflect, kReflectGlyph, kInnerRage, kReckless, kEnd,
                kSteps
            };

            static constexpr uint32 kShieldWall = 871;
            static constexpr uint32 kGlyphOfShieldWall = 63329;
            static constexpr uint32 kSpellReflection = 23920;
            static constexpr uint32 kGlyphOfSpellReflection = 63328;
            static constexpr uint32 kInnerRageSpell = 1134;
            static constexpr uint32 kRecklessness = 1719;
            static constexpr uint32 kExcluded = 98836;
            static constexpr uint32 kHeroicStrike = 78;
            static constexpr uint32 kCleave = 845;
            static constexpr uint32 kBolt = 116;                    ///< the Camel's Frostbolt
            static constexpr int32 kStrikeCooldownMs = 3000;        ///< the client data's category cooldown of Heroic Strike and Cleave
            static constexpr uint32 kShortMs = 500;
            static constexpr uint32 kStepMs = 2500;

            bool m_shield = false;

            /// His cast of `spell` at himself, its cooldown taken off first, and the cooldown it left read in seconds: a second
            /// either way is the wall clock's (the store keeps whole seconds), so it is kept as the nearest of the two round
            /// cooldowns the client gives (300 and 420 for Shield Wall, 25 and 20 for Spell Reflection) when it is within one of
            /// it. `reads["cd"]` and `reads["held"]`.
            void CastKept(Player& p, uint32 spell, uint32 k, std::map<std::string, int64>& reads)
            {
                p.Casting().RemoveSpellCooldown(spell, true);
                if (spell == kSpellReflection)
                {
                    // Spell Reflection costs rage and the stage sets it to 0: give him what the engine says the cast costs
                    SpellEntry const* info = sSpellStore.LookupEntry(spell);
                    uint32 const cost = info ? Spell::CalculatePowerCost(info, &p) : 1000;
                    // Rage decays out of combat between the set and the cast (the box trace read 150 set, 133 and 145 at the cast, so
                    // the cast was refused for no power): a margin of 300 tenths above the cost, the cast spends only the cost
                    uint32 const given = cost + 300;
                    SetRage(p, given);
                    m_rec.Note("his rage set to the cast's cost of " + U(cost) + " tenths and 300 above it, " + U(given) + ", for the decay");
                }
                reads["cast"] = int64(CastAsHandler(&p, spell, &p, uint8(k + 1)));
                reads["held"] = Holds(&p, spell);
                int64 const left = int64(p.GetSpellCooldownDelay(spell));
                reads["cd"] = RoundCooldown(left);
            }

            /// `left` seconds as the nearest of the cooldowns the client gives when within one second of it.
            static int64 RoundCooldown(int64 left)
            {
                static int64 const wanted[] = { 300, 420, 25, 20 };
                for (int64 want : wanted)
                {
                    if (std::llabs(left - want) <= 1)
                    {
                        return want;
                    }
                }
                return left;
            }

            /// The amount of effect `index` of the aura `spell` he holds; 0 when he holds none.
            static int64 AmountOf(Player& p, uint32 spell, SpellEffectIndex index)
            {
                Aura const* aura = p.Auras().GetAura(spell, index);
                return aura ? int64(aura->GetModifier()->m_amount) : 0;
            }

            /// The maximum duration of the holder of `spell` he holds, in ms; -1 when he holds none.
            static int64 DurationOf(Player& p, uint32 spell)
            {
                SpellAuraHolder* holder = p.Auras().GetSpellAuraHolder(spell);
                return holder ? int64(holder->GetAuraMaxDuration()) : -1;
            }

            /// What his spell modifiers of `op` make of `base` for `spell`, as the stage read notes it (the engine's own call).
            static int64 ModifiedMs(Player& p, uint32 spell, SpellModOp op, int32 base)
            {
                SpellModMgr* mods = p.GetSpellMods();
                float value = float(base);
                if (mods)
                {
                    mods->ApplySpellMod(spell, op, value);
                }
                return int64(std::lround(value));
            }
        };
    }

    void RegisterWarriorDefensiveKitScenarios(Runner& r)
    {
        r.Register(new WarriorDefensiveKit());
    }
}
