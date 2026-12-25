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

#include "Harness/scenarios/deathknight/DeathKnightScenarioHelpers.h"
#include "Harness/StagedWarriorScenario.h"

#include <algorithm>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosDeathKnightBloodShield.cpp
 * @brief The scenarios of Blood Shield (2312, 2313): the absorb a Death Strike in Blood Presence leaves, its number,
 * its stacking up to the maximum health and what it takes.
 */

namespace Harness
{
    namespace
    {
        /// The fingerprints beyond the base prints, as prints.py writes them from the client data.
        std::vector<SpellPrint> const& BloodShieldPrints()
        {
            static std::vector<SpellPrint> const prints = DeathKnightPrints(
            {
// 49998: 72 fields, fnv 7d397963
{ 49998, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 112 }, { "eff0.EffectChainAmplitude", 1101004800 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 150 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 7 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 45470: 26 fields, fnv a24523ad
{ 45470, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 630 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 101568: 26 fields, fnv 36630506
{ 101568, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 2305843009213693952 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 81138: 72 fields, fnv 527f42e9
{ 81138, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 120 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 16 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 7 }, { "eff1.EffectSpellClassMask.Flags", 16 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 4 }, { "eff2.EffectBasePoints", 45 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags", 16 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 77513: 49 fields, fnv f36ed01b
{ 77513, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1086849024 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectSpellClassMask.Flags", 33554432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 625 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 77535: 26 fields, fnv fdcdaf3e
{ 77535, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 63611: 49 fields, fnv 30594cec
{ 63611, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 138 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 319 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 12294: 72 fields, fnv eec36ce5
{ 12294, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 118 }, { "eff0.EffectBasePoints", -25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 121 }, { "eff1.EffectBasePoints", 94 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 80 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
            });
            return prints;
        }

        /// What the two scenarios share: his health, presence, mastery and one Death Strike with its outcome forced.
        class BloodShieldBase : public DeathKnightProofScenario
        {
        public:
            BloodShieldBase(char const* name, int order, char const* category)
                : DeathKnightProofScenario(name, order, category) {}

        protected:
            static constexpr uint32 kDeathStrike = 49998;
            static constexpr uint32 kMastery = 77513;
            static constexpr uint32 kShield = 77535;
            static constexpr uint32 kMaxHealth = 100000;
            static constexpr uint32 kHealth = 40000;
            static constexpr uint32 kActMs = 1500;

            std::vector<SpellPrint> Prints() const override { return BloodShieldPrints(); }
            std::vector<uint32> KitSpells() const override { return { kDeathStrike }; }
            bool TakesDamage() const override { return true; }
            bool Heals() const override { return true; }

            /// A two-hander, the presence, the maximum health of 100000 and the mastery; true when all hold.
            bool Stand(Player& p, uint32 presence)
            {
                uint32 const main = HeldIn(p, EQUIPMENT_SLOT_MAINHAND);
                bool const armed = main == kTwoHander || main == kTwoHanderSpare || GiveTwoHander(p) != NULL;
                bool const held = EnterPresence(p, presence);
                if (!p.Auras().HasAura(kMastery))
                {
                    PutAura(&p, kMastery, &p);
                }
                return armed && held && Holds(&p, kMastery) == 1 && StageMaxHealth(p, kMaxHealth) == kMaxHealth;
            }

            /// One Death Strike at the Camel from `health` with 9.975 mastery points, so that the mastery's 6.25 a
            /// point gives 62.34375 percent; whether it went off.
            bool Strike(Player& p, Creature& camel, uint32 health,
                        Combat::ForcedOutcome hit = Combat::ForcedOutcome::Hit)
            {
                ReadyCast(p, kDeathStrike);
                p.SetHealth(health);
                p.SetFloatValue(PLAYER_MASTERY, 9.975f);
                ArmStrike(p, hit);
                size_t const from = m_rec.Packets().size();
                p.CastSpell(&camel, kDeathStrike, false);
                return CastsSince(m_rec, from, p, kDeathStrike) != 0;
            }

            /// The points of his Blood Shield; 0 without one.
            static int64 Shield(Player const& p)
            {
                return std::max<int32>(AmountOf(p, kShield, EFFECT_INDEX_0), 0);
            }

            /// "INVALID(...)" when a step did not run or its stage or strike did not hold; else empty.
            static std::string Unfit(St const& st, size_t steps)
            {
                EndForced();
                if (!AllStepsRan(st, steps))
                {
                    return "BUG(the steps did not all run)";
                }
                for (uint32 k = 0; k < steps; ++k)
                {
                    if (Kept(st, k, "stand") != 1 || Kept(st, k, "went") != 1)
                    {
                        return "INVALID(the stage or the strike of step " + U(k) + " did not hold)";
                    }
                }
                return std::string();
            }
        };

        /**
         * S2312 `deathknight-blood-shield`: a level 85 human death knight in Blood Presence with a two-hander, Mastery:
         * Blood Shield (77513) at 62.34375 percent and a maximum health of 100000. Each Death Strike is made at 40000
         * health, the shield taken off before each step but `adds`:
         *  - `first`: with no damage before;
         *  - `adds`: a second strike 4 s later: the shield's points and seconds left;
         *  - `lost`: with Improved Death Strike 3/3 (81138), after a blow of 50000;
         *  - `full`: at full health;
         *  - `missed`: the strike missed;
         *  - `cut`: with Mortal Strike (12294, 25 percent less healing taken) on him, which leaves 5250 of the 7000.
         *
         * OK at `first=4364,adds=8728/10,lost=9039,full=4364,missed=4364,cut=4364`: 62.34375 percent of the heal of
         * 7000, twice that in one shield, and of the 14500 of 50000 damage. At the base (BUG) there is no shield.
         */
        class DeathKnightBloodShield : public BloodShieldBase
        {
        public:
            DeathKnightBloodShield() : BloodShieldBase("deathknight-blood-shield", 2312, "deathknightBloodShield") {}

        protected:
            std::vector<Step> Steps() const override
            {
                // `adds` comes 4 s after `first`; the wait of `lost` lets its 50000 leave the 5 s window
                return { Wait(kAddMs), Wait(kActMs), Wait(kOldMs), Wait(kActMs), Wait(kActMs), Wait(kActMs) };
            }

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
                reads["stand"] = Stand(*p, kBloodPresence) ? 1 : 0;
                if (k != kAdds)
                {
                    p->Auras().RemoveAurasDueToSpell(kShield);
                }
                uint32 health = kHealth;
                if (k == kLost)
                {
                    PutAura(p, kImproved, p);
                    reads["blow"] = StagedWarriorScenario::BlowAt(*camel, *p, kBlow, SPELL_SCHOOL_MASK_NORMAL).lost;
                }
                if (k == kFull)
                {
                    health = p->GetMaxHealth();
                }
                if (k == kCut)
                {
                    PutReadyAura(p, kMortalStrike, kDebuffMs, camel);
                    reads["debuff"] = Holds(p, kMortalStrike);
                }
                size_t const from = m_rec.Packets().size();
                reads["went"] = Strike(*p, *camel, health, k == kMissed ? Combat::ForcedOutcome::Miss
                                                                        : Combat::ForcedOutcome::Hit) ? 1 : 0;
                reads["hits"] = HitsSince(m_rec, from, kDeathStrike);
                reads["healed"] = int64(p->GetHealth()) - int64(health);
                reads["shield"] = Shield(*p);
                if (k == kAdds)
                {
                    m_added = AmountAndLeft(*p, kShield, EFFECT_INDEX_0);
                }
                p->Auras().RemoveAurasDueToSpell(kImproved);
                p->Auras().RemoveAurasDueToSpell(kMortalStrike);
                m_rec.Note("Death Strike " + U(k) + " leaves a shield of " + std::to_string(reads["shield"]));
            }

            std::string Own(St const& st) const override
            {
                std::string const unfit = Unfit(st, kSteps);
                if (!unfit.empty())
                {
                    return unfit;
                }
                if (Kept(st, kLost, "blow") != kBlow || Kept(st, kCut, "debuff") != 1)
                {
                    return "INVALID(the blow did not take 50000, or the debuff did not hold)";
                }
                if (Kept(st, kMissed, "hits") != 0)
                {
                    return "INVALID(the strike of the missed step hit)";
                }
                if (Kept(st, kCut, "healed") != kCutHeal)
                {
                    return "INVALID(the debuff did not cut the heal to 5250)";
                }
                std::string const value = "first=" + std::to_string(Kept(st, 0, "shield")) + ",adds=" + m_added +
                                          ",lost=" + std::to_string(Kept(st, kLost, "shield")) +
                                          ",full=" + std::to_string(Kept(st, kFull, "shield")) +
                                          ",missed=" + std::to_string(Kept(st, kMissed, "shield")) +
                                          ",cut=" + std::to_string(Kept(st, kCut, "shield"));
                bool const ok = value == "first=4364,adds=8728/10,lost=9039,full=4364,missed=4364,cut=4364";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Death Strike leaves 62.34375 percent of its heal before healing taken as a shield, on full "
                       "health and on a miss too, added to what is left for 10 s)";
            }

        private:
            static constexpr uint32 kImproved = 81138;
            static constexpr uint32 kMortalStrike = 12294;
            static constexpr uint32 kBlow = 50000;
            static constexpr int64 kCutHeal = 5250;
            static constexpr uint32 kAddMs = 4000;
            static constexpr uint32 kOldMs = 6000;
            static constexpr int32 kDebuffMs = 10000;
            static constexpr uint32 kAdds = 1;
            static constexpr uint32 kLost = 2;
            static constexpr uint32 kFull = 3;
            static constexpr uint32 kMissed = 4;
            static constexpr uint32 kCut = 5;
            static constexpr size_t kSteps = 6;

            std::string m_added = "none";
        };

        /**
         * S2313 `deathknight-blood-shield-limits`: the same stage; each Death Strike at 40000 health, the shield taken
         * off before each step:
         *  - `cap`: a shield of 99000 put on him by call, then a strike;
         *  - `frost`: a strike in Frost Presence;
         *  - `kept`: a strike, then Frost Presence: whether the shield is still there;
         *  - `succor`: a strike, then Dark Succor (101568) put on him: whether he holds both;
         *  - `takes`: a strike, then a physical blow of 1000 and a holy one: whether the first leaves his health alone
         *    and the shield 1000 smaller, and the second takes 1000 health and leaves the shield alone.
         *
         * OK at `cap=100000,frost=0,kept=yes,succor=yes,takes=yes`. At the base (BUG) there is no shield:
         * `cap=99000,frost=0,kept=no,succor=no,takes=no`.
         */
        class DeathKnightBloodShieldLimits : public BloodShieldBase
        {
        public:
            DeathKnightBloodShieldLimits()
                : BloodShieldBase("deathknight-blood-shield-limits", 2313, "deathknightBloodShieldLimits") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kActMs), Wait(kActMs), Wait(kActMs), Wait(kActMs), Wait(kActMs) };
            }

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
                reads["stand"] = Stand(*p, k == kFrost ? kFrostPresence : kBloodPresence) ? 1 : 0;
                p->Auras().RemoveAurasDueToSpell(kShield);
                if (k == kCap)
                {
                    int32 points = kNearlyFull;
                    p->CastCustomSpell(p, kShield, &points, NULL, NULL, true);
                    reads["put"] = Shield(*p);
                }
                reads["went"] = Strike(*p, *camel, kHealth) ? 1 : 0;
                if (k == kCap || k == kFrost)
                {
                    reads["result"] = Shield(*p);
                }
                else if (k == kLeft)
                {
                    EnterPresence(*p, kFrostPresence);
                    reads["result"] = Holds(p, kShield);
                }
                else if (k == kSuccorStep)
                {
                    PutAura(p, kSuccor, p);
                    reads["result"] = Holds(p, kShield) && Holds(p, kSuccor) ? 1 : 0;
                    p->Auras().RemoveAurasDueToSpell(kSuccor);
                }
                else
                {
                    int64 const before = Shield(*p);
                    int64 const lost = BlowFrom(*camel, *p, kHealth, kBlow);
                    int64 const after = Shield(*p);
                    int64 const holy = BlowFrom(*camel, *p, kHealth, kBlow, SPELL_SCHOOL_MASK_HOLY);
                    bool const physical = lost == 0 && before - after == kBlow;
                    reads["result"] = physical && holy == kBlow && Shield(*p) == after ? 1 : 0;
                }
                m_rec.Note("step " + U(k) + " reads " + std::to_string(reads["result"]));
            }

            std::string Own(St const& st) const override
            {
                std::string const unfit = Unfit(st, kSteps);
                if (!unfit.empty())
                {
                    return unfit;
                }
                if (Kept(st, kCap, "put") != kNearlyFull)
                {
                    return "INVALID(the shield of 99000 did not hold)";
                }
                std::string const value = "cap=" + std::to_string(Kept(st, kCap, "result")) +
                                          ",frost=" + std::to_string(Kept(st, kFrost, "result")) +
                                          ",kept=" + Word(Kept(st, kLeft, "result") == 1) +
                                          ",succor=" + Word(Kept(st, kSuccorStep, "result") == 1) +
                                          ",takes=" + Word(Kept(st, kTakes, "result") == 1);
                bool const ok = value == "cap=100000,frost=0,kept=yes,succor=yes,takes=yes";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "the shield holds at most the maximum health, is made in Blood Presence only, stays after it, "
                       "stands beside Dark Succor and takes physical damage only)";
            }

        private:
            static constexpr uint32 kSuccor = 101568;
            static constexpr uint32 kBlow = 1000;
            static constexpr int32 kNearlyFull = 99000;
            static constexpr uint32 kCap = 0;
            static constexpr uint32 kFrost = 1;
            static constexpr uint32 kLeft = 2;
            static constexpr uint32 kSuccorStep = 3;
            static constexpr uint32 kTakes = 4;
            static constexpr size_t kSteps = 5;
        };
    }

    void RegisterDeathKnightBloodShieldScenarios(Runner& r)
    {
        r.Register(new DeathKnightBloodShield());
        r.Register(new DeathKnightBloodShieldLimits());
    }
}
