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
#include "entities/player/PlayerRegistry.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarlockVoidwalker.cpp
 * @brief The Voidwalker's scenario: its Sacrifice and the Succubus' Seduction with Glyph of Seduction. Order 1321.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1321 `warlock-voidwalker-succubus`: the Voidwalker's Sacrifice and the Succubus' Seduction with Glyph of
         * Seduction. A level 85 human warlock with no talents, Corruption (172) learned, Precision (13843, by call) and
         * free-for-all PvP, a Camel that is never cast at, and a level 85 human player eight yards ahead and eight to the
         * side, his enemy by free-for-all PvP (a humanoid, which Seduction asks for). The demons are made by their summon
         * spells (SummonDemon) and ended (EndSummonedDemon). Steps, each a wait whose act is named:
         *  1. at 0.3 s: nothing done; the step marks the setup;
         *  2. at 0.8 s: the Voidwalker summoned; the step lasts 1.5 s;
         *  3. at 2.3 s: the Voidwalker's health set to its maximum by call and Sacrifice (7812) cast through the pet cast
         *     handler's calls (PetCastAsHandler); its health, its base health, what the cast's cost is wanted at (the
         *     spell's cost, 25 percent of the Voidwalker's base health) and the shield on him are read at once, the
         *     cast being instant; the step lasts 1.5 s;
         *  4. at 3.8 s: the Voidwalker ended, the Succubus summoned; the step lasts 1.5 s;
         *  5. at 5.3 s: Glyph of Seduction (56250) put on him by call, Corruption cast at the player, the Succubus set
         *     facing the player and Seduction (6358) cast at him through the pet cast handler's calls, a cast of 1.7 s;
         *     the step lasts 2.5 s;
         *  6. at 7.8 s: what the player holds of Corruption, Seduction and periodic damage is read, the Succubus ended;
         *     the step lasts 0.5 s.
         *
         * `voidwalker-succubus`: `voidwalker-succubus=sacrifice=<the health the Voidwalker lost>/<wanted>,shield=<1 when
         * he holds 7812>,seduction=<1 when the player holds 6358>,whole=<its whole duration, ms>,corruption=<1 when the player held it before Seduction
         * landed>/<1 when he holds it after>,periodic=<the player's periodic damage auras after>`. OK when the Voidwalker
         * lost the 25 percent of its base health, he holds the shield, the player holds Seduction for 8,000 ms (6358's data
         * says 30,000 ms; the 8 s of a player is the engine's PvP limit, `SpellMgr.cpp:3591-3634`; the issue's claim, #913
         * To prove 3, names 54075 and 54110), held Corruption before
         * and holds it no more, and holds no periodic damage aura. The master takes the cost the same (a health power
         * cost of 25 percent of the base health, which the cast takes as any power cost) and keeps the player's
         * Corruption (BUG).
         */
        class WarlockVoidwalkerSuccubus : public WarlockDemonAbilitiesScenario
        {
        public:
            WarlockVoidwalkerSuccubus() : WarlockDemonAbilitiesScenario("warlock-voidwalker-succubus", 1321, "voidwalker-succubus")
            {
                m_hostile = ObjectGuid();
            }

            void Prepare() override
            {
                m_hostile = ObjectGuid();
                WarlockDemonAbilitiesScenario::Prepare();
            }

        protected:
            std::vector<uint32> Spells() const override { return { kCorruption }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kSetupMs), Wait(kSettleMs), Wait(kSettleMs), Wait(kSettleMs), Wait(kSeduceMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = {
                    // 7812: 49 fields, fnv 062a7b27
                    { 7812, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 305 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 27 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 6358: 26 fields, fnv 67da24d9
                    { 6358, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 56250: 26 fields, fnv 7fd15ef1
                    { 56250, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 1152921504606846976 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 172: 49 fields, fnv d737c349
                    { 172, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1043609944 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 13843: 49 fields, fnv c66a1548
                    { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                };
                for (Demon demon : { DEMON_VOIDWALKER, DEMON_SUCCUBUS })
                {
                    AppendDemonPrints(prints, demon);
                }
                return prints;
            }

            void AfterStage(Player& p) override
            {
                PutAura(&p, kPrecision);
                float const x = P0.x + kHostileYards;
                float const y = P0.y + kHostileYards;
                Player* hostile = SpawnPlayer(x, y, Ground(x, y, P0.z), 0.0f);
                if (!hostile)
                {
                    m_rec.Note("the hostile player did not spawn");
                    return;
                }
                StagePlan plan;
                plan.level = 85;
                bool const staged = StagePlayer(*hostile, plan);
                p.SetFFAPvP(true);
                hostile->SetFFAPvP(true);
                m_hostile = hostile->GetObjectGuid();
                m_rec.Note("Precision (" + U(kPrecision) + ") put on him by call; the hostile player: level " + U(hostile->getLevel()) + (staged ? ", staged" : ", not staged") +
                           "; his enemy: " + (p.IsHostileTo(hostile) ? "yes" : "no"));
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps || atRead)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["ran"] = 1;
                Player* hostile = sPlayerRegistry.Find(m_hostile);
                if (k == kSetupStep)
                {
                    reads["hostile"] = hostile ? 1 : 0;
                    return;
                }
                if (k == kVoidwalkerStep)
                {
                    Pet* pet = SummonDemon(*p, DEMON_VOIDWALKER);
                    reads["made"] = pet && pet->GetEntry() == kVoidwalkerEntry ? 1 : 0;
                    m_rec.Note(std::string("the summon made ") + (reads["made"] ? "the Voidwalker" : "no such demon"));
                }
                else if (k == kSacrificeStep)
                {
                    Pet* pet = p->GetPet();
                    if (!pet)
                    {
                        m_rec.Note("he has no Voidwalker; nothing is cast");
                        return;
                    }
                    pet->SetHealth(pet->GetMaxHealth());
                    uint32 const create = pet->GetCreateHealth();
                    uint32 const before = pet->GetHealth();
                    SpellEntry const* info = sSpellStore.LookupEntry(kSacrifice);
                    uint32 const percent = info ? info->GetManaCostPercentage() : 0;
                    reads["cast"] = int64(PetCastAsHandler(p, pet, kSacrifice, NULL, uint8(k + 1)));
                    uint32 const after = pet->GetHealth();
                    reads["lost"] = int64(before) - int64(after);
                    reads["wanted"] = int64(create) * int64(percent) / 100;
                    reads["shield"] = Holds(p, kSacrifice);
                    Aura const* shield = p->Auras().GetAura(kSacrifice, EFFECT_INDEX_0);
                    reads["shieldAmount"] = shield ? int64(shield->GetModifier()->m_amount) : 0;
                    m_rec.Note("the Voidwalker's base health " + U(create) + ", its health " + U(before) + " before Sacrifice and " + U(after) +
                               " after; the cost the spell names, " + U(percent) + " percent of the base health, is " + std::to_string(reads["wanted"]) +
                               "; the pet cast handler answers " + std::to_string(reads["cast"]) + " (SPELL_CAST_OK, 255, is a cast made); his shield " +
                               (reads["shield"] ? "held" : "not held") + ", absorbing " + std::to_string(reads["shieldAmount"]));
                }
                else if (k == kSuccubusStep)
                {
                    EndSummonedDemon(p);
                    Pet* pet = SummonDemon(*p, DEMON_SUCCUBUS);
                    reads["made"] = pet && pet->GetEntry() == kSuccubusEntry ? 1 : 0;
                    m_rec.Note(std::string("the Voidwalker ended; the summon made ") + (reads["made"] ? "the Succubus" : "no such demon"));
                }
                else if (k == kSeduceStep)
                {
                    Pet* pet = p->GetPet();
                    if (!pet || !hostile)
                    {
                        m_rec.Note("he has no Succubus or the player is gone; nothing is cast");
                        return;
                    }
                    PutAura(p, kGlyphOfSeduction);
                    reads["glyph"] = Holds(p, kGlyphOfSeduction);
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    reads["corruptionCast"] = int64(CastAsHandler(p, kCorruption, hostile, uint8(k + 1)));
                    reads["corruptionBefore"] = hostile->Auras().GetSpellAuraHolder(kCorruption, p->GetObjectGuid()) ? 1 : 0;
                    float const dx = hostile->Where().X() - pet->Where().X();
                    float const dy = hostile->Where().Y() - pet->Where().Y();
                    pet->NearTeleportTo(pet->Where().X(), pet->Where().Y(), pet->Where().Z(), std::atan2(dy, dx));
                    pet->SetPower(POWER_MANA, pet->GetMaxPower(POWER_MANA));
                    PutAura(pet, kPrecision);
                    reads["cast"] = int64(PetCastAsHandler(p, pet, kSeduction, hostile, uint8(k + 2)));
                    m_rec.Note("Glyph of Seduction (" + U(kGlyphOfSeduction) + ") put on him by call: " + (reads["glyph"] ? "held" : "not held") + "; his Corruption at the player: " +
                               std::to_string(reads["corruptionCast"]) + ", held " + std::to_string(reads["corruptionBefore"]) + "; Seduction: the pet cast handler answers " +
                               std::to_string(reads["cast"]) + " (SPELL_CAST_OK, 255, is a cast made)");
                }
                else if (k == kEndStep)
                {
                    if (!hostile)
                    {
                        m_rec.Note("the player is gone");
                        return;
                    }
                    reads["seduced"] = Holds(hostile, kSeduction);
                    SpellAuraHolder* seduction = hostile->Auras().GetSpellAuraHolder(kSeduction);
                    reads["seductionWhole"] = seduction ? int64(seduction->GetAuraMaxDuration()) : -1;
                    reads["corruptionAfter"] = hostile->Auras().GetSpellAuraHolder(kCorruption, p->GetObjectGuid()) ? 1 : 0;
                    reads["periodic"] = int64(hostile->Auras().GetAurasByType(SPELL_AURA_PERIODIC_DAMAGE).size());
                    m_rec.Note(std::string("the player holds Seduction: ") + (reads["seduced"] ? "yes" : "no") + ", whole " + std::to_string(reads["seductionWhole"]) + " ms; his Corruption: " +
                               (reads["corruptionAfter"] ? "held" : "gone") + "; periodic damage auras " + std::to_string(reads["periodic"]));
                    EndSummonedDemon(p);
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
                ran = ran && Kept(st, kSetupStep, "hostile") == 1 && Kept(st, kVoidwalkerStep, "made") == 1 && Kept(st, kSuccubusStep, "made") == 1 &&
                      Kept(st, kSacrificeStep, "cast") == int64(SPELL_CAST_OK) && Kept(st, kSeduceStep, "cast") == int64(SPELL_CAST_OK) && Kept(st, kSeduceStep, "glyph") == 1 &&
                      Kept(st, kSeduceStep, "corruptionCast") == int64(kCorruption);
                int64 const lost = Kept(st, kSacrificeStep, "lost");
                int64 const wanted = Kept(st, kSacrificeStep, "wanted");
                int64 const shield = Kept(st, kSacrificeStep, "shield");
                int64 const seduced = Kept(st, kEndStep, "seduced");
                int64 const whole = Kept(st, kEndStep, "seductionWhole");
                int64 const before = Kept(st, kSeduceStep, "corruptionBefore");
                int64 const after = Kept(st, kEndStep, "corruptionAfter");
                int64 const periodic = Kept(st, kEndStep, "periodic");
                std::string const value = "voidwalker-succubus=sacrifice=" + std::to_string(lost) + "/" + std::to_string(wanted) + ",shield=" + std::to_string(shield) +
                                          ",seduction=" + std::to_string(seduced) + ",whole=" + std::to_string(whole) + ",corruption=" + std::to_string(before) + "/" + std::to_string(after) +
                                          ",periodic=" + std::to_string(periodic);
                bool const ok = ran && wanted > 0 && lost == wanted && shield == 1 && seduced == 1 && whole == kSeductionPvpMs && before == 1 && after == 0 && periodic == 0;
                std::string const detail =
                    "Sacrifice (7812) costs the Voidwalker 25 percent of its base health, the spell's own cost, and gives the warlock a shield; with "
                    "Glyph of Seduction (56250) the Succubus' Seduction (6358) takes the target's damage over time away when it lands, so the "
                    "target holds Seduction for 8,000 ms (the issue's 8 s on a player, 54075 and 54110) and no Corruption";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kCorruption = 172;
            static constexpr uint32 kSacrifice = 7812;
            static constexpr uint32 kSeduction = 6358;
            static constexpr uint32 kGlyphOfSeduction = 56250;
            static constexpr float kHostileYards = 8.0f;
            static constexpr int64 kSeductionPvpMs = 8000;      ///< the engine's PvP limit of the 30,000 ms of 6358 (`SpellMgr.cpp:3591-3634`)

            static constexpr uint32 kSetupMs = 500;
            static constexpr uint32 kSettleMs = 1500;
            static constexpr uint32 kSeduceMs = 2500;
            static constexpr uint32 kEndMs = 500;

            static constexpr uint32 kSetupStep = 0;
            static constexpr uint32 kVoidwalkerStep = 1;
            static constexpr uint32 kSacrificeStep = 2;
            static constexpr uint32 kSuccubusStep = 3;
            static constexpr uint32 kSeduceStep = 4;
            static constexpr uint32 kEndStep = 5;
            static constexpr size_t kSteps = 6;

            ObjectGuid m_hostile;               ///< the hostile player's guid; never printed
        };
    }

    void RegisterWarlockVoidwalkerScenarios(Runner& r)
    {
        r.Register(new WarlockVoidwalkerSuccubus());
    }
}
