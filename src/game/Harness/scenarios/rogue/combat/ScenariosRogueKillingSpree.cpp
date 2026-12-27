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


#include "Harness/scenarios/rogue/RogueScenarioHelpers.h"
#include "entities/unit/UnitCombat.h"
#include "Time/GameTime.h"
#include "State.h"
#include "session/handlers/entities/MovementHandlers.h"
#include "session/WorldSession.h"
#include "wire/TeleportCodec.h"
#include "WorldPacket.h"

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosRogueKillingSpree.cpp
 * @brief The scenarios of Killing Spree (51690): the damage of its assaults with and without its glyph, and the control
 * it keeps off while it runs.
 */

namespace Harness
{
    namespace
    {
        /// What the two scenarios share: a Combat rogue who holds Killing Spree, both hands' damage held to one value,
        /// the Camel three yards ahead without armour, and the forced hits of every strike of a spree.
        class RogueSpreeScenario : public RogueProofScenario
        {
        public:
            RogueSpreeScenario(char const* name, int order, char const* ownCategory)
                : RogueProofScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kSpree = 51690;
            static constexpr uint32 kBonus = 61851;
            static constexpr uint32 kStrike = 57841;
            static constexpr uint32 kOffStrike = 57842;
            static constexpr uint32 kGlyph = 63252;
            static constexpr uint32 kKidneyShot = 408;
            static constexpr uint32 kCrippling = 3409;
            static constexpr uint32 kArmedStrikes = 12;     ///< more than the ten hits of five assaults

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kCombat, { kSpree });
            }

