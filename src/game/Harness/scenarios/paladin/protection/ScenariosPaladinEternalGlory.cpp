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
#include "entities/player/PlayerRegistry.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosPaladinEternalGlory.cpp
 * @brief The scenarios of Eternal Glory (2195, 2196): a Word of Glory, on himself or a friend, has a chance to give
 * the Holy Power it spent back, at most once in 15 seconds; a cast that Divine Purpose made free keeps the Divine
 * Purpose instead, with the same roll and the same 15 seconds, and gives no Holy Power.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenarios 2195 and 2196 cast or put on him beyond the base prints: Word of Glory
        /// (85673), both ranks of Guarded by the Light (85639, 85646) and its shield (88063), both ranks of Eternal
        /// Glory (87163, 87164) and its refund (88676), Divine Purpose's free cast (90174), Glyph of the Long Word
        /// (93466) and the heal absorb (73975), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& EternalGloryPrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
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

        /**
         * S2195 `paladin-eternal-glory`: a level 85 human paladin with no talents and no gear, taught Word of Glory
         * (85673), his spell crit taken to none (the crit aura at -100), rank 2 of Eternal Glory (87164, 30) put on him
         * by call and a friend (a level 85 mage in his group). Four steps (2.5 s each), each acting at its start with
         * his mana full, Word of Glory's cooldowns off (its own alone, so the refund's stands) and his Holy Power at 3,
         * the roll of the talent forced (`ForceProc` at the rank's id):
         *  - 0: a cast at himself, the roll forced to land: the cast spent the 3 and the refund gave 3 back, 3;
         *  - 1: again, the roll forced to land, the refund still inside its 15 seconds (no second refund): 0;
         *  - 2: the refund's cooldown taken off, a cast at the friend, forced to land: 3;
         *  - 3: the cooldown taken off, a cast at the friend, forced to fail: 0.
         *
         * `eternalGlory`: `hp=<0>/<1>/<2>/<3>`, the Holy Power he holds after each cast (one line). OK at
         * `hp=3/0/3/0`. A tree without the talent's part gives nothing back: `hp=0/0/0/0` (BUG). INVALID when a cast
         * was refused, his Holy Power was not 3 before it or the rank was not on him.
         */
        class PaladinEternalGlory : public PaladinProofScenario
        {
        public:
            PaladinEternalGlory() : PaladinProofScenario("paladin-eternal-glory", 2195, "eternalGlory") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kWordOfGlory }; }

            /// His heals are declared.
            bool Heals() const override { return true; }

            void AfterStage(Player& p) override
            {
                int32 points = -kCritAuraPoints;
                p.CastCustomSpell(&p, kCritAura, &points, NULL, NULL, true);
                m_rec.Note(std::string("his spell crit taken to none by the crit aura: ") +
                           (p.Auras().HasAura(kCritAura) ? "held" : "not held"));
                m_friend = ObjectGuid();
                if (Player* mate = FriendCaster(CLASS_MAGE))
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

            std::vector<SpellPrint> Prints() const override { return EternalGloryPrints(); }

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

                DropForced();
                DropForcedProcs();
                for (uint32 aura : { kRankOne, kRankTwo, kWordOfGlory })
                {
                    p->Auras().RemoveAurasDueToSpell(aura);
                }
                mate->Auras().RemoveAurasDueToSpell(kWordOfGlory);
                PutAura(p, kRankTwo, p);
                reads["held"] = Holds(p, kRankTwo);
                if (row.clearsRefund)
                {
                    p->Casting().RemoveSpellCooldown(kRefund, true);
                }
                reads["refundCooldown"] = p->HasSpellCooldown(kRefund) ? 1 : 0;
                ReadyAgain(*p, kWordOfGlory);
                SetMana(*p, p->GetMaxPower(POWER_MANA));
                if (row.atFriend)
                {
                    mate->SetHealth(mate->GetMaxHealth() / 2);
                }
                reads["before"] = int64(SetHolyPower(*p, kCharges));
                ForceProc(*p, kRankTwo, row.lands);
                reads["cast"] = int64(CastAsHandler(p, kWordOfGlory, healed, uint8(k + 1)));
                reads["hp"] = int64(HolyPower(*p));
                reads["refundCooldownAfter"] = p->HasSpellCooldown(kRefund) ? 1 : 0;
                m_rec.Note("step " + U(k + 1) + ": Word of Glory at " + (row.atFriend ? "his friend" : "himself") +
                           " with the roll forced to " + (row.lands ? "land" : "fail") + ", the refund " +
                           (reads["refundCooldown"] ? "on" : "off") + " cooldown before it: cast " +
                           std::to_string(reads["cast"]) + ", Holy Power " + std::to_string(reads["hp"]) + " after it");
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
                std::string hp;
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
                    hp += (k ? "/" : "") + std::to_string(Kept(st, k, "hp"));
                }
                std::string const value = "hp=" + hp;
                bool const ok = value == kWanted;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "a Word of Glory with Eternal Glory gives the Holy Power it spent back when the roll lands, at "
                       "himself or a friend, and not again while the refund is on its 15 seconds; the refund was on "
                       "cooldown before step " + U(1) + ": " + Word(Kept(st, 1, "refundCooldown") == 1) + ")";
            }

        private:
            struct Row
            {
                bool atFriend;      ///< the cast is at the friend, else at himself
                bool clearsRefund;  ///< the refund's cooldown is taken off first
                bool lands;         ///< the roll of the talent is forced to land, else to fail
            };

            static constexpr Row kRows[] =
            {
                { false, true, true }, { false, false, true }, { true, true, true }, { true, true, false }
            };

            static constexpr uint32 kWordOfGlory = 85673;
            static constexpr uint32 kRankOne = 87163;
            static constexpr uint32 kRankTwo = 87164;
            static constexpr uint32 kRefund = 88676;
            static constexpr uint32 kCharges = 3;
            static constexpr size_t kSteps = 4;
            static constexpr uint32 kStepMs = 2500;

            static constexpr char const* kWanted = "hp=3/0/3/0";

            ObjectGuid m_friend;
        };

        /**
         * S2196 `paladin-eternal-glory-divine-purpose`: the same paladin with no Holy Power, rank 2 on him by call and
         * Divine Purpose (90174, which makes the next spender free and counts 3) put on him by call before each cast
         * that finds it gone. Three steps (2.5 s each) of a cast of Word of Glory at himself, the roll forced:
         *  - 0: the refund's cooldown off, the roll forced to land: the cast was free, so the roll keeps Divine Purpose
         *    on him and gives no Holy Power;
         *  - 1: at once again, Divine Purpose still on him, the roll forced to land but not asked, the refund being
         *    inside its 15 seconds: the cast uses it up;
         *  - 2: the cooldown taken off, Divine Purpose put on him again, the roll forced to fail: the cast uses it up.
         *
         * `eternalGloryDivinePurpose`: `dp=<0>/<1>/<2> hp=<0>/<1>/<2>`, whether Divine Purpose is on him after each
         * cast (1 or 0) and the Holy Power he holds after it (one line). OK at `dp=1/0/0 hp=0/0/0`. A tree without the
         * talent's part uses Divine Purpose up at every cast: `dp=0/0/0 hp=0/0/0` (BUG). INVALID when a cast was
         * refused, or the rank was not on him.
         */
        class PaladinEternalGloryDivinePurpose : public PaladinProofScenario
        {
        public:
            PaladinEternalGloryDivinePurpose()
                : PaladinProofScenario("paladin-eternal-glory-divine-purpose", 2196, "eternalGloryDivinePurpose") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kWordOfGlory }; }

            /// His heals are declared.
            bool Heals() const override { return true; }

            void AfterStage(Player& p) override
            {
                int32 points = -kCritAuraPoints;
                p.CastCustomSpell(&p, kCritAura, &points, NULL, NULL, true);
                m_rec.Note(std::string("his spell crit taken to none by the crit aura: ") +
                           (p.Auras().HasAura(kCritAura) ? "held" : "not held"));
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

            std::vector<SpellPrint> Prints() const override { return EternalGloryPrints(); }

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
                std::map<std::string, int64>& reads = st.seen[k].reads;
                bool const secondCast = k == kAgainStep;

                DropForced();
                DropForcedProcs();
                for (uint32 aura : { kRankOne, kRankTwo, kWordOfGlory })
                {
                    p->Auras().RemoveAurasDueToSpell(aura);
                }
                PutAura(p, kRankTwo, p);
                reads["held"] = Holds(p, kRankTwo);
                if (!secondCast)
                {
                    p->Auras().RemoveAurasDueToSpell(kDivinePurpose);
                    p->Casting().RemoveSpellCooldown(kRefund, true);
                }
                reads["purposeAtStart"] = Holds(p, kDivinePurpose);
                if (!Holds(p, kDivinePurpose))
                {
                    PutAura(p, kDivinePurpose, p);
                }
                reads["purposeStaged"] = Holds(p, kDivinePurpose);
                reads["refundCooldown"] = p->HasSpellCooldown(kRefund) ? 1 : 0;
                ReadyAgain(*p, kWordOfGlory);
                SetMana(*p, p->GetMaxPower(POWER_MANA));
                p->SetHealth(p->GetMaxHealth());
                reads["before"] = int64(SetHolyPower(*p, 0));
                ForceProc(*p, kRankTwo, k != kFailStep);
                reads["cast"] = int64(CastAsHandler(p, kWordOfGlory, p, uint8(k + 1)));
                reads["dp"] = Holds(p, kDivinePurpose);
                reads["hp"] = int64(HolyPower(*p));
                m_rec.Note("step " + U(k + 1) + ": Word of Glory at himself, Divine Purpose " +
                           (reads["purposeAtStart"] ? "on him" : "put on him") + ", the roll forced to " +
                           (k != kFailStep ? "land" : "fail") + ", the refund " +
                           (reads["refundCooldown"] ? "on" : "off") + " cooldown: cast " +
                           std::to_string(reads["cast"]) + ", Divine Purpose " + (reads["dp"] ? "kept" : "used") +
                           ", Holy Power " + std::to_string(reads["hp"]));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "INVALID(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                std::string dp;
                std::string hp;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    if (Kept(st, k, "cast") != int64(kWordOfGlory) || Kept(st, k, "held") != 1 ||
                        Kept(st, k, "purposeStaged") != 1 || Kept(st, k, "before") != 0)
                    {
                        return "INVALID(step " + U(k) + ": the cast was refused by the spellbook, Divine Purpose or "
                               "the rank was not on him, or his Holy Power was not 0)";
                    }
                    if (CastFailedResult(k, kWordOfGlory) != -1)
                    {
                        return "INVALID(the cast of step " + U(k) + " was refused)";
                    }
                    dp += (k ? "/" : "") + std::to_string(Kept(st, k, "dp"));
                    hp += (k ? "/" : "") + std::to_string(Kept(st, k, "hp"));
                }
                std::string const value = "dp=" + dp + " hp=" + hp;
                bool const ok = value == kWanted;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "a free Word of Glory of Divine Purpose keeps the aura when the roll of Eternal Glory lands "
                       "and the refund is off cooldown, and gives no Holy Power; inside the 15 seconds, or when the "
                       "roll fails, the aura is used up; "
                       "Divine Purpose was on him at the start of step " + U(1) + ": " +
                       Word(Kept(st, 1, "purposeAtStart") == 1) + ")";
            }

        private:
            static constexpr uint32 kWordOfGlory = 85673;
            static constexpr uint32 kRankOne = 87163;
            static constexpr uint32 kRankTwo = 87164;
            static constexpr uint32 kRefund = 88676;
            static constexpr uint32 kDivinePurpose = 90174;
            static constexpr size_t kSteps = 3;
            static constexpr uint32 kAgainStep = 1;
            static constexpr uint32 kFailStep = 2;
            static constexpr uint32 kStepMs = 2500;

            static constexpr char const* kWanted = "dp=1/0/0 hp=0/0/0";
        };
    }

    void RegisterPaladinEternalGloryScenarios(Runner& r)
    {
        r.Register(new PaladinEternalGlory());
        r.Register(new PaladinEternalGloryDivinePurpose());
    }
}
