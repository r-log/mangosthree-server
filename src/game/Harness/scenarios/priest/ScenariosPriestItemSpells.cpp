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

#include <algorithm>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPriestItemSpells.cpp
 * @brief The priest's item spell scenario, order 1521: Val'anyr's Blessing of Ancient Kings (64411) answers a priest's
 * heal with a shield on the unit healed, the proc row the mage's item spells hold, which no mage could prove.
 */

namespace Harness
{
    namespace
    {
        /**
         * S1521 `priest-item-ancient-kings`: Blessing of Ancient Kings (64411), Val'anyr's dummy aura, makes the heal of
         * the unit that holds it cast Ancient Kings' shield (64413) at the unit healed, triggered by the aura, for 15% of
         * the heal. Its effect 0 triggers -1 in the client's data, so the scenario prints that id as absent.
         * Staged: a level 85 human priest (StagedCasterScenario with CLASS_PRIEST) with no talents and no spell power;
         * the Camel ten yards in front of him, unused. Once he is staged, a second harness player, a human priest taken
         * to level 85 with that level's stats, is spawned kFriendSide yards to his side: the friend every heal of the
         * scenario goes to. Steps, kStepMs apart, each a wait whose own act comes right after it starts:
         *  1. 64411 put on him as the GM aura command puts it, with him as its caster, ready to proc for kAuraMs; the
         *     friend's health set to kLowPercent of its maximum; his Flash Heal (2061) at the friend, triggered; the
         *     friend's holder of his 64413 and its effect 0 amount read at the step's read;
         *  2. 64411 and the friend's 64413 taken off him and the friend; the friend's health set again; a second Flash
         *     Heal; the friend's holder read again.
         *
         * `ancientKings`: `with=<the whole heal>/<the friend's 64413 amount>,without=<the amount at step 2>`, an amount
         * or `none`. With H the whole heal of his 2061 heal log about the friend (the heal, its overheal inside it,
         * and its absorb) and Shield(H) = H x 15 / 100 (the engine's integer product): OK when 64411 was put on him, both heals
         * were logged, the friend's 64413 at step 1 is Shield(H) and the friend holds none at step 2.
         */
        class PriestAncientKings : public StagedCasterScenario
        {
        public:
            PriestAncientKings() : StagedCasterScenario("priest-item-ancient-kings", 1521, "ancientKings", CLASS_PRIEST) {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return std::vector<std::pair<uint32, uint32> >();
            }
            bool Heals() const override { return true; }

