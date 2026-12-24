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

#include "Harness/scenarios/paladin/holy/HolyScenarioHelpers.h"
#include "entities/player/PlayerRegistry.h"
#include "spells/SpellCooldownMgr.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPaladinDaybreak.cpp
 * @brief The scenario of Daybreak (2106): the aura a heal can give, the Holy Shock it makes free, and the spend.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2106 reaches beyond the Holy prints: Daybreak's aura (88819) and its two
        /// ranks (88820, 88821), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& DaybreakPrints()
        {
            static std::vector<SpellPrint> const prints = HolyPrints(
            {
// 88819: 26 fields, fnv f066bf7c
{ 88819, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 2097152 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 88820: 26 fields, fnv 1a3fde2e
{ 88820, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 34359746576 }, { "eff0.EffectTriggerSpell", 88819 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 88821: 26 fields, fnv 1a3fde2e
{ 88821, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 34359746576 }, { "eff0.EffectTriggerSpell", 88819 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S2106 `paladin-daybreak`: a level 85 human paladin with the Holy path (HolyPath), Daybreak at rank 2 (88821,
         * 20 percent), the mastery passive (HolyMasteryKit) and Flash of Light, Holy Light, Divine Light and Holy
         * Radiance taught; a mage of his group 8 yards to his left at half its health, and the Camel three yards
         * ahead. Nine steps, each acting at its start with his mana full and the cast made as the cast handler makes
         * it (CastAsHandler), and read at its end (the stepped clock never runs a stored cooldown out, so a cooldown a
         * cast started is still in his store at the read):
         *  - 0: Flash of Light at the mage, the roll of 88821 forced to land (ForceProc, twice: see below); read: 88819
         *    held (`gain`);
         *  - 1: Holy Shock at the mage; read: no cooldown stored (`free`) and 88819 gone;
         *  - 2: Holy Shock at the mage again; read: a cooldown stored, which is the aura's spend (`spent`: the gain,
         *    the aura gone after the first and the next Holy Shock starting a cooldown);
         *  - 3 to 5: the same with Divine Light and a Holy Shock at the Camel, the magic roll of its strike made a hit;
         *  - 6: Holy Radiance at the mage with the roll of 88821 forced to land: the roll is asked for it, and the
         *    mask of the row (which names no Holy Radiance) refuses the aura; read: 88819 not held (`radiance`);
         *  - 7: Holy Shock at the mage, no aura: its cooldown runs;
         *  - 8: Flash of Light at the mage with the roll forced, the Holy Shock's cooldown left running; read: 88819
         *    held and the cooldown still stored (`running`: gaining the aura clears no cooldown; it is OK only when the
         *    aura stands).
         * A cast asks the chance of a proc aura twice: at its end (PROC_EX_CAST_END, SpellCast.cpp, which rolls before
         * the mask and the cast-end filter drop the event, UnitAuraProcs.cpp) and at its hit, which is the one that
         * gives the aura. Each cast of the scenario therefore arms two answers (ArmDaybreak); an answer no roll takes
         * is dropped at the read of its step.
         *
         * `daybreak`: `gain=<yes|no>/<yes|no>,free=<yes|no>/<yes|no>,spent=<yes|no>/<yes|no>,radiance=<yes|no>,
         * running=<kept|cleared>`, the pairs for Flash of Light with a Holy Shock on the friend and for Divine Light
         * with a Holy Shock on the enemy. OK at `gain=yes/yes,free=yes/yes,spent=yes/yes,radiance=no,running=kept`.
         * BUG on the base with the old database (the client's class mask on 88820 and 88821 names none of the three
         * heals): `gain=no/no,free=no/no,spent=no/no,radiance=no,running=kept`. BUG on the base with the update
         * Rel22_16_049 but no code (the aura is never spent): `gain=yes/yes,free=yes/yes,spent=no/no,radiance=no,
         * running=kept`. Say in the run's notes which of the two bases ran. INVALID when a cast is refused by the
         * spellbook or a unit did not spawn.
         */
        class PaladinDaybreak : public PaladinHolyScenario
        {
        public:
            PaladinDaybreak() : PaladinHolyScenario("paladin-daybreak", 2106, "daybreak") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return PaladinTalents(Appended(HolyPath(), { kDaybreakRank2 }));
            }

            std::vector<uint32> KitSpells() const override
            {
                return Appended(HolyMasteryKit(), { kFlash, kHolyLight, kDivineLight, kHolyRadiance });
            }

            void AfterStage(Player& p) override
            {
                m_friend = ObjectGuid();
                if (Player* mate = InjuredFriend(CLASS_MAGE, kFriendYards, kFriendDegrees, kFriendPercent))
                {
                    m_friend = mate->GetObjectGuid();
                }
                m_rec.Note(std::string("his friend was ") + (m_friend ? "spawned" : "not spawned") +
                           "; he holds Daybreak rank 2: " + (p.HasSpell(kDaybreakRank2) ? "yes" : "no"));
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    uint32 const everyMs = k == kRadianceStep ? kLongStepMs : kStepMs;
                    steps.push_back(WaitRead(everyMs, everyMs - kReadBeforeEndMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return DaybreakPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                Player* mate = m_friend ? sPlayerRegistry.Find(m_friend) : NULL;
                if (!p || !camel || !mate)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                DropForced();
                DropForcedProcs();
                if (atRead)
                {
                    reads["aura"] = Holds(p, kDaybreakAura);
                    SpellCooldowns const& stored = p->Casting().GetSpellCooldownMgr().GetSpellCooldownMap();
                    reads["stored"] = stored.find(kHolyShockSpell) != stored.end() ? 1 : 0;
                    m_rec.Note("step " + U(k) + " read: Daybreak " + (reads["aura"] ? "held" : "not held") +
                               ", Holy Shock cooldown " + (reads["stored"] ? "stored" : "not stored"));
                    if (k == kSteps - 1)
                    {
                        GroupBreak(*p);
                    }
                    return;
                }
                mate->SetHealth(mate->GetMaxHealth() / 2);
                camel->SetHealth(camel->GetMaxHealth());
                SetMana(*p, p->GetMaxPower(POWER_MANA));
                switch (k)
                {
                    case 0:     reads["cast"] = Gain(*p, *mate, kFlash, k); break;
                    case 3:     reads["cast"] = Gain(*p, *mate, kDivineLight, k); break;
                    case 1:
                    case 2:     reads["cast"] = Shock(*p, *mate, false, k); break;
                    case 4:
                    case 5:     reads["cast"] = Shock(*p, *camel, true, k); break;
                    case 6:
                        p->Auras().RemoveAurasDueToSpell(kDaybreakAura);
                        ReadyAgain(*p, kHolyRadiance);
                        ArmDaybreak(*p);
                        reads["cast"] = int64(CastAsHandler(p, kHolyRadiance, mate, uint8(k + 1)));
                        break;
                    case 7:
                        p->Auras().RemoveAurasDueToSpell(kDaybreakAura);
                        reads["cast"] = Shock(*p, *mate, false, k);
                        break;
                    case 8:
                        // the cooldown of step 7 is left running: only Flash of Light is made ready
                        p->Auras().RemoveAurasDueToSpell(kDaybreakAura);
                        ReadyAgain(*p, kFlash);
                        ArmDaybreak(*p);
                        reads["cast"] = int64(CastAsHandler(p, kFlash, mate, uint8(k + 1)));
                        break;
                    default:
                        break;
                }
                m_rec.Note("step " + U(k) + ": cast " + std::to_string(reads["cast"]));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (!m_friend)
                {
                    return "INVALID(his friend was not staged)";
                }
                static uint32 const casts[kSteps] = { kFlash, kHolyShockSpell, kHolyShockSpell, kDivineLight,
                                                      kHolyShockSpell, kHolyShockSpell, kHolyRadiance,
                                                      kHolyShockSpell, kFlash };
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    if (Kept(st, k, "cast") != int64(casts[k]))
                    {
                        return "INVALID(step " + U(k) + ": the cast was refused by the spellbook)";
                    }
                }
                bool gain[2], noCooldown[2], spent[2];
                for (uint32 round = 0; round < 2; ++round)
                {
                    uint32 const first = round * 3;
                    gain[round] = Kept(st, first, "aura") == 1;
                    noCooldown[round] = Kept(st, first + 1, "stored") == 0;
                    bool const gone = Kept(st, first + 1, "aura") == 0;
                    bool const starts = Kept(st, first + 2, "stored") == 1;
                    spent[round] = gain[round] && gone && starts;
                }
                bool const radiance = Kept(st, kRadianceStep, "aura") == 1;
                bool const running = Kept(st, kRunningStep, "stored") == 1;
                bool const standing = Kept(st, kRunningStep, "aura") == 1;

                std::string const value =
                    std::string("gain=") + Word(gain[0]) + "/" + Word(gain[1]) + ",free=" + Word(noCooldown[0]) +
                    "/" + Word(noCooldown[1]) + ",spent=" + Word(spent[0]) + "/" + Word(spent[1]) + ",radiance=" +
                    Word(radiance) + ",running=" + (running ? "kept" : "cleared");
                bool const ok = gain[0] && gain[1] && noCooldown[0] && noCooldown[1] && spent[0] && spent[1] &&
                                !radiance && running && standing;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "a Flash of Light and a Divine Light, each with the roll of Daybreak forced, give him 88819; "
                       "the next Holy Shock, at a friend or at an enemy, starts no cooldown and takes the aura off, "
                       "and the Holy Shock after it starts one; a Holy Radiance gives no aura; an aura gained while "
                       "a Holy Shock's cooldown runs leaves the cooldown as it is)";
            }

        private:
            static constexpr uint32 kDaybreakRank2 = 88821;
            static constexpr uint32 kDaybreakAura = 88819;
            static constexpr uint32 kFlash = 19750;
            static constexpr uint32 kHolyLight = 635;
            static constexpr uint32 kDivineLight = 82326;
            static constexpr uint32 kHolyRadiance = 82327;
            static constexpr float kFriendYards = 8.0f;
            static constexpr float kFriendDegrees = 90.0f;
            static constexpr float kFriendPercent = 50.0f;
            static constexpr uint32 kSteps = 9;
            static constexpr uint32 kRadianceStep = 6;
            static constexpr uint32 kRunningStep = 8;
            static constexpr uint32 kStepMs = 6000;
            static constexpr uint32 kLongStepMs = 8000;
            static constexpr uint32 kReadBeforeEndMs = 500;     ///< the read, after the longest cast of a step

            ObjectGuid m_friend;

            /// The roll of Daybreak's rank forced to land twice: the cast-end event and the hit each ask it.
            static void ArmDaybreak(Player& p)
            {
                ForceProc(p, kDaybreakRank2, true);
                ForceProc(p, kDaybreakRank2, true);
            }

            /// `spell` (Flash of Light or Divine Light) at `target` with the roll of Daybreak's rank forced to land and
            /// the aura taken off first, his cooldown and the global cooldown of it taken off; the spell cast, 0 when
            /// the spellbook refused it.
            int64 Gain(Player& p, Unit& target, uint32 spell, uint32 k)
            {
                p.Auras().RemoveAurasDueToSpell(kDaybreakAura);
                ReadyAgain(p, spell);
                ArmDaybreak(p);
                return int64(CastAsHandler(&p, spell, &target, uint8(k + 1)));
            }

            /// Holy Shock at `target`, made ready first; for an enemy the magic hit, resist and partial resist rolls of
            /// the strike (25912, a magic-class spell; the cast itself, 20473, has no damage class and asks none) made
            /// a plain hit. The spell cast, 0 when the spellbook refused it.
            int64 Shock(Player& p, Unit& target, bool hostile, uint32 k)
            {
                ReadyAgain(p, kHolyShockSpell);
                if (hostile)
                {
                    Force(p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::MagicResist, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::PartialResist, Combat::ForcedOutcome::Hit);
                }
                return int64(CastAsHandler(&p, kHolyShockSpell, &target, uint8(k + 1)));
            }
        };
    }

    void RegisterPaladinDaybreakScenarios(Runner& r)
    {
        r.Register(new PaladinDaybreak());
    }
}
