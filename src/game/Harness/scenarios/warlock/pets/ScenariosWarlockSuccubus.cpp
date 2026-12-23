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
#include "entities/unit/CharmInfo.h"
#include "entities/creature/Pet.h"
#include "movement/MoveSpline.h"

#include <cmath>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarlockSuccubus.cpp
 * @brief The Succubus' Lesser Invisibility, Lash of Pain with its glyph and Whiplash. Order 1410.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1410 `warlock-succubus-spells`: the Succubus' (made by Summon Succubus) Lesser Invisibility (7870: an invisibility
         * aura of 300,000 ms, "This spell can only be used out of combat"), Lash of Pain with Glyph of Lash of Pain (7814 and
         * 70947: +25 percent) and Whiplash (6360: Shadow damage and a knock back to the enemies within 5 yards, a recovery of
         * 25,000 ms). The Succubus has Precision and Denounce (it cannot crit). Steps, each a wait whose act is named:
         *  1. at 0.3 s: the step marks the setup;
         *  2. at 0.8 s: the Succubus summoned; the step lasts 1.5 s;
         *  3. at 2.3 s: Lesser Invisibility at itself through the pet cast handler's calls (PetCastAsHandler); the step lasts
         *     1.8 s, past the pet's global cooldown; the holder is read at the step's read;
         *  4. at 4.1 s: the invisibility taken off it by call, the Camel's health set to its maximum, the Succubus set beside
         *     the Camel, its done bonus of 1,000 for Lash of Pain at the Camel read without the glyph and with it (Glyph of
         *     Lash of Pain put on him), Lash of Pain cast at the Camel; the step lasts 1.8 s;
         *  5. at 5.9 s: the Succubus set beside the Camel again (the chase after Lash of Pain moved them), the Camel's
         *     position and its distance from the Succubus kept, Whiplash cast at the Camel; the step lasts 1.8 s, the read
         *     0.3 s after the act (mid-jump: the knock back is a jump of about 8.3 yards over about 0.41 s, so the read is the
         *     knock back and not the chase that follows it);
         *  6. at 7.7 s: whether the Succubus is in combat read, Lesser Invisibility cast at itself again through the handler;
         *     the step lasts 0.8 s;
         *  7. at 8.5 s: the Succubus ended.
         *
         * `succubus`: `succubus=invis=<1 when held>/<whole duration, ms>,lash=<hits>/<damage>,glyph=<done bonus with>/<without>,
         * whip=<hits>/<damage>/<yards the Camel moved in the 0.3 s after the cast>,again=<1 when in combat>/<the handler's answer>`. OK at `invis=1/300000`, one Lash
         * of Pain hit of damage 1 or more that is no crit, the glyph's done ratio 125 (within 1), one Whiplash hit of damage 1
         * or more and the Camel (its live spline position, 0.3 s into the jump) moved at least 2 yards from where it stood, farther from the Succubus than before, and, the
         * Succubus in combat, a second Lesser Invisibility refused with SPELL_FAILED_AFFECTING_COMBAT (1,
         * `SpellChecks.cpp:1878-1880`), so a refusal for another reason cannot read OK. Sources: the spells' texts and
         * `spell_info.py` (7870, 7814, 6360, 70947); #913's To prove 3 and 4. The Camel's mechanic immune mask is 0
         * (`creature_template` 50249): a knock back works on it. The master reads the same rows: the line is the same on both
         * trees.
         */
        class WarlockSuccubusSpells : public WarlockPetProof
        {
        public:
            WarlockSuccubusSpells() : WarlockPetProof("warlock-succubus-spells", 1410, "succubus") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kSetupMs), Wait(kSummonMs), Wait(kStepMs), Wait(kStepMs), Wait(kStepMs), Wait(kAgainMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = Merged(PetBasics(), Extra());
                AppendDemonPrints(prints, DEMON_SUCCUBUS);
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                Pet* pet = p->GetPet();
                if (atRead)
                {
                    reads["read"] = 1;
                    if (k == kInvisStep && pet)
                    {
                        SpellAuraHolder* invis = pet->Auras().GetSpellAuraHolder(kLesserInvisibility);
                        reads["invis"] = invis ? 1 : 0;
                        reads["whole"] = invis ? int64(invis->GetAuraMaxDuration()) : -1;
                        m_rec.Note(std::string("the Succubus holds Lesser Invisibility: ") + (reads["invis"] ? "yes" : "no") + ", whole " + std::to_string(reads["whole"]) + " ms");
                    }
                    if (k == kWhipStep && pet && camel)
                    {
                        // the live position of the spline (`Unit::UpdateSplineMovement` writes the world position every 400 ms,
                        // so `Where()` mid-jump is the position of the last write: the box run read 1.96 yd of a jump that
                        // had gone much farther)
                        float lx = camel->Where().X();
                        float ly = camel->Where().Y();
                        if (camel->movespline->Initialized() && !camel->movespline->Finalized())
                        {
                            Movement::Location const live = camel->movespline->ComputePosition();
                            lx = live.x;
                            ly = live.y;
                        }
                        float const dx = lx - float(reads["x0"]) / 100.0f;
                        float const dy = ly - float(reads["y0"]) / 100.0f;
                        reads["moved"] = int64(std::sqrt(dx * dx + dy * dy) * 100.0f);
                        reads["yardsAfter"] = int64(Flat(pet->Where().X(), pet->Where().Y(), lx, ly) * 100.0f);
                        m_rec.Note("0.3 s after Whiplash the Camel is " + std::to_string(reads["moved"]) + " hundredths of a yard from where it stood, " + std::to_string(reads["yardsAfter"]) +
                                   " from the Succubus (" + std::to_string(reads["yardsBefore"]) + " before)");
                    }
                    return;
                }
                reads["ran"] = 1;
                if (k == kSummonStep)
                {
                    pet = SummonDemon(*p, DEMON_SUCCUBUS);
                    reads["made"] = pet && pet->GetEntry() == kSuccubusEntry ? 1 : 0;
                    m_rec.Note(std::string("the summon made ") + (reads["made"] ? "the Succubus" : "no such demon"));
                    return;
                }
                if (k == kEndStep)
                {
                    EndSummonedDemon(p);
                    return;
                }
                if (k == kSetupStep || !pet || !camel)
                {
                    return;
                }
                pet->SetPower(POWER_MANA, pet->GetMaxPower(POWER_MANA));
                if (k == kInvisStep)
                {
                    reads["known"] = pet->HasSpell(kLesserInvisibility) ? 1 : 0;
                    reads["cast"] = int64(PetCastAsHandler(p, pet, kLesserInvisibility, pet, uint8(k + 1)));
                }
                else if (k == kLashStep)
                {
                    pet->Auras().RemoveAurasDueToSpell(kLesserInvisibility);
                    PutAura(pet, kPrecision);
                    PutAura(pet, kDenounce, pet);
                    camel->SetHealth(camel->GetMaxHealth());
                    SetBeside(pet, camel);
                    SpellEntry const* lash = sSpellStore.LookupEntry(kLashOfPain);
                    reads["without"] = lash ? int64(pet->Combat().SpellDamageBonusDone(camel, lash, 1000, SPELL_DIRECT_DAMAGE)) : -1;
                    PutAura(p, kGlyph, p);
                    reads["glyph"] = Holds(p, kGlyph);
                    reads["with"] = lash ? int64(pet->Combat().SpellDamageBonusDone(camel, lash, 1000, SPELL_DIRECT_DAMAGE)) : -1;
                    reads["lashKnown"] = pet->HasSpell(kLashOfPain) ? 1 : 0;
                    reads["cast"] = int64(PetCastAsHandler(p, pet, kLashOfPain, camel, uint8(k + 1)));
                }
                else if (k == kWhipStep)
                {
                    camel->SetHealth(camel->GetMaxHealth());
                    SetBeside(pet, camel);
                    reads["x0"] = int64(camel->Where().X() * 100.0f);
                    reads["y0"] = int64(camel->Where().Y() * 100.0f);
                    reads["yardsBefore"] = int64(Flat(pet->Where().X(), pet->Where().Y(), camel->Where().X(), camel->Where().Y()) * 100.0f);
                    reads["whipKnown"] = pet->HasSpell(kWhiplash) ? 1 : 0;
                    reads["cast"] = int64(PetCastAsHandler(p, pet, kWhiplash, camel, uint8(k + 1)));
                }
                else if (k == kAgainStep)
                {
                    reads["combat"] = pet->IsInCombat() ? 1 : 0;
                    // the pet's own Lash of Pain autocast starts its global cooldown about every 1.5 s, so the handler's
                    // silent refusal (-1) could hide the combat refusal; the global cooldown cleared by call, as the
                    // cast would find it after the wait the player's client makes
                    if (SpellEntry const* invisInfo = sSpellStore.LookupEntry(kLesserInvisibility))
                    {
                        if (pet->GetCharmInfo())
                        {
                            pet->GetCharmInfo()->GetGlobalCooldownMgr().CancelGlobalCooldown(invisInfo);
                        }
                    }
                    reads["cast"] = int64(PetCastAsHandler(p, pet, kLesserInvisibility, pet, uint8(k + 1)));
                }
                m_rec.Note("step " + U(k) + ": the pet cast handler answers " + std::to_string(reads["cast"]) + " (SPELL_CAST_OK, 255, is a cast made)");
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
                    ran = ran && Kept(st, k, "ran") == 1 && Kept(st, k, "read") == 1;
                }
                ran = ran && Kept(st, kSummonStep, "made") == 1 && Kept(st, kInvisStep, "known") == 1 && Kept(st, kInvisStep, "cast") == int64(SPELL_CAST_OK) &&
                      Kept(st, kLashStep, "lashKnown") == 1 && Kept(st, kLashStep, "cast") == int64(SPELL_CAST_OK) && Kept(st, kLashStep, "glyph") == 1 &&
                      Kept(st, kWhipStep, "whipKnown") == 1 && Kept(st, kWhipStep, "cast") == int64(SPELL_CAST_OK);
                std::vector<DamageLine> const lash = DamageLogs(kLashStep, kLashOfPain);
                std::vector<DamageLine> const whip = DamageLogs(kWhipStep, kWhiplash);
                int64 const invis = Kept(st, kInvisStep, "invis");
                int64 const whole = Kept(st, kInvisStep, "whole");
                int64 const with = Kept(st, kLashStep, "with");
                int64 const without = Kept(st, kLashStep, "without");
                int64 const moved = Kept(st, kWhipStep, "moved");
                bool const farther = Kept(st, kWhipStep, "yardsAfter") > Kept(st, kWhipStep, "yardsBefore");
                int64 const combat = Kept(st, kAgainStep, "combat");
                int64 const again = Kept(st, kAgainStep, "cast");
                bool const lashOk = lash.size() == 1 && !lash[0].crit && lash[0].damage >= 1;
                bool const whipOk = whip.size() == 1 && !whip[0].crit && whip[0].damage >= 1;
                bool const ratio = with > 0 && without > 0 && with * 100 / without >= 124 && with * 100 / without <= 126;
                bool const refused = combat == 1 && again == int64(SPELL_FAILED_AFFECTING_COMBAT);
                bool const ok = ran && invis == 1 && whole == kInvisMs && lashOk && ratio && whipOk && moved >= 200 && farther && refused;
                char yards[32];
                snprintf(yards, sizeof(yards), "%.1f", double(moved) / 100.0);
                std::string const value = "succubus=invis=" + std::to_string(invis) + "/" + std::to_string(whole) + ",lash=" + U(uint32(lash.size())) + "/" +
                                          (lash.size() == 1 ? U(lash[0].damage) : std::string("none")) + ",glyph=" + std::to_string(with) + "/" + std::to_string(without) +
                                          ",whip=" + U(uint32(whip.size())) + "/" + (whip.size() == 1 ? U(whip[0].damage) : std::string("none")) + "/" + yards +
                                          ",again=" + std::to_string(combat) + "/" + std::to_string(again);
                std::string const detail =
                    "the Succubus' Lesser Invisibility lasts 300,000 ms and is refused in combat, its Lash of Pain (" + U(kLashOfPain) + ") hits once and is 25 percent higher with the glyph (" + U(kGlyph) +
                    "), and its Whiplash (" + U(kWhiplash) + ") hits once and knocks the Camel back";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static float Flat(float x0, float y0, float x1, float y1)
            {
                return std::sqrt((x1 - x0) * (x1 - x0) + (y1 - y0) * (y1 - y0));
            }

            static constexpr uint32 kLesserInvisibility = 7870;
            static constexpr uint32 kLashOfPain = 7814;
            static constexpr uint32 kWhiplash = 6360;
            static constexpr uint32 kGlyph = 70947;
            static constexpr int64 kInvisMs = 300000;           ///< 7870's duration (`spell_info.py 7870`)
            static constexpr uint32 kSetupMs = 500;
            static constexpr uint32 kSummonMs = 1500;
            static constexpr uint32 kStepMs = 1800;
            static constexpr uint32 kAgainMs = 800;
            static constexpr uint32 kEndMs = 300;
            static constexpr uint32 kSetupStep = 0;
            static constexpr uint32 kSummonStep = 1;
            static constexpr uint32 kInvisStep = 2;
            static constexpr uint32 kLashStep = 3;
            static constexpr uint32 kWhipStep = 4;
            static constexpr uint32 kAgainStep = 5;
            static constexpr uint32 kEndStep = 6;
            static constexpr size_t kSteps = 7;

            static std::vector<SpellPrint> Extra()
            {
                return {
                    // 7870: 49 fields, fnv fb40d60c
                    { 7870, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 18 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 7814: 26 fields, fnv 3284c579
                    { 7814, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 6360: 49 fields, fnv 21a1ab4d
                    { 6360, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 8 }, { "eff0.EffectRadiusIndex_1", 8 }, { "eff0.ImplicitTarget_0", 16 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 1 }, { "eff1.Effect", 144 }, { "eff1.EffectBasePoints", 40 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 200 }, { "eff1.EffectRadiusIndex_0", 8 }, { "eff1.EffectRadiusIndex_1", 8 }, { "eff1.ImplicitTarget_0", 16 }, { "eff1.ImplicitTarget_1", 16 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 70947: 26 fields, fnv a152d4f1
                    { 70947, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 8192 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }
        };
    }

    void RegisterWarlockSuccubusScenarios(Runner& r)
    {
        r.Register(new WarlockSuccubusSpells());
    }
}
