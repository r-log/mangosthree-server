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

#include "Harness/scenarios/druid/DruidScenarioHelpers.h"
#include "entities/player/PlayerRegistry.h"

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosDruidEfflorescence.cpp
 * @brief Efflorescence (2541): the circle Swiftmend leaves, its pulses and whom they heal.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2541 `druid-efflorescence`: a level 85 night elf druid with Efflorescence rank 3 (81275), 10000 spell power
         * and Harmony at 10 percent. Five friends of his group stand within 8 yards of the third, at 90, 70, 50, 40 and
         * 30 percent of a large health. He casts Swiftmend on the third, who holds his Rejuvenation, and 8.5 s are
         * read; then he casts Healing Touch (5185) on the first.
         *
         * `pulses=<the most heals of 81269 on one unit>,targets=<units it healed>,amount=<its heals, -1 when they
         * differ>,touch=<1 when the Healing Touch left a circle 81262>`. OK at
         * `pulses=7,targets=3,amount=1886,touch=0`: seven pulses on the three most hurt, each 12 percent of the
         * Swiftmend of 14295 with Harmony's 10 percent for periodic heals, which the Swiftmend puts on him. BUG on a
         * tree where Healing Touch leaves the circle: `pulses=0,targets=0,amount=0,touch=1`.
         */
        class DruidEfflorescence : public DruidProofScenario
        {
        public:
            DruidEfflorescence() : DruidProofScenario("druid-efflorescence", 2541, "druidEfflorescence") {}

        protected:
            bool Heals() const override { return true; }

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kRestoration, { kEfflorescence });
            }

            std::vector<uint32> KitSpells() const override { return { kRejuvenation, kHealingTouch }; }

            std::vector<Step> Steps() const override
            {
                return { WaitRead(kCircleMs, kCircleReadMs), Wait(kTouchMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 18562: 26 fields, fnv b2933cbe
{ 18562, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1057568588 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 774: 49 fields, fnv 4fb4315b
{ 774, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 8 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1040791372 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 189 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 4 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 5185: 26 fields, fnv 75b6df2a
{ 5185, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 36 }, { "eff0.EffectBonusCoefficient", 1062098436 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 15 }, { "eff0.EffectRealPointsPerLevel", 1061997773 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 81275: 49 fields, fnv e4b401d9
{ 81275, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 4 }, { "eff0.EffectMiscValue_1", 16 }, { "eff0.EffectSpellClassMask.Flags", 32 }, { "eff0.EffectTriggerSpell", 81262 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 81262: 49 fields, fnv 8ee695d8
{ 81262, { { "eff0.present", 1 }, { "eff0.Effect", 27 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.ImplicitTarget_0", 87 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 226 }, { "eff1.EffectAuraPeriod", 1000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 81269: 26 fields, fnv c942efc5
{ 81269, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 14 }, { "eff0.ImplicitTarget_0", 87 }, { "eff0.ImplicitTarget_1", 31 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 100977: 49 fields, fnv 57682f0e
{ 100977, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 22 }, { "eff0.EffectSpellClassMask.Flags", 288230444871188688 }, { "eff0.EffectSpellClassMask.Flags2", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 128 }, { "eff1.EffectSpellClassMask.Flags2", 2 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 16833: 49 fields, fnv 59b4dba3
{ 16833, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 527769339428864 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 3000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectSpellClassMask.Flags", 281474976710656 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 85101: 26 fields, fnv 09f03e36
{ 85101, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 134 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 87305: 49 fields, fnv c86cfbce
{ 87305, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 432345572817502432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 22 }, { "eff1.EffectSpellClassMask.Flags", 288230444871188688 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 96429: 26 fields, fnv 05e31643
{ 96429, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 144115196665790688 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 77495: 49 fields, fnv a90c78e6
{ 77495, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBonusCoefficient", 1067450368 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 144115196665790560 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 125 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (!p)
                {
                    return;
                }
                if (k == 0 && !atRead)
                {
                    Cast(*p);
                    return;
                }
                if (!m_staged)
                {
                    return;
                }
                if (k == 0)
                {
                    ReadCircle(*p);
                    return;
                }
                Player* first = m_friends.empty() ? NULL : sPlayerRegistry.Find(m_friends[0]);
                if (!first)
                {
                    m_staged = false;
                }
                else if (!atRead)
                {
                    SetShare(*first, kShares[0]);
                    m_from = m_rec.Packets().size();
                    ReadyCast(*p, kHealingTouch);
                    DropForced();
                    Force(*p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                    p->CastSpell(first, kHealingTouch, true);
                }
                else
                {
                    m_staged = HealedSince(m_rec, m_from, *p, *first, kHealingTouch) > 0;
                    m_value = m_circle + ",touch=" + std::to_string(Holds(p, kCircle));
                    m_rec.Note(m_value);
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
                if (!m_staged || m_value.empty())
                {
                    return "INVALID(a friend, the Swiftmend or the Healing Touch did not land)";
                }
                bool const ok = m_value == "pulses=7,targets=3,amount=1886,touch=0";
                return m_value + (ok ? "(OK: " : "(BUG: ") + "Swiftmend, not Healing Touch, leaves a circle that heals "
                       "the three most hurt in it for a share of the Swiftmend each second)";
            }

        private:
            static constexpr uint32 kSwiftmend = 18562;
            static constexpr uint32 kRejuvenation = 774;
            static constexpr uint32 kHarmonyMastery = 77495;
            static constexpr int32 kHarmonyDirect = 10;
            static constexpr int32 kSpellPower = 10000;
            static constexpr uint32 kHealth = 1000000;
            static constexpr uint32 kEfflorescence = 81275;
            static constexpr uint32 kCircle = 81262;
            static constexpr uint32 kPulse = 81269;
            static constexpr uint32 kHealingTouch = 5185;
            static constexpr uint32 kFriends = 5;
            static constexpr uint32 kShares[kFriends] = { 90, 70, 50, 40, 30 };
            static constexpr uint32 kCircleMs = 9000;      ///< past the circle's 7 s
            static constexpr uint32 kCircleReadMs = 8500;
            static constexpr uint32 kTouchMs = 1500;
            static constexpr size_t kSteps = 2;

            std::vector<ObjectGuid> m_friends;
            std::string m_circle;
            std::string m_value;
            size_t m_from = 0;
            bool m_staged = false;

            /// His spell power to 10000 and Harmony's direct half to 10 percent (8 mastery); true when both hold.
            bool StageNumbers(Player& p)
            {
                bool const power = StageSpellPower(p, kSpellPower);
                // 8 mastery: Harmony's periodic half is reckoned from this field, which the stage leaves at 0
                p.SetFloatValue(PLAYER_MASTERY, 8.0f);
                Aura* harmony = p.Auras().GetAura(kHarmonyMastery, EFFECT_INDEX_0);
                if (!harmony)
                {
                    return false;
                }
                m_rec.Note("Harmony's direct half as learned: " + std::to_string(harmony->GetModifier()->m_amount));
                if (harmony->GetModifier()->m_amount != kHarmonyDirect)
                {
                    harmony->SetModifierValue(float(kHarmonyDirect));
                }
                return power;
            }

            /// `friendPlayer`'s health: `percent` of a maximum of a million, so that no heal here moves his place
            /// among the hurt.
            static void SetShare(Player& friendPlayer, uint32 percent)
            {
                friendPlayer.SetMaxHealth(kHealth);
                friendPlayer.SetHealth(kHealth / 100 * percent);
            }

            /// Swiftmend (18562) at `target` as the client casts it, its heal armed not to crit.
            void Swiftmend(Player& p, Unit& target)
            {
                ReadyCast(p, kSwiftmend);
                DropForced();
                Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                CastAsClient(&p, kSwiftmend, &target, 1);
            }

            /// The heals of `spell` he dealt since `from` on `target`, summed.
            static int64 HealedSince(Recorder const& log, size_t from, Unit const& caster, Unit const& target,
                                     uint32 spell)
            {
                std::vector<Recorder::Seen> const& packets = log.Packets();
                int64 sum = 0;
                for (size_t i = from; i < packets.size(); ++i)
                {
                    Trace::SpellHealLog heal;
                    if (packets[i].opcode == SMSG_SPELLHEALLOG && !packets[i].payload.empty() &&
                        Trace::ReadSpellHealLog(&packets[i].payload[0], packets[i].payload.size(), heal) &&
                        heal.caster == caster.GetObjectGuid().GetRawValue() &&
                        heal.target == target.GetObjectGuid().GetRawValue() && heal.spell == spell)
                    {
                        sum += int64(heal.heal);
                    }
                }
                return sum;
            }

            /// The five friends, the Rejuvenation on the third and the Swiftmend.
            void Cast(Player& p)
            {
                std::vector<Player*> friends;
                for (uint32 percent : kShares)
                {
                    if (Player* mate = FriendCaster(CLASS_WARRIOR))
                    {
                        SetShare(*mate, percent);
                        m_friends.push_back(mate->GetObjectGuid());
                        friends.push_back(mate);
                    }
                }
                if (friends.size() != kFriends || !StageNumbers(p))
                {
                    return;
                }
                p.CastSpell(friends[2], kRejuvenation, true);
                m_staged = friends[2]->Auras().HasAura(kRejuvenation);
                m_from = m_rec.Packets().size();
                Swiftmend(p, *friends[2]);
            }

            /// What the circle healed since the Swiftmend.
            void ReadCircle(Player& p)
            {
                uint32 pulses = 0;
                uint32 targets = 0;
                bool wrong = false;
                std::vector<int64> const amounts = HealsSince(m_rec, m_from, p, kPulse);
                int64 amount = amounts.empty() ? 0 : amounts.front();
                for (int64 one : amounts)
                {
                    amount = one == amount ? amount : -1;
                }
                for (size_t n = 0; n < m_friends.size(); ++n)
                {
                    Player* mate = sPlayerRegistry.Find(m_friends[n]);
                    uint32 const lines = mate ? LinesOn(p, *mate) : 0;
                    m_rec.Note("the friend at " + std::to_string(kShares[n]) + " percent took " +
                               std::to_string(lines) + " pulses");
                    pulses = std::max(pulses, lines);
                    targets += lines ? 1 : 0;
                    wrong = wrong || (lines && n < 2);
                }
                m_circle = "pulses=" + std::to_string(pulses) + ",targets=" + std::to_string(targets) +
                           (wrong ? "(not the most hurt)" : "") + ",amount=" + std::to_string(amount);
            }

            /// The heal lines of the circle's heal on `mate` since the Swiftmend.
            uint32 LinesOn(Player const& p, Unit const& mate) const
            {
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                uint32 lines = 0;
                for (size_t i = m_from; i < packets.size(); ++i)
                {
                    Trace::SpellHealLog heal;
                    if (packets[i].opcode == SMSG_SPELLHEALLOG && !packets[i].payload.empty() &&
                        Trace::ReadSpellHealLog(&packets[i].payload[0], packets[i].payload.size(), heal) &&
                        heal.caster == p.GetObjectGuid().GetRawValue() &&
                        heal.target == mate.GetObjectGuid().GetRawValue() && heal.spell == kPulse)
                    {
                        ++lines;
                    }
                }
                return lines;
            }
        };
    }

    void RegisterDruidEfflorescenceScenarios(Runner& r)
    {
        r.Register(new DruidEfflorescence());
    }
}
