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
 * @file ScenariosPaladinHandOfSacrifice.cpp
 * @brief The scenarios of Hand of Sacrifice: the Hand ends once the damage it moved to the paladin reaches his
 * maximum health, the 100 percent of its second effect, and not before (2062); that damage breaks a Polymorph on him
 * (3577).
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2062 casts beyond the base prints (the seals, the auras and what they
        /// trigger): Hand of Sacrifice (6940), as prints.py writes it from the client data.
        std::vector<SpellPrint> const& HandOfSacrificePrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
            {
// 6940: 49 fields, fnv e01de9ec
{ 6940, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectAura", 81 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 57 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S2062 `paladin-hand-of-sacrifice`: a level 85 human paladin with no talents, taught Hand of Sacrifice (6940),
         * a friend (a priest of level 85 in his group, 800000 health) and the Camel three yards ahead. Ten steps:
         *  - 0 (1 s): Hand of Sacrifice at the friend, as the cast handler makes it, his mana full and the cooldown
         *    taken off first: the holder on the friend and its maximum duration;
         *  - 1 to 8 (1 s each, the last 13 s): the Camel's white swing at the friend, its outcome forced to a plain
         *    hit, its damage pinned to 20000 and the friend's armor off; before each, his maximum and current health
         *    set to 30000 (so that he lives and his maximum is the cap's base) and the friend's to 800000. Each act
         *    keeps the health he lost to the swing (the damage the Hand moved) and whether the Hand is still on the
         *    friend;
         *  - 9: a last read of the Hand, after its 12 s.
         * The Hand moves 30 percent of each swing, 6000, to him; its second effect (type 0, 100 base points) is the
         * share of his maximum health it may move: it ends at the swing that brings the total to 30000 (the fifth, with
         * these numbers), and the Hand's 12 s are not reached.
         *
         * `handOfSacrifice`: `capEnds=<yes or no>,heldBefore=<yes or no>,expiry=<gone or held>` (one line): `capEnds`
         * is whether the Hand was gone at the first swing after which the damage moved reached 30000, and at no swing
         * before; `heldBefore` whether it stood after each swing before that; `expiry` whether it is gone at the last
         * read. OK at `capEnds=yes,heldBefore=yes,expiry=gone`. At the W1 master the Hand knows no cap and stands
         * through every swing until its 12 s end: `capEnds=no,heldBefore=yes,expiry=gone` (BUG).
         */
        class PaladinHandOfSacrifice : public PaladinProofScenario
        {
        public:
            PaladinHandOfSacrifice() : PaladinProofScenario("paladin-hand-of-sacrifice", 2062, "handOfSacrifice") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kHandOfSacrifice }; }

            /// The Camel's swings hurt him and his friend, and the friend is healed by nothing.
            bool TakesDamage() const override { return true; }

            void AfterStage(Player& /*p*/) override
            {
                m_friend = ObjectGuid();
                if (Player* mate = FriendCaster(CLASS_PRIEST, kFriendLevel))
                {
                    m_friend = mate->GetObjectGuid();
                }
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(k == kLastSwingStep ? kLongMs : kStepMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return HandOfSacrificePrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    DropForced();
                    if (k == kSteps - 1 && p)
                    {
                        GroupBreak(*p);
                    }
                    return;
                }
                if (!p || !camel)
                {
                    return;
                }
                Player* mate = m_friend ? sPlayerRegistry.Find(m_friend) : NULL;
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["friend"] = mate ? 1 : 0;
                if (!mate)
                {
                    return;
                }
                if (k == kHandStep)
                {
                    ReadyAgain(*p, kHandOfSacrifice);
                    SetMana(*p, p->GetMaxPower(POWER_MANA));
                    reads["cast"] = CastAsHandler(p, kHandOfSacrifice, mate, uint8(k + 1)) ? 1 : 0;
                    reads["held"] = Holds(mate, kHandOfSacrifice);
                    reads["ms"] = int64(HolderDuration(mate, kHandOfSacrifice));
                    m_rec.Note("the Hand at the friend: " + HolderOf(mate, kHandOfSacrifice));
                }
                else if (k < kSteps - 1)
                {
                    StageMaxHealth(*p, kPaladinHealth);
                    StageMaxHealth(*mate, kFriendHealth);
                    NoArmor(*mate);
                    CamelDamage(*camel, kSwingDamage);
                    DropForced();
                    Force(*camel, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Hit);
                    uint32 const before = p->GetHealth();
                    uint32 const friendBefore = mate->GetHealth();
                    camel->Combat().AttackerStateUpdate(mate);
                    reads["moved"] = int64(before) - int64(p->GetHealth());
                    reads["taken"] = int64(friendBefore) - int64(mate->GetHealth());
                    reads["held"] = Holds(mate, kHandOfSacrifice);
                    reads["alive"] = p->IsAlive() && mate->IsAlive() ? 1 : 0;
                    DropForced();
                    m_rec.Note("swing " + U(k) + ": the friend lost " + std::to_string(reads["taken"]) + ", he lost " +
                               std::to_string(reads["moved"]) + " of his maximum " + U(kPaladinHealth) + ", the Hand " +
                               (reads["held"] ? "stands" : "is gone"));
                }
                else
                {
                    reads["held"] = Holds(mate, kHandOfSacrifice);
                    m_rec.Note(std::string("after the 12 s: the Hand ") + (reads["held"] ? "stands" : "is gone"));
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (Kept(st, kHandStep, "friend") != 1)
                {
                    return "INVALID(the friend was not staged)";
                }
                if (CastFailedResult(kHandStep, kHandOfSacrifice) != -1 || Kept(st, kHandStep, "cast") != 1 ||
                    Kept(st, kHandStep, "held") != 1)
                {
                    return "INVALID(the Hand was not cast at the friend or is not on him)";
                }
                // the damage he took, swing by swing, and the swing the Hand is first gone after
                int64 total = 0;
                int64 capSwing = 0;
                int64 goneSwing = 0;
                bool heldBefore = true;
                for (uint32 k = kFirstSwingStep; k <= kLastSwingStep; ++k)
                {
                    if (Kept(st, k, "alive") != 1)
                    {
                        return "INVALID(he or the friend died at swing " + U(k) + ")";
                    }
                    int64 const moved = Kept(st, k, "moved");
                    total += moved;
                    bool const held = Kept(st, k, "held") == 1;
                    if (!capSwing && total >= int64(kPaladinHealth))
                    {
                        capSwing = int64(k);
                    }
                    if (!goneSwing && !held)
                    {
                        goneSwing = int64(k);
                    }
                    if (!capSwing && !held)
                    {
                        heldBefore = false;
                    }
                }
                if (Kept(st, kFirstSwingStep, "moved") <= 0)
                {
                    return "INVALID(the first swing moved no damage to him: the Hand did not split it)";
                }
                if (!capSwing)
                {
                    return "INVALID(the eight swings did not reach the cap: " + U(uint64(total)) + " moved)";
                }
                bool const capEnds = goneSwing == capSwing;
                bool const gone = Kept(st, kLastStep, "held") == 0;
                std::string const value = std::string("capEnds=") + (capEnds ? "yes" : "no") +
                                          ",heldBefore=" + (heldBefore ? "yes" : "no") +
                                          ",expiry=" + (gone ? "gone" : "held");
                bool const ok = value == kWanted;
                std::string const detail =
                    "the Hand moves 30 percent of the damage the friend takes to him and ends at the swing that brings "
                    "the total it moved to his maximum health (30000, its second effect's 100 percent), standing "
                    "through every swing before it; the swing it was gone after is " +
                    (goneSwing ? U(uint64(goneSwing)) : std::string("none")) + ", the swing that reached the cap " +
                    U(uint64(capSwing));
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kHandOfSacrifice = 6940;
            static constexpr uint32 kFriendLevel = 85;
            static constexpr uint32 kPaladinHealth = 30000;
            static constexpr uint32 kFriendHealth = 800000;
            static constexpr uint32 kSwingDamage = 20000;
            static constexpr uint32 kStepMs = 1000;
            static constexpr uint32 kLongMs = 13000;
            static constexpr uint32 kHandStep = 0;
            static constexpr uint32 kFirstSwingStep = 1;
            static constexpr uint32 kLastSwingStep = 8;
            static constexpr uint32 kLastStep = 9;
            static constexpr size_t kSteps = 10;

            /// The value the line reads at the head.
            static constexpr char const* kWanted = "capEnds=yes,heldBefore=yes,expiry=gone";

            ObjectGuid m_friend;
        };
    }

    namespace
    {
        /**
         * S3577 `paladin-sacrifice-polymorph`: S2062's stage, two steps. 0: Hand of Sacrifice (6940) at the friend as
         * the cast handler makes it. 1: Polymorph (118) is put on the paladin by call and the Camel's white swing, a
         * plain hit of 20000, lands on the friend.
         *
         * `sacrificepoly=moved=<the health the paladin lost>,sheep=<Polymorph held before the swing>/<after it>`. OK
         * when damage moved and `sheep=1/0`; BUG at `sheep=1/1`.
         */
        class PaladinSacrificePolymorph : public PaladinProofScenario
        {
        public:
            PaladinSacrificePolymorph() : PaladinProofScenario("paladin-sacrifice-polymorph", 3577, "handOfSacrifice") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kHandOfSacrifice }; }

            bool TakesDamage() const override { return true; }

            void AfterStage(Player& /*p*/) override
            {
                m_friend = ObjectGuid();
                if (Player* mate = FriendCaster(CLASS_PRIEST, 85))
                {
                    m_friend = mate->GetObjectGuid();
                }
            }

            std::vector<Step> Steps() const override { return { Wait(1000), Wait(1000) }; }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = HandOfSacrificePrints();
                prints.push_back(
                    // 118: 49 fields, fnv ffbe2272
                    { 118, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 56 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 16372 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } }
                );
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= 2)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    DropForced();
                    if (k == 1 && p)
                    {
                        GroupBreak(*p);
                    }
                    return;
                }
                Player* const mate = m_friend ? sPlayerRegistry.Find(m_friend) : NULL;
                if (!p || !camel || !mate)
                {
                    return;
                }
                if (k == 0)
                {
                    ReadyAgain(*p, kHandOfSacrifice);
                    SetMana(*p, p->GetMaxPower(POWER_MANA));
                    CastAsHandler(p, kHandOfSacrifice, mate, uint8(k + 1));
                    return;
                }
                StageMaxHealth(*p, 30000);
                StageMaxHealth(*mate, 800000);
                NoArmor(*mate);
                CamelDamage(*camel, 20000);
                PutAura(p, 118, camel);
                m_before = Holds(p, 118);
                DropForced();
                Force(*camel, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Hit);
                uint32 const health = p->GetHealth();
                camel->Combat().AttackerStateUpdate(mate);
                m_moved = int64(health) - int64(p->GetHealth());
                m_after = Holds(p, 118);
                DropForced();
                m_rec.Note("he lost " + std::to_string(m_moved) + "; Polymorph on him before " +
                           std::to_string(m_before) + ", after " + std::to_string(m_after));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                std::string const value = "sacrificepoly=moved=" + std::to_string(m_moved) + ",sheep=" +
                                          std::to_string(m_before) + "/" + std::to_string(m_after);
                bool const ok = AllStepsRan(st, 2) && m_moved > 0 && m_before == 1 && m_after == 0;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "the damage Hand of Sacrifice moves to the paladin breaks a mage's Polymorph on him)";
            }

        private:
            static constexpr uint32 kHandOfSacrifice = 6940;

            ObjectGuid m_friend;
            int64 m_moved = 0;
            int m_before = 0;
            int m_after = 0;
        };
    }

    void RegisterPaladinHandOfSacrificeScenarios(Runner& r)
    {
        r.Register(new PaladinHandOfSacrifice());
        r.Register(new PaladinSacrificePolymorph());
    }
}
