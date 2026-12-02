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

#include "StagedWarlockScenario.h"
#include "scenarios/warlock/WarlockScenarioHelpers.h"

#include <cmath>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarlockDarkArts.cpp
 * @brief Dark Arts' Imp half, order 1460: the cast time of the Imp's Firebolt with Dark Arts, and the damage modifier it gives
 * the Felhunter's Shadow Bite. The Felguard half, order 1461,
 * is in pets/ScenariosWarlockFelguard.cpp, where the Felguard's staging is.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1460 `warlock-dark-arts-firebolt`: Dark Arts rank 3 (85284: ADD_FLAT_MODIFIER of -750 on the cast time, misc 10, class
         * mask [4096, 0, 0] which names Firebolt; its other two effects are the Felguard's and the Felhunter's; `spell_info.py
         * 85284 3110`: Firebolt's cast time is 2,500 ms) put by call on the warlock of the Imp scenarios (WarlockImpTalentsScenario:
         * an Imp built for him that learns its spells as a summoned one does; Precision and Denounce put on the Imp by call), with
         * him as its caster (lesson 22; the issue's text "Firebolt 1,750 ms"). The Imp casts Firebolt (3110) at the Camel through
         * the pet cast handler twice, with no Dark Arts and with it. Steps, each a wait whose act is named:
         *  1. at 0.3 s: the Imp's staging and the plain read (what his spell modifiers make of Firebolt's 2,500 ms);  0.5 s;
         *  2. at 0.8 s: the Imp casts Firebolt; the step lasts 4 s (a cast of 2.5 s, the flight, the margin);
         *  3. at 4.8 s: Dark Arts put on him, the read again, the Imp casts Firebolt again; 4 s;
         *  4. at 8.8 s: the step marks the end.
         *
         * `darkartsfirebolt`: `darkartsfirebolt=mod=<Firebolt's cast time through his modifiers with no Dark Arts>/<with it>,
         * cast=<the cast time the client was sent in the first SMSG_SPELL_START>/<in the second>,bite=<what his modifiers
         * of the damage make of 10,000 for Shadow Bite (54049) with no Dark Arts>/<with it>`, in milliseconds and in hundredths
         * of a percent. OK at `mod=2500/1750,cast=2500/1750,bite=10000/11500` (the third effect, ADD_PCT_MODIFIER of 15 on the
         * damage, misc 0, class mask [0, 4194304, 0]: issue #932 "Shadow Bite +15% at rank 3"; a read of the modifier, not of
         * a Felhunter's hit: the hit's path through the owner's modifiers is the Felguard's of 1461), each cast answered 255 (SPELL_CAST_OK): the Imp's cast time is the 2,500 of the
         * data less the 750 of the owner's modifier (pets take their owner's spell modifiers through the spell-modifier owner,
         * as 1378 reads the Glyph of Imp). Units: milliseconds. A cast time of 2500/2500 is the BUG (the modifier does not reach
         * the Imp); `cast=0/0` means the pet's SMSG_SPELL_START did not reach the recorder, and only the modifier read stands.
         * The master reads the same rows: the line is the same on both trees.
         */
        class WarlockDarkArtsFirebolt : public WarlockImpTalentsScenario
        {
        public:
            WarlockDarkArtsFirebolt() : WarlockImpTalentsScenario("warlock-dark-arts-firebolt", 1460, "darkartsfirebolt") {}

        protected:
            std::vector<uint32> Spells() const override { return { kSoulFire }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kSetupMs), Wait(kFireboltMs), Wait(kFireboltMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = PrintsWith({ kDenounce, kFirebolt });
                std::vector<SpellPrint> const extra = {
// 85284: 72 fields, fnv 6855e4da
{ 85284, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -750 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 4096 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags2", 67108864 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", 15 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags", 18014398509481984 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 54049: 49 fields, fnv 74c2b6c5
{ 54049, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 30 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
                };
                prints.insert(prints.end(), extra.begin(), extra.end());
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
                    return;
                }
                reads["ran"] = 1;
                Pet* pet = p->GetPet();
                if (k == kEnd)
                {
                    return;
                }
                if (k == kSetup)
                {
                    reads["pet"] = pet && pet->GetEntry() == kImpEntry ? 1 : 0;
                    reads["mod"] = CastTimeMod(p);
                    reads["bite"] = BiteMod(p);
                    m_rec.Note("his modifiers make Firebolt's 2500 ms of " + std::to_string(reads["mod"]) + " and Shadow Bite's damage of 10000 of " + std::to_string(reads["bite"]));
                    if (pet)
                    {
                        PutAura(pet, kPrecision);
                        PutReadyAura(pet, kDenounce, kTenMinutesMs, pet);
                        reads["known"] = pet->HasSpell(kFirebolt) ? 1 : 0;
                        m_rec.Note(std::string("the Imp knows Firebolt: ") + (reads["known"] ? "yes" : "no"));
                    }
                    return;
                }
                if (!pet || !camel)
                {
                    m_rec.Note("he has no Imp, or no Camel to burn; nothing is cast");
                    return;
                }
                if (k == kWith)
                {
                    PutAura(p, kDarkArts, p);
                    reads["held"] = Holds(p, kDarkArts);
                    reads["mod"] = CastTimeMod(p);
                    reads["bite"] = BiteMod(p);
                    m_rec.Note("Dark Arts rank 3 (" + U(kDarkArts) + ") put on him by call: " + HolderOf(p, kDarkArts) + "; his modifiers make Firebolt's 2500 ms of " +
                               std::to_string(reads["mod"]) + " and Shadow Bite's damage of 10000 of " + std::to_string(reads["bite"]));
                }
                else
                {
                    reads["mod"] = CastTimeMod(p);
                }
                camel->SetHealth(camel->GetMaxHealth());
                pet->SetPower(POWER_MANA, pet->GetMaxPower(POWER_MANA));
                PlaceBeside(pet, camel);
                reads["cast"] = int64(PetCastAsHandler(p, pet, kFirebolt, camel, uint8(k + 1)));
                m_rec.Note("the Imp casts Firebolt at the Camel: the pet cast handler answers " + std::to_string(reads["cast"]));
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
                int64 const plain = Kept(st, kPlain, "mod"), with = Kept(st, kWith, "mod");
                int64 const firstCast = int64(CastPathOf(kPlain).castTime), secondCast = int64(CastPathOf(kWith).castTime);
                bool const cast = Kept(st, kPlain, "cast") == int64(SPELL_CAST_OK) && Kept(st, kWith, "cast") == int64(SPELL_CAST_OK);
                int64 const bitePlain = Kept(st, kSetup, "bite"), biteWith = Kept(st, kWith, "bite");
                bool const ok = ran && cast && Kept(st, kSetup, "pet") == 1 && Kept(st, kWith, "held") == 1 && plain == 2500 && with == 1750 &&
                                firstCast == 2500 && secondCast == 1750 && bitePlain == 10000 && biteWith == 11500;
                std::string const value = "darkartsfirebolt=mod=" + std::to_string(plain) + "/" + std::to_string(with) + ",cast=" + std::to_string(firstCast) + "/" + std::to_string(secondCast) +
                                          ",bite=" + std::to_string(bitePlain) + "/" + std::to_string(biteWith);
                std::string const detail =
                    "with Dark Arts rank 3 (" + U(kDarkArts) + ") the Imp's Firebolt (" + U(kFirebolt) + ") takes 1750 ms to cast, 750 less than its 2500";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// What his spell modifiers of the cast time make of Firebolt's 2500 ms (SpellModMgr::ApplySpellMod, the call the
            /// engine's cast time makes), rounded.
            static int64 CastTimeMod(Player* p)
            {
                float value = 2500.0f;
                if (SpellModMgr* mods = p->GetSpellMods())
                {
                    mods->ApplySpellMod(kFirebolt, SPELLMOD_CASTING_TIME, value);
                }
                return int64(std::lround(value));
            }

            /// What his spell modifiers of the damage make of 10000 for the Felhunter's Shadow Bite (SpellModMgr::ApplySpellMod, the
            /// call the engine's damage bonus makes through the pet's modifier owner), rounded: Dark Arts' third effect.
            static int64 BiteMod(Player* p)
            {
                float value = 10000.0f;
                if (SpellModMgr* mods = p->GetSpellMods())
                {
                    mods->ApplySpellMod(kShadowBite, SPELLMOD_DAMAGE, value);
                }
                return int64(std::lround(value));
            }

            static constexpr uint32 kShadowBite = 54049;        ///< the Felhunter's Shadow Bite: +15 percent damage from Dark Arts rank 3
            static constexpr uint32 kDarkArts = 85284;         ///< rank 3: -750 ms on Firebolt, +15 percent on Legion Strike and on Shadow Bite
            static constexpr uint32 kSetupMs = 500;
            static constexpr uint32 kFireboltMs = 4000;
            static constexpr uint32 kEndMs = 500;
            static constexpr size_t kSteps = 4;
            static constexpr uint32 kSetup = 0;
            static constexpr uint32 kPlain = 1;
            static constexpr uint32 kWith = 2;
            static constexpr uint32 kEnd = 3;
        };
    }

    void RegisterWarlockDarkArtsScenarios(Runner& r)
    {
        r.Register(new WarlockDarkArtsFirebolt());
    }
}
