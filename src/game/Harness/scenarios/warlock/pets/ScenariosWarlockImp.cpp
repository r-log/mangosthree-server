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

#include <cmath>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarlockImp.cpp
 * @brief The Imp's scenarios: Glyph of Imp's 20 percent of the damage of the Imp's Firebolt through the warlock's spell
 * modifiers, read from the Imp's own damage bonus. Order 1378.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1378 `warlock-glyph-of-imp`: Glyph of Imp (56248: ADD_PCT_MODIFIER 20 on the Imp's Firebolt, "Increases the damage
         * done by your Imp's Firebolt spell by 20%"; GlyphProperties 284) on a level 85 Destruction warlock with his Imp (416, by
         * PetEntry, that learns its spells as a summoned one does) with Precision and Denounce (85509, aura 290 at -100: it
         * cannot crit), the Camel six yards ahead. The glyph is staged as a glyph is (Scenario::StagePlayer). What his spell
         * modifiers make of 100 for Firebolt (3110) is read with the glyph and with its aura taken off him by call; the Imp
         * casts Firebolt (through the pet cast handler's calls, PetCastAsHandler) with each, the Imp set down two yards west of
         * the Camel, facing it, before each cast, its mana set to its maximum. Steps, each a wait whose act is named:
         *  1. at 0.3 s: the Imp made ready (its auras put on it, its spells read) and the modifier read with the glyph; the step
         *     lasts 0.5 s;
         *  2. at 0.8 s: the Imp's Firebolt at the Camel, a cast of 2.5 s and a flight of 0.13 s; the step lasts 4.0 s;
         *  3. at 4.8 s: the glyph taken off him, the modifier read again, then the Imp's Firebolt; 4.0 s;
         *  4. at 8.8 s: the step marks the end.
         *
         * `glyphofimp`: `glyphofimp=percent=<what 100 becomes with the glyph>/<without it>,done=<the Imp's done bonus of 1000 with the glyph>/<without it>,firebolt=<the hit with the glyph>/<the
         * hit without>`. OK at `percent=120/100` and the done ratio 120 (within 1), with each Firebolt one plain hit of the Imp: the glyph's modifier (the client's
         * data: 56248's one effect, ADD_PCT_MODIFIER 20 of the damage operation, class mask the Imp's Firebolt) applies to the
         * spell the Imp casts through its owner's spell modifiers (`UnitCombatBonus.cpp` takes them from the spell-modifier owner,
         * the warlock, for a pet) and not otherwise. The proof is the Imp's own damage path: `pet->SpellDamageBonusDone` of a
         * base of 1000 for Firebolt, read with and without the glyph, and `with * 100 / without` judged 120 within 1 (printed as
         * `done=<with>/<without>`; the warlock's own modifier read stays as the `percent` field). The two hits are printed and not
         * judged: Firebolt's base rolls in a band wider than the glyph's 20 percent. The master reads the same rows: the line is the same on both trees.
         */
        class WarlockGlyphOfImp : public WarlockImpTalentsScenario
        {
        public:
            WarlockGlyphOfImp() : WarlockImpTalentsScenario("warlock-glyph-of-imp", 1378, "glyphofimp") {}

        protected:
            std::vector<uint32> Glyphs() const override { return { kGlyphProperties }; }
            std::vector<uint32> Spells() const override { return { kSoulFire }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kSetupMs), Wait(kFireboltMs), Wait(kFireboltMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = PrintsWith({ kDenounce, kFirebolt });
                for (SpellPrint const& print : Extra())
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
                if (k == kSetupStep)
                {
                    reads["pet"] = pet && pet->GetEntry() == kImpEntry ? 1 : 0;
                    reads["glyph"] = Holds(p, kGlyphOfImp);
                    reads["percent"] = ModifiedPercent(p);
                    reads["done"] = ImpDone(pet, camel);
                    m_rec.Note("his Glyph of Imp (" + U(kGlyphOfImp) + "): " + HolderOf(p, kGlyphOfImp) + "; Firebolt's damage through his modifiers " +
                               std::to_string(reads["percent"]) + "%; the Imp's done bonus of 1000: " + std::to_string(reads["done"]));
                    if (!pet)
                    {
                        m_rec.Note("he has no Imp; nothing is cast");
                        return;
                    }
                    PutAura(pet, kPrecision);
                    PutReadyAura(pet, kDenounce, kTenMinutesMs, pet);
                    reads["known"] = pet->HasSpell(kFirebolt) ? 1 : 0;
                    m_rec.Note(std::string("the Imp knows Firebolt: ") + (reads["known"] ? "yes" : "no") + "; its Precision " + (pet->Auras().HasAura(kPrecision) ? "held" : "not held"));
                    return;
                }
                if (!pet || !camel)
                {
                    m_rec.Note("he has no Imp, or no Camel to burn; nothing is cast");
                    return;
                }
                if (k == kWithoutStep)
                {
                    p->Auras().RemoveAurasDueToSpell(kGlyphOfImp);
                    reads["glyphAfter"] = Holds(p, kGlyphOfImp);
                    reads["percent"] = ModifiedPercent(p);
                    reads["done"] = ImpDone(pet, camel);
                    m_rec.Note("his glyph taken off by call: " + std::string(reads["glyphAfter"] ? "still held" : "gone") + "; Firebolt's damage through his modifiers " +
                               std::to_string(reads["percent"]) + "%; the Imp's done bonus of 1000: " + std::to_string(reads["done"]));
                }
                pet->SetPower(POWER_MANA, pet->GetMaxPower(POWER_MANA));
                PlaceBeside(pet, camel);
                reads["cast"] = int64(PetCastAsHandler(p, pet, kFirebolt, camel, uint8(k + 1)));
                m_rec.Note("the Imp casts Firebolt at the Camel: the pet cast handler answers " + std::to_string(reads["cast"]) + " (SPELL_CAST_OK, 255, is a cast made)");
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
                ran = ran && Kept(st, kSetupStep, "pet") == 1 && Kept(st, kSetupStep, "known") == 1 && Kept(st, kSetupStep, "glyph") == 1 &&
                      Kept(st, kWithStep, "cast") == int64(SPELL_CAST_OK) && Kept(st, kWithoutStep, "cast") == int64(SPELL_CAST_OK) &&
                      Kept(st, kWithoutStep, "glyphAfter") == 0;
                std::vector<DamageLine> const with = DamageLogs(kWithStep, kFirebolt);
                std::vector<DamageLine> const without = DamageLogs(kWithoutStep, kFirebolt);
                bool const hits = with.size() == 1 && without.size() == 1 && !with[0].crit && !without[0].crit && with[0].damage > 0 && without[0].damage > 0;
                int64 const having = Kept(st, kSetupStep, "percent");
                int64 const lacking = Kept(st, kWithoutStep, "percent");
                int64 const doneWith = Kept(st, kSetupStep, "done");
                int64 const doneWithout = Kept(st, kWithoutStep, "done");
                bool const ratio = doneWith > 0 && doneWithout > 0 && doneWith * 100 / doneWithout >= 100 + kGlyphPercent - 1 && doneWith * 100 / doneWithout <= 100 + kGlyphPercent + 1;
                bool const ok = ran && hits && having == 100 + kGlyphPercent && lacking == 100 && ratio;
                std::string const value = "glyphofimp=percent=" + std::to_string(having) + "/" + std::to_string(lacking) + ",done=" + std::to_string(doneWith) + "/" +
                                          std::to_string(doneWithout) + ",firebolt=" +
                                          (with.size() == 1 ? U(with[0].damage) : std::string("none")) + "/" + (without.size() == 1 ? U(without[0].damage) : std::string("none"));
                std::string const detail =
                    "with Glyph of Imp (" + U(kGlyphOfImp) + ") his spell modifiers make 100 of the Imp's Firebolt (" + U(kFirebolt) + ") 120, and 100 once the glyph is off; the Imp's hits "
                    "go through the warlock's modifiers (the Imp's own done bonus of 1000 is 120 percent of the one without the glyph, within 1)";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// What his spell modifiers of the damage operation make of 100 for Firebolt (SpellModMgr::ApplySpellMod, the call
            /// the engine's own damage step makes), rounded.
            static int64 ModifiedPercent(Player* p)
            {
                float value = 100.0f;
                if (SpellModMgr* mods = p->GetSpellMods())
                {
                    mods->ApplySpellMod(kFirebolt, SPELLMOD_DAMAGE, value);
                }
                return int64(std::lround(value));
            }

            /// The Imp's own damage bonus of a base of 1000 for Firebolt (UnitCombat::SpellDamageBonusDone, which takes the owner's spell
            /// modifiers through the spell-modifier owner for a pet), at the Camel; -1 with no Imp or no Camel.
            static int64 ImpDone(Pet* pet, Creature* camel)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(kFirebolt);
                if (!pet || !camel || !info)
                {
                    return -1;
                }
                return int64(pet->Combat().SpellDamageBonusDone(camel, info, 1000, SPELL_DIRECT_DAMAGE));
            }

            static constexpr uint32 kGlyphProperties = 284;     ///< the GlyphProperties id of the glyph whose spell is 56248
            static constexpr uint32 kGlyphOfImp = 56248;        ///< +20 percent to the damage of the Imp's Firebolt
            static constexpr int64 kGlyphPercent = 20;          ///< 56248's one effect
            static constexpr uint32 kSetupMs = 500;
            static constexpr uint32 kFireboltMs = 4000;         ///< a cast of 2.5 s, a flight of 0.13 s, then the margin
            static constexpr uint32 kEndMs = 500;
            static constexpr size_t kSteps = 4;
            static constexpr uint32 kSetupStep = 0;
            static constexpr uint32 kWithStep = 1;
            static constexpr uint32 kWithoutStep = 2;

            static std::vector<SpellPrint> Extra()
            {
                return {
                    // 56248: 26 fields, fnv 1d6853c7
                    { 56248, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 4096 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }
        };
    }

    void RegisterWarlockImpScenarios(Runner& r)
    {
        r.Register(new WarlockGlyphOfImp());
    }
}
