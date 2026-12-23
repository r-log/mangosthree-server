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

#include "Harness/StagedCasterScenario.h"
#include "Opcodes.h"
#include "entities/player/PlayerRegistry.h"
#include "social/groups/Group.h"

#include <algorithm>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPriestPrayerOfHealing.cpp
 * @brief The priest's Glyph of Prayer of Healing scenario, order 1520: the heal over time his Prayer of Healing
 * leaves on each unit it heals, a tenth of the heal there with the glyph and none without it.
 */

namespace Harness
{
    namespace
    {
        /**
         * S1520 `priest-holy-glyph-of-prayer-of-healing`: Glyph of Prayer of Healing (55680) makes each heal of his
         * Prayer of Healing (596) cast a heal over time (56161) at the unit it heals, triggered by the glyph, for half
         * of the glyph's percent of the heal (the glyph's effect 0 is 20: a tenth of the heal, over the heal over
         * time's two ticks, 3 s apart, in the client's text).
         * Staged: a level 85 human priest (StagedCasterScenario with CLASS_PRIEST) with no talents and kSpellPower
         * spell power; the Camel ten yards in front of him, unused. Once he is staged, a second harness player, a human
         * priest taken to level 85 with that level's stats, is spawned kFriendSide yards to his side, and he and the
         * friend are put in one group: each linked to an in-memory Group by Player::SetGroup, with no group row and no
         * member row, since the harness never writes to the character database. Steps, kStepMs apart, each a wait whose
         * own act comes right after it starts:
         *  1. the glyph put on him as the GM aura command puts it, with him as its caster, its effect 0 amount read; the
         *     group read; his health and the friend's set to kLowPercent of their maxima; his Prayer of Healing at
         *     himself, triggered; each unit's holder of his 56161 and its effect 0 amount read at the step's read;
         *  2. the glyph and the two units' 56161 taken off; the healths set again; his Prayer of Healing again; the
         *     holders read again;
         *  3. he and the friend leave the group, which is deleted.
         *
         * `glyphOfPrayerOfHealing`: `with=<his 56161 amount on him>/<on the friend>,without=<the same at step 2>`, an
         * amount or `none`. With G = the glyph's effect 0 amount, H the whole heal of each unit's 596 heal log of his
         * (the heal, its overheal inside it, and its absorb), and Tick(H) = H x G / 200 (the engine's integer
         * products): OK when G is
         * positive, the friend was spawned and he and the friend are two linked members of his group, both his 596 heals
         * were logged in both steps, the units' 56161 amounts at step 1 are Tick of their heals, and none holds a 56161
         * at step 2.
         */
        class PriestGlyphOfPrayerOfHealing : public StagedCasterScenario
        {
        public:
            PriestGlyphOfPrayerOfHealing()
                : StagedCasterScenario("priest-holy-glyph-of-prayer-of-healing", 1520, "glyphOfPrayerOfHealing",
                                       CLASS_PRIEST) {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return std::vector<std::pair<uint32, uint32> >();
            }
            int32 SpellPower() const override { return kSpellPower; }
            bool Heals() const override { return true; }