            void AfterStage(Player& /*p*/) override
            {
                m_friend = ObjectGuid();
                const float y = P0.y + kFriendSide;
                if (Player* friendPlayer = SpawnPlayer(P0.x, y, Ground(P0.x, y, P0.z), PlayerFacing(), CLASS_PRIEST))
                {
                    m_friend = friendPlayer->GetObjectGuid();
                    friendPlayer->SetLevel(kFriendLevel);
                    friendPlayer->InitStatsForLevel(true);
                }
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kStepMs), Wait(kStepMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return {
                    // 2061: 26 fields, fnv b42e3764
                    { 2061, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectBonusCoefficient", 1060739482 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.EffectRealPointsPerLevel", 1072902963 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 64411: 26 fields, fnv bb33db68
                    { 64411, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 4294967295 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 64413: 26 fields, fnv bff13de9
                    { 64413, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    { 0xFFFFFFFFu, { { "absent", 1 } } },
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
                if (!friendPlayer)
                {
                    if (!atRead)
                    {
                        m_rec.Note("the friend was not spawned");
                    }
                    return;
                }
                if (atRead)
                {
                    reads["shield"] = ShieldOn(p, friendPlayer);
                    m_rec.Note("his " + U(kShield) + " on the friend: " + HolderOf(friendPlayer, kShield) +
                               ", its effect 0 amount " + std::to_string(reads["shield"]) + " (-1 for none)");
                    return;
                }
                if (k == kWithStep)
                {
                    PutReadyAura(p, kAncientKings, kAuraMs, p);
                    reads["put"] = p->Auras().GetSpellAuraHolder(kAncientKings) ? 1 : 0;
                    m_rec.Note(U(kAncientKings) + " put on him: " + HolderOf(p, kAncientKings));
                }
                else
                {
                    p->Auras().RemoveAurasDueToSpell(kAncientKings);
                    friendPlayer->Auras().RemoveAurasDueToSpell(kShield);
                    m_rec.Note(U(kAncientKings) + " taken off him and " + U(kShield) + " off the friend");
                }
                friendPlayer->SetHealth(friendPlayer->GetMaxHealth() * kLowPercent / 100);
                m_rec.Note("the friend's health " + U(friendPlayer->GetHealth()) + " of " + U(friendPlayer->GetMaxHealth()) +
                           "; he casts " + U(kFlashHeal) + " at the friend, triggered");
                p->CastSpell(friendPlayer, kFlashHeal, true);
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                const uint64 self = st.player.GetRawValue();
                const uint64 other = m_friend.GetRawValue();
                const HealRead with = HealOf(kWithStep, self, other);
                const HealRead without = HealOf(kWithoutStep, self, other);
                const int64 shield = Kept(st, kWithStep, "shield");
                const int64 left = Kept(st, kWithoutStep, "shield");
                const int64 wanted = with.seen ? int64(with.whole) * 15 / 100 : -1;

                const bool ok = Kept(st, kWithStep, "put") == 1 && with.seen && without.seen && wanted > 0 &&
                                shield == wanted && left == -1;

                const std::string value = "with=" + HealText(with) + "/" + Shown(shield) + ",without=" + Shown(left);
                const std::string detail =
                    std::string("64411 ") + (Kept(st, kWithStep, "put") == 1 ? "put on him" : "not put on him") +
                    "; the heals " + HealText(with) + " with it, " + HealText(without) + " without; wanted the shield " +
                    Shown(wanted) + " with it and none without";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kAncientKings = 64411;
            static constexpr uint32 kShield = 64413;
            static constexpr uint32 kFlashHeal = 2061;
            static constexpr uint32 kFriendLevel = 85;
            static constexpr float kFriendSide = 4.0f;
            static constexpr uint32 kLowPercent = 20;
            static constexpr int32 kAuraMs = 60000;
            static constexpr uint32 kStepMs = 2500;
            static constexpr size_t kSteps = 2;
            static constexpr uint32 kWithStep = 0;
            static constexpr uint32 kWithoutStep = 1;

            ObjectGuid m_friend;        ///< the friend every heal goes to, spawned after the stage

            /// A 2061 heal log of his about the friend: whether one was seen, and its whole heal.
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

            /// The effect 0 amount of `unit`'s holder of 64413 whose caster is `p`; -1 when it holds none.
            static int64 ShieldOn(Player* p, Unit* unit)
            {
                SpellAuraHolder* holder = unit->Auras().GetSpellAuraHolder(kShield, p->GetObjectGuid());
                Aura* aura = holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
                return aura ? int64(aura->GetModifier()->m_amount) : -1;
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

            /// The first Flash Heal log of `caster` about `target` in step k's windows.
            HealRead HealOf(uint32 k, uint64 caster, uint64 target) const
            {
                HealRead read;
                std::vector<Recorder::Seen const*> packets = StepPackets(k);
                for (size_t i = 0; i < packets.size() && !read.seen; ++i)
                {
                    Trace::SpellHealLog log;
                    if (packets[i]->opcode == SMSG_SPELLHEALLOG && !packets[i]->payload.empty() &&
                        Trace::ReadSpellHealLog(&packets[i]->payload[0], packets[i]->payload.size(), log) &&
                        log.spell == kFlashHeal && log.caster == caster && log.target == target)
                    {
                        read.seen = true;
                        read.whole = log.heal + log.absorb;
                    }
                }
                return read;
            }
        };
    }

    void RegisterPriestItemSpellsScenarios(Runner& r)
    {
        r.Register(new PriestAncientKings());
    }
}
