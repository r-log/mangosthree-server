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

#include <cstdio>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarlockBurningEmbers.cpp
 * @brief Burning Embers' scenario: its second rank (85112), a share of a hit spread over seven ticks. Order 1364.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1364 `warlock-burning-embers`: Burning Embers' second rank (85112: 50 percent of a hit over seven ticks, a cap of
         * (the spell power x 1.4 + the second effect's flat part) / 7 a tick; taught as a spell, its aura put on him by call
         * when learning left him without it) on a level 85 Destruction warlock with 1000 spell power staged (1171 with his
         * Intellect's share, as 1314 reads it: the cap reads the engine's figure), Precision and no crit,
         * his Imp (416, by PetEntry, that learns its spells as a summoned one does) with Precision and Denounce (85509, aura
         * 290 at -100: it can not crit), and the Camel six yards ahead. His mana and the Imp's are set to their maxima
         * before each cast, and the Imp is set down two yards west of the Camel, facing it, before each Firebolt, which it
         * casts through the pet cast handler's calls (PetCastAsHandler); the warlock's Soul Fire (6353, a cast of 4.0 s) is
         * the handler's too. Steps, each a wait whose act is named:
         *  1. at 0.3 s: nothing cast; the Imp is made ready (its auras put on it, its spells and the owner's numbers read);
         *     the step lasts 0.5 s;
         *  2. at 0.8 s: the Camel's 85421 read (none), the Imp's Firebolt at the Camel (a cast of 2.5 s and a flight of 0.13
         *     s: hit H1); the step lasts 4.0 s;
         *  3. at 4.8 s: the Camel's 85421 read (his own holder and the Imp's: the ember is the warlock's), then the second
         *     Firebolt (hit H2); the step lasts 4.0 s;
         *  4. at 8.8 s: the Camel's 85421 read, then Soul Fire at the Camel (a cast of 4.0 s and a flight of 0.25 s: hit
         *     H3); the step lasts 5.0 s;
         *  5. at 13.8 s: the Camel's 85421 read; the step lasts 3.5 s, so that three ticks of the last ember fall in it.
         *
         * `embers`: `embers=first=<the first ember's tick>/<its whole duration in ms>,second=<the tick after the second
         * Firebolt>/<its whole duration>,soulFire=<the tick after Soul Fire>/<the cap>`, `none` for an ember that is not
         * there. OK when each hit is one plain log (no crit) and the warlock, not the Imp, holds the ember after each of
         * them: the first tick is H1 x 50 / 100 / 7 (cut), the second is the first plus H2 x 50 / 100 / 7, the third is
         * the second plus H3 x 50 / 100 / 7 held at the cap (the warlock's fire spell power x 7 / 10 x 2 + the talent's
         * second effect, over 7), which binds (Soul Fire's hit, about 4,000 to 4,700 with Fiery Apocalypse's 10 and
         * Cataclysm's 25 percent, gives a share of about 285 to 335 against a cap of 220); each ember's whole duration is
         * 7,000 ms, the re-cast of the same caster keeping the tick that is due on top of it (UnitAura.cpp's
         * CarryPeriodicTimers: up to one more period), and has more than 4,000 ms left a second or two after the hit
         * that made it; and the first tick of the second step's windows is the first ember's amount and the first tick of
         * the last step's windows is the last ember's: the tick lands as it was cast (the ember takes no done bonus, the
         * Camel no taken bonus). The client's text: "Your Soul Fire and your Imp's Firebolt cause a Burning Ember
         * damage-over-time effect on the target equal to $s1% of the damage done"; Patch 4.3.0 made it 25 / 50 percent. The
         * master has no ember at all (BUG).
         */
        class WarlockBurningEmbers : public WarlockImpTalentsScenario
        {
        public:
            WarlockBurningEmbers() : WarlockImpTalentsScenario("warlock-burning-embers", 1364, "embers") {}

        protected:
            std::vector<uint32> PassiveTalents() const override { return { kBurningEmbers }; }
            // the talent is not taught: its passive takes its scaling row's cast time and would land a second holder 3 s
            // later (each holder procs); it is put on him by call alone, with him as its caster
            std::vector<uint32> Spells() const override { return { kSoulFire }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kSetupMs), Wait(kFireboltMs), Wait(kFireboltMs), Wait(kSoulFireMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return PrintsWith({ kDenounce, kBurningEmbers, kBurningEmber, kFirebolt, kSoulFire });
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
                ObjectGuid const own = p->GetObjectGuid();
                if (k == kSetupStep)
                {
                    reads["pet"] = pet && pet->GetEntry() == kImpEntry ? 1 : 0;
                    reads["talent"] = Holds(p, kBurningEmbers);
                    reads["percent"] = EffectAmount(p, kBurningEmbers, EFFECT_INDEX_0);
                    reads["flat"] = EffectAmount(p, kBurningEmbers, EFFECT_INDEX_1);
                    reads["sp"] = p->SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_FIRE);
                    m_rec.Note("his Burning Embers (" + U(kBurningEmbers) + "): " + HolderOf(p, kBurningEmbers) + ", the percent " + std::to_string(reads["percent"]) +
                               ", the cap's flat part " + std::to_string(reads["flat"]) + "; his fire spell power " + std::to_string(reads["sp"]));
                    if (!pet)
                    {
                        m_rec.Note("he has no Imp; nothing is cast");
                        return;
                    }
                    PutAura(pet, kPrecision);
                    PutReadyAura(pet, kDenounce, kTenMinutesMs, pet);
                    reads["known"] = pet->HasSpell(kFirebolt) ? 1 : 0;
                    m_rec.Note(OwnerText(ReadOwner(*p)));
                    m_rec.Note(DemonText(ReadDemon(pet)));
                    m_rec.Note(std::string("the Imp knows Firebolt: ") + (reads["known"] ? "yes" : "no") + "; its all-crit auras sum to " +
                               std::to_string(pet->GetTotalAuraModifier(SPELL_AURA_MOD_ALL_CRIT_CHANCE)) + "; its Precision " + (pet->HasAura(kPrecision) ? "held" : "not held"));
                    return;
                }
                if (!pet || !camel)
                {
                    m_rec.Note("he has no Imp, or no Camel to burn; nothing is cast");
                    return;
                }
                if (k >= kFirstFireboltStep)
                {
                    ReadHolder(reads, camel, kBurningEmber, own, "e");
                    SpellAuraHolder const* impsEmber = camel->GetSpellAuraHolder(kBurningEmber, pet->GetObjectGuid());
                    reads["imps"] = impsEmber ? 1 : 0;
                    m_rec.Note("the Camel's ember (" + U(kBurningEmber) + ") of his: " + std::string(reads["e.held"] ? "held" : "not held") + ", amount " + std::to_string(reads["e.amount"]) +
                               ", whole " + std::to_string(reads["e.whole"]) + " ms, " + std::to_string(reads["e.left"]) + " ms left; one of the Imp's: " + (reads["imps"] ? "held" : "not held"));
                }
                if (k == kFirstFireboltStep || k == kSecondFireboltStep)
                {
                    pet->SetPower(POWER_MANA, pet->GetMaxPower(POWER_MANA));
                    PlaceBeside(pet, camel);
                    reads["cast"] = int64(PetCastAsHandler(p, pet, kFirebolt, camel, uint8(k + 1)));
                    m_rec.Note("the Imp casts Firebolt at the Camel: the pet cast handler answers " + std::to_string(reads["cast"]) + " (SPELL_CAST_OK, 255, is a cast made)");
                    return;
                }
                if (k == kSoulFireStep)
                {
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    reads["cast"] = int64(CastAsHandler(p, kSoulFire, camel, uint8(k + 1)));
                    m_rec.Note("he casts Soul Fire at the Camel: cast " + U(uint32(reads["cast"])));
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
                    ran = ran && Kept(st, k, "ran") == 1 && Kept(st, k, "read") == 1;
                }
                ran = ran && Kept(st, kSetupStep, "pet") == 1 && Kept(st, kSetupStep, "known") == 1 && Kept(st, kSetupStep, "talent") == 1 &&
                      Kept(st, kFirstFireboltStep, "cast") == int64(SPELL_CAST_OK) && Kept(st, kSecondFireboltStep, "cast") == int64(SPELL_CAST_OK) &&
                      Kept(st, kSoulFireStep, "cast") == int64(kSoulFire);

                // The three hits, each one plain log.
                std::vector<DamageLine> const first = DamageLogs(kFirstFireboltStep, kFirebolt);
                std::vector<DamageLine> const second = DamageLogs(kSecondFireboltStep, kFirebolt);
                std::vector<DamageLine> const fire = DamageLogs(kSoulFireStep, kSoulFire);
                bool const plain = first.size() == 1 && second.size() == 1 && fire.size() == 1 && !first[0].crit && !second[0].crit &&
                                   !fire[0].crit && first[0].damage > 0 && second[0].damage > 0 && fire[0].damage > 0;
                int64 const h1 = plain ? int64(first[0].damage) : 0;
                int64 const h2 = plain ? int64(second[0].damage) : 0;
                int64 const h3 = plain ? int64(fire[0].damage) : 0;

                // The ticks the ember is wanted to hold.
                int64 const percent = Kept(st, kSetupStep, "percent");
                int64 const flat = Kept(st, kSetupStep, "flat");
                int64 const cap = Cap(Kept(st, kSetupStep, "sp"), kEmberRank, flat);
                int64 const want1 = Capped(Share(h1, kEmberPercent), cap);
                int64 const want2 = Capped(want1 + Share(h2, kEmberPercent), cap);
                int64 const want3 = Capped(want2 + Share(h3, kEmberPercent), cap);
                bool const bound = want2 + Share(h3, kEmberPercent) > cap && cap > 0 && want2 < cap;

                // What the Camel held at each read: the warlock's own ember, never the Imp's.
                int64 const a1 = Kept(st, kSecondFireboltStep, "e.amount");
                int64 const a2 = Kept(st, kSoulFireStep, "e.amount");
                int64 const a3 = Kept(st, kEndStep, "e.amount");
                int64 const whole1 = Kept(st, kSecondFireboltStep, "e.whole");
                int64 const whole2 = Kept(st, kSoulFireStep, "e.whole");
                int64 const whole3 = Kept(st, kEndStep, "e.whole");
                bool const held = Kept(st, kFirstFireboltStep, "e.held") == 0 && Kept(st, kSecondFireboltStep, "e.held") == 1 &&
                                  Kept(st, kSoulFireStep, "e.held") == 1 && Kept(st, kEndStep, "e.held") == 1;
                bool const impless = Kept(st, kFirstFireboltStep, "imps") == 0 && Kept(st, kSecondFireboltStep, "imps") == 0 &&
                                     Kept(st, kSoulFireStep, "imps") == 0 && Kept(st, kEndStep, "imps") == 0;
                bool const wholes = whole1 == kEmberMs && whole2 >= kEmberMs && whole2 <= kEmberMs + kTickMs && whole3 >= kEmberMs && whole3 <= kEmberMs + kTickMs;
                bool const refreshed = Kept(st, kSoulFireStep, "e.left") > kRefreshedMs && Kept(st, kEndStep, "e.left") > kRefreshedMs && Kept(st, kSecondFireboltStep, "e.left") > 0;
                bool const ticks = a1 == want1 && a2 == want2 && a3 == want3 && a3 == cap && a1 > 0;

                // The tick lands as it was cast: the first tick of the second step's windows is the first ember's amount (the
                // second Firebolt has not landed yet), and the first tick of the last step's windows the last ember's.
                std::vector<uint32> const ticksTwo = TickAmounts(kSecondFireboltStep, kBurningEmber);
                std::vector<uint32> const ticksEnd = TickAmounts(kEndStep, kBurningEmber);
                bool const landed = !ticksTwo.empty() && !ticksEnd.empty() && int64(ticksTwo[0]) == a1 && int64(ticksEnd[0]) == a3;

                bool const ok = ran && plain && percent == kEmberPercent && flat > 0 && held && impless && wholes && refreshed && ticks && bound && landed;
                std::string const value = "embers=first=" + Shown(a1) + "/" + WholeText(whole1, 0) + ",second=" + Shown(a2) + "/" + WholeText(whole2, kTickMs) +
                                          ",soulFire=" + Shown(a3) + "/" + std::to_string(cap);
                std::string const detail =
                    "with Burning Embers' second rank (" + U(kBurningEmbers) + ") the warlock, not his Imp, holds one ember (" + U(kBurningEmber) + ") on the Camel: each hit of the Imp's Firebolt (" +
                    U(kFirebolt) + ") and of his Soul Fire (" + U(kSoulFire) + ") adds 50 percent of the hit over seven ticks to the tick it holds and puts it back to its 7000 ms, up to the cap of "
                    "(his fire spell power x 1.4 + the second effect) / 7, which Soul Fire's hit reaches; the tick lands as it was cast (Patch 4.3.0; \"equal to $s1% of the damage done\"); "
                    "the master has no ember";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kSetupMs = 500;
            static constexpr uint32 kFireboltMs = 4000;         ///< a cast of 2.5 s, a flight of 0.13 s, then the margin
            static constexpr uint32 kSoulFireMs = 5000;         ///< a cast of 4.0 s, a flight of 0.25 s, then the margin
            static constexpr uint32 kEndMs = 3500;              ///< three ticks of the last ember
            static constexpr size_t kSteps = 5;
            static constexpr uint32 kSetupStep = 0;
            static constexpr uint32 kFirstFireboltStep = 1;
            static constexpr uint32 kSecondFireboltStep = 2;
            static constexpr uint32 kSoulFireStep = 3;
            static constexpr uint32 kEndStep = 4;
        };
    }

    void RegisterWarlockBurningEmbersScenarios(Runner& r)
    {
        r.Register(new WarlockBurningEmbers());
    }
}
