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

#include <cmath>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarlockDarkArts.cpp
 * @brief Dark Arts' Imp half, order 1460: the cast time of the Imp's Firebolt with Dark Arts, and the damage modifier it gives
 * the Felhunter's Shadow Bite, and order 1506 (a Felhunter's bite with and without Dark Arts). The Felguard half, order 1461,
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

        /**
         * S1506 `warlock-dark-arts-shadow-bite`: Dark Arts rank 3's +15 percent on the Felhunter's Shadow Bite as a hit (issue #932,
         * To prove 2, "Shadow Bite +15 percent at rank 3"; 1460 reads the modifier only, as 1461 reads the Felguard's hit). Dark Arts
         * (85284: its third effect ADD_PCT_MODIFIER of 15 on the damage, misc 0, class mask [0, 4194304, 0] which names Shadow
         * Bite; `spell_info.py 85284 54049`) is put on a level 85 human warlock by call with him as its caster (lesson 22; not
         * taught) whose demon is a Felhunter (417, `PetEntry`; it learns its spells as a summoned one does, `PetLearnsSpells`), as
         * 1461's Felguard. The Felhunter, with Precision and Denounce (no crit) put on it by call, is set down two yards from the
         * Camel (which holds Hit Me, 100446, from its spawn so that the bite lands) and casts Shadow Bite (54049) at it through
         * the pet cast handler twice, with no Dark Arts and with it; the Camel holds no damage over time of his (Shadow Bite
         * adds 30 percent to its damage for each of them). Before each bite the pet's own damage bonus of 1000 for Shadow Bite at
         * the Camel is read (`UnitCombat::SpellDamageBonusDone`, lesson 5: the hit's path through the owner's modifiers is the pet's own).
         * Between the bites the pet's cooldown of Shadow Bite and its category are taken off by call (`StrikeAt`'s way, 1461) and
         * the pet's global cooldown cancelled (`GetCharmInfo()->GetGlobalCooldownMgr().CancelGlobalCooldown`). Steps, each a wait
         * whose act is named:
         *  1. at 0.3 s: the Felhunter staged (Precision, Denounce, its spells known, set down by the Camel);  the step lasts 0.5 s;
         *  2. at 0.8 s: the pet's done read, the first bite;                                                    the step lasts 3 s;
         *  3. at 3.8 s: Dark Arts put on him, the pet's cooldowns taken off, the done read again, the second bite; 3 s;
         *  4. at 6.8 s: the step marks the end.
         *
         * `darkartsbite`: `darkartsbite=hit=<the first bite's damage log, whole>/<the second's>,ratio=<the second over the first,
         * thousandths>,done=<the pet's done step for 1000 before the first>/<before the second>,doneratio=<the second over the
         * first>,band=<the first bite's band>/<the second's>,base=<the roll's base>+-<its spread>`. OK when each bite is one log of no
         * crit, each hit lies inside its own band and the ratio of the done steps lies between 1140 and 1160 (1.15). The pet's
         * done step includes its spell power share, so it is printed whole (1461's box read 2311 and 2658 for the Felguard) and the
         * hits are not judged as a ratio of each other: each bite rolls its own base, 54049's scaling row of class 9 (effect 0
         * coefficient 0.126, variance 0.35: `Unit.cpp:2698-2700`) gives 121 +- 21 (base = int(0.126 x 962.33563), spread =
         * int(0.126 x 962.33563 x 0.35) / 2), and the done step is linear (`UnitCombatBonus.cpp`: (base + spell power part) x
         * multiplier), so a bite lies in done(0) + (121 +- 21) x M, M = (done(1000) - done(0)) / 1000 read before that bite, with 2
         * of rounding slack each way. `ratio` is printed. Units: points of damage, thousandths. A ratio of 1000 is the BUG: the owner's Dark Arts does not reach
         * Shadow Bite. The master reads the same rows: the line is the same on both trees.
         */
        class WarlockDarkArtsShadowBite : public WarlockImpTalentsScenario
        {
        public:
            WarlockDarkArtsShadowBite() : WarlockImpTalentsScenario("warlock-dark-arts-shadow-bite", 1506, "darkartsbite") {}

        protected:
            uint32 PetEntry() const override { return kFelhunterEntry; }
            uint32 TargetAura() const override { return kHitMe; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kSetupMs), Wait(kBiteMs), Wait(kBiteMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = PrintsWith({ kDenounce });
                AppendDemonPrints(prints, DEMON_FELHUNTER);
                std::vector<SpellPrint> const more = {
// 85284: 72 fields, fnv 6855e4da
{ 85284, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -750 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 4096 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags2", 67108864 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", 15 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags", 18014398509481984 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 54049: 49 fields, fnv 74c2b6c5
{ 54049, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 30 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 100446: 72 fields, fnv d831e1e8
{ 100446, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 49 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 184 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 186 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                };
                for (SpellPrint const& print : more)
                {
                    bool held = false;
                    for (SpellPrint const& have : prints)
                    {
                        held = held || have.spell == print.spell;
                    }
                    if (!held)
                    {
                        prints.push_back(print);
                    }
                }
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
                if (!pet || !camel)
                {
                    m_rec.Note("he has no Felhunter, or no Camel to bite; nothing is cast");
                    return;
                }
                if (k == kSetup)
                {
                    reads["pet"] = pet->GetEntry() == kFelhunterEntry ? 1 : 0;
                    PutAura(pet, kPrecision);
                    PutReadyAura(pet, kDenounce, kTenMinutesMs, pet);
                    PlaceBeside(pet, camel);
                    if (!pet->HasSpell(kShadowBite))
                    {
                        pet->learnSpell(kShadowBite);
                    }
                    reads["known"] = pet->HasSpell(kShadowBite) ? 1 : 0;
                    m_rec.Note(std::string("the Felhunter ") + (reads["pet"] ? "stands" : "is not his demon") + " and " + (reads["known"] ? "knows" : "does not know") +
                               " Shadow Bite; Precision and Denounce put on it, set down by the Camel");
                    return;
                }
                SpellEntry const* bite = sSpellStore.LookupEntry(kShadowBite);
                if (k == kWith)
                {
                    PutAura(p, kDarkArts, p);
                    reads["held"] = Holds(p, kDarkArts);
                    if (pet->HasSpellCooldown(kShadowBite))
                    {
                        pet->m_CreatureSpellCooldowns.erase(kShadowBite);
                    }
                    if (bite)
                    {
                        pet->m_CreatureCategoryCooldowns.erase(bite->GetCategory());
                        if (pet->GetCharmInfo())
                        {
                            pet->GetCharmInfo()->GetGlobalCooldownMgr().CancelGlobalCooldown(bite);
                        }
                    }
                    m_rec.Note("Dark Arts rank 3 (" + U(kDarkArts) + ") put on him by call: " + HolderOf(p, kDarkArts) + "; the Felhunter's cooldown of " + U(kShadowBite) +
                               ", its category and its global cooldown taken off by call");
                }
                reads["done"] = bite ? int64(pet->Combat().SpellDamageBonusDone(camel, bite, 1000, SPELL_DIRECT_DAMAGE)) : -1;
                reads["done0"] = bite ? int64(pet->Combat().SpellDamageBonusDone(camel, bite, 0, SPELL_DIRECT_DAMAGE)) : -1;
                camel->SetHealth(camel->GetMaxHealth());
                pet->SetPower(POWER_MANA, pet->GetMaxPower(POWER_MANA));
                PlaceBeside(pet, camel);
                reads["cast"] = int64(PetCastAsHandler(p, pet, kShadowBite, camel, uint8(k + 1)));
                m_rec.Note("the Felhunter's own damage bonus of 1000 for Shadow Bite: " + std::to_string(reads["done"]) + " (for 0: " + std::to_string(reads["done0"]) + "); it bites the Camel: the pet cast handler answers " +
                           std::to_string(reads["cast"]));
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
                std::vector<DamageLine> const first = DamageLogs(kPlain, kShadowBite);
                std::vector<DamageLine> const second = DamageLogs(kWith, kShadowBite);
                bool const one = first.size() == 1 && second.size() == 1 && !first[0].crit && !second[0].crit;
                int64 const a = one ? int64(first[0].damage + first[0].absorb + first[0].resist) : -1;
                int64 const b = one ? int64(second[0].damage + second[0].absorb + second[0].resist) : -1;
                int64 const ratio = a > 0 ? (b * 1000 + a / 2) / a : 0;
                int64 const doneA = Kept(st, kPlain, "done"), doneB = Kept(st, kWith, "done");
                int64 const doneRatio = doneA > 0 ? (doneB * 1000 + doneA / 2) / doneA : 0;
                // Shadow Bite's own roll: effect 0's scaling value (coefficient 0.126 of the class 9 value at 85, 121) +- half its variance (0.35, 21)
                SpellEntry const* biteInfo = sSpellStore.LookupEntry(kShadowBite);
                SpellScalingEntry const* scaling = biteInfo ? biteInfo->GetSpellScaling() : NULL;
                GtSpellScalingEntry const* gt = scaling ? sGtSpellScalingStore.LookupEntry(
                    (int32(scaling->Class) == -1 ? uint32(MAX_CLASSES - 1) : scaling->Class - 1) * GT_MAX_LEVEL + 85 - 1) : NULL;
                int64 const rollBase = scaling && gt ? int64(int32(scaling->Coefficient[0] * gt->value)) : -1;
                int64 const rollSpread = scaling && gt ? int64(int32(scaling->Coefficient[0] * gt->value * scaling->Variance[0])) / 2 : -1;
                // each bite lies in done(0) + (base +- spread) x M, with M the pet's multiplier per point (done(1000) - done(0)) / 1000
                int64 band[2][2] = { { 0, 0 }, { 0, 0 } };
                bool inBand[2] = { false, false };
                int64 const hits[2] = { a, b };
                for (uint32 i = 0; i < 2; ++i)
                {
                    int64 const d0 = Kept(st, kPlain + i, "done0"), d1000 = Kept(st, kPlain + i, "done");
                    double const m = double(d1000 - d0) / 1000.0;
                    band[i][0] = int64(double(d0) + double(rollBase - rollSpread) * m) - 2;
                    band[i][1] = int64(double(d0) + double(rollBase + rollSpread) * m) + 2;
                    inBand[i] = rollBase > 0 && d1000 > d0 && hits[i] >= band[i][0] && hits[i] <= band[i][1];
                }
                ran = ran && Kept(st, kSetup, "pet") == 1 && Kept(st, kSetup, "known") == 1 && Kept(st, kPlain, "cast") == int64(SPELL_CAST_OK) &&
                      Kept(st, kWith, "cast") == int64(SPELL_CAST_OK) && Kept(st, kWith, "held") == 1;
                bool const ok = ran && one && a > 0 && inBand[0] && inBand[1] && doneRatio >= 1140 && doneRatio <= 1160;
                std::string const value = "darkartsbite=hit=" + (one ? std::to_string(a) : std::string("none")) + "/" + (one ? std::to_string(b) : std::string("none")) +
                                          ",ratio=" + std::to_string(ratio) + ",done=" + std::to_string(doneA) + "/" + std::to_string(doneB) + ",doneratio=" + std::to_string(doneRatio) +
                                          ",band=" + std::to_string(band[0][0]) + ".." + std::to_string(band[0][1]) + "/" + std::to_string(band[1][0]) + ".." + std::to_string(band[1][1]) +
                                          ",base=" + std::to_string(rollBase) + "+-" + std::to_string(rollSpread);
                std::string const detail =
                    "Dark Arts rank 3 (" + U(kDarkArts) + ") makes the Felhunter's Shadow Bite (" + U(kShadowBite) + ") hit and its own damage bonus 15 percent larger "
                    "(each hit inside its own roll's band, 1140 to 1160 thousandths for the bonus)";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kShadowBite = 54049;        ///< the Felhunter's Shadow Bite: +15 percent damage from Dark Arts rank 3
            static constexpr uint32 kDarkArts = 85284;          ///< rank 3: -750 ms on Firebolt, +15 percent on Legion Strike and on Shadow Bite
            static constexpr uint32 kHitMe = 100446;            ///< +20 percent spell hit against its holder, which the Camel holds from its spawn
            static constexpr uint32 kSetupMs = 500;
            static constexpr uint32 kBiteMs = 3000;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kSetup = 0;
            static constexpr uint32 kPlain = 1;
            static constexpr uint32 kWith = 2;
            static constexpr uint32 kEnd = 3;
            static constexpr size_t kSteps = 4;
        };
    }

    void RegisterWarlockDarkArtsScenarios(Runner& r)
    {
        r.Register(new WarlockDarkArtsFirebolt());
        r.Register(new WarlockDarkArtsShadowBite());
    }
}
