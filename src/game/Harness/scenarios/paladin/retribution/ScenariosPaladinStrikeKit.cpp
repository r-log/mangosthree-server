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

#include "Harness/scenarios/paladin/PaladinScenarioHelpers.h"
#include "data/dbc/DBCStores.h"

#include <algorithm>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosPaladinStrikeKit.cpp
 * @brief The scenario of the Retribution strikes the class waves leave to the engine (2053): Crusader Strike's Holy
 * Power, damage and cooldown, Hammer of Wrath's refusal above 20 percent and its damage below, the glyphs of both and
 * Inquisition's duration.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2053 casts, puts on him or reads beyond the base prints: Crusader Strike
        /// (35395), Hammer of Wrath (24275), Inquisition (84963), the glyphs of Crusader Strike (54927, 54938) and of
        /// Hammer of Wrath (54926) and Inquiry of Faith (53382), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& StrikeKitPrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
            {
// 35395: 72 fields, fnv 0a1bc219
{ 35395, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 135 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 30 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 9 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 24275: 26 fields, fnv 3bacb3fd
{ 24275, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 350 }, { "eff0.EffectBonusCoefficient", 1039113650 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 37 }, { "eff0.EffectRealPointsPerLevel", 1075419546 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 84963: 26 fields, fnv 7eb9b96a
{ 84963, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 54927: 26 fields, fnv 88016dd5
{ 54927, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 140737488355328 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 54938: 26 fields, fnv 0d082a0b
{ 54938, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 140737488355328 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 54926: 26 fields, fnv 307dfd82
{ 54926, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 549755813888 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53382: 49 fields, fnv 00f179b4
{ 53382, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 22 }, { "eff0.EffectSpellClassMask.Flags", 536870912 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 200 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectSpellClassMask.Flags2", 32768 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /// The amount of a damage log as HitAmounts writes it (`<amount>`, `c` added for a crit).
        uint32 AmountOf(std::string const& log)
        {
            return uint32(std::strtoul(log.c_str(), NULL, 10));
        }

        /// Whether a damage log as HitAmounts writes it is a crit.
        bool CritOf(std::string const& log)
        {
            return !log.empty() && log[log.size() - 1] == 'c';
        }

        /**
         * S2053 `paladin-strike-kit`: a level 85 human paladin with no talents, taught Crusader Strike (35395), Hammer
         * of Wrath (24275) and Inquisition (84963), a two-hander (3.6 s) in his hands, his attack power written to
         * 10040 and 1500 spell power as an item adds it, and a Camel three yards ahead. Eight steps 2.5 s apart, each
         * acting at its start; every roll a cast of his makes is a plain hit and no crit (ArmSealRolls), his mana full
         * and the spell ready except where a step is about its cooldown, and the cast made as the cast handler makes
         * it:
         *  - step 0: Crusader Strike at the Camel with his Holy Power at 0: the Holy Power it gives, the damage it
         *    dealt (the Camel's health in the act, before and after, its armor off) against 135 percent of the
         *    normalized damage the engine reckons for his main hand held to one value, cut, a point either way, and its
         *    cooldown stored;
         *  - step 1: Crusader Strike again with its cooldown left standing: refused, not ready (the 4.5 s cooldown is
         *    the spell's), the bar unchanged;
         *  - step 2: Hammer of Wrath at the Camel at full health: refused, caster's target aura state (a target above
         *    20 percent health);
         *  - step 3: Hammer of Wrath at the Camel at 15 percent health (the aura state healthless 20 percent set by
         *    call, as a unit update sets it): its damage log, one log and no crit, against the client's rule (the
         *    table's value times 3.9 with a variance of 0.1 half either way, 0.117 of his Holy spell power and 0.39 of
         *    his attack power, whole, three points either side);
         *  - step 4: the spell modifiers of the three glyphs read, each put on him by call and taken off: Hammer of
         *    Wrath's cost (12 percent of his base mana, none with 54926), Crusader Strike's cost (10 percent, less 30
         *    percent with 54938) and its crit chance (5 added with 54927);
         *  - steps 5 and 6: Inquisition cast with 3 Holy Power, without and with Inquiry of Faith (53382, put on him by
         *    call): the holder's whole duration, 12000 and 36000 ms (4 s for each Holy Power, and 200 percent more);
         *  - step 7: nothing (the last read).
         *
         * `strikeKit`: `cs=<Holy Power gained>/<damage>/<refusal>,how=<refusal>/<damage>,glyphs=<costs and crit>,
         * inq=<ms>/<ms>` (a damage is `exact`, or the amount dealt, `of` the amount wanted). OK at
         * `cs=1/exact/not-ready,how=target-aurastate/exact,glyphs=how0/cs7/crit5,inq=12000/36000` (one line; the
         * glyphs' costs are whole percents of his base mana with the glyph on): the spells do what the 4.3.4 data gives
         * them and nothing in PL8 moves them; the same at the W1 top.
         */
        class PaladinStrikeKit : public PaladinSealScenario
        {
        public:
            PaladinStrikeKit() : PaladinSealScenario("paladin-strike-kit", 2053, "strikeKit") {}

        protected:
            /// Crusader Strike, Hammer of Wrath and Inquisition: the spells he casts, which his stage teaches.
            std::vector<uint32> KitSpells() const override { return { kCrusaderStrike, kHammerOfWrath, kInquisition }; }

            /// The spell power an item of that much adds, on top of what his intellect gives.
            int32 SpellPower() const override { return kStagedSpellPower; }

            void AfterStage(Player& p) override
            {
                m_hands = GiveTwoHander(p) != NULL;
                m_rec.Note(std::string("his two-hander: ") + (m_hands ? "equipped" : "not equipped"));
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

            std::vector<SpellPrint> Prints() const override { return StrikeKitPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                camel->SetHealth(camel->GetMaxHealth());
                camel->Auras().ModifyAuraState(AURA_STATE_HEALTHLESS_20_PERCENT, false);
                reads["ap"] = int64(std::max(p->GetTotalAttackPowerValue(BASE_ATTACK),
                                             p->GetTotalAttackPowerValue(RANGED_ATTACK)));
                reads["sp"] = int64(std::max(p->Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_HOLY), 0));
                switch (k)
                {
                    case kStrikeStep:
                    case kAgainStep:
                    {
                        if (k == kStrikeStep)
                        {
                            p->SetInt32Value(UNIT_FIELD_ATTACK_POWER, kAttackPower);
                            p->SetInt32Value(UNIT_FIELD_ATTACK_POWER_MOD_POS, 0);
                            p->SetFloatValue(UNIT_FIELD_ATTACK_POWER_MULTIPLIER, 0.0f);
                            ReadyCast(*p, kCrusaderStrike);
                            HoldWeaponDamage(*p);
                            NoArmor(*camel);
                            // the strike's damage by the engine's own rule (Spell::EffectWeaponDmg): the normalized
                            // damage of the held main hand (one value: its range holds no spread) at the percent the
                            // second effect holds, cut; the Camel's armor is off, so nothing reduces it
                            reads["want"] = int64(int32(float(p->Combat().CalculateDamage(BASE_ATTACK, true)) *
                                                        (float(kStrikePercent) / 100.0f)));
                        }
                        reads["before"] = int64(SetHolyPower(*p, k == kStrikeStep ? 0 : 1));
                        uint32 const health = camel->GetHealth();
                        ArmSealRolls(*p);
                        reads["cast"] = int64(CastAsHandler(p, kCrusaderStrike, camel, uint8(k + 1)));
                        reads["dealt"] = int64(health) - int64(camel->GetHealth());
                        DropForced();
                        p->Combat().AttackStop();
                        reads["after"] = int64(HolyPower(*p));
                        reads["delay"] = int64(p->GetSpellCooldownDelay(kCrusaderStrike));
                        break;
                    }
                    case kRefusedStep:
                    case kHammerStep:
                    {
                        ReadyCast(*p, kHammerOfWrath);
                        if (k == kHammerStep)
                        {
                            camel->SetHealth(camel->GetMaxHealth() * kLowHealthPercent / 100);
                            camel->Auras().ModifyAuraState(AURA_STATE_HEALTHLESS_20_PERCENT, true);
                        }
                        ArmSealRolls(*p);
                        reads["cast"] = int64(CastAsHandler(p, kHammerOfWrath, camel, uint8(k + 1)));
                        break;
                    }
                    case kGlyphStep:
                    {
                        ReadGlyphs(*p, reads);
                        break;
                    }
                    case kPlainInquisitionStep:
                    case kFaithInquisitionStep:
                    {
                        p->Auras().RemoveAurasDueToSpell(kInquisition);
                        p->Auras().RemoveAurasDueToSpell(kInquiryOfFaith);
                        if (k == kFaithInquisitionStep)
                        {
                            PutAura(p, kInquiryOfFaith, p);
                        }
                        ReadyCast(*p, kInquisition);
                        reads["before"] = int64(SetHolyPower(*p, kMaxHolyPower));
                        reads["cast"] = int64(CastAsHandler(p, kInquisition, p, uint8(k + 1)));
                        SpellAuraHolder const* holder = p->Auras().GetSpellAuraHolder(kInquisition);
                        reads["dur"] = holder ? int64(holder->GetAuraMaxDuration()) : -1;
                        p->Auras().RemoveAurasDueToSpell(kInquisition);
                        p->Auras().RemoveAurasDueToSpell(kInquiryOfFaith);
                        break;
                    }
                    default:
                        break;
                }
                m_rec.Note("step " + U(k + 1) + ": attack power " + U(uint32(reads["ap"])) + ", Holy spell power " +
                           U(uint32(reads["sp"])) + CastWord(reads));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (!m_hands)
                {
                    return "INVALID(his two-hander did not hold in his hands; the gear notes name what he holds)";
                }
                for (uint32 k : { kStrikeStep, kAgainStep, kRefusedStep, kHammerStep, kPlainInquisitionStep,
                                  kFaithInquisitionStep })
                {
                    if (Kept(st, k, "cast") == 0)
                    {
                        return "INVALID(the spellbook refused a cast at step " + U(k + 1) + ")";
                    }
                }

                // Crusader Strike: the Holy Power it gives, the damage it dealt, and the cast again refused
                int64 const gained = Kept(st, kStrikeStep, "after") - Kept(st, kStrikeStep, "before");
                int64 const struck = Kept(st, kStrikeStep, "dealt");
                int64 const strike = Kept(st, kStrikeStep, "want");
                bool const dealt = std::llabs(struck - strike) <= kStrikeSlack;
                std::string const dealtWord = dealt ? std::string("exact") : std::to_string(struck) + "of" +
                                                                              std::to_string(strike);
                std::string const again = RefusalName(CastFailedResult(kAgainStep, kCrusaderStrike));
                bool const kept = Kept(st, kAgainStep, "after") == Kept(st, kAgainStep, "before");

                // Hammer of Wrath: the refusal at full health and the damage at 15 percent
                std::string const above = RefusalName(CastFailedResult(kRefusedStep, kHammerOfWrath));
                std::vector<std::string> const logs = HitAmounts(kHammerStep, kHammerOfWrath);
                SpellEntry const* info = sSpellStore.LookupEntry(kHammerOfWrath);
                int32 low = 0;
                int32 high = 0;
                if (!info || !ScaledBand(*info, low, high))
                {
                    return "INVALID(no scaling row or gtSpellScaling value for Hammer of Wrath at level 85)";
                }
                int64 const attack = Kept(st, kHammerStep, "ap");
                int64 const spell = Kept(st, kHammerStep, "sp");
                int64 const share = int64(kHammerSpellPower * float(spell)) + int64(kHammerAttackPower * float(attack));
                std::string damage = "none";
                bool exact = false;
                if (logs.size() == 1)
                {
                    int64 const seen = int64(AmountOf(logs[0]));
                    exact = !CritOf(logs[0]) && seen + kSlack >= int64(low) + share &&
                            seen <= int64(high) + share + kSlack;
                    damage = exact ? std::string("exact") : U(uint32(seen)) + (CritOf(logs[0]) ? "c" : "") + "of" +
                                                            std::to_string(int64(low) + share) + "-" +
                                                            std::to_string(int64(high) + share);
                }
                else if (!logs.empty())
                {
                    damage = U(uint32(logs.size())) + "logs";
                }

                // the glyphs' spell modifiers
                int64 const baseMana = Kept(st, kGlyphStep, "baseMana");
                // each cost with its glyph, in whole percents of his base mana
                int64 const howPercent = PercentOf(Kept(st, kGlyphStep, "howGlyph"), baseMana);
                int64 const csPercent = PercentOf(Kept(st, kGlyphStep, "csGlyph"), baseMana);
                std::string const glyphs = "how" + std::to_string(howPercent) + "/cs" + std::to_string(csPercent) +
                                           "/crit" + std::to_string(Kept(st, kGlyphStep, "critGlyph"));
                bool const glyphsOk =
                    std::llabs(Kept(st, kGlyphStep, "howPlain") - baseMana * kHammerCostPercent / 100) <= 1 &&
                    Kept(st, kGlyphStep, "howGlyph") == 0 &&
                    std::llabs(Kept(st, kGlyphStep, "csPlain") - baseMana * kStrikeCostPercent / 100) <= 1 &&
                    std::llabs(Kept(st, kGlyphStep, "csGlyph") - Kept(st, kGlyphStep, "csPlain") * 70 / 100) <= 1 &&
                    Kept(st, kGlyphStep, "critPlain") == 0 && Kept(st, kGlyphStep, "critGlyph") == 5;

                // Inquisition
                int64 const plain = Kept(st, kPlainInquisitionStep, "dur");
                int64 const faith = Kept(st, kFaithInquisitionStep, "dur");

                std::string const value = "cs=" + std::to_string(gained) + "/" + dealtWord + "/" +
                                          again + ",how=" + above + "/" + damage + ",glyphs=" + glyphs + ",inq=" +
                                          std::to_string(plain) + "/" + std::to_string(faith);
                bool const ok = gained == 1 && dealt && again == "not-ready" && kept && above == "target-aurastate" &&
                                exact && glyphsOk && plain == 12000 && faith == 36000;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Crusader Strike gives 1 Holy Power, strikes for 135 percent of the normalized weapon damage of "
                       "the held main hand (" + std::to_string(strike) + " wanted, " + std::to_string(struck) +
                       " dealt) and stands on its own cooldown; "
                       "Hammer of Wrath is refused above 20 percent health and below it deals its base, 0.117 of his "
                       "spell power and 0.39 of his attack power (" + std::to_string(low) + " to " +
                       std::to_string(high) + " and " + std::to_string(share) + ", a log of " +
                       (logs.size() == 1 ? U(AmountOf(logs[0])) : std::string("none")) + "); the glyphs: 54926 takes "
                       "Hammer of Wrath's cost to 0 and 54938 Crusader Strike's by 30 percent, 54927 adds 5 to its "
                       "crit; "
                       "Inquisition at 3 Holy Power lasts 12 s, and 36 s with Inquiry of Faith)";
            }

        private:
            /// What `reads` keeps of the glyphs' spell modifiers (SPELLMOD_COST and SPELLMOD_CRITICAL_CHANCE of the
            /// spells' ids): his base mana, Hammer of Wrath's and Crusader Strike's cost in percent of it without and
            /// with their glyphs, and Crusader Strike's crit chance added without and with its glyph, each glyph put on
            /// him by call and taken off again.
            static void ReadGlyphs(Player& p, std::map<std::string, int64>& reads)
            {
                reads["baseMana"] = int64(p.GetCreateMana());
                SpellModMgr* mods = p.GetSpellMods();
                if (!mods)
                {
                    return;
                }
                float const base = float(p.GetCreateMana());
                for (uint32 glyph : { kHammerGlyph, kStrikeCostGlyph, kStrikeCritGlyph })
                {
                    p.Auras().RemoveAurasDueToSpell(glyph);
                }
                reads["howPlain"] = CostOf(*mods, kHammerOfWrath, base, kHammerCostPercent);
                reads["csPlain"] = CostOf(*mods, kCrusaderStrike, base, kStrikeCostPercent);
                reads["critPlain"] = CritAdded(*mods, kCrusaderStrike);
                PutAura(&p, kHammerGlyph, &p);
                PutAura(&p, kStrikeCostGlyph, &p);
                PutAura(&p, kStrikeCritGlyph, &p);
                reads["howGlyph"] = CostOf(*mods, kHammerOfWrath, base, kHammerCostPercent);
                reads["csGlyph"] = CostOf(*mods, kCrusaderStrike, base, kStrikeCostPercent);
                reads["critGlyph"] = CritAdded(*mods, kCrusaderStrike);
                for (uint32 glyph : { kHammerGlyph, kStrikeCostGlyph, kStrikeCritGlyph })
                {
                    p.Auras().RemoveAurasDueToSpell(glyph);
                }
            }

            /// " , the cast was taken" or " , the cast was refused by the spellbook" for a step that cast; nothing
            /// else.
            static std::string CastWord(std::map<std::string, int64> const& reads)
            {
                std::map<std::string, int64>::const_iterator cast = reads.find("cast");
                if (cast == reads.end())
                {
                    return std::string();
                }
                return cast->second ? ", the cast was taken" : ", the cast was refused by the spellbook";
            }

            /// `part` in whole percents of `whole`, rounded; -1 for a whole of 0 or less.
            static int64 PercentOf(int64 part, int64 whole)
            {
                return whole > 0 ? (part * 100 + whole / 2) / whole : -1;
            }

            /// The cost of `spell` in mana, `percent` of `base` mana with the spell modifiers of cost applied to it.
            static int64 CostOf(SpellModMgr& mods, uint32 spell, float base, int64 percent)
            {
                float cost = base * float(percent) / 100.0f;
                mods.ApplySpellMod(spell, SPELLMOD_COST, cost);
                return int64(cost);
            }

            /// The critical strike chance the spell modifiers add to `spell`.
            static int64 CritAdded(SpellModMgr& mods, uint32 spell)
            {
                float added = 0.0f;
                mods.ApplySpellMod(spell, SPELLMOD_CRITICAL_CHANCE, added);
                return int64(added);
            }

            /// Hammer of Wrath's base points at level 85 by the client's rule (Spell_C.cpp: the scaling coefficient
            /// times the gtSpellScaling value, its integer, then half the variance of that either side): false when the
            /// data holds no such row.
            static bool ScaledBand(SpellEntry const& info, int32& low, int32& high)
            {
                SpellScalingEntry const* scaling = info.GetSpellScaling();
                if (!scaling || !scaling->Coefficient[0])
                {
                    return false;
                }
                uint32 const level = 85;
                uint32 const row = scaling->Class == uint32(-1) ? uint32(MAX_CLASSES - 1) : scaling->Class - 1;
                GtSpellScalingEntry const* gt = sGtSpellScalingStore.LookupEntry(row * GT_MAX_LEVEL + level - 1);
                if (!gt)
                {
                    return false;
                }
                int32 const points = int32(scaling->Coefficient[0] * gt->value);
                int32 const half = int32(float(points) * scaling->Variance[0]) / 2;
                low = points - half;
                high = points + half;
                return true;
            }

            static constexpr uint32 kCrusaderStrike = 35395;
            static constexpr uint32 kHammerOfWrath = 24275;
            static constexpr uint32 kInquisition = 84963;
            /// The glyphs: Hammer of Wrath's cost, Crusader Strike's cost (Ascetic Crusader) and its crit chance.
            static constexpr uint32 kHammerGlyph = 54926;
            static constexpr uint32 kStrikeCostGlyph = 54938;
            static constexpr uint32 kStrikeCritGlyph = 54927;
            /// Inquiry of Faith's last rank: the duration of Inquisition up by 200 percent.
            static constexpr uint32 kInquiryOfFaith = 53382;
            static constexpr int32 kStagedSpellPower = 1500;
            static constexpr int32 kAttackPower = 10040;
            /// The percent of his base mana each spell costs (the client's data: Hammer of Wrath 12, Crusader Strike
            /// 10).
            static constexpr int64 kHammerCostPercent = 12;
            static constexpr int64 kStrikeCostPercent = 10;
            /// Hammer of Wrath's shares: 0.117 of spell power (its effect's coefficient) and 0.39 of attack power (the
            /// spell's own field).
            static constexpr float kHammerSpellPower = 0.117f;
            static constexpr float kHammerAttackPower = 0.39f;
            static constexpr uint32 kLowHealthPercent = 15;
            static constexpr int64 kSlack = 3;
            /// Crusader Strike's weapon damage percent (135, its second effect) and the points a strike may be off the
            /// engine's own reckoning of it.
            static constexpr int32 kStrikePercent = 135;
            static constexpr int64 kStrikeSlack = 1;
            static constexpr size_t kSteps = 8;
            static constexpr uint32 kStepMs = 2500;
            static constexpr uint32 kStrikeStep = 0;
            static constexpr uint32 kAgainStep = 1;
            static constexpr uint32 kRefusedStep = 2;
            static constexpr uint32 kHammerStep = 3;
            static constexpr uint32 kGlyphStep = 4;
            static constexpr uint32 kPlainInquisitionStep = 5;
            static constexpr uint32 kFaithInquisitionStep = 6;

            bool m_hands = false;
        };
    }

    void RegisterPaladinStrikeKitScenarios(Runner& r)
    {
        r.Register(new PaladinStrikeKit());
    }
}
