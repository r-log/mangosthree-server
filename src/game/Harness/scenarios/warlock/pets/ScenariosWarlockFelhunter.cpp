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

#include "Harness/StagedWarlockScenario.h"
#include "Harness/scenarios/warlock/WarlockScenarioHelpers.h"
#include "entities/creature/Pet.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarlockFelhunter.cpp
 * @brief The Felhunter's scenario: Shadow Bite's rise with the warlock's damage over time effects on its target, and
 * Devour Magic's heal with and without Glyph of Felhunter. Order 1320.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1320 `warlock-felhunter`: Shadow Bite's rise with the warlock's damage over time effects on its target, and
         * Devour Magic's heal with and without Glyph of Felhunter. A level 85 human warlock with no talents, 3000 spell
         * power, Precision (13843, by call) and his spell crit taken to none by Increased Critical Spell (23434, at -100,
         * by call), a Felhunter built for him (417, by PetEntry, that learns its spells as a summoned one does) that
         * can not crit either (Denounce, 85509, aura 290 at -100, put on it by call for ten minutes) and has Precision,
         * and two Camels in a line ten yards ahead. Steps, each a wait whose act is named:
         *  1. at 0.3 s: nothing done; the step marks the setup (the Felhunter's numbers are read);
         *  2. at 0.8 s: the Felhunter set down 2 yards from the first Camel and Shadow Bite cast at it through the pet cast
         *     handler's calls (PetCastAsHandler); the step lasts 3.0 s;
         *  3. at 3.8 s: Corruption (172), Bane of Agony (980) and Immolate (348) put on the second Camel by call, with
         *     the warlock as their caster (PutAura), the Felhunter's cooldown of Shadow Bite taken off it by call (the
         *     cooldown store runs on time(NULL), which the harness does not advance), the Felhunter set down 2 yards from
         *     the second Camel and Shadow Bite cast at it; the step lasts 3.0 s;
         *  4. at 6.8 s: Power Word: Fortitude's aura (79104) put on the first Camel by call, the Felhunter and the
         *     warlock set to half of their health, the Felhunter's cooldowns of Devour Magic taken off it, the Felhunter
         *     set down 2 yards from the first Camel and Devour Magic (19505) cast at it; the step lasts 3.0 s;
         *  5. at 9.8 s: Glyph of Felhunter (56249) put on him by call, the same set-up and Devour Magic again; the step
         *     lasts 3.0 s;
         *  6. at 12.8 s: nothing done; the step marks the end.
         * A hit is read as the damage log of 54049 in its step's windows: what it came to before the target's absorb and
         * resist (the damage and what was absorbed and resisted). A heal is the SMSG_SPELLHEALLOG of 19658 about the
         * Felhunter or about him in its step's windows.
         *
         * `felhunter`: `felhunter=bite=<the clean hit>/<the hit at three effects>/<the second over the first in thousandths>,
         * effects=<the owner's holders of the three spells on the second Camel>,devour=<the heals of the Felhunter joined
         * by +>/<the heals of the warlock>/want <the amount wanted>,glyph=<the heals of the Felhunter>/<the heals of the
         * warlock>/want <the amount wanted>`, `none` for no heal. The amount wanted is the heal's own first effect at the
         * Felhunter's level (UnitCombat::CalculateSpellDamage's scaling arm: the scaling row's coefficient times the
         * class scale of the level, cut to a whole number: 1283 at level 85) and the heal's coefficient (0.3, its first
         * effect's bonus coefficient, from the client's data) of the Felhunter's spell power
         * (UnitCombat::SpellBaseDamageBonusDone, half the warlock's), the fraction cut off, read at the act. OK when
         * the three effects were held, neither hit crit, the ratio of the hits is between 1750 and 2050 thousandths (30
         * percent for each of the three effects on the whole hit, 1900, and the hit's base roll, which ranges over a
         * third of its value, moves it by a few percent: the master's base-only rise gives about 1100), the Felhunter's
         * heal is the amount wanted and none reaches the warlock without the glyph, and with it each reaches one of the
         * amount wanted. The master raises the base roll alone (a ratio of about 1100), heals the Felhunter for the
         * scaled value alone, 1283, and heals the warlock for nothing (BUG).
         */
        class WarlockFelhunter : public WarlockDemonAbilitiesScenario
        {
        public:
            WarlockFelhunter() : WarlockDemonAbilitiesScenario("warlock-felhunter", 1320, "felhunter")
            {
                m_pet = 0;
            }

            void Prepare() override
            {
                m_pet = 0;
                WarlockDemonAbilitiesScenario::Prepare();
            }

        protected:
            uint32 PetEntry() const override { return kFelhunterEntry; }
            bool PetLearnsSpells() const override { return true; }
            int32 SpellPower() const override { return kSpellPower; }
            uint32 TargetCount() const override { return 2; }
            bool Heals() const override { return true; }

            void AfterStage(Player& p) override
            {
                PutAura(&p, kPrecision);
                int32 points = -kCritAuraPoints;
                p.CastCustomSpell(&p, kCritAura, &points, NULL, NULL, true);
                m_rec.Note("Precision (" + U(kPrecision) + ") put on him by call; his spell crit taken to none by " + U(kCritAura) + " at -100: " +
                           (p.Auras().HasAura(kCritAura) ? "held" : "not held"));
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kSetupMs), Wait(kStepMs), Wait(kStepMs), Wait(kStepMs), Wait(kStepMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = {
                    // 54049: 49 fields, fnv 74c2b6c5
                    { 54049, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 30 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
                    // 19505: 49 fields, fnv 7a26a3d7
                    { 19505, { { "eff0.present", 1 }, { "eff0.Effect", 38 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 234 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 19658: 26 fields, fnv e1029b10
                    { 19658, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1050253722 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1082130432 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 56249: 26 fields, fnv 8870891a
                    { 56249, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 18014398509481984 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 172: 49 fields, fnv d737c349
                    { 172, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1043609944 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 980: 49 fields, fnv 1bdfccfd
                    { 980, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 7 }, { "eff0.EffectBonusCoefficient", 1035221336 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 348: 72 fields, fnv 2c9c775e
                    { 348, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1046562734 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 3 }, { "eff2.EffectAuraPeriod", 3000 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectBonusCoefficient", 1043609944 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                    // 79104: 26 fields, fnv e5a877fb
                    { 79104, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 29 }, { "eff0.EffectBasePoints", 43 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 13843: 49 fields, fnv c66a1548
                    { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 23434: 26 fields, fnv 6bb46cc2
                    { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 85509: 26 fields, fnv bc976202
                    { 85509, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 290 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 8589934592 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
                AppendDemonPrints(prints, DEMON_FELHUNTER);
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || atRead)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["ran"] = 1;
                Pet* pet = p->GetPet();
                if (k == kSetupStep)
                {
                    reads["pet"] = pet ? 1 : 0;
                    if (!pet)
                    {
                        m_rec.Note("he has no Felhunter; nothing is cast");
                        return;
                    }
                    m_pet = RawOf(pet);
                    PutAura(pet, kPrecision);
                    PutReadyAura(pet, kDenounce, kTenMinutesMs, pet);
                    DemonRead const demon = ReadDemon(pet);
                    reads["known"] = pet->HasSpell(kShadowBite) && pet->HasSpell(kDevourMagic) ? 1 : 0;
                    reads["level"] = int64(pet->getLevel());
                    m_rec.Note(OwnerText(ReadOwner(*p)));
                    m_rec.Note(DemonText(demon));
                    m_rec.Note(std::string("the Felhunter knows Shadow Bite and Devour Magic: ") + (reads["known"] ? "yes" : "no") +
                               "; its Denounce (aura 290 at -100) " + (pet->Auras().HasAura(kDenounce) ? "held" : "not held") + "; its all-crit auras sum to " +
                               std::to_string(pet->Auras().GetTotalAuraModifier(SPELL_AURA_MOD_ALL_CRIT_CHANCE)));
                    return;
                }
                if (!pet)
                {
                    m_rec.Note("he has no Felhunter; nothing is cast");
                    return;
                }
                pet->SetPower(POWER_MANA, pet->GetMaxPower(POWER_MANA));
                if (k == kCleanStep)
                {
                    PlaceBeside(pet, camel);
                    reads["cast"] = int64(PetCastAsHandler(p, pet, kShadowBite, camel, uint8(k + 1)));
                    m_rec.Note("the Felhunter bites the first Camel: the pet cast handler answers " + std::to_string(reads["cast"]) + " (SPELL_CAST_OK, 255, is a cast made)");
                }
                else if (k == kBittenStep)
                {
                    Creature* second = Get(st.targets.size() > 1 ? st.targets[1] : ObjectGuid());
                    if (!second)
                    {
                        m_rec.Note("the second Camel did not spawn");
                        return;
                    }
                    for (uint32 spell : { kCorruption, kBaneOfAgony, kImmolate })
                    {
                        PutAura(second, spell, p);
                    }
                    reads["effects"] = EffectsOf(p, second);
                    pet->_AddCreatureSpellCooldown(kShadowBite, 0);
                    PlaceBeside(pet, second);
                    reads["cast"] = int64(PetCastAsHandler(p, pet, kShadowBite, second, uint8(k + 1)));
                    m_rec.Note("three effects of the warlock's put on the second Camel by call: " + std::to_string(reads["effects"]) + " held; the Felhunter bites it: " +
                               "the pet cast handler answers " + std::to_string(reads["cast"]));
                }
                else if (k == kDevourStep || k == kGlyphStep)
                {
                    if (k == kGlyphStep)
                    {
                        PutAura(p, kGlyphOfFelhunter);
                        reads["glyph"] = Holds(p, kGlyphOfFelhunter);
                    }
                    PutAura(camel, kBuff, camel);
                    reads["buff"] = Holds(camel, kBuff);
                    p->SetHealth(p->GetMaxHealth() / 2);
                    pet->SetHealth(pet->GetMaxHealth() / 2);
                    pet->_AddCreatureSpellCooldown(kDevourMagic, 0);
                    pet->_AddCreatureCategoryCooldown(kDevourMagicCategory, 0);
                    PlaceBeside(pet, camel);
                    int32 const spellPower = pet->Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_SHADOW);
                    reads["spellPower"] = spellPower;
                    reads["want"] = WantedHeal(pet, spellPower);
                    reads["cast"] = int64(PetCastAsHandler(p, pet, kDevourMagic, camel, uint8(k + 1)));
                    reads["buffAfter"] = Holds(camel, kBuff);
                    m_rec.Note("his health " + U(p->GetHealth()) + " of " + U(p->GetMaxHealth()) + " and the Felhunter's " + U(pet->GetHealth()) + " of " +
                               U(pet->GetMaxHealth()) + " set to half by call; the Camel's buff (" + U(kBuff) + ") put on by call: " + (reads["buff"] ? "held" : "not held") +
                               "; the Felhunter's spell power " + std::to_string(spellPower) + ", the heal wanted " + std::to_string(reads["want"]) +
                               "; Devour Magic: the pet cast handler answers " + std::to_string(reads["cast"]) + "; the Camel's buff after: " +
                               (reads["buffAfter"] ? "held" : "gone") + (k == kGlyphStep ? "; Glyph of Felhunter " + std::string(reads["glyph"] ? "held" : "not held") : std::string()));
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                bool ran = true;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    ran = ran && Kept(st, k, "ran") == 1;
                }
                ran = ran && Kept(st, kSetupStep, "pet") == 1 && Kept(st, kSetupStep, "known") == 1 && Kept(st, kCleanStep, "cast") == int64(SPELL_CAST_OK) &&
                      Kept(st, kBittenStep, "cast") == int64(SPELL_CAST_OK) && Kept(st, kDevourStep, "cast") == int64(SPELL_CAST_OK) && Kept(st, kGlyphStep, "cast") == int64(SPELL_CAST_OK) &&
                      Kept(st, kDevourStep, "buff") == 1 && Kept(st, kGlyphStep, "buff") == 1 && Kept(st, kGlyphStep, "glyph") == 1;

                // Shadow Bite: one hit at each Camel, neither a crit, and the second over the first.
                std::vector<DamageLine> const clean = DamageLogs(kCleanStep, kShadowBite);
                std::vector<DamageLine> const bitten = DamageLogs(kBittenStep, kShadowBite);
                bool const hits = clean.size() == 1 && bitten.size() == 1 && !clean[0].crit && !bitten[0].crit && clean[0].Whole() > 0;
                int64 const ratio = hits ? int64(bitten[0].Whole()) * 1000 / int64(clean[0].Whole()) : 0;
                int64 const effects = Kept(st, kBittenStep, "effects");
                bool const bites = hits && effects == 3 && ratio >= kRatioLow && ratio <= kRatioHigh;

                // Devour Magic: the heal of the Felhunter alone, then the same heal at the warlock too.
                std::vector<uint32> const devourPet = HealsOf(kDevourStep, kHeal, m_pet);
                std::vector<uint32> const devourOwner = HealsOf(kDevourStep, kHeal, st.player.GetRawValue());
                std::vector<uint32> const glyphPet = HealsOf(kGlyphStep, kHeal, m_pet);
                std::vector<uint32> const glyphOwner = HealsOf(kGlyphStep, kHeal, st.player.GetRawValue());
                int64 const wantDevour = Kept(st, kDevourStep, "want");
                int64 const wantGlyph = Kept(st, kGlyphStep, "want");
                bool const devours = wantDevour > 0 && devourPet.size() == 1 && int64(devourPet[0]) == wantDevour && devourOwner.empty() &&
                                     Kept(st, kDevourStep, "buffAfter") == 0;
                bool const glyphs = wantGlyph > 0 && glyphPet.size() == 1 && int64(glyphPet[0]) == wantGlyph && glyphOwner.size() == 1 &&
                                    int64(glyphOwner[0]) == wantGlyph && Kept(st, kGlyphStep, "buffAfter") == 0;

                std::string const hit = clean.empty() ? std::string("none") : U(clean[0].Whole()) + (clean[0].crit ? "c" : "");
                std::string const hit3 = bitten.empty() ? std::string("none") : U(bitten[0].Whole()) + (bitten[0].crit ? "c" : "");
                std::string const value = "felhunter=bite=" + hit + "/" + hit3 + "/" + std::to_string(ratio) + ",effects=" + std::to_string(effects) +
                                          ",devour=" + Joined(devourPet) + "/" + Joined(devourOwner) + "/want " + std::to_string(wantDevour) + ",glyph=" +
                                          Joined(glyphPet) + "/" + Joined(glyphOwner) + "/want " + std::to_string(wantGlyph);
                bool const ok = ran && bites && devours && glyphs;
                std::string const detail =
                    "Shadow Bite (54049) takes 30 percent more of its whole hit for each of the warlock's damage over time effects on its target, so a "
                    "target with three takes about 1.9 of what a clean one takes (wanted " + std::to_string(kRatioLow) + " to " + std::to_string(kRatioHigh) +
                    " thousandths); Devour Magic (19505) heals the Felhunter through 19658 for the heal's own first effect at its level and the heal's "
                    "coefficient of the Felhunter's spell power, and with Glyph of Felhunter (56249) heals the warlock for the same amount";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kShadowBite = 54049;
            static constexpr uint32 kDevourMagic = 19505;
            static constexpr uint32 kDevourMagicCategory = 12;      ///< Devour Magic's category (its 15 s cooldown is the category's)
            static constexpr uint32 kHeal = 19658;
            static constexpr uint32 kGlyphOfFelhunter = 56249;
            static constexpr uint32 kCorruption = 172;
            static constexpr uint32 kBaneOfAgony = 980;
            static constexpr uint32 kImmolate = 348;
            static constexpr uint32 kBuff = 79104;                  ///< Power Word: Fortitude's aura, a magic buff to devour
            static constexpr uint32 kDenounce = 85509;              ///< aura 290 at -100: a creature that holds it causes no critical effect
            static constexpr int32 kTenMinutesMs = 600000;
            static constexpr int32 kSpellPower = 3000;
            static constexpr float kBiteYards = 2.0f;
            static constexpr int64 kRatioLow = 1750;
            static constexpr int64 kRatioHigh = 2050;

            static constexpr uint32 kSetupMs = 500;
            static constexpr uint32 kStepMs = 3000;
            static constexpr uint32 kEndMs = 500;

            static constexpr uint32 kSetupStep = 0;
            static constexpr uint32 kCleanStep = 1;
            static constexpr uint32 kBittenStep = 2;
            static constexpr uint32 kDevourStep = 3;
            static constexpr uint32 kGlyphStep = 4;
            static constexpr size_t kSteps = 6;

            /// The Felhunter set down kBiteYards yards west of `camel`, facing it, as 1309 sets it down for its bite.
            void PlaceBeside(Pet* pet, Creature* camel)
            {
                float const x = camel->Where().X() - kBiteYards;
                float const y = camel->Where().Y();
                pet->NearTeleportTo(x, y, Ground(x, y, camel->Where().Z()), 0.0f);
            }

            /// How many of Corruption, Bane of Agony and Immolate `second` holds of the warlock's.
            static int64 EffectsOf(Player* p, Creature* second)
            {
                int64 held = 0;
                for (uint32 spell : { kCorruption, kBaneOfAgony, kImmolate })
                {
                    held += second->Auras().GetSpellAuraHolder(spell, p->GetObjectGuid()) ? 1 : 0;
                }
                return held;
            }

            /// The heal the Felhunter's Devour Magic is wanted to give at its level and spell power `spellPower`: the heal's
            /// own first effect as UnitCombat::CalculateSpellDamage's scaling arm reckons it with no variance (the scaling row's
            /// coefficient times the class scale of the level, cut to a whole number; the row holds no cast time and no
            /// nerf factor) and the heal's bonus coefficient of the spell power, the fraction cut off; typed here so the
            /// file builds on master too. 0 when the client's data lacks a row.
            static int64 WantedHeal(Pet* pet, int32 spellPower)
            {
                SpellEntry const* heal = sSpellStore.LookupEntry(kHeal);
                SpellScalingEntry const* scaling = heal ? heal->GetSpellScaling() : NULL;
                SpellEffectEntry const* effect = heal ? heal->GetSpellEffect(EFFECT_INDEX_0) : NULL;
                if (!scaling || !effect || !scaling->IsScalableEffect(EFFECT_INDEX_0))
                {
                    return 0;
                }
                uint32 const row = (int32(scaling->Class) == -1 ? uint32(MAX_CLASSES - 1) : uint32(scaling->Class - 1)) * GT_MAX_LEVEL + pet->getLevel() - 1;
                GtSpellScalingEntry const* scale = sGtSpellScalingStore.LookupEntry(row);
                if (!scale)
                {
                    return 0;
                }
                int32 const base = int32(scaling->Coefficient[EFFECT_INDEX_0] * scale->value);
                int32 const share = spellPower > 0 ? int32(float(spellPower) * effect->EffectBonusCoefficient) : 0;
                return int64(base) + int64(share);
            }

            uint64 m_pet;                       ///< the Felhunter's raw guid, for comparing a heal's; never printed
        };
    }

    void RegisterWarlockFelhunterScenarios(Runner& r)
    {
        r.Register(new WarlockFelhunter());
    }
}
