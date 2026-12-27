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
#include "combat/HostileRefManager.h"
#include "combat/ThreatManager.h"

#include <cmath>
#include <string>
#include <vector>

/**
 * @file ScenariosRogueTricks.cpp
 * @brief Tricks of the Trade: what spends it, whom it takes, and what the tier set bonuses add.
 *
 * S2894 reads the tier 10 energy only with the world row of 70805 (spell_proc_event, Rel22_16_069); without the row
 * its `t10` field reads 50 whatever the code does.
 */

namespace Harness
{
    namespace
    {
        /// What the three scenarios share: the spells, the prints, the friend and the casts.
        class RogueTricksBase : public RogueProofScenario
        {
        public:
            RogueTricksBase(char const* name, int order, char const* ownCategory)
                : RogueProofScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kTricks = 57934;
            static constexpr uint32 kTricksDamage = 57933;
            static constexpr uint32 kTricksRedirect = 59628;
            static constexpr uint32 kGlyph = 63256;
            static constexpr uint32 kKick = 1766;
            static constexpr uint32 kSinisterStrike = 1752;
            static constexpr uint32 kSprint = 2983;
            static constexpr uint32 kCamelHealth = 50000000;
            static constexpr float kFriendDamage = 1000.0f;

            std::vector<uint32> KitSpells() const override
            {
                return { kTricks, kKick, kSinisterStrike, kSprint };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(0, {
// 57934: 49 fields, fnv 9abb0dcc
{ 57934, { { "eff0.present", 1 }, { "eff0.Effect", 130 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 30000 }, { "eff0.ImplicitTarget_0", 57 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 57933: 26 fields, fnv 5edcf018
{ 57933, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 57 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 59628: 26 fields, fnv aa165a8b
{ 59628, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 63256: 49 fields, fnv 2ab68201
{ 63256, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 562949953421312 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 3 }, { "eff1.EffectSpellClassMask.Flags", 288230376151711744 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 70804: 26 fields, fnv 983c690d
{ 70804, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 70805: 49 fields, fnv 2cf77279
{ 70805, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 562949953421312 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 42 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 70804 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 99175: 26 fields, fnv fc697949
{ 99175, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectSpellClassMask.Flags", 1073741824 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 99186: 26 fields, fnv 03e0059c
{ 99186, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 189 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 917504 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 99187: 26 fields, fnv 609f4ed7
{ 99187, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 189 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1792 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 99188: 26 fields, fnv 7ecfaa1d
{ 99188, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 189 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 33554432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 105849: 26 fields, fnv 27d1b028
{ 105849, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 35 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 16 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 105864: 26 fields, fnv 1c044616
{ 105864, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 72 }, { "eff0.EffectBasePoints", -20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectMiscValue_1", 8 }, { "eff0.EffectSpellClassMask.Flags", 441352840791720048 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1766: 26 fields, fnv 4daf6710
{ 1766, { { "eff0.present", 1 }, { "eff0.Effect", 68 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 26 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1752: 72 fields, fnv b838c5ed
{ 1752, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 80 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 42 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1060907254 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 2983: 26 fields, fnv 017eb7d4
{ 2983, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 31 }, { "eff0.EffectBasePoints", 70 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    });
            }

            static void KeepAlive(Creature& camel)
            {
                camel.SetMaxHealth(kCamelHealth);
                camel.SetHealth(kCamelHealth);
            }

            static float Threat(Creature& camel, Unit& unit)
            {
                return camel.Combat().GetThreatManager().getThreat(&unit);
            }

            /// Tricks of the Trade at `target`, untriggered, ready first; the refusal, else SPELL_CAST_OK.
            static SpellCastResult Tricks(Player& p, Unit& target)
            {
                ReadyAgain(p, kTricks);
                return Strike(p, target, kTricks);
            }

            /// A weapon ability at the Camel with a forced result, and no auto attack left running.
            static SpellCastResult Attack(Player& p, Creature& camel, uint32 spell, Combat::ForcedOutcome hit)
            {
                ReadyAgain(p, spell);
                ArmStrike(p, hit);
                SpellCastResult const result = Strike(p, camel, spell);
                p.Combat().AttackStop();
                DropForced();
                return result;
            }

            /// The Tricks that waits taken off, with what it redirects.
            static void CancelTricks(Player& p)
            {
                p.Auras().RemoveAurasDueToSpell(kTricks, NULL, AURA_REMOVE_BY_CANCEL);
                p.Auras().RemoveAurasDueToSpell(kTricksRedirect);
                p.Combat().GetHostileRefManager().ResetThreatRedirection();
            }
        };

        /**
         * S2892 `rogue-tricks`: Tricks on a friend; a Sinister Strike that misses; a Kick at a Camel that casts
         * nothing; 7 s; a Sinister Strike, with the share of its threat that goes to the friend and the friend's swing
         * against the one before; a second Tricks while the first one's buff runs; 7 s and a Sinister Strike; the first
         * moved threat 29 s and 31 s after it; then the same cast with the glyph: its energy cost and the friend's
         * swing.
         *
         * OK `miss=kept,kick=kept,moved=all,second=kept,fade=yes,friend=1150,glyph=0:1100` (swings in permille of the
         * one before). On the old code the second Tricks takes the first one's buff off, whose removal ends the new
         * redirect: `second=lost`.
         */
        class RogueTricks : public RogueTricksBase
        {
        public:
            RogueTricks() : RogueTricksBase("rogue-tricks", 2892, "rogueTricks") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { WaitRead(1500, 1200), WaitRead(1500, 1200), WaitRead(7000, 500), WaitRead(1500, 1200),
                         WaitRead(7000, 500), WaitRead(20500, 1500), WaitRead(3000, 2000), WaitRead(1500, 1200) };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || !p || !camel)
                {
                    return;
                }
                if (!atRead)
                {
                    Act(k, *p, *camel);
                    return;
                }
                Read(k, *p, *camel);
                if (k + 1 == kSteps)
                {
                    GroupBreak(*p);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_friend || m_refused || m_before <= 0)
                {
                    return "INVALID(no friend, a refused cast or no swing of the friend)";
                }
                std::string const value = std::string("miss=") + (m_missKept ? "kept" : "spent") + ",kick=" +
                                          (m_kickKept ? "kept" : "spent") + ",moved=" + Share(m_moved) +
                                          ",second=" + (m_second == 100 ? "kept" : "lost") + ",fade=" +
                                          Word(m_faded) + ",friend=" + std::to_string(m_ratio) + ",glyph=" +
                                          std::to_string(m_glyphCost) + ":" + std::to_string(m_glyphRatio);
                bool const ok = value == "miss=kept,kick=kept,moved=all,second=kept,fade=yes,friend=1150,glyph=0:1100";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Tricks waits for an attack that deals damage, and a second one outlives the first one's buff)";
            }

        private:
            static constexpr uint32 kSteps = 8;

            static std::string Share(int64 share)
            {
                return share == 100 ? "all" : share == 0 ? "none" : std::to_string(share);
            }

            /// His friend's white swing at the Camel.
            int64 FriendSwing(Creature& camel)
            {
                NoArmor(camel);
                Force(*m_friend, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Hit);
                return StrikeRead(*m_friend, &camel).damage;
            }

            /// The swing now against `before` in permille, to the nearest ten.
            int64 Ratio(Creature& camel, int64 before)
            {
                return before > 0 ? (FriendSwing(camel) * 100 + before / 2) / before * 10 : -1;
            }

            void Act(uint32 k, Player& p, Creature& camel)
            {
                if (k == 0)
                {
                    KeepAlive(camel);
                    m_friend = FriendCaster(CLASS_WARRIOR);
                    if (!m_friend)
                    {
                        return;
                    }
                    m_friend->SetBaseWeaponDamage(BASE_ATTACK, MINDAMAGE, kFriendDamage);
                    m_friend->SetBaseWeaponDamage(BASE_ATTACK, MAXDAMAGE, kFriendDamage);
                    m_friend->UpdateDamagePhysical(BASE_ATTACK);
                    m_before = FriendSwing(camel);
                    SetEnergy(p, 100);
                    Note(Tricks(p, *m_friend));
                    return;
                }
                if (!m_friend)
                {
                    return;
                }
                if (k == 1)
                {
                    Note(Attack(p, camel, kSinisterStrike, Combat::ForcedOutcome::Miss));
                }
                else if (k == 2)
                {
                    Note(Attack(p, camel, kKick, Combat::ForcedOutcome::Hit));
                }
                else if (k == 3 || k == 5)
                {
                    m_own = Threat(camel, p);
                    m_theirs = Threat(camel, *m_friend);
                    Note(Attack(p, camel, kSinisterStrike, Combat::ForcedOutcome::Hit));
                }
                else if (k == 4)
                {
                    Note(Tricks(p, *m_friend));
                }
                else if (k == 6)
                {
                    m_held = Threat(camel, *m_friend);
                }
                else if (k == 7)
                {
                    CancelTricks(p);
                    p.CastSpell(&p, kGlyph, true);
                    m_glyphBefore = FriendSwing(camel);
                    ReadyAgain(p, kTricks);
                    Note(Strike(p, *m_friend, kTricks));
                    m_glyphCost = 100 - int64(p.GetPower(POWER_ENERGY));
                    Note(Attack(p, camel, kSinisterStrike, Combat::ForcedOutcome::Hit));
                }
            }

            /// B's part, in percent, of the threat the step added.
            int64 Moved(Player& p, Creature& camel)
            {
                float const own = Threat(camel, p) - m_own;
                float const theirs = Threat(camel, *m_friend) - m_theirs;
                m_rec.Note("threat added: his " + std::to_string(int64(own)) + ", B's " +
                           std::to_string(int64(theirs)));
                float const added = own + theirs;
                return added > 0.0f ? int64(std::floor(theirs * 100.0f / added + 0.5f)) : -1;
            }

            void Read(uint32 k, Player& p, Creature& camel)
            {
                if (!m_friend)
                {
                    return;
                }
                if (k == 1)
                {
                    m_missKept = Holds(&p, kTricks) == 1;
                }
                else if (k == 2)
                {
                    m_kickKept = Holds(&p, kTricks) == 1;
                }
                else if (k == 3)
                {
                    m_moved = Moved(p, camel);
                    m_part = Threat(camel, *m_friend) - m_theirs;
                    m_ratio = Ratio(camel, m_before);
                }
                else if (k == 5)
                {
                    m_second = Moved(p, camel);
                }
                else if (k == 6)
                {
                    float const left = m_held - Threat(camel, *m_friend);
                    m_rec.Note("threat that left B between 29 s and 31 s: " + std::to_string(int64(left)) +
                               ", the first part " + std::to_string(int64(m_part)));
                    m_faded = m_part > 0.0f && std::fabs(left - m_part) <= m_part * 0.01f;
                }
                else if (k == 7)
                {
                    m_glyphRatio = Ratio(camel, m_glyphBefore);
                }
            }

            void Note(SpellCastResult result)
            {
                if (result != SPELL_CAST_OK)
                {
                    m_rec.Note("a cast was refused: " + RefusalName(int32(result)));
                    m_refused = true;
                }
            }

            Player* m_friend = NULL;
            bool m_refused = false;
            bool m_missKept = false;
            bool m_kickKept = false;
            bool m_faded = false;
            int64 m_before = 0;
            int64 m_moved = -1;
            int64 m_second = -1;
            int64 m_ratio = -1;
            int64 m_glyphBefore = 0;
            int64 m_glyphCost = -1;
            int64 m_glyphRatio = -1;
            float m_own = 0.0f;
            float m_theirs = 0.0f;
            float m_part = 0.0f;
            float m_held = 0.0f;
        };

        /**
         * S2893 `rogue-tricks-who`: the refusal Tricks gives at himself, at a dead friend, at a rogue outside his group
         * and at the Camel; then Tricks on a friend who dies before the attack: where the threat of the next Sinister
         * Strike goes and whether it lands. A guard: OK on both trees when the Camel is refused, the threat stays with
         * him and nothing stops. The other names are part of the line, the same on both trees: the client itself
         * offers no dead target to a spell without the attribute for it (Ex2 0x1), and the server does not ask.
         */
        class RogueTricksWho : public RogueTricksBase
        {
        public:
            RogueTricksWho() : RogueTricksBase("rogue-tricks-who", 2893, "rogueTricksWho") {}

        protected:
            std::vector<Step> Steps() const override { return { WaitRead(1500, 1200), WaitRead(1500, 1200) }; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || !p || !camel || atRead)
                {
                    return;
                }
                if (k == 0)
                {
                    KeepAlive(*camel);
                    m_friend = FriendCaster(CLASS_WARRIOR);
                    Player* dead = FriendCaster(CLASS_WARRIOR);
                    Player* outsider = FriendCaster(CLASS_ROGUE);
                    if (!m_friend || !dead || !outsider)
                    {
                        return;
                    }
                    outsider->SetGroup(NULL);
                    Kill(*dead);
                    m_self = Probe(*p, *p);
                    m_dead = Probe(*p, *dead);
                    m_outsider = Probe(*p, *outsider);
                    m_enemy = Probe(*p, *camel);
                    return;
                }
                if (!m_friend)
                {
                    return;
                }
                SetEnergy(*p, 100);
                m_cast = Tricks(*p, *m_friend);
                Kill(*m_friend);
                float const own = Threat(*camel, *p);
                uint32 const health = camel->GetHealth();
                m_strike = Attack(*p, *camel, kSinisterStrike, Combat::ForcedOutcome::Hit);
                m_landed = camel->GetHealth() < health;
                m_after = Threat(*camel, *p) > own && Threat(*camel, *m_friend) <= 0.0f;
                GroupBreak(*p);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 2))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_friend || m_cast != SPELL_CAST_OK)
                {
                    return "INVALID(no friends, or Tricks on a living friend refused)";
                }
                bool const stops = m_strike != SPELL_CAST_OK || !m_landed;
                std::string const value = "self=" + RefusalName(m_self) + ",dead=" + RefusalName(m_dead) +
                                          ",outsider=" + RefusalName(m_outsider) + ",enemy=" +
                                          RefusalName(m_enemy) + ",after=" + (m_after ? "rogue" : "moved") +
                                          ",stops=" + Word(stops);
                bool const ok = m_enemy != SPELL_CAST_OK && m_after && !stops;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Tricks refuses the enemy, and a friend who dies takes no threat)";
            }

        private:
            static void Kill(Player& friendly)
            {
                friendly.SetHealth(0);
                friendly.SetDeathState(JUST_DIED);
            }

            /// The refusal of Tricks at `target`; what a cast that was not refused left is taken off again.
            static int32 Probe(Player& p, Unit& target)
            {
                SetEnergy(p, 100);
                int32 const result = int32(Tricks(p, target));
                CancelTricks(p);
                return result;
            }

            Player* m_friend = NULL;
            int32 m_self = -1;
            int32 m_dead = -1;
            int32 m_outsider = -1;
            int32 m_enemy = -1;
            SpellCastResult m_cast = SPELL_FAILED_UNKNOWN;
            SpellCastResult m_strike = SPELL_FAILED_UNKNOWN;
            bool m_landed = false;
            bool m_after = false;
        };

        /**
         * S2894 `rogue-tricks-sets`: with 70805 (tier 10, two pieces), the energy after Tricks and after Sprint from
         * 50; with 99175 (tier 12, four pieces) and 1000 haste, critical strike and mastery rating, 30 casts with the
         * three buffs taken off between them, then casts with them left on; with 105849 (tier 13, two pieces),
         * Sinister Strike's cost before the attack that spends Tricks and after it.
         *
         * OK `t10=65,other=50,t12=250,t13=45/36`; on the old code `t10=50,other=50,t12=none,t13=45/45`.
         */
        class RogueTricksSets : public RogueTricksBase
        {
        public:
            RogueTricksSets() : RogueTricksBase("rogue-tricks-sets", 2894, "rogueTricksSets") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { WaitRead(1500, 1200), WaitRead(1500, 1200), WaitRead(1500, 1200) };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || !p || !camel)
                {
                    return;
                }
                if (atRead)
                {
                    if (k == 2)
                    {
                        GroupBreak(*p);
                    }
                    return;
                }
                if (k == 0)
                {
                    KeepAlive(*camel);
                    m_friend = FriendCaster(CLASS_WARRIOR);
                    if (m_friend)
                    {
                        Energy(*p);
                    }
                    return;
                }
                if (!m_friend)
                {
                    return;
                }
                if (k == 1)
                {
                    Ratings(*p);
                    return;
                }
                Cost(*p, *camel);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 3))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_friend || m_refused)
                {
                    return "INVALID(no friend, or a refused cast)";
                }
                std::string const value = "t10=" + std::to_string(m_tricks) + ",other=" + std::to_string(m_other) +
                                          ",t12=" + m_rating + ",t13=" + std::to_string(m_costBefore) + "/" +
                                          std::to_string(m_costAfter);
                bool const ok = value == "t10=65,other=50,t12=250,t13=45/36";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "tier 10 gives 15 energy, tier 12 a quarter of one rating, tier 13 cheaper attacks)";
            }

        private:
            static constexpr uint32 kTier10 = 70805;
            static constexpr uint32 kTier12 = 99175;
            static constexpr uint32 kTier13 = 105849;
            static constexpr uint32 kCasts = 30;
            static constexpr uint32 kKeptCasts = 6;       ///< three kinds: a kind comes twice by the fourth
            static constexpr int32 kRating = 1000;

            void Note(SpellCastResult result)
            {
                if (result != SPELL_CAST_OK)
                {
                    m_rec.Note("a cast was refused: " + RefusalName(int32(result)));
                    m_refused = true;
                }
            }

            void Energy(Player& p)
            {
                p.CastSpell(&p, kTier10, true);
                SetEnergy(p, 50);
                RestartRegen(p);
                StagedMeleeServices::ReadyAgain(p, kTricks);
                Note(Strike(p, *m_friend, kTricks));
                m_tricks = int64(p.GetPower(POWER_ENERGY));
                CancelTricks(p);
                SetEnergy(p, 50);
                RestartRegen(p);
                StagedMeleeServices::ReadyAgain(p, kSprint);
                Note(Strike(p, p, kSprint));
                m_other = int64(p.GetPower(POWER_ENERGY));
                p.Auras().RemoveAurasDueToSpell(kTier10);
            }

            /// The buffs of the three he holds; `wrong` set when one of them is not a quarter of the rating.
            static uint32 Buffs(Player const& p, bool& wrong)
            {
                uint32 held = 0;
                for (uint32 buff : { 99186u, 99187u, 99188u })
                {
                    if (p.Auras().HasAura(buff))
                    {
                        ++held;
                        wrong = wrong || AmountOf(p, buff, EFFECT_INDEX_0) != kRating / 4;
                    }
                }
                return held;
            }

            static void TakeBuffs(Player& p)
            {
                for (uint32 buff : { 99186u, 99187u, 99188u })
                {
                    p.Auras().RemoveAurasDueToSpell(buff);
                }
            }

            void Ratings(Player& p)
            {
                for (CombatRating cr : { CR_CRIT_MELEE, CR_HASTE_MELEE, CR_MASTERY })
                {
                    p.ApplyRatingMod(cr, kRating - int32(p.GetUInt32Value(PLAYER_FIELD_COMBAT_RATING_1 + cr)), true);
                }
                p.CastSpell(&p, kTier12, true);
                bool wrong = false;
                uint32 none = 0;
                uint32 several = 0;
                for (uint32 n = 0; n < kCasts; ++n)
                {
                    CancelTricks(p);
                    TakeBuffs(p);
                    SetEnergy(p, 100);
                    Note(Tricks(p, *m_friend));
                    uint32 const held = Buffs(p, wrong);
                    none += held == 0 ? 1u : 0u;
                    several += held > 1 ? 1u : 0u;
                }
                TakeBuffs(p);
                for (uint32 n = 0; n < kKeptCasts; ++n)
                {
                    CancelTricks(p);
                    SetEnergy(p, 100);
                    Note(Tricks(p, *m_friend));
                    Buffs(p, wrong);
                }
                m_rec.Note("casts with no buff " + std::to_string(none) + ", with more than one " +
                           std::to_string(several) + ", a buff that is not " + std::to_string(kRating / 4) + ": " +
                           Word(wrong));
                m_rating = none == kCasts ? "none" : none || several || wrong ? "uneven" : std::to_string(kRating / 4);
                TakeBuffs(p);
                CancelTricks(p);
                p.Auras().RemoveAurasDueToSpell(kTier12);
            }

            static int64 StrikeCost(Player& p)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(kSinisterStrike);
                return info ? int64(Spell::CalculatePowerCost(info, &p)) : -1;
            }

            void Cost(Player& p, Creature& camel)
            {
                p.CastSpell(&p, kTier13, true);
                SetEnergy(p, 100);
                Note(Tricks(p, *m_friend));
                m_costBefore = StrikeCost(p);
                Note(Attack(p, camel, kSinisterStrike, Combat::ForcedOutcome::Hit));
                m_costAfter = StrikeCost(p);
            }

            Player* m_friend = NULL;
            bool m_refused = false;
            int64 m_tricks = -1;
            int64 m_other = -1;
            int64 m_costBefore = -1;
            int64 m_costAfter = -1;
            std::string m_rating = "unread";
        };
    }

    void RegisterRogueTricksScenarios(Runner& r)
    {
        r.Register(new RogueTricks());
        r.Register(new RogueTricksWho());
        r.Register(new RogueTricksSets());
    }
}
