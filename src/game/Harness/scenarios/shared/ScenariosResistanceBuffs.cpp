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
#include "entities/creature/Pet.h"
#include "entities/player/PlayerRegistry.h"

#include <algorithm>
#include <string>
#include <vector>

/**
 * @file ScenariosResistanceBuffs.cpp
 * @brief The scenarios of the resistance buffs and the raid stat buffs (2008 to 2011): the level formula and the lower
 * of the two levels (2008), the highest amount of a school alone (2009), Blessing of Kings and Mark of the Wild as one
 * buff (2010), the raid buffs that reach no pets (2011), the area auras that reach none (3680)
 * and the later form of a raid buff replacing the earlier (3682).
 *
 * The rule is no paladin's: it is the shared rule of every class's resistance buff, the racials and every raid stat
 * buff (spells/classes/shared/ResistanceBuffs.cpp). The scenarios stage the paladin because he casts the buffs the
 * rule is judged on (Resistance Aura, Blessing of Kings, Blessing of Might); a friend (the staged paladin's) of any
 * class holds them. They call no Shared:: leaf (they build on a base that has none): the level formula the rule
 * reckons is typed below as a judge, quoting the client's text of Resistance Aura (19891). On a base that gives the
 * buffs the scaled amounts of the data (461 Resistance Aura, 145 Shadow Protection and 269 Blessing of Kings and Mark
 * of the Wild at the level of the unit that holds them, 46 Aspect of the Wild), adds every resistance aura of a school
 * up, lets Blessing of Kings and Mark of the Wild stand together and fills a raid buff's targets with pets, every line
 * reads BUG.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what the scenarios put on units, cast or read, as prints.py writes them from the client
        /// data: Blessing of Kings (20217 with its single-target aura 79062 and its raid aura 79063), Mark of the
        /// Wild's raid aura (79061), Shadow Protection's raid aura (79107), Elemental Resistance (8185), Aspect of the
        /// Wild (20043), the Frost Resistance racial (20596), Blessing of Might (19740 with 79101 and 79102) and the
        /// Imp's Firebolt (3110); the base prints (the seals, the auras, Resistance Aura 19891 among them) come from
        /// PaladinPrints.
        std::vector<SpellPrint> const& ResistanceBuffPrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
            {
// 20217: 26 fields, fnv eff840ba
{ 20217, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 79062 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 79062: 49 fields, fnv 37719b99
{ 79062, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 137 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", -1 }, { "eff0.EffectMiscValue_1", 15 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 143 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 124 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 79063: 49 fields, fnv 65d8253b
{ 79063, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 137 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", -1 }, { "eff0.EffectMiscValue_1", 15 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 143 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 124 }, { "eff1.EffectRadiusIndex_0", 12 }, { "eff1.ImplicitTarget_0", 56 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 79061: 49 fields, fnv cec2f244
{ 79061, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectAura", 137 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectMiscValue_1", 15 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 143 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 124 }, { "eff1.EffectRadiusIndex_0", 12 }, { "eff1.ImplicitTarget_0", 56 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 79107: 26 fields, fnv ee9ffcc1
{ 79107, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 143 }, { "eff0.EffectBasePoints", 60 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 32 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 8185: 26 fields, fnv 3b1a09e1
{ 8185, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 143 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 28 }, { "eff0.EffectRadiusIndex_0", 10 }, { "eff0.EffectRadiusIndex_1", 10 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 20043: 26 fields, fnv 59d5ffcd
{ 20043, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 143 }, { "eff0.EffectBasePoints", 45 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectRadiusIndex_0", 10 }, { "eff0.EffectRadiusIndex_1", 10 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 20596: 26 fields, fnv 4e316787
{ 20596, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 143 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 16 }, { "eff0.EffectRealPointsPerLevel", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 19740: 26 fields, fnv 25710dd6
{ 19740, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 79101 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 79101: 72 fields, fnv b58156ab
{ 79101, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 166 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 167 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 85 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 21 }, { "eff2.EffectIndex", 2 } } },
// 79102: 72 fields, fnv 288e6a54
{ 79102, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 166 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 167 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 12 }, { "eff1.ImplicitTarget_0", 56 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 85 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRadiusIndex_0", 12 }, { "eff2.ImplicitTarget_0", 56 }, { "eff2.EffectIndex", 2 } } },
// 3110: 49 fields, fnv b0efd6fd
{ 3110, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /// The resistance the client's text of Resistance Aura (19891) gives at `level`: `level` up to 70; `level` and
        /// 5 for each level above 70 up to 80; and 7 for each level above 80 besides; with `halved` the whole number
        /// below half of it, as the texts of Blessing of Kings (79063) and Mark of the Wild (79061) print.
        int64 WantedAmount(uint32 level, bool halved)
        {
            int64 amount = int64(level);
            if (level > 70)
            {
                amount += int64(level - 70) * 5;
            }
            if (level > 80)
            {
                amount += int64(level - 80) * 7;
            }
            return halved ? amount / 2 : amount;
        }

        /// The base of the four scenarios: the staged paladin and the reads they share.
        class ResistanceBuffScenario : public PaladinProofScenario
        {
        public:
            ResistanceBuffScenario(char const* name, int order, char const* ownCategory)
                : PaladinProofScenario(name, order, ownCategory) {}

        protected:
            std::vector<SpellPrint> Prints() const override { return ResistanceBuffPrints(); }

            /// The resistance of `unit` in `school`, as the engine holds it.
            static int64 ResistanceOf(Unit const& unit, SpellSchools school)
            {
                return int64(unit.GetResistance(school));
            }

            /// The positive buff field of `unit` in `school` (what the client shows as the green part), whole points.
            static int64 BuffFieldOf(Unit const& unit, SpellSchools school)
            {
                return int64(unit.GetResistanceBuffMods(school, true));
            }

            /// The player of `guid`; NULL when there is none.
            static Player* PlayerOf(ObjectGuid guid)
            {
                return guid ? sPlayerRegistry.Find(guid) : NULL;
            }

            /// The aura ids of `spells` that `unit` holds, joined by `+`; `-` for none.
            static std::string HeldOf(Unit const* unit, std::vector<uint32> const& spells)
            {
                std::string text;
                for (uint32 spell : spells)
                {
                    if (unit && unit->Auras().HasAura(spell))
                    {
                        text += (text.empty() ? "" : "+") + U(spell);
                    }
                }
                return text.empty() ? "-" : text;
            }

            /// `spell` when `unit` holds it, else `-`.
            static std::string HeldAs(Unit const* unit, uint32 spell)
            {
                return unit && unit->Auras().HasAura(spell) ? U(spell) : "-";
            }

            /// Blessing of Kings cast by `p` at `target`, triggered (the paladin's dummy casts the single-target aura
            /// 79062 for a target outside his group and the raid aura 79063 for one inside it), his cooldown of it
            /// taken off first (it is stored on the wall clock, which the stepped clock never runs out).
            static void CastBlessing(Player& p, uint32 blessing, Unit& target)
            {
                p.Casting().RemoveSpellCooldown(blessing, true);
                p.CastSpell(&target, blessing, true);
            }

            static constexpr uint32 kBlessingOfKings = 20217;
            static constexpr uint32 kKingsSingle = 79062;
            static constexpr uint32 kKingsRaid = 79063;
            static constexpr uint32 kMarkRaid = 79061;
            static constexpr uint32 kShadowProtectionRaid = 79107;
            static constexpr uint32 kElementalResistance = 8185;
            static constexpr uint32 kAspectOfTheWild = 20043;
            static constexpr uint32 kFrostResistanceRacial = 20596;
            static constexpr uint32 kBlessingOfMight = 19740;
            static constexpr uint32 kMightRaid = 79102;
        };

        /**
         * S2008 `resistance-buff-levels`: a level 85 human paladin with no talents and six friends of his group at
         * levels 85, 84, 76, 72, 61 and 33 (warriors, each a second player with that level's stats:
         * Scenario::SpawnPlayer, InitStatsForLevel), the Camel three yards ahead. Resistance Aura (19891), Elemental
         * Resistance (8185), Aspect of the Wild (20043), Shadow Protection (79107) give the resistance the client's
         * text of Resistance Aura prints as a function of the level, Blessing of Kings (79062 or 79063) and Mark of the
         * Wild (79061) its whole half; the level is the lower of the caster's and the unit's. Two steps, the second
         * 1500 ms after the first:
         *  - step 0: he enters Resistance Aura (EnterAura, a triggered self-cast): its area aura reaches each friend at
         *    the next updates of the world;
         *  - step 1, in its act: each friend's fire resistance is read (Resistance Aura's misc value 52 holds fire,
         *    frost and shadow) and the aura taken off him and the friends; the group ended; Blessing of Kings (20217)
         *    cast by him at each friend, triggered, outside any group, so that its dummy casts the single-target aura
         *    79062, each friend's fire resistance read and 79062 taken off; then his level set to 75 by call, Kings
         *    cast at the level 85 friend and read (the lower of the two levels), taken off, his level set back to 85;
         *    then, on the level 85 friend, the aura put on by call as the GM aura command puts it (he the caster) and
         *    read in the same act: Shadow Protection's raid aura 79107 (shadow), Mark of the Wild's 79061 (frost),
         *    Elemental Resistance 8185 (fire) and Aspect of the Wild 20043 (nature), each taken off after its read.
         * The client data holds the amounts as coefficients of the level 85 value (Resistance Aura 1.04, Shadow
         * Protection 0.154, Blessing of Kings and Mark of the Wild 0.608; 461, 145 and 269 at level 85), which the rule
         * replaces; 8185 reads the caster's level on both trees (195 at 85) and Aspect of the Wild's data holds 45.
         *
         * `levels`: `ra=<the six>,kings=<the six>,kings75=<n>,sp=<n>,motw=<n>,er=<n>,aotw=<n>`. OK at
         * `ra=195/182/106/82/61/33,kings=97/91/53/41/30/16,kings75=50,sp=195,motw=97,er=195,aotw=195` (the client's
         * formula at the lower of 85 and the friend's level, and of 75 and 85; Shadow Protection, Elemental Resistance
         * and Aspect of the Wild whole, Mark of the Wild halved). Where a friend does not hold what was put on him, or
         * a friend or his aura was not staged, the line reads INVALID.
         */
        class ResistanceBuffLevels : public ResistanceBuffScenario
        {
        public:
            ResistanceBuffLevels() : ResistanceBuffScenario("resistance-buff-levels", 2008, "levels") {}

        protected:
            void AfterStage(Player& /*p*/) override
            {
                m_friends.clear();
                m_staged = 0;
                m_ran = false;
                m_auraHeld = false;
                m_friendsHeld = 0;
                m_kingsLanded = 0;
                m_putLanded = 0;
                m_ra.clear();
                m_kings.clear();
                m_kings75 = -1;
                m_sp = m_motw = m_er = m_aotw = -1;
                for (uint32 level : kFriendLevels)
                {
                    Player* mate = FriendCaster(CLASS_WARRIOR, level);
                    m_friends.push_back(mate ? mate->GetObjectGuid() : ObjectGuid());
                    m_staged += mate && mate->getLevel() == level ? 1 : 0;
                }
                m_rec.Note("six friends in his group, levels 85/84/76/72/61/33: " + U(m_staged) + " staged");
            }

            std::vector<Step> Steps() const override { return { Wait(kAuraMs), Wait(kEndMs) }; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p)
                {
                    return;
                }
                if (k == kAuraStep)
                {
                    AuraRead const read = EnterAura(*p, kResistanceAura);
                    m_auraHeld = read.held;
                    m_rec.Note(std::string("his Resistance Aura is ") + (read.held ? "held" : "not held"));
                    return;
                }
                m_ran = true;
                ReadAura(*p);
                ReadKings(*p);
                ReadPuts(*p);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || !m_ran)
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (m_staged != kFriendCount || !m_auraHeld || m_friendsHeld != kFriendCount ||
                    m_kingsLanded != kFriendCount + 1 || m_putLanded != 4)
                {
                    return "INVALID(" + U(m_staged) + " of " + U(kFriendCount) + " friends staged, his Resistance " +
                           "Aura " +
                           (m_auraHeld ? "held" : "not held") + ", " + U(m_friendsHeld) + " friends holding it, " +
                           U(m_kingsLanded) + " of " + U(kFriendCount + 1) + " Blessings of Kings landed, " +
                           U(m_putLanded) + " of 4 auras put on)";
                }
                std::vector<int64> wantedRa;
                std::vector<int64> wantedKings;
                for (uint32 level : kFriendLevels)
                {
                    wantedRa.push_back(WantedAmount(std::min<uint32>(kLevel, level), false));
                    wantedKings.push_back(WantedAmount(std::min<uint32>(kLevel, level), true));
                }
                int64 const wantedKings75 = WantedAmount(std::min<uint32>(kLowerLevel, kLevel), true);
                int64 const wantedWhole = WantedAmount(kLevel, false);
                int64 const wantedHalf = WantedAmount(kLevel, true);
                std::string const value = "ra=" + Slashed(m_ra) + ",kings=" + Slashed(m_kings) + ",kings75=" +
                                          std::to_string(m_kings75) + ",sp=" + std::to_string(m_sp) + ",motw=" +
                                          std::to_string(m_motw) + ",er=" + std::to_string(m_er) + ",aotw=" +
                                          std::to_string(m_aotw);
                bool const ok = m_ra == wantedRa && m_kings == wantedKings && m_kings75 == wantedKings75 &&
                                m_sp == wantedWhole && m_motw == wantedHalf && m_er == wantedWhole &&
                                m_aotw == wantedWhole;
                std::string const detail =
                    "the resistance of each buff is the client's level formula (the level up to 70, the level and 5 "
                    "for each level above 70 up to 80, 7 more for each level above 80, halved for Blessing of Kings "
                    "and Mark of the Wild) at the lower of the caster's and the unit's level: 195 at 85, " +
                    Slashed(wantedRa) + " for Resistance Aura at the friends' levels, " + Slashed(wantedKings) +
                    " for Blessing of Kings, " +
                    std::to_string(wantedKings75) + " at his level 75, whole for Shadow Protection, Elemental "
                    "Resistance and Aspect of the Wild and half for Mark of the Wild at 85";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The step that enters Resistance Aura and the step that reads and puts the rest, and the steps' times.
            static constexpr uint32 kAuraStep = 0;
            static constexpr size_t kSteps = 2;
            static constexpr uint32 kAuraMs = 1500;
            static constexpr uint32 kEndMs = 500;
            /// His level and the level he is set to for the lower-level read.
            static constexpr uint32 kLevel = 85;
            static constexpr uint32 kLowerLevel = 75;
            /// The six friends' levels.
            static constexpr uint32 kFriendLevels[] = { 85, 84, 76, 72, 61, 33 };
            static constexpr uint32 kFriendCount = 6;

            /// Each friend's fire resistance with his Resistance Aura on him, then the aura off him and the friends and
            /// the group ended.
            void ReadAura(Player& p)
            {
                for (ObjectGuid guid : m_friends)
                {
                    Player* mate = PlayerOf(guid);
                    m_friendsHeld += mate && mate->Auras().HasAura(kResistanceAura) ? 1 : 0;
                    m_ra.push_back(mate ? ResistanceOf(*mate, SPELL_SCHOOL_FIRE) : -1);
                }
                m_rec.Note("Resistance Aura on " + U(m_friendsHeld) + " friends, their fire resistance " +
                           Slashed(m_ra));
                for (ObjectGuid guid : m_friends)
                {
                    if (Player* mate = PlayerOf(guid))
                    {
                        mate->Auras().RemoveAurasDueToSpell(kResistanceAura);
                    }
                }
                p.Auras().RemoveAurasDueToSpell(kResistanceAura);
                for (uint32 overflow : kAuraOverflows)
                {
                    p.Auras().RemoveAurasDueToSpell(overflow);
                }
                GroupBreak(p);
            }

            /// Blessing of Kings cast at each friend and read, then at the level 85 friend with his level at 75.
            void ReadKings(Player& p)
            {
                for (ObjectGuid guid : m_friends)
                {
                    Player* mate = PlayerOf(guid);
                    if (!mate)
                    {
                        m_kings.push_back(-1);
                        continue;
                    }
                    CastBlessing(p, kBlessingOfKings, *mate);
                    m_kingsLanded += mate->Auras().HasAura(kKingsSingle) ? 1 : 0;
                    m_kings.push_back(ResistanceOf(*mate, SPELL_SCHOOL_FIRE));
                    mate->Auras().RemoveAurasDueToSpell(kKingsSingle);
                }
                m_rec.Note("Blessing of Kings landed on " + U(m_kingsLanded) + " friends, their fire resistance " +
                           Slashed(m_kings));
                Player* first = m_friends.empty() ? NULL : PlayerOf(m_friends.front());
                if (!first)
                {
                    return;
                }
                p.SetLevel(kLowerLevel);
                CastBlessing(p, kBlessingOfKings, *first);
                m_kingsLanded += first->Auras().HasAura(kKingsSingle) ? 1 : 0;
                m_kings75 = ResistanceOf(*first, SPELL_SCHOOL_FIRE);
                first->Auras().RemoveAurasDueToSpell(kKingsSingle);
                p.SetLevel(kLevel);
                m_rec.Note("his level 75, Blessing of Kings on the level 85 friend: fire resistance " +
                           std::to_string(m_kings75) + "; his level back at " + U(p.getLevel()));
            }

            /// Four auras put on the level 85 friend by call, he their caster, each read in the act and taken off.
            void ReadPuts(Player& p)
            {
                Player* first = m_friends.empty() ? NULL : PlayerOf(m_friends.front());
                if (!first)
                {
                    return;
                }
                m_sp = PutRead(p, *first, kShadowProtectionRaid, SPELL_SCHOOL_SHADOW);
                m_motw = PutRead(p, *first, kMarkRaid, SPELL_SCHOOL_FROST);
                m_er = PutRead(p, *first, kElementalResistance, SPELL_SCHOOL_FIRE);
                m_aotw = PutRead(p, *first, kAspectOfTheWild, SPELL_SCHOOL_NATURE);
                m_rec.Note("put on the level 85 friend by call: Shadow Protection " + std::to_string(m_sp) +
                           " shadow, Mark of the Wild " + std::to_string(m_motw) + " frost, Elemental Resistance " +
                           std::to_string(m_er) + " fire, Aspect of the Wild " + std::to_string(m_aotw) + " nature");
            }

            /// `aura` put on `unit` as the GM aura command puts it, `p` its caster; the resistance of `unit` in
            /// `school` read in the same act (an area aura of a caster who holds none goes at the unit's next update)
            /// and the aura taken off again.
            int64 PutRead(Player& p, Player& unit, uint32 aura, SpellSchools school)
            {
                PutAura(&unit, aura, &p);
                m_putLanded += unit.Auras().HasAura(aura) ? 1 : 0;
                int64 const read = ResistanceOf(unit, school);
                unit.Auras().RemoveAurasDueToSpell(aura);
                return read;
            }

            std::vector<ObjectGuid> m_friends;
            uint32 m_staged = 0;
            bool m_ran = false;
            bool m_auraHeld = false;
            uint32 m_friendsHeld = 0;
            uint32 m_kingsLanded = 0;
            uint32 m_putLanded = 0;
            std::vector<int64> m_ra;
            std::vector<int64> m_kings;
            int64 m_kings75 = -1;
            int64 m_sp = -1;
            int64 m_motw = -1;
            int64 m_er = -1;
            int64 m_aotw = -1;
        };

        /**
         * S2009 `resistance-buff-highest`: a level 85 human paladin with no talents, a friend of his group (a warrior
         * of level 85) and the Camel. Of the exclusive resistance auras (aura 143) a unit holds, only the highest of
         * each school counts: one racial, Mark of the Wild and Shadow Protection never add up. One step, all in its
         * act, each aura put on the friend by call as the GM aura command puts it (PutAura) and his shadow and frost
         * resistance read after each (their positive buff fields, the green part the client shows, are noted):
         *  1. the Frost Resistance racial (20596: 85 at level 85, one point and one more for each level; the data holds
         *     no other resistance for it);
         *  2. Mark of the Wild's raid aura (79061, he its caster: all magical resistances, 97 at 85);
         *  3. Shadow Protection's raid aura (79107, he its caster: shadow, 195 at 85);
         *  4. Mark of the Wild taken off.
         *
         * `highest`: `frost=<four>,shadow=<four>`. OK at `frost=85/97/97/85,shadow=0/97/195/195`: the highest of each
         * school alone, the racial's 85 again when Mark of the Wild leaves, Shadow Protection's 195 standing when it
         * does. On a base that adds them up the line reads the sums (frost 85, 354, 354, 85; shadow 0, 269, 414, 145 at
         * the data's scaled amounts).
         */
        class ResistanceBuffHighest : public ResistanceBuffScenario
        {
        public:
            ResistanceBuffHighest() : ResistanceBuffScenario("resistance-buff-highest", 2009, "highest") {}

        protected:
            void AfterStage(Player& /*p*/) override
            {
                m_friend = ObjectGuid();
                m_ran = false;
                m_held = 0;
                m_frost.clear();
                m_shadow.clear();
                m_frostBuff.clear();
                m_shadowBuff.clear();
                if (Player* mate = FriendCaster(CLASS_WARRIOR, kLevel))
                {
                    m_friend = mate->GetObjectGuid();
                }
            }

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                Player* mate = PlayerOf(m_friend);
                if (atRead || !p || !mate)
                {
                    return;
                }
                m_ran = true;
                PutAura(mate, kFrostResistanceRacial, mate);
                m_held += mate->Auras().HasAura(kFrostResistanceRacial) ? 1 : 0;
                Read(*mate);
                PutAura(mate, kMarkRaid, p);
                m_held += mate->Auras().HasAura(kMarkRaid) ? 1 : 0;
                Read(*mate);
                PutAura(mate, kShadowProtectionRaid, p);
                m_held += mate->Auras().HasAura(kShadowProtectionRaid) ? 1 : 0;
                Read(*mate);
                mate->Auras().RemoveAurasDueToSpell(kMarkRaid);
                Read(*mate);
                m_rec.Note("frost " + Slashed(m_frost) + ", shadow " + Slashed(m_shadow) +
                           "; positive buff fields frost " + Slashed(m_frostBuff) + ", shadow " +
                           Slashed(m_shadowBuff));
                GroupBreak(*p);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || !m_ran)
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (!m_friend || m_held != 3)
                {
                    return "INVALID(the friend was " + std::string(m_friend ? "staged" : "not staged") + ", " +
                           U(m_held) + " of 3 auras put on him held)";
                }
                std::string const value = "frost=" + Slashed(m_frost) + ",shadow=" + Slashed(m_shadow);
                bool const ok = m_frost == std::vector<int64>({ 85, 97, 97, 85 }) &&
                                m_shadow == std::vector<int64>({ 0, 97, 195, 195 });
                std::string const detail =
                    "of the exclusive resistance auras a unit holds only the highest of each school counts: the "
                    "racial's 85 frost, Mark of the Wild's 97 in every magic school, Shadow Protection's 195 shadow; "
                    "Mark of the Wild leaves and the racial's 85 frost and Shadow Protection's 195 stand; the positive "
                    "buff field of each school (the green part the client shows) reads " + Slashed(m_frostBuff) +
                    " frost and " + Slashed(m_shadowBuff) + " shadow";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kLevel = 85;
            static constexpr uint32 kActMs = 800;
            static constexpr size_t kSteps = 1;

            /// The friend's frost and shadow resistance and their positive buff fields now.
            void Read(Player& mate)
            {
                m_frost.push_back(ResistanceOf(mate, SPELL_SCHOOL_FROST));
                m_shadow.push_back(ResistanceOf(mate, SPELL_SCHOOL_SHADOW));
                m_frostBuff.push_back(BuffFieldOf(mate, SPELL_SCHOOL_FROST));
                m_shadowBuff.push_back(BuffFieldOf(mate, SPELL_SCHOOL_SHADOW));
            }

            ObjectGuid m_friend;
            bool m_ran = false;
            uint32 m_held = 0;
            std::vector<int64> m_frost;
            std::vector<int64> m_shadow;
            std::vector<int64> m_frostBuff;
            std::vector<int64> m_shadowBuff;
        };

        /**
         * S2010 `kings-mark-exclusive`: a level 85 human paladin with no talents, two friends of his group (a level 85
         * warrior, the one read, and a level 85 druid, the caster of Mark of the Wild) and the Camel. Blessing of Kings
         * and Mark of the Wild are one buff: the later replaces the earlier. One step, all in its act, on the warrior:
         *  1. Blessing of Kings (20217) cast by him at the warrior, triggered: he is in his group, so its dummy casts
         *     the raid aura 79063 on himself, which reaches the raid; the warrior's holders read;
         *  2. Mark of the Wild's raid aura (79061) put on the warrior by call as the GM aura command puts it, the druid
         *     its caster; the holders read;
         *  3. Blessing of Kings cast again at the warrior; the holders read.
         *
         * `exclusive`: `afterMark=<the warrior's holders>,afterKings=<the warrior's holders>`, each the aura ids of
         * 79063 and 79061 he holds, joined by `+`, `-` for none. OK at `afterMark=79061,afterKings=79063` (the later
         * alone each time; the first cast must have left him 79063). On a base where the two stand together the line
         * reads
         * `afterMark=79063+79061,afterKings=79063+79061`.
         */
        class KingsMarkExclusive : public ResistanceBuffScenario
        {
        public:
            KingsMarkExclusive() : ResistanceBuffScenario("kings-mark-exclusive", 2010, "exclusive") {}

        protected:
            void AfterStage(Player& /*p*/) override
            {
                m_warrior = ObjectGuid();
                m_druid = ObjectGuid();
                m_ran = false;
                m_first = "unread";
                m_afterMark = "unread";
                m_afterKings = "unread";
                if (Player* mate = FriendCaster(CLASS_WARRIOR, kLevel))
                {
                    m_warrior = mate->GetObjectGuid();
                }
                if (Player* mate = FriendCaster(CLASS_DRUID, kLevel))
                {
                    m_druid = mate->GetObjectGuid();
                }
            }

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                Player* warrior = PlayerOf(m_warrior);
                Player* druid = PlayerOf(m_druid);
                if (atRead || !p || !warrior || !druid)
                {
                    return;
                }
                m_ran = true;
                std::vector<uint32> const holders = { kKingsRaid, kMarkRaid };
                CastBlessing(*p, kBlessingOfKings, *warrior);
                m_first = HeldOf(warrior, holders);
                PutAura(warrior, kMarkRaid, druid);
                m_afterMark = HeldOf(warrior, holders);
                CastBlessing(*p, kBlessingOfKings, *warrior);
                m_afterKings = HeldOf(warrior, holders);
                m_rec.Note("the warrior's Kings and Mark of the Wild holders: after his Kings " + m_first +
                           ", after the druid's Mark " + m_afterMark + ", after his Kings again " + m_afterKings);
                GroupBreak(*p);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || !m_ran)
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (!m_warrior || !m_druid || m_first != "79063")
                {
                    return "INVALID(the warrior was " + std::string(m_warrior ? "staged" : "not staged") +
                           ", the druid " + (m_druid ? "staged" : "not staged") +
                           ", the warrior's holders after his first Blessing of Kings: " + m_first + ")";
                }
                std::string const value = "afterMark=" + m_afterMark + ",afterKings=" + m_afterKings;
                bool const ok = m_afterMark == "79061" && m_afterKings == "79063";
                std::string const detail =
                    "Blessing of Kings and Mark of the Wild are one buff: the warrior holds Kings' raid aura 79063 "
                    "after the first cast, Mark of the Wild's 79061 alone after the druid's, and 79063 alone after the "
                    "second Kings";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kLevel = 85;
            static constexpr uint32 kActMs = 800;
            static constexpr size_t kSteps = 1;

            ObjectGuid m_warrior;
            ObjectGuid m_druid;
            bool m_ran = false;
            std::string m_first = "unread";
            std::string m_afterMark = "unread";
            std::string m_afterKings = "unread";
        };

        /**
         * S2011 `raid-buffs-skip-pets`: a level 85 human paladin with no talents, a warlock friend of his group (level
         * 85) with an Imp (an owned pet, level 85, 2 yards from the friend: Scenario::BuildOwnedPet) and the Camel. The
         * raid stat buffs cast on a raid reach the raid's players and no pets. Two steps, the second ending the pet and
         * the group:
         *  - step 0, in its act: Blessing of Kings (20217) cast by him at the friend, triggered, he in the friend's
         *    group, so that its dummy casts the raid aura 79063 on himself; the aura held by him, the friend and the
         *    Imp read; then Blessing of Might (19740) cast at the friend, the same with 79102 (a paladin's Blessing
         *    replaces his other one on every unit it reaches, so each is read right after its cast);
         *  - step 1: the Imp ended (its owner guid cleared first, then the friend's pet guid, then the removal) and the
         *    group ended.
         *
         * `skipPets`: `paladin=<Kings>/<Might>,friend=<Kings>/<Might>,imp=<Kings>/<Might>`, each the aura id of the
         * raid aura (79063, 79102) the unit holds after its cast, `-` for none. OK at
         * `paladin=79063/79102,friend=79063/79102,imp=-/-`: the raid buffs reach him and the friend and not the Imp. On
         * a base whose raid fill takes the raid's pets the Imp reads `79063/79102`.
         */
        class RaidBuffsSkipPets : public ResistanceBuffScenario
        {
        public:
            RaidBuffsSkipPets() : ResistanceBuffScenario("raid-buffs-skip-pets", 2011, "skipPets") {}

        protected:
            void AfterStage(Player& /*p*/) override
            {
                m_friend = ObjectGuid();
                m_pet = ObjectGuid();
                m_ran = false;
                m_paladin = m_friendHolds = m_imp = "unread";
                m_group = 0;
                if (Player* mate = FriendCaster(CLASS_WARLOCK, kLevel))
                {
                    m_friend = mate->GetObjectGuid();
                    float const x = mate->Where().X();
                    float const y = mate->Where().Y() + kPetApart;
                    Load(x, y);
                    if (Pet* pet = BuildOwnedPet(mate, kImp, x, y, PlayerFacing()))
                    {
                        m_pet = pet->GetObjectGuid();
                    }
                }
                m_rec.Note(std::string("the friend ") + (m_friend ? "staged" : "not staged") + ", his Imp " +
                           (m_pet ? "staged" : "not staged"));
            }

            std::vector<Step> Steps() const override { return { Wait(kActMs), Wait(kEndMs) }; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p)
                {
                    return;
                }
                if (k == kActStep)
                {
                    ReadBlessings(*p);
                }
                else
                {
                    m_group = PartyMembers(*p);
                    EndThePet();
                    GroupBreak(*p);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || !m_ran)
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (!m_friend || !m_pet || m_group != 2)
                {
                    return "INVALID(the friend was " + std::string(m_friend ? "staged" : "not staged") + ", his Imp " +
                           (m_pet ? "staged" : "not staged") + ", his group held " + U(m_group) + " members of 2)";
                }
                std::string const value = "paladin=" + m_paladin + ",friend=" + m_friendHolds + ",imp=" + m_imp;
                bool const ok = m_paladin == "79063/79102" && m_friendHolds == "79063/79102" && m_imp == "-/-";
                std::string const detail =
                    "the raid auras of Blessing of Kings (79063) and Blessing of Might (79102) reach the paladin and "
                    "the friend in his group and not the friend's Imp: a raid buff's target fill takes the raid's "
                    "players and no pets";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kImp = 416;
            static constexpr uint32 kLevel = 85;
            static constexpr float kPetApart = 2.0f;
            static constexpr uint32 kActStep = 0;
            static constexpr size_t kSteps = 2;
            static constexpr uint32 kActMs = 800;
            static constexpr uint32 kEndMs = 500;

            /// The Imp, found by its guid; NULL when none.
            Pet* PetUnit() const { return m_pet && GetMap() ? GetMap()->GetPet(m_pet) : NULL; }

            /// Each blessing cast at the friend and the raid aura read on the three units right after it.
            void ReadBlessings(Player& p)
            {
                Player* mate = PlayerOf(m_friend);
                Pet* imp = PetUnit();
                if (!mate || !imp)
                {
                    return;
                }
                m_ran = true;
                CastBlessing(p, kBlessingOfKings, *mate);
                std::string paladin = HeldAs(&p, kKingsRaid);
                std::string friendHolds = HeldAs(mate, kKingsRaid);
                std::string impHolds = HeldAs(imp, kKingsRaid);
                CastBlessing(p, kBlessingOfMight, *mate);
                m_paladin = paladin + "/" + HeldAs(&p, kMightRaid);
                m_friendHolds = friendHolds + "/" + HeldAs(mate, kMightRaid);
                m_imp = impHolds + "/" + HeldAs(imp, kMightRaid);
                m_rec.Note("the raid auras after the casts: paladin " + m_paladin + ", friend " + m_friendHolds +
                           ", Imp " + m_imp);
            }

            /// The Imp ended as ScenariosControl.cpp's EndPet ends one: its owner guid cleared first, so no path out
            /// saves it, then the friend's pet guid, then the removal.
            void EndThePet()
            {
                Pet* pet = PetUnit();
                if (!pet)
                {
                    m_rec.Note("the Imp was already gone");
                    return;
                }
                pet->SetOwnerGuid(ObjectGuid());
                Player* owner = PlayerOf(m_friend);
                if (owner && owner->GetPetGuid() == m_pet)
                {
                    owner->SetPet(NULL);
                }
                pet->Unsummon(PET_SAVE_NOT_IN_SLOT);
                m_rec.Note("the Imp ended");
            }

            ObjectGuid m_friend;
            ObjectGuid m_pet;                   ///< the friend's Imp; kept after it is ended, for the line
            bool m_ran = false;
            uint32 m_group = 0;
            std::string m_paladin = "unread";
            std::string m_friendHolds = "unread";
            std::string m_imp = "unread";
        };

        /**
         * S3680 `raid-auras-skip-pets`: S2011's stage (the level 85 paladin, a warlock friend of his group with an Imp,
         * the Camel) and the two kinds of area buff whose client data keeps them off pets: Devotion Aura (465), an area
         * aura of the raid, and Horn of Winter (57330), a raid area target fill. Three steps:
         *  - step 0, in its act: both cast by the paladin on himself, triggered;
         *  - step 1: the two auras read on the paladin, the friend and the Imp, after the area aura's update;
         *  - step 2, the Imp and the group ended.
         *
         * `auraPets`: `paladin=<465>/<57330>,friend=<465>/<57330>,imp=<465>/<57330>`, each the aura id the unit holds,
         * `-` for none. OK at `paladin=465/57330,friend=465/57330,imp=-/-`. On a base that gives these auras to pets
         * the Imp reads `465/57330`.
         */
        class RaidAurasSkipPets : public ResistanceBuffScenario
        {
        public:
            RaidAurasSkipPets() : ResistanceBuffScenario("raid-auras-skip-pets", 3680, "auraPets") {}

        protected:
            void AfterStage(Player& /*p*/) override
            {
                m_friend = ObjectGuid();
                m_pet = ObjectGuid();
                m_ran = false;
                m_paladin = m_friendHolds = m_imp = "unread";
                m_group = 0;
                if (Player* mate = FriendCaster(CLASS_WARLOCK, kLevel))
                {
                    m_friend = mate->GetObjectGuid();
                    float const x = mate->Where().X();
                    float const y = mate->Where().Y() + kPetApart;
                    Load(x, y);
                    if (Pet* pet = BuildOwnedPet(mate, kImp, x, y, PlayerFacing()))
                    {
                        m_pet = pet->GetObjectGuid();
                    }
                }
                m_rec.Note(std::string("the friend ") + (m_friend ? "staged" : "not staged") + ", his Imp " +
                           (m_pet ? "staged" : "not staged"));
            }

            std::vector<Step> Steps() const override { return { Wait(kActMs), Wait(kActMs), Wait(kEndMs) }; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p)
                {
                    return;
                }
                if (k == 0)
                {
                    p->CastSpell(p, kDevotionAura, true);
                    p->CastSpell(p, kHornOfWinter, true);
                }
                else if (k == 1)
                {
                    ReadAuras(*p);
                }
                else
                {
                    m_group = PartyMembers(*p);
                    EndThePet();
                    GroupBreak(*p);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || !m_ran)
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (!m_friend || !m_pet || m_group != 2)
                {
                    return "INVALID(the friend was " + std::string(m_friend ? "staged" : "not staged") + ", his Imp " +
                           (m_pet ? "staged" : "not staged") + ", his group held " + U(m_group) + " members of 2)";
                }
                std::string const value = "paladin=" + m_paladin + ",friend=" + m_friendHolds + ",imp=" + m_imp;
                bool const ok = m_paladin == "465/57330" && m_friendHolds == "465/57330" && m_imp == "-/-";
                std::string const detail =
                    "Devotion Aura (465) and Horn of Winter (57330) reach the paladin and the friend in his group and "
                    "not the friend's Imp";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kImp = 416;
            static constexpr uint32 kLevel = 85;
            static constexpr float kPetApart = 2.0f;
            static constexpr uint32 kDevotionAura = 465;
            static constexpr uint32 kHornOfWinter = 57330;
            static constexpr size_t kSteps = 3;
            static constexpr uint32 kActMs = 1500;
            static constexpr uint32 kEndMs = 500;

            /// The Imp, found by its guid; NULL when none.
            Pet* PetUnit() const { return m_pet && GetMap() ? GetMap()->GetPet(m_pet) : NULL; }

            void ReadAuras(Player& p)
            {
                Player* mate = PlayerOf(m_friend);
                Pet* imp = PetUnit();
                if (!mate || !imp)
                {
                    return;
                }
                m_ran = true;
                m_paladin = HeldAs(&p, kDevotionAura) + "/" + HeldAs(&p, kHornOfWinter);
                m_friendHolds = HeldAs(mate, kDevotionAura) + "/" + HeldAs(mate, kHornOfWinter);
                m_imp = HeldAs(imp, kDevotionAura) + "/" + HeldAs(imp, kHornOfWinter);
                m_rec.Note("the auras: paladin " + m_paladin + ", friend " + m_friendHolds + ", Imp " + m_imp);
            }

            /// The Imp ended as S2011 ends it: its owner guid cleared first, then the friend's pet guid, then the
            /// removal.
            void EndThePet()
            {
                Pet* pet = PetUnit();
                if (!pet)
                {
                    m_rec.Note("the Imp was already gone");
                    return;
                }
                pet->SetOwnerGuid(ObjectGuid());
                Player* owner = PlayerOf(m_friend);
                if (owner && owner->GetPetGuid() == m_pet)
                {
                    owner->SetPet(NULL);
                }
                pet->Unsummon(PET_SAVE_NOT_IN_SLOT);
                m_rec.Note("the Imp ended");
            }

            ObjectGuid m_friend;
            ObjectGuid m_pet;                   ///< the friend's Imp; kept after it is ended, for the line
            bool m_ran = false;
            uint32 m_group = 0;
            std::string m_paladin = "unread";
            std::string m_friendHolds = "unread";
            std::string m_imp = "unread";
        };

        /**
         * S3682 `raid-buff-forms-replace`: a level 85 human paladin with no talents and a friend of his group (a
         * paladin, level 85). One step, in its act: for each raid buff the single-target aura put on the paladin by
         * the friend, triggered, then the raid aura cast by the paladin on himself, triggered; both ids read on him
         * right after, then taken off.
         *
         * `forms`: `kings=<the ids he holds>,might=<>,mark=<>,fort=<>,brill=<>,shadow=<>`, each the ids of the two forms
         * joined by `+`. OK at `kings=79063,might=79102,mark=79061,fort=79105,brill=79058,shadow=79107`: the later form
         * replaces the earlier. On a base that lets two paladins' blessings add up, `kings=79062+79063` and
         * `might=79101+79102`.
         */
        class RaidBuffFormsReplace : public ResistanceBuffScenario
        {
        public:
            RaidBuffFormsReplace() : ResistanceBuffScenario("raid-buff-forms-replace", 3682, "forms") {}

        protected:
            void AfterStage(Player& /*p*/) override
            {
                m_friend = ObjectGuid();
                m_value = "unread";
                if (Player* mate = FriendCaster(CLASS_PALADIN, kLevel))
                {
                    m_friend = mate->GetObjectGuid();
                }
            }

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= 1)
                {
                    return;
                }
                Mark(st, k, atRead);
                Player* mate = PlayerOf(m_friend);
                if (atRead || !p || !mate)
                {
                    return;
                }
                static constexpr struct
                {
                    char const* name;
                    uint32 single;
                    uint32 raid;
                } kForms[] =
                {
                    { "kings", 79062, 79063 }, { "might", 79101, 79102 }, { "mark", 79060, 79061 },
                    { "fort", 79104, 79105 }, { "brill", 79057, 79058 }, { "shadow", 79106, 79107 },
                };
                std::string value;
                for (auto const& form : kForms)
                {
                    mate->CastSpell(p, form.single, true);
                    p->CastSpell(p, form.raid, true);
                    value += (value.empty() ? "" : ",") + std::string(form.name) + "=" +
                             HeldOf(p, { form.single, form.raid });
                    p->Auras().RemoveAurasDueToSpell(form.single);
                    p->Auras().RemoveAurasDueToSpell(form.raid);
                }
                m_value = value;
                GroupBreak(*p);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1) || m_value == "unread")
                {
                    return "BUG(the step did not run)";
                }
                bool const ok = m_value == "kings=79063,might=79102,mark=79061,fort=79105,brill=79058,shadow=79107";
                return m_value + (ok ? "(OK: " : "(BUG: ") + "the later form of a raid buff replaces the earlier)";
            }

        private:
            static constexpr uint32 kLevel = 85;
            static constexpr uint32 kActMs = 800;

            ObjectGuid m_friend;
            std::string m_value = "unread";
        };
    }

    void RegisterResistanceBuffsScenarios(Runner& r)
    {
        r.Register(new ResistanceBuffLevels());
        r.Register(new ResistanceBuffHighest());
        r.Register(new KingsMarkExclusive());
        r.Register(new RaidBuffsSkipPets());
        r.Register(new RaidAurasSkipPets());
        r.Register(new RaidBuffFormsReplace());
    }
}
