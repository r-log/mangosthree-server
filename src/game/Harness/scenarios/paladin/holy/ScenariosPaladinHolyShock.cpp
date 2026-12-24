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
#include "Opcodes.h"
#include "entities/player/PlayerRegistry.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPaladinHolyShock.cpp
 * @brief The scenarios of Holy Shock (2107, what it casts and the Holy Power of a hit and of a miss) and of Infusion of
 * Light (2108, a guard for the heal Holy Shock casts).
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2108 reaches beyond the Holy prints: the first rank's aura of Infusion of
        /// Light (53672), as prints.py writes it from the client data.
        std::vector<SpellPrint> const& InfusionPrints()
        {
            static std::vector<SpellPrint> const prints = HolyPrints(
            {
// 53672: 26 fields, fnv b029f4a8
{ 53672, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -750 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 3221225472 }, { "eff0.EffectSpellClassMask.Flags2", 1536 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S2107 `paladin-holy-shock`: a level 85 human paladin with the Holy path (HolyPath) and the mastery passive
         * (HolyMasteryKit), a mage of his group 8 yards to his left at half its health and the Camel three yards ahead.
         * Three steps, each acting at its start with his mana full, his Holy Power at 0, Holy Shock made ready and the
         * cast made as the cast handler makes it (CastAsHandler), and read at its end:
         *  - 0: Holy Shock at the mage;
         *  - 1: Holy Shock at the Camel, the magic hit, resist and partial resist rolls of the strike made a plain hit
         *    (25912 is a magic-class spell; 20473, the cast, has no damage class and asks none);
         *  - 2: Holy Shock at the Camel, the magic hit roll made a miss.
         *
         * `holyShock`: `friend=<the heal logged at the mage, 0 for none>,foe=<the damage logged on the Camel in step 1,
         * 0 for none>,power=<his Holy Power at the end of step 0>/<1>/<2>`. OK at
         * `friend=25914,foe=25912,power=1/1/0`: one Holy Power for the heal at a friend and for the hit at an enemy,
         * none for the miss (since 4.0.6 a Holy Shock that misses gives no Holy Power). BUG on the base, where the
         * energize of the strike is aimed at the paladin and so never misses: `friend=25914,foe=25912,power=1/1/1`.
         * INVALID when a cast is refused by the spellbook, a unit did not spawn or the forced miss was not the strike's
         * (no cast of 25912 that lists the Camel as missed in step 2, or a damage log of it).
         */
        class PaladinHolyShock : public PaladinHolyScenario
        {
        public:
            PaladinHolyShock() : PaladinHolyScenario("paladin-holy-shock", 2107, "holyShock") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return PaladinTalents(HolyPath()); }

            std::vector<uint32> KitSpells() const override { return HolyMasteryKit(); }

            void AfterStage(Player& /*p*/) override
            {
                m_friend = ObjectGuid();
                if (Player* mate = InjuredFriend(CLASS_MAGE, kFriendYards, kFriendDegrees, kFriendPercent))
                {
                    m_friend = mate->GetObjectGuid();
                }
                m_rec.Note(std::string("his friend was ") + (m_friend ? "spawned" : "not spawned"));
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

            std::vector<SpellPrint> Prints() const override { return HolyPrints(); }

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
                if (atRead)
                {
                    reads["power"] = int64(HolyPower(*p));
                    m_rec.Note("step " + U(k) + " read: his Holy Power " + std::to_string(reads["power"]));
                    if (k == kSteps - 1)
                    {
                        GroupBreak(*p);
                    }
                    return;
                }
                mate->SetHealth(mate->GetMaxHealth() / 2);
                camel->SetHealth(camel->GetMaxHealth());
                SetMana(*p, p->GetMaxPower(POWER_MANA));
                SetHolyPower(*p, 0);
                ReadyAgain(*p, kHolyShockSpell);
                Unit* target = mate;
                if (k != 0)
                {
                    target = camel;
                }
                if (k == 1)
                {
                    Force(*p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                    Force(*p, Combat::ForcedRoll::MagicResist, Combat::ForcedOutcome::Hit);
                    Force(*p, Combat::ForcedRoll::PartialResist, Combat::ForcedOutcome::Hit);
                }
                else if (k == 2)
                {
                    Force(*p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Miss);
                }
                reads["cast"] = int64(CastAsHandler(p, kHolyShockSpell, target, uint8(k + 1)));
                m_rec.Note("step " + U(k) + ": Holy Shock at his " + (k == 0 ? "friend" : "Camel") + ": cast " +
                           std::to_string(reads["cast"]));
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
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    if (Kept(st, k, "cast") != int64(kHolyShockSpell))
                    {
                        return "INVALID(step " + U(k) + ": the cast was refused by the spellbook)";
                    }
                }
                if (!HitAmounts(2, kStrikeSpell).empty() || st.targets.empty() ||
                    MissesOf(2, st.targets[0], kStrikeSpell) != 1)
                {
                    return "INVALID(the forced miss was not the strike's: step 2 holds no cast of 25912 that "
                           "lists the Camel as missed, or the Camel took a hit of it)";
                }
                uint32 const friendHeal = HealsBy(0, st.player, m_friend, kHolyShockHealSpell).count;
                uint32 const foeHits = uint32(HitAmounts(1, kStrikeSpell).size());
                int64 const power[kSteps] = { Kept(st, 0, "power"), Kept(st, 1, "power"), Kept(st, 2, "power") };

                std::string const value = "friend=" + U(friendHeal ? kHolyShockHealSpell : 0u) + ",foe=" +
                                          U(foeHits ? kStrikeSpell : 0u) + ",power=" +
                                          Slashed({ power[0], power[1], power[2] });
                bool const ok = friendHeal == 1 && foeHits == 1 && power[0] == 1 && power[1] == 1 && power[2] == 0;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Holy Shock at a friend casts the heal 25914 and gives one Holy Power, at an enemy it casts "
                       "the damage 25912 and gives one, and a strike that missed gives none: the friend's heals " +
                       U(friendHeal) + ", the Camel's hits " + U(foeHits) + ")";
            }

        private:
            static constexpr uint32 kStrikeSpell = 25912;
            static constexpr float kFriendYards = 8.0f;
            static constexpr float kFriendDegrees = 90.0f;
            static constexpr float kFriendPercent = 50.0f;
            static constexpr uint32 kSteps = 3;
            static constexpr uint32 kStepMs = 5000;

            ObjectGuid m_friend;

            /// His casts of `spell` in step k's windows whose SMSG_SPELL_GO lists `target` alone as missed, with the
            /// condition miss (SPELL_MISS_MISS). A spell that misses writes no SMSG_SPELLLOGMISS.
            uint32 MissesOf(uint32 k, ObjectGuid target, uint32 spell) const
            {
                Trace::Roles roles = m_rec.Roles();
                roles.target = target.GetRawValue();
                std::string const head = "spell=" + U(spell) + " ";
                std::string const missed = " miss=[target:" + U(uint32(SPELL_MISS_MISS)) + "]";
                uint32 found = 0;
                for (std::string const& window : StepWindows(k))
                {
                    for (Recorder::Seen const* seen : m_rec.SeenIn(window, SMSG_SPELL_GO))
                    {
                        std::string text;
                        if (!seen->payload.empty() &&
                            Trace::DecodeSpellCast(true, &seen->payload[0], seen->payload.size(), roles, text) &&
                            text.compare(0, head.size(), head) == 0 && text.find(" caster=self ") != std::string::npos &&
                            text.find(missed) != std::string::npos)
                        {
                            ++found;
                        }
                    }
                }
                return found;
            }
        };

        /**
         * S2108 `paladin-infusion`, a guard for the cast Holy Shock sends on (it reads the same on the base and on the
         * head): a level 85 human paladin with the Holy path, Infusion of Light at rank 2 (53576) and the mastery
         * passive, Divine Light taught, a mage of his group 8 yards to his left at half its health. Four steps, each
         * acting at its start with his mana full, the Holy Shock and the Divine Light made ready and the cast made as
         * the cast handler makes it, and read at its end:
         *  - 0: Holy Shock at the mage, the next heal made a crit (NextHealCrits, the special crit roll forced); read:
         *    54149 held (`onCrit`) and its full duration;
         *  - 1: 54149 taken off, Holy Shock at the mage, the next heal made a plain hit; read: 54149 held (`plain`);
         *  - 2: 54149 taken off, Holy Shock at the mage, a crit; read: 54149 held;
         *  - 3: Divine Light at the mage, the next heal made a plain hit; read: 54149 not held (`spent`, with the read
         *    of step 2).
         *
         * `infusion`: `onCrit=<yes|no>,plain=<yes|no>,left=<seconds of 54149's whole duration, none for no aura>s,
         * spent=<yes|no>`. OK at `onCrit=yes,plain=no,left=15s,spent=yes` on both trees. INVALID when a cast is
         * refused by the spellbook or the friend was not staged.
         */
        class PaladinInfusion : public PaladinHolyScenario
        {
        public:
            PaladinInfusion() : PaladinHolyScenario("paladin-infusion", 2108, "infusion") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return PaladinTalents(Appended(HolyPath(), { kInfusionRank2 }));
            }

            std::vector<uint32> KitSpells() const override
            {
                return Appended(HolyMasteryKit(), { kDivineLight });
            }

            void AfterStage(Player& /*p*/) override
            {
                m_friend = ObjectGuid();
                if (Player* mate = InjuredFriend(CLASS_MAGE, kFriendYards, kFriendDegrees, kFriendPercent))
                {
                    m_friend = mate->GetObjectGuid();
                }
                m_rec.Note(std::string("his friend was ") + (m_friend ? "spawned" : "not spawned"));
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(WaitRead(kStepMs, kReadMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return InfusionPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                Player* mate = m_friend ? sPlayerRegistry.Find(m_friend) : NULL;
                if (!p || !mate)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                DropForced();
                if (atRead)
                {
                    SpellAuraHolder const* holder = p->Auras().GetSpellAuraHolder(kInfusionAura);
                    reads["aura"] = holder ? 1 : 0;
                    reads["whole"] = holder ? int64(holder->GetAuraMaxDuration()) : -1;
                    m_rec.Note("step " + U(k) + " read: 54149 " + (holder ? "held" : "not held"));
                    if (k == kSteps - 1)
                    {
                        GroupBreak(*p);
                    }
                    return;
                }
                mate->SetHealth(mate->GetMaxHealth() / 2);
                SetMana(*p, p->GetMaxPower(POWER_MANA));
                uint32 const spell = k == kDivineLightStep ? kDivineLight : kHolyShockSpell;
                if (k != kDivineLightStep)
                {
                    p->Auras().RemoveAurasDueToSpell(kInfusionAura);
                }
                ReadyAgain(*p, spell);
                if (k == 0 || k == 2)
                {
                    NextHealCrits(*p);
                }
                else
                {
                    NextHealPlain(*p);
                }
                reads["cast"] = int64(CastAsHandler(p, spell, mate, uint8(k + 1)));
                m_rec.Note("step " + U(k) + ": " + (k == kDivineLightStep ? "Divine Light" : "Holy Shock") +
                           " at his friend: cast " + std::to_string(reads["cast"]));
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
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    uint32 const wanted = k == kDivineLightStep ? kDivineLight : kHolyShockSpell;
                    if (Kept(st, k, "cast") != int64(wanted))
                    {
                        return "INVALID(step " + U(k) + ": the cast was refused by the spellbook)";
                    }
                }
                bool const onCrit = Kept(st, 0, "aura") == 1;
                bool const plain = Kept(st, 1, "aura") == 1;
                int64 const whole = Kept(st, 0, "whole");
                bool const spent = Kept(st, 2, "aura") == 1 && Kept(st, kDivineLightStep, "aura") == 0;

                std::string const seconds = whole < 0 ? std::string("none") : std::to_string(whole / 1000);
                std::string const value = std::string("onCrit=") + Word(onCrit) + ",plain=" + Word(plain) + ",left=" +
                                          seconds + "s,spent=" + Word(spent);
                bool const ok = onCrit && !plain && whole == int64(kInfusionSeconds) * 1000 && spent;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "a crit of the heal Holy Shock casts gives him 54149 for " + U(kInfusionSeconds) +
                       " s, a plain heal gives none, and the next Divine Light takes it off)";
            }

        private:
            static constexpr uint32 kInfusionRank2 = 53576;
            static constexpr uint32 kInfusionAura = 54149;
            static constexpr uint32 kInfusionSeconds = 15;
            static constexpr uint32 kDivineLight = 82326;
            static constexpr uint32 kDivineLightStep = 3;
            static constexpr float kFriendYards = 8.0f;
            static constexpr float kFriendDegrees = 90.0f;
            static constexpr float kFriendPercent = 50.0f;
            static constexpr uint32 kSteps = 4;
            static constexpr uint32 kStepMs = 6000;
            static constexpr uint32 kReadMs = 5500;     ///< after the Divine Light's cast time

            ObjectGuid m_friend;
        };
    }

    void RegisterPaladinHolyShockScenarios(Runner& r)
    {
        r.Register(new PaladinHolyShock());
        r.Register(new PaladinInfusion());
    }
}
