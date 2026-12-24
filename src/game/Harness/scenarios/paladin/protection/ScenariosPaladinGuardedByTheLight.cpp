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
#include "entities/unit/UnitCombat.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPaladinGuardedByTheLight.cpp
 * @brief The scenarios of Guarded by the Light (2193, 2194): Word of Glory heals the paladin for 5 or 10 percent more,
 * the glyph's ticks included and a friend not at all, and with the second rank what the direct heal wastes on him
 * becomes an absorb shield for 6 seconds, added onto what is left of his own shield.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenarios 2193 and 2194 cast or put on him beyond the Holy prints: Word of Glory
        /// (85673), both ranks of Guarded by the Light (85639, 85646) and its shield (88063), both ranks of Eternal
        /// Glory (87163, 87164) and its refund (88676), Divine Purpose's free cast (90174), Glyph of the Long Word
        /// (93466) and the heal absorb (73975), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& GuardedPrints()
        {
            static std::vector<SpellPrint> const prints = HolyPrints(
            {
// 85673: 49 fields, fnv f03171dd
{ 85673, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 49 }, { "eff0.EffectBonusCoefficient", 1045824537 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 11 }, { "eff0.EffectRealPointsPerLevel", 1061997773 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 8 }, { "eff1.EffectAuraPeriod", 2000 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1024363122 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 85639: 26 fields, fnv 731bc784
{ 85639, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags2", 16384 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 85646: 26 fields, fnv a107c03e
{ 85646, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags2", 16384 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 88063: 26 fields, fnv bff13de9
{ 88063, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 87163: 26 fields, fnv 593cfa42
{ 87163, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 87164: 26 fields, fnv 8f28e88d
{ 87164, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 88676: 26 fields, fnv 1dfced8d
{ 88676, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 9 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 90174: 26 fields, fnv f71915b3
{ 90174, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 562949953421312 }, { "eff0.EffectSpellClassMask.Flags2", 2154496 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 93466: 49 fields, fnv 5b82b610
{ 93466, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags2", 16384 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 73975: 72 fields, fnv 5378e48b
{ 73975, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 301 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 216 }, { "eff2.EffectBasePoints", -30 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
            });
            return prints;
        }

        /// The hit of `attacker` on `victim`: `amount` of `school` damage through the absorb and resist step and the
        /// victim's health (the calls the `.damage` command makes), its combat state left as the damage made it
        /// except the attacker's auto-attack, which is stopped so that it does not swing again.
        void StrikeFor(Unit& attacker, Unit& victim, uint32 amount, SpellSchoolMask school)
        {
            if (amount == 0)
            {
                return;
            }
            uint32 absorb = 0;
            uint32 resist = 0;
            victim.Combat().CalculateDamageAbsorbAndResist(&attacker, school, SPELL_DIRECT_DAMAGE, amount, &absorb,
                                                           &resist);
            if (amount > absorb + resist)
            {
                uint32 left = amount - absorb - resist;
                attacker.Combat().DealDamageMods(&victim, left, &absorb);
                attacker.Combat().DealDamage(&victim, left, NULL, DIRECT_DAMAGE, school, NULL, false);
            }
            attacker.Combat().AttackStop();
        }

        /// `part` over `whole` as a whole percent, rounded; 0 when there is no whole.
        int64 PercentOf(int64 part, int64 whole)
        {
            return whole > 0 ? (part * 100 + whole / 2) / whole : 0;
        }

        /// The percent a heal reads, shown as `wanted` when it is within 2 of it, else as `plain` (the heal of a tree
        /// that has no part of the talent) when it is within 2 of that, else as it is: the roll of the direct heal
        /// moves its amount inside a band and never the text.
        std::string SnapPercent(int64 percent, int64 wanted, int64 plain)
        {
            int64 const off = percent > wanted ? percent - wanted : wanted - percent;
            int64 const offPlain = percent > plain ? percent - plain : plain - percent;
            return std::to_string(off <= 2 ? wanted : (offPlain <= 2 ? plain : percent));
        }

        /**
         * S2193 `paladin-guarded-by-the-light`: a level 85 human paladin with no talents and no gear, taught Word of
         * Glory (85673), his spell crit taken to none (the crit aura at -100), his attack power at 100000 (a heal is
         * then 19800 a charge from it, so the 5.4 percent roll of its value moves a heal by well under a percent) and
         * a friend (a level 85 mage in his group). Seven steps, each acting at its start with his mana full, Word of
         * Glory's cooldowns off, his Holy Power at 3 and the unit healed (the friend at half his health):
         *  - 0, 1, 2 (2.5 s each): a heal on himself with no talent, with rank 1 (85639, 5) and with rank 2
         *    (85646, 10), the ranks put on him by call: the heal is 100, 105 and 110 percent of the first;
         *  - 3, 4: a heal on the friend with no talent and with rank 2: the talent is his own, so 100 percent;
         *  - 5, 6: a heal on himself with Glyph of the Long Word (93466) with no talent and with rank 2, whose heal
         *    over time (the aura's amount, a tick, without a roll: effect 1 has no variance) is 110 percent of the
         *    first: the ticks are the talent's too.
         * A heal's amount is the whole the packet logs (heal and heal absorb, overheal included).
         *
         * `guardedByTheLight`: `self=<0>/<1>/<2> friend=<4 over 3> tick=<6 over 5>` in percent (one line). A figure is
         * the expected one when within 2 of it, else the no-talent one (100) when within 2 of that, else the figure
         * read. OK at `self=100/105/110 friend=100 tick=110`. A tree without the talent's part heals himself the same
         * at every rank: `self=100/100/100 friend=100 tick=100` (BUG). INVALID when a cast was refused, a heal was not
         * one log of the cast's own, the heal over time was missing, or a unit was not staged.
         */
        class PaladinGuardedByTheLight : public PaladinHolyScenario
        {
        public:
            PaladinGuardedByTheLight()
                : PaladinHolyScenario("paladin-guarded-by-the-light", 2193, "guardedByTheLight") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kWordOfGlory }; }

            void AfterStage(Player& p) override
            {
                m_rec.Note(std::string("his spell crit taken to none by the crit aura: ") +
                           (NoCrit(p) ? "held" : "not held"));
                m_friend = ObjectGuid();
                if (Player* mate = InjuredFriend(CLASS_MAGE, kFriendYards, kFriendDegrees, kHalf))
                {
                    m_friend = mate->GetObjectGuid();
                }
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (size_t k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kStepMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return GuardedPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    if (k == kSteps - 1 && p)
                    {
                        GroupBreak(*p);
                    }
                    return;
                }
                Player* mate = m_friend ? sPlayerRegistry.Find(m_friend) : NULL;
                if (!p || !mate)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                Row const& row = kRows[k];
                Unit* healed = row.atFriend ? static_cast<Unit*>(mate) : static_cast<Unit*>(p);

                for (uint32 aura : { kRankOne, kRankTwo, kShield, kLongWord, kWordOfGlory })
                {
                    p->Auras().RemoveAurasDueToSpell(aura);
                }
                mate->Auras().RemoveAurasDueToSpell(kWordOfGlory);
                if (row.rank)
                {
                    PutAura(p, row.rank, p);
                }
                if (row.glyph)
                {
                    PutAura(p, kLongWord, p);
                }
                reads["held"] = row.rank ? Holds(p, row.rank) : 1;
                ReadyAgain(*p, kWordOfGlory);
                SetMana(*p, p->GetMaxPower(POWER_MANA));
                if (row.atFriend)
                {
                    HealthTo(*mate, kHalf);
                }
                else
                {
                    p->SetHealth(p->GetMaxHealth());
                }
                p->SetInt32Value(UNIT_FIELD_ATTACK_POWER, kAttackPower);
                p->SetInt32Value(UNIT_FIELD_ATTACK_POWER_MOD_POS, 0);
                reads["before"] = int64(SetHolyPower(*p, kCharges));
                reads["cast"] = int64(CastAsHandler(p, kWordOfGlory, healed, uint8(k + 1)));
                reads["tick"] = row.glyph ? int64(FirstAmount(*p, kWordOfGlory)) : 0;
                m_rec.Note("step " + U(k + 1) + ": Word of Glory at " + (row.atFriend ? "his friend" : "himself") +
                           ", " + (row.rank ? "rank " + U(row.rank) : std::string("no talent")) +
                           (row.glyph ? ", Glyph of the Long Word" : "") + ": cast " +
                           std::to_string(reads["cast"]) + ", a tick of " + std::to_string(reads["tick"]));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "INVALID(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (!m_friend)
                {
                    return "INVALID(his friend was not staged)";
                }
                int64 whole[kSteps] = {};
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    if (Kept(st, k, "cast") != int64(kWordOfGlory) || Kept(st, k, "before") != int64(kCharges) ||
                        Kept(st, k, "held") != 1)
                    {
                        return "INVALID(step " + U(k) + ": the cast was refused by the spellbook, his Holy Power was "
                               "not staged or the rank was not on him)";
                    }
                    if (CastFailedResult(k, kWordOfGlory) != -1)
                    {
                        return "INVALID(the cast of step " + U(k) + " was refused)";
                    }
                    HealSum const sum = HealsBy(k, st.player, kRows[k].atFriend ? m_friend : st.player, kWordOfGlory);
                    if (sum.count != 1)
                    {
                        return "INVALID(step " + U(k) + ": " + U(sum.count) + " direct heals of the cast, one wanted)";
                    }
                    if (kRows[k].glyph && Kept(st, k, "tick") <= 0)
                    {
                        return "INVALID(step " + U(k) + ": the heal over time was not on him)";
                    }
                    whole[k] = sum.whole;
                }
                std::string const self = "self=100/" + SnapPercent(PercentOf(whole[1], whole[0]), 105, 100) + "/" +
                                         SnapPercent(PercentOf(whole[2], whole[0]), 110, 100);
                std::string const friendRead = "friend=" + SnapPercent(PercentOf(whole[4], whole[3]), 100, 100);
                std::string const tick = "tick=" + SnapPercent(PercentOf(Kept(st, 6, "tick"), Kept(st, 5, "tick")),
                                                                110, 100);
                std::string const value = self + " " + friendRead + " " + tick;
                bool const ok = value == kWanted;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Word of Glory heals the paladin himself for 5 percent more with rank 1 and 10 with rank 2, "
                       "the ticks of Glyph of the Long Word included, and a friend not at all; the heals " +
                       std::to_string(whole[0]) + "/" + std::to_string(whole[1]) + "/" + std::to_string(whole[2]) +
                       " on himself, " + std::to_string(whole[3]) + "/" + std::to_string(whole[4]) + " on his "
                       "friend, the ticks " + std::to_string(Kept(st, 5, "tick")) + "/" +
                       std::to_string(Kept(st, 6, "tick")) + ")";
            }

        private:
            struct Row
            {
                uint32 rank;        ///< the talent's rank put on him, 0 for none
                bool atFriend;      ///< the heal is at the friend, else at himself
                bool glyph;         ///< Glyph of the Long Word is on him
            };

            static constexpr Row kRows[] =
            {
                { 0, false, false }, { 85639, false, false }, { 85646, false, false },
                { 0, true, false }, { 85646, true, false },
                { 0, false, true }, { 85646, false, true }
            };

            static constexpr uint32 kWordOfGlory = 85673;
            static constexpr uint32 kRankOne = 85639;
            static constexpr uint32 kRankTwo = 85646;
            static constexpr uint32 kShield = 88063;
            static constexpr uint32 kLongWord = 93466;
            static constexpr uint32 kCharges = 3;
            static constexpr int32 kAttackPower = 100000;
            static constexpr float kHalf = 50.0f;
            static constexpr float kFriendYards = 6.0f;
            static constexpr float kFriendDegrees = 90.0f;
            static constexpr size_t kSteps = 7;
            static constexpr uint32 kStepMs = 2500;

            static constexpr char const* kWanted = "self=100/105/110 friend=100 tick=110";

            ObjectGuid m_friend;
        };

        /**
         * S2194 `paladin-guarded-shield`: the same paladin, rank 2 (85646) put on him by call, at full health, Word of
         * Glory cast at himself in four steps (2.5 s each, acting at the start, Holy Power 3, cooldowns off):
         *  - 0: the whole heal X is wasted: a shield (88063) of X, the talent still on him (the shield and the rank
         *    share an icon and neither takes the other off);
         *  - 1: a blow on him (the Camel, fire) of a quarter of the shield lowers it to A, and a second heal,
         *    wasting B, leaves one shield of A + B (the second heal's cast starts the 6 seconds anew);
         *  - 2: his shield taken off and a heal absorb (73975) of C on him: the absorb comes off the heal first, so
         *    the shield is X - C, what an absorb ate is not wasted;
         *  - 3: rank 1 (85639) in the rank's place, his shield taken off: no shield.
         * C is 10000, read from the aura; A and B are read in the run.
         *
         * `guardedShield`: `shield=<0> sum=<1> afterAbsorb=<2> rank1=<3>`, with ` talent=1` after it where a shield
         * stood and the rank still stood after it (one line). A figure reads `X` (the whole of step 0's heal), `A+B`,
         * `X-C` when the shield is exactly that, else the amount read. OK at `shield=X sum=A+B afterAbsorb=X-C
         * rank1=0 talent=1`. A tree without the talent's part makes no shield: `shield=0 sum=0 afterAbsorb=0 rank1=0`
         * (BUG). INVALID when a cast was refused, a heal was not one log of the cast's own, the Camel or the heal
         * absorb was not staged, or the heal absorb did not take its amount.
         */
        class PaladinGuardedShield : public PaladinHolyScenario
        {
        public:
            PaladinGuardedShield() : PaladinHolyScenario("paladin-guarded-shield", 2194, "guardedShield") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kWordOfGlory }; }

            void AfterStage(Player& p) override
            {
                m_rec.Note(std::string("his spell crit taken to none by the crit aura: ") +
                           (NoCrit(p) ? "held" : "not held"));
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (size_t k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kStepMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return GuardedPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;

                p->Auras().RemoveAurasDueToSpell(kWordOfGlory);
                p->Auras().RemoveAurasDueToSpell(kHealAbsorb);
                if (k == kSecondStep)
                {
                    // the shield of the first step stands: a blow of a quarter of it lowers it
                    reads["shieldBefore"] = int64(FirstAmount(*p, kShield));
                    StrikeFor(*camel, *p, uint32(reads["shieldBefore"] / 4), SPELL_SCHOOL_MASK_FIRE);
                    reads["left"] = int64(FirstAmount(*p, kShield));
                }
                else if (k != kRankOneStep)
                {
                    p->Auras().RemoveAurasDueToSpell(kShield);
                }
                if (k == kRankOneStep)
                {
                    // the shield of the third step is taken off after the rank takes its place beside it
                    p->Auras().RemoveAurasDueToSpell(kRankTwo);
                    PutAura(p, kRankOne, p);
                    reads["held"] = Holds(p, kRankOne);
                    reads["shieldAfterRank"] = Holds(p, kShield);
                    p->Auras().RemoveAurasDueToSpell(kShield);
                }
                else if (!Holds(p, kRankTwo))
                {
                    PutAura(p, kRankTwo, p);
                    reads["held"] = Holds(p, kRankTwo);
                }
                else
                {
                    reads["held"] = 1;
                }
                reads["absorbHeld"] = 0;
                if (k == kAbsorbStep)
                {
                    reads["absorbHeld"] = HealAbsorbOn(*p, kAbsorbPoints) ? 1 : 0;
                    reads["absorb"] = int64(FirstAmount(*p, kHealAbsorb));
                }
                ReadyAgain(*p, kWordOfGlory);
                SetMana(*p, p->GetMaxPower(POWER_MANA));
                p->SetHealth(p->GetMaxHealth());
                p->SetInt32Value(UNIT_FIELD_ATTACK_POWER, kAttackPower);
                p->SetInt32Value(UNIT_FIELD_ATTACK_POWER_MOD_POS, 0);
                reads["before"] = int64(SetHolyPower(*p, kCharges));
                reads["cast"] = int64(CastAsHandler(p, kWordOfGlory, p, uint8(k + 1)));
                reads["shield"] = int64(FirstAmount(*p, kShield));
                reads["talent"] = Holds(p, k == kRankOneStep ? kRankOne : kRankTwo);
                p->Auras().RemoveAurasDueToSpell(kHealAbsorb);
                m_rec.Note("step " + U(k + 1) + ": a heal on himself, the shield " + std::to_string(reads["shield"]) +
                           (k == kSecondStep ? ", the blow left " + std::to_string(reads["left"]) + " of " +
                                                   std::to_string(reads["shieldBefore"]) : std::string("")));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "INVALID(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                std::vector<HealSeen> heals[kSteps];
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    if (Kept(st, k, "cast") != int64(kWordOfGlory) || Kept(st, k, "before") != int64(kCharges) ||
                        Kept(st, k, "held") != 1)
                    {
                        return "INVALID(step " + U(k) + ": the cast was refused by the spellbook, his Holy Power was "
                               "not staged or the rank was not on him)";
                    }
                    if (CastFailedResult(k, kWordOfGlory) != -1)
                    {
                        return "INVALID(the cast of step " + U(k) + " was refused)";
                    }
                    heals[k] = HealsOf(k, kWordOfGlory);
                    if (heals[k].size() != 1 || heals[k][0].target != st.player.GetRawValue())
                    {
                        return "INVALID(step " + U(k) + ": " + U(uint32(heals[k].size())) + " heals of the cast, one "
                               "wanted, on himself)";
                    }
                }
                if (Kept(st, kAbsorbStep, "absorbHeld") != 1 || Kept(st, kAbsorbStep, "absorb") != kAbsorbPoints ||
                    heals[kAbsorbStep][0].absorbed != uint32(kAbsorbPoints))
                {
                    return "INVALID(the heal absorb was not staged, or did not take " + std::to_string(kAbsorbPoints) +
                           " off the heal)";
                }

                int64 const x = int64(heals[0][0].Whole());
                int64 const shield = Kept(st, 0, "shield");
                int64 const left = Kept(st, kSecondStep, "left");
                int64 const second = int64(heals[kSecondStep][0].Whole());
                int64 const sum = Kept(st, kSecondStep, "shield");
                int64 const afterAbsorb = Kept(st, kAbsorbStep, "shield");
                int64 const taken = int64(heals[kAbsorbStep][0].heal);
                int64 const rankOne = Kept(st, kRankOneStep, "shield");

                std::string value = "shield=" + (shield > 0 && shield == x ? std::string("X") : std::to_string(shield));
                value += " sum=" + (sum > 0 && sum == left + second ? std::string("A+B") : std::to_string(sum));
                value += " afterAbsorb=" + (afterAbsorb > 0 && afterAbsorb == taken ? std::string("X-C")
                                                                                     : std::to_string(afterAbsorb));
                value += " rank1=" + std::to_string(rankOne);
                if (shield > 0 || sum > 0 || afterAbsorb > 0)
                {
                    bool stood = true;
                    for (uint32 k : { 0u, uint32(kSecondStep), uint32(kAbsorbStep) })
                    {
                        stood = stood && Kept(st, k, "talent") == 1;
                    }
                    value += std::string(" talent=") + (stood ? "1" : "0");
                }
                bool const ok = value == kWanted;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "what Word of Glory's direct heal wastes on a paladin with rank 2 becomes an absorb shield, "
                       "added onto what is left of his own, and rank 1 gives none; X " + std::to_string(x) + ", the "
                       "shield left at " + std::to_string(left) + " by the blow and the second heal " +
                       std::to_string(second) + ", the heal after the absorb " + std::to_string(taken) + "; the "
                       "shield was still on him after rank 1 took its place: " +
                       Word(Kept(st, kRankOneStep, "shieldAfterRank") == 1) + ")";
            }

        private:
            static constexpr uint32 kWordOfGlory = 85673;
            static constexpr uint32 kRankOne = 85639;
            static constexpr uint32 kRankTwo = 85646;
            static constexpr uint32 kShield = 88063;
            static constexpr uint32 kHealAbsorb = 73975;
            static constexpr uint32 kCharges = 3;
            static constexpr int32 kAttackPower = 100000;
            static constexpr int32 kAbsorbPoints = 10000;
            static constexpr size_t kSteps = 4;
            static constexpr uint32 kSecondStep = 1;
            static constexpr uint32 kAbsorbStep = 2;
            static constexpr uint32 kRankOneStep = 3;
            static constexpr uint32 kStepMs = 2500;

            static constexpr char const* kWanted = "shield=X sum=A+B afterAbsorb=X-C rank1=0 talent=1";
        };
    }

    void RegisterPaladinGuardedByTheLightScenarios(Runner& r)
    {
        r.Register(new PaladinGuardedByTheLight());
        r.Register(new PaladinGuardedShield());
    }
}