            void AfterStage(Player& p) override
            {
                m_friend = ObjectGuid();
                m_group.reset(new Group());
                p.SetGroup(m_group.get(), 0);
                const float y = P0.y + kFriendSide;
                if (Player* friendPlayer = SpawnPlayer(P0.x, y, Ground(P0.x, y, P0.z), PlayerFacing(), CLASS_PRIEST))
                {
                    m_friend = friendPlayer->GetObjectGuid();
                    friendPlayer->SetLevel(kFriendLevel);
                    friendPlayer->InitStatsForLevel(true);
                    friendPlayer->SetGroup(m_group.get(), 0);
                }
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kStepMs), Wait(kStepMs), Wait(kStepMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return {
                    // 596: 49 fields, fnv 10ec7be4
                    { 596, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1051595899 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 10 }, { "eff0.EffectRadiusIndex_1", 10 }, { "eff0.ImplicitTarget_0", 21 }, { "eff0.ImplicitTarget_1", 37 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 98367 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 98367: 26 fields, fnv 31cc8cad
                    { 98367, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 55680: 26 fields, fnv 73357461
                    { 55680, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 6 }, { "eff0.EffectSpellClassMask.Flags", 512 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 56161: 26 fields, fnv 8db7d5be
                    { 56161, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 8 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 10 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*target*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                Player* friendPlayer = sPlayerRegistry.Find(m_friend);
                if (atRead)
                {
                    if (k != kGlyphStep && k != kPlainStep)
                    {
                        return;
                    }
                    reads["tick.self"] = TickOn(p, p);
                    reads["tick.friend"] = friendPlayer ? TickOn(p, friendPlayer) : -1;
                    m_rec.Note("his " + U(kGlyphHeal) + " on him: " + HolderOf(p, kGlyphHeal) + ", its effect 0 amount " +
                               std::to_string(reads["tick.self"]) + "; on the friend: " +
                               (friendPlayer ? HolderOf(friendPlayer, kGlyphHeal) : std::string("(no friend)")) +
                               ", its effect 0 amount " + std::to_string(reads["tick.friend"]) + " (-1 for none)");
                    return;
                }
                if (k == kLeaveStep)
                {
                    LeaveTheGroup(p, friendPlayer);
                    return;
                }
                if (k == kGlyphStep)
                {
                    PutAura(p, kGlyph, p);
                    Aura const* glyph = p->Auras().GetDummyAura(kGlyph);
                    reads["glyph"] = glyph ? int64(glyph->GetModifier()->m_amount) : 0;
                    uint32 grouped = 0;
                    if (Group* group = p->GetGroup())
                    {
                        for (GroupReference* itr = group->GetFirstMember(); itr != NULL; itr = itr->next())
                        {
                            grouped += itr->getSource() ? 1 : 0;
                        }
                    }
                    reads["grouped"] = grouped;
                    reads["friend"] = friendPlayer ? 1 : 0;
                    m_rec.Note(U(kGlyph) + " put on him: " + HolderOf(p, kGlyph) + ", its effect 0 amount " +
                               std::to_string(reads["glyph"]) + "; " + U(grouped) + " members linked to his group");
                }
                else
                {
                    p->Auras().RemoveAurasDueToSpell(kGlyph);
                    p->Auras().RemoveAurasDueToSpell(kGlyphHeal);
                    if (friendPlayer)
                    {
                        friendPlayer->Auras().RemoveAurasDueToSpell(kGlyphHeal);
                    }
                    m_rec.Note(U(kGlyph) + " and both units' " + U(kGlyphHeal) + " taken off");
                }
                p->SetHealth(p->GetMaxHealth() * kLowPercent / 100);
                if (friendPlayer)
                {
                    friendPlayer->SetHealth(friendPlayer->GetMaxHealth() * kLowPercent / 100);
                }
                m_rec.Note("his health " + U(p->GetHealth()) + " of " + U(p->GetMaxHealth()) + ", the friend's " +
                           (friendPlayer ? U(friendPlayer->GetHealth()) + " of " + U(friendPlayer->GetMaxHealth())
                                         : std::string("(none)")) + "; he casts " + U(kPrayerOfHealing) +
                           " at himself, triggered");
                p->CastSpell(p, kPrayerOfHealing, true);
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                const uint64 self = st.player.GetRawValue();
                const uint64 other = m_friend.GetRawValue();
                const int64 percent = Kept(st, kGlyphStep, "glyph");
                const HealRead selfHeal = HealOf(kGlyphStep, self, self);
                const HealRead friendHeal = HealOf(kGlyphStep, self, other);
                const HealRead selfPlain = HealOf(kPlainStep, self, self);
                const HealRead friendPlain = HealOf(kPlainStep, self, other);
                const int64 selfTick = Kept(st, kGlyphStep, "tick.self");
                const int64 friendTick = Kept(st, kGlyphStep, "tick.friend");
                const int64 selfWanted = selfHeal.seen ? int64(selfHeal.whole) * percent / 200 : -1;
                const int64 friendWanted = friendHeal.seen ? int64(friendHeal.whole) * percent / 200 : -1;
                const int64 selfPlainTick = Kept(st, kPlainStep, "tick.self");
                const int64 friendPlainTick = Kept(st, kPlainStep, "tick.friend");

                const bool ok = percent > 0 && Kept(st, kGlyphStep, "friend") == 1 &&
                                Kept(st, kGlyphStep, "grouped") == 2 && selfHeal.seen && friendHeal.seen &&
                                selfPlain.seen && friendPlain.seen && selfWanted > 0 && friendWanted > 0 &&
                                selfTick == selfWanted && friendTick == friendWanted && selfPlainTick == -1 &&
                                friendPlainTick == -1;

                const std::string value = "with=" + Shown(selfTick) + "/" + Shown(friendTick) + ",without=" +
                                          Shown(selfPlainTick) + "/" + Shown(friendPlainTick);
                const std::string detail =
                    "the glyph's effect 0 " + Shown(percent) + "; the heals " + HealText(selfHeal) + "/" +
                    HealText(friendHeal) + " (him/the friend) with the glyph, " + HealText(selfPlain) + "/" +
                    HealText(friendPlain) + " without; wanted the ticks " + Shown(selfWanted) + "/" +
                    Shown(friendWanted) + " with it and none without";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kPrayerOfHealing = 596;
            static constexpr uint32 kGlyph = 55680;
            static constexpr uint32 kGlyphHeal = 56161;
            static constexpr int32 kSpellPower = 2000;
            static constexpr uint32 kFriendLevel = 85;
            static constexpr float kFriendSide = 4.0f;
            static constexpr uint32 kLowPercent = 20;
            static constexpr uint32 kStepMs = 2500;
            static constexpr size_t kSteps = 3;
            static constexpr uint32 kGlyphStep = 0;
            static constexpr uint32 kPlainStep = 1;
            static constexpr uint32 kLeaveStep = 2;

            ObjectGuid m_friend;                ///< the friend, spawned after the stage
            std::unique_ptr<Group> m_group;     ///< the group he and the friend are linked to; never stored

            /// A 596 heal log of his about a unit: whether one was seen, and its whole heal (the heal, its overheal
            /// inside it, and its absorb).
            struct HealRead
            {
                bool seen = false;
                uint32 whole = 0;
            };

            /// What ReadOwn kept of step k under `name`; -2 when the step was not read.
            static int64 Kept(St const& st, uint32 k, char const* name)
            {
                if (k >= st.seen.size())
                {
                    return -2;
                }
                std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
                return i == st.seen[k].reads.end() ? -2 : i->second;
            }

            static std::string Shown(int64 value)
            {
                return value >= 0 ? std::to_string(value) : std::string("none");
            }

            static std::string HealText(HealRead const& read)
            {
                return read.seen ? U(read.whole) : std::string("none");
            }

            /// The effect 0 amount of `unit`'s holder of 56161 whose caster is `p`; -1 when it holds none.
            static int64 TickOn(Player* p, Unit* unit)
            {
                SpellAuraHolder* holder = unit->Auras().GetSpellAuraHolder(kGlyphHeal, p->GetObjectGuid());
                Aura* aura = holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
                return aura ? int64(aura->GetModifier()->m_amount) : -1;
            }

            /// He and the friend leave the group, which is deleted.
            void LeaveTheGroup(Player* p, Player* friendPlayer)
            {
                if (!m_group)
                {
                    return;
                }
                if (p->GetGroup() == m_group.get())
                {
                    p->SetGroup(NULL);
                }
                if (friendPlayer && friendPlayer->GetGroup() == m_group.get())
                {
                    friendPlayer->SetGroup(NULL);
                }
                m_group.reset();
                m_rec.Note("he and the friend left the group");
            }

            /// The packets recorded in step k's windows, in the order they were sent.
            std::vector<Recorder::Seen const*> StepPackets(uint32 k) const
            {
                const std::vector<std::string> windows = StepWindows(k);
                std::vector<Recorder::Seen const*> out;
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    if (std::find(windows.begin(), windows.end(), packets[i].window) != windows.end())
                    {
                        out.push_back(&packets[i]);
                    }
                }
                return out;
            }

            /// The first 596 heal log of `caster` about `target` in step k's windows.
            HealRead HealOf(uint32 k, uint64 caster, uint64 target) const
            {
                HealRead read;
                std::vector<Recorder::Seen const*> packets = StepPackets(k);
                for (size_t i = 0; i < packets.size() && !read.seen; ++i)
                {
                    Trace::SpellHealLog log;
                    if (packets[i]->opcode == SMSG_SPELLHEALLOG && !packets[i]->payload.empty() &&
                        Trace::ReadSpellHealLog(&packets[i]->payload[0], packets[i]->payload.size(), log) &&
                        log.spell == kPrayerOfHealing && log.caster == caster && log.target == target)
                    {
                        read.seen = true;
                        read.whole = log.heal + log.absorb;
                    }
                }
                return read;
            }
        };
    }

    void RegisterPriestPrayerOfHealingScenarios(Runner& r)
    {
        r.Register(new PriestGlyphOfPrayerOfHealing());
    }
}