            bool TakesDamage() const override { return true; }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(181, {
// 13741: 49 fields, fnv c1240e95
{ 13741, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 1000 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 8 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 14 }, { "eff1.EffectSpellClassMask.Flags", 8 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 51690: 72 fields, fnv 0fcff76c
{ 51690, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 226 }, { "eff0.EffectAuraPeriod", 500 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 13 }, { "eff1.EffectRadiusIndex_1", 13 }, { "eff1.ImplicitTarget_0", 18 }, { "eff1.ImplicitTarget_1", 16 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 263 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 61851: 72 fields, fnv 8578bc01
{ 61851, { { "eff0.present", 1 }, { "eff0.Effect", 93 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 147 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1733 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 79 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 57840: 26 fields, fnv b0f1ae1a
{ 57840, { { "eff0.present", 1 }, { "eff0.Effect", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 7 }, { "eff0.ImplicitTarget_0", 1 }, { "eff0.ImplicitTarget_1", 65 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 57841: 49 fields, fnv 21f44a43
{ 57841, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 57842 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 57842: 26 fields, fnv 29a32518
{ 57842, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 63252: 26 fields, fnv 510ca6d4
{ 63252, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 23 }, { "eff0.EffectSpellClassMask.Flags", 4611686018427387904 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 408: 49 fields, fnv e61c2a97
{ 408, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 87 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 3409: 26 fields, fnv 19564556
{ 3409, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -70 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    });
            }

            /// The Camel at full health and three yards ahead of him, his weapons' damage held, no armour.
            void Ready(Player& p, Creature& camel)
            {
                camel.SetHealth(camel.GetMaxHealth());
                NoArmor(camel);
                PlaceTarget(p, camel, 3.0f);
                HoldWeaponDamage(p, BASE_ATTACK);
                HoldWeaponDamage(p, OFF_ATTACK);
            }

            /// Every strike that follows lands, is not blocked and is not critical.
            static void ArmHits(Player& p)
            {
                DropForced();
                for (uint32 n = 0; n < kArmedStrikes; ++n)
                {
                    Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                }
            }

            /// Killing Spree cast by him, its cooldown cleared first.
            SpellCastResult Spree(Player& p)
            {
                ReadyAgain(p, kSpree);
                SpellCastResult const result = Strike(p, p, kSpree);
                p.Combat().AttackStop();
                m_rec.Note("Killing Spree cast: " + RefusalName(int32(result)));
                return result;
            }

            /// His client's answer to the near teleport a spree's steps leave pending: CMSG_MOVE_TELEPORT_ACK down the
            /// handler the client's own packet goes down.
            static void LandTeleport(Player& p)
            {
                if (!p.IsBeingTeleportedNear())
                {
                    return;
                }
                Player const* seen = &p;
                Motion::PendingChange const* pending = seen->MotionState().Pending().Get(Motion::ChangeType::Teleport);
                Wire::TeleportAck ack;
                ack.counter = pending ? pending->counter : 0;
                ack.time = GameTime::GetGameTimeMS();
                ack.guid = p.GetObjectGuid().GetRawValue();
                WorldPacket packet(CMSG_MOVE_TELEPORT_ACK, 16);
                Wire::EncodeTeleportAck(packet, ack);
                packet.rpos(0);
                packet.ResetBitReader();
                MovementHandlers::HandleMoveTeleportAck(*SessionOf(p), packet);
            }

            size_t LogSize() const { return m_rec.Packets().size(); }
        };

        /**
         * S2992 `rogue-killing-spree`: (1) 57841 cast by hand, the plain line of each hand. (2, 3) Killing Spree: at
         * 700 ms 51690 and 61851 on him, at 2300 ms 61851 and the assaults' lines. (4) The same with the glyph (63252).
         * The line is `assaults=<57841's>+<57842's>,main=<thousandths of the plain line>,off=<same>,
         * glyph=<main>/<off>,both=<yes|no>,left=<yes|no>`; a thousandth within 2 of 1000, 1200 or 1300 reads as that,
         * and lines of a hand that differ read as `<smallest>~<largest>`.
         */
        class RogueKillingSpree : public RogueSpreeScenario
        {
        public:
            RogueKillingSpree() : RogueSpreeScenario("rogue-killing-spree", 2992, "rogueKillingSpree") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(1500), WaitRead(800, 700), WaitRead(2200, 1500), WaitRead(3500, 2800) };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || !p || !camel)
                {
                    return;
                }
                PlanExploration(st, *p);        // the spree moves him
                if (!atRead)
                {
                    Act(k, *p, *camel);
                    return;
                }
                if (k == 1)
                {
                    m_both = Holds(p, kSpree) == 1 && Holds(p, kBonus) == 1;
                }
                else if (k == 2)
                {
                    m_left = Holds(p, kBonus) == 1;
                    m_assaults = std::to_string(Count(*p, kStrike)) + "+" + std::to_string(Count(*p, kOffStrike));
                    m_main = Share(*p, kStrike, m_plainMain);
                    m_off = Share(*p, kOffStrike, m_plainOff);
                    DropForced();
                    LandTeleport(*p);
                }
                else if (k == 3)
                {
                    m_glyph = Share(*p, kStrike, m_plainMain) + "/" + Share(*p, kOffStrike, m_plainOff);
                    p->Auras().RemoveAurasDueToSpell(kGlyph);
                    DropForced();
                    LandTeleport(*p);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                std::string const value = "assaults=" + m_assaults + ",main=" + m_main + ",off=" + m_off +
                    ",glyph=" + m_glyph + ",both=" + Word(m_both) + ",left=" + Word(m_left);
                bool const ok = value == "assaults=5+5,main=1200,off=1200,glyph=1300/1300,both=yes,left=no";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Killing Spree gives 20% more damage, 30% with its glyph, for as long as it runs)";
            }

        private:
            static constexpr size_t kSteps = 4;

            void Act(uint32 k, Player& p, Creature& camel)
            {
                if (k == 2)
                {
                    return;
                }
                Ready(p, camel);
                ArmHits(p);
                m_from = LogSize();
                if (k == 0)
                {
                    p.CastSpell(&camel, kStrike, true);
                    p.Combat().AttackStop();
                    std::vector<int64> const main = DamagesSince(m_rec, m_from, p, kStrike);
                    std::vector<int64> const off = DamagesSince(m_rec, m_from, p, kOffStrike);
                    m_plainMain = main.empty() ? 0 : main.front();
                    m_plainOff = off.empty() ? 0 : off.front();
                    m_rec.Note("plain lines: " + std::to_string(m_plainMain) + " and " + std::to_string(m_plainOff));
                    DropForced();
                    return;
                }
                if (k == 3)
                {
                    p.CastSpell(&p, kGlyph, true);
                }
                Spree(p);
            }

            /// His damage lines of `spell` since the step's act.
            size_t Count(Player const& p, uint32 spell) const
            {
                return DamagesSince(m_rec, m_from, p, spell).size();
            }

            /// The thousandths of `plain` his lines of `spell` since the step's act deal.
            std::string Share(Player const& p, uint32 spell, int64 plain)
            {
                std::vector<int64> const lines = DamagesSince(m_rec, m_from, p, spell);
                if (lines.empty() || plain <= 0)
                {
                    return "none";
                }
                std::string text = "lines of " + std::to_string(spell) + ":";
                for (int64 line : lines)
                {
                    text += " " + std::to_string(line);
                }
                m_rec.Note(text);
                int64 const low = *std::min_element(lines.begin(), lines.end()) * 1000 / plain;
                int64 const high = *std::max_element(lines.begin(), lines.end()) * 1000 / plain;
                for (int64 whole : { int64(1000), int64(1200), int64(1300) })
                {
                    if (low >= whole - 2 && high <= whole + 2)
                    {
                        return std::to_string(whole);
                    }
                }
                return low == high ? std::to_string(low) : std::to_string(low) + "~" + std::to_string(high);
            }

            size_t m_from = 0;
            int64 m_plainMain = 0;
            int64 m_plainOff = 0;
            std::string m_assaults = "none";
            std::string m_main = "none";
            std::string m_off = "none";
            std::string m_glyph = "none";
            bool m_both = false;
            bool m_left = false;
        };

        /**
         * S2993 `rogue-spree-control`: Killing Spree; 700 ms in, the Camel casts Kidney Shot (408) and Crippling Poison
         * (3409) at him, read at 900 ms; after the spree its main hand's lines are counted and 57841 is cast by hand
         * with its roll forced to a miss (the client's data lets nothing dodge, parry or block it). The line is
         * `stun=<yes|no>,slow=<yes|no>,hits=<57841's lines of the spree>,miss=<57841's>+<57842's lines of the missed
         * strike>`.
         */
        class RogueSpreeControl : public RogueSpreeScenario
        {
        public:
            RogueSpreeControl() : RogueSpreeScenario("rogue-spree-control", 2993, "rogueSpreeControl") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { WaitRead(700, 600), WaitRead(1600, 200), WaitRead(1000, 500) };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || !p || !camel)
                {
                    return;
                }
                PlanExploration(st, *p);
                if (atRead)
                {
                    if (k == 1)
                    {
                        m_stun = Holds(p, kKidneyShot) == 1;
                        m_slow = Holds(p, kCrippling) == 1;
                    }
                    return;
                }
                if (k == 0)
                {
                    Ready(*p, *camel);
                    ArmHits(*p);
                    m_from = LogSize();
                    Spree(*p);
                }
                else if (k == 1)
                {
                    EnemyCastsAt(*camel, *p, kKidneyShot);
                    EnemyCastsAt(*camel, *p, kCrippling);
                }
                else
                {
                    m_hits = int64(HitsSince(m_rec, m_from, kStrike));
                    p->Auras().RemoveAurasDueToSpell(kKidneyShot);
                    p->Auras().RemoveAurasDueToSpell(kCrippling);
                    Ready(*p, *camel);
                    DropForced();
                    Force(*p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Miss);
                    size_t const from = LogSize();
                    p->CastSpell(camel, kStrike, true);
                    p->Combat().AttackStop();
                    m_missed = std::to_string(HitsSince(m_rec, from, kStrike)) + "+" +
                               std::to_string(HitsSince(m_rec, from, kOffStrike));
                    DropForced();
                    LandTeleport(*p);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                std::string const value = std::string("stun=") + Word(m_stun) + ",slow=" + Word(m_slow) +
                    ",hits=" + std::to_string(m_hits) + ",miss=" + m_missed;
                bool const ok = value == "stun=no,slow=no,hits=5,miss=0+0";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "nothing stuns or slows the rogue during Killing Spree, and the off hand strikes only when "
                       "the main hand lands)";
            }

        private:
            static constexpr size_t kSteps = 3;

            size_t m_from = 0;
            int64 m_hits = -1;
            std::string m_missed = "none";
            bool m_stun = false;
            bool m_slow = false;
        };
    }

    void RegisterRogueKillingSpreeScenarios(Runner& r)
    {
        r.Register(new RogueKillingSpree());
        r.Register(new RogueSpreeControl());
    }
}
