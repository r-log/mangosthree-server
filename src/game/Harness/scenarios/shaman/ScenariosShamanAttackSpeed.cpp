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

#include "Harness/scenarios/shaman/ShamanScenarioHelpers.h"
#include "data/world/ObjectMgr.h"

#include <cmath>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanAttackSpeed.cpp
 * @brief The attack-speed auras 319, 320 and 342 (the engine change of the shaman round): Windfury Totem's haste on a
 * warrior of his group (1610) and Earth Shock's slow on a Camel (1611).
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Windfury Totem's summon (8512) and aura (8515: aura 319 and aura 320, +10 each, to the
        /// raid within 40 yards), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& WindfuryPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 8512: 26 fields, fnv 176a4c9d
                { 8512, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 6112 }, { "eff0.EffectMiscValue_1", 83 }, { "eff0.ImplicitTarget_0", 43 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 8515: 49 fields, fnv d2f26f2b
                { 8515, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 319 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 23 }, { "eff0.EffectRadiusIndex_1", 23 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 65 }, { "eff1.EffectAura", 320 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 23 }, { "eff1.EffectRadiusIndex_1", 23 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /// The fingerprints of Earth Shock (8042: aura 342 -20 for 8 s at effect 0, its damage at effect 1) and of
        /// Precision (13843, the +6% spell hit that makes the cast certain), as prints.py writes them.
        std::vector<SpellPrint> const& EarthShockPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 8042: 49 fields, fnv f993f465
                { 8042, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 342 }, { "eff0.EffectBasePoints", -20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 8 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 16 }, { "eff1.EffectBonusCoefficient", 1053139403 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 3 }, { "eff1.EffectRealPointsPerLevel", 1056964608 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 13843: 49 fields, fnv c66a1548
                { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /// `unit`'s attack time of `attack` as the unit field the client shows holds it, in thousandths of a
        /// millisecond (the field is a float); -1 for no unit.
        int64 Milli(Unit const* unit, WeaponAttackType attack)
        {
            return unit ? int64(std::llround(double(unit->GetFloatValue(UNIT_FIELD_BASEATTACKTIME + attack)) * 1000.0)) : -1;
        }

        /// `milli` in whole milliseconds, as a trace prints it.
        std::string Whole(int64 milli)
        {
            return milli < 0 ? std::string("none") : std::to_string((milli + 500) / 1000);
        }

        /// Whether `got` is `before` x `num` / `den`, to within 5 thousandths of a millisecond (the field's float).
        bool Scaled(int64 got, int64 before, double num, double den)
        {
            return got >= 0 && before >= 0 && std::llabs(got - int64(std::llround(double(before) * num / den))) <= 5;
        }

        /// The three attack times of `unit` kept in `reads` as main, off and ranged, in thousandths of a millisecond.
        void ReadTimes(std::map<std::string, int64>& reads, Unit const* unit)
        {
            reads["main"] = Milli(unit, BASE_ATTACK);
            reads["off"] = Milli(unit, OFF_ATTACK);
            reads["ranged"] = Milli(unit, RANGED_ATTACK);
        }

        /// `before / during / after` of one attack type, in whole milliseconds, as a value prints it.
        std::string Trio(int64 before, int64 during, int64 after)
        {
            return Whole(before) + "/" + Whole(during) + "/" + Whole(after);
        }

        /**
         * S1610 `shaman-windfury-totem-haste`: a level 85 dwarf shaman at 3000 spell power and a level 85 human warrior,
         * the friend, 30 yards from him in his group with the two-hand sword of his start outfit in his main hand (Worn
         * Greatsword, 49778, delay 2900 ms: the human warrior's CharStartOutfit row, equipped by Player::Create; a warrior
         * has no ranged weapon, so his ranged time is the player's default). Windfury Totem
         * (8512, his triggered cast at himself) is dropped; the totem casts Windfury Totem's aura (8515: an area aura of
         * the raid within 40 yards, aura 319 +10 at effect 0 and aura 320 +10 at effect 1) at itself, and the friend takes
         * it. Steps, each a wait whose act is named:
         *  1. at 0.3 s: the friend's main-hand, off-hand and ranged attack times read;
         *  2. at 1.8 s: the totem dropped;
         *  3. at 4.8 s: the friend's 8515 and its two amounts, and his three attack times, read; the totem ended;
         *  4. at 6.3 s: the same read again; he and the friend leave the group.
         *
         * `haste`: `haste=main:<before>/<with the totem>/<after>,off:<...>,ranged:<...>,holds=<with>/<after>,amount=<eff 0>/
         * <eff 1>,weapon=<the delay of his main-hand weapon>`, the times in whole milliseconds as the unit fields the client
         * shows hold them. OK when he holds 8515 at +10 / +10 with the totem and not after it, and each of the three times
         * with the totem is the time before it divided by 1.10 (the engine's Unit::ApplyAttackTimePercentMod at +10:
         * 2900 -> 2636 and 2000 -> 1818 for the sword and the default ranged time) and each after the totem is the one
         * before. The master keeps the aura without a handler, so the times do not move: BUG at `main:2900/2900/2900`.
         */
        class ShamanWindfuryTotemHaste : public ShamanProofScenario
        {
        public:
            ShamanWindfuryTotemHaste() : ShamanProofScenario("shaman-windfury-totem-haste", 1610, "haste") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kBeforeMs), Wait(kTotemMs), Wait(kEndMs), Wait(kAfterMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = PrintsFor({});
                prints.insert(prints.end(), WindfuryPrints().begin(), WindfuryPrints().end());
                return prints;
            }

            /// The friend: a warrior of the group (his own helper, ShamanProofScenario's friend being a mage) with a
            /// two-hand sword of his start outfit in his main hand.
            void AfterStage(Player& p) override
            {
                ShamanProofScenario::AfterStage(p);
                bool const staged = StageWarrior(p, kFriendYards);
                Player* warrior = Friend();
                Item* weapon = warrior ? warrior->GetWeaponForAttack(BASE_ATTACK, true, false) : NULL;
                m_rec.Note(std::string("the friend, a level ") + U(kFriendLevel) + " warrior, " + (staged ? "spawned" : "was not spawned") +
                           " in his group, " + std::to_string(int(kFriendYards)) + " yards away; his main hand holds " +
                           (weapon ? "item " + U(weapon->GetEntry()) + ", delay " + U(weapon->GetProto()->Delay) : std::string("no weapon")));
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    reads["read"] = 1;
                    return;
                }
                reads["ran"] = 1;
                Player* friendPlayer = Friend();
                reads["friend"] = friendPlayer ? 1 : 0;
                if (k == kDropStep)
                {
                    DropTotem(*p, kWindfuryTotemSpell);
                    Totem* totem = FirstTotem(*p);
                    reads["totem"] = totem && totem->GetEntry() == kWindfuryTotem ? 1 : 0;
                    m_rec.Note(TotemText(ReadTotem(totem)));
                    return;
                }
                ReadTimes(reads, friendPlayer);
                reads["holds"] = Holds(friendPlayer, kWindfuryAura);
                reads["amount0"] = AmountOf(friendPlayer, kWindfuryAura, EFFECT_INDEX_0);
                reads["amount1"] = AmountOf(friendPlayer, kWindfuryAura, EFFECT_INDEX_1);
                if (k == kBeforeStep)
                {
                    Item* weapon = friendPlayer ? friendPlayer->GetWeaponForAttack(BASE_ATTACK, true, false) : NULL;
                    reads["weapon"] = weapon ? int64(weapon->GetProto()->Delay) : 0;
                    reads["grouped"] = friendPlayer && friendPlayer->GetGroup() && friendPlayer->GetGroup() == p->GetGroup() ? 1 : 0;
                }
                m_rec.Note(std::string("the friend ") + (reads["holds"] ? "holds" : "does not hold") + " " + U(kWindfuryAura) + " (amounts " +
                           std::to_string(reads["amount0"]) + " and " + std::to_string(reads["amount1"]) + "); his main-hand time " +
                           Whole(reads["main"]) + " ms, off-hand " + Whole(reads["off"]) + ", ranged " + Whole(reads["ranged"]));
                if (k == kWithStep)
                {
                    EndTotems(p);
                }
                else if (k == kAfterStep)
                {
                    LeaveTheGroup(p);
                }
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                bool const staged = Kept(st, kBeforeStep, "friend") == 1 && Kept(st, kBeforeStep, "grouped") == 1 && Kept(st, kDropStep, "totem") == 1 &&
                                    Kept(st, kBeforeStep, "main") > 0 && Kept(st, kBeforeStep, "ranged") > 0 &&
                                    Kept(st, kBeforeStep, "weapon") > 0;
                bool ok = staged && Kept(st, kWithStep, "holds") == 1 && Kept(st, kAfterStep, "holds") == 0 &&
                          Kept(st, kWithStep, "amount0") == kHaste && Kept(st, kWithStep, "amount1") == kHaste;
                for (char const* attack : { "main", "off", "ranged" })
                {
                    int64 const before = Kept(st, kBeforeStep, attack);
                    ok = ok && Scaled(Kept(st, kWithStep, attack), before, 100.0, 100.0 + double(kHaste)) &&
                         Scaled(Kept(st, kAfterStep, attack), before, 1.0, 1.0);
                }
                std::string value = "haste=";
                char const* const names[] = { "main", "off", "ranged" };
                for (size_t i = 0; i < 3; ++i)
                {
                    value += std::string(i ? "," : "") + names[i] + ":" +
                             Trio(Kept(st, kBeforeStep, names[i]), Kept(st, kWithStep, names[i]), Kept(st, kAfterStep, names[i]));
                }
                value += ",holds=" + std::to_string(Kept(st, kWithStep, "holds")) + "/" + std::to_string(Kept(st, kAfterStep, "holds")) +
                         ",amount=" + std::to_string(Kept(st, kWithStep, "amount0")) + "/" + std::to_string(Kept(st, kWithStep, "amount1")) +
                         ",weapon=" + std::to_string(Kept(st, kBeforeStep, "weapon"));
                std::string const detail =
                    "Windfury Totem's aura (" + U(kWindfuryAura) + ": 319 at +10 and 320 at +10, to the raid within 40 yards) divides the friend's "
                    "main-hand, off-hand and ranged attack times by 1.10 while he stands in the totem, as Unit::ApplyAttackTimePercentMod at +10 "
                    "gives them, and gives them back when the totem ends; the master holds the aura but moves no time";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// A level 85 human warrior, `yards` from him on his +y side and in his group (an in-memory Group, linked by
            /// Player::SetGroup), with a two-hand sword equipped. Answers whether he was spawned. ShamanProofScenario's
            /// StageFriend stages a mage; this is the same staging for the warrior (this PR leaves that file as it is).
            bool StageWarrior(Player& p, float yards)
            {
                m_friend = ObjectGuid();
                m_group.reset(new Group());
                p.SetGroup(m_group.get(), 0);
                float const y = P0.y + yards;
                Player* warrior = SpawnPlayer(P0.x, y, Ground(P0.x, y, P0.z), PlayerFacing(), CLASS_WARRIOR);
                if (!warrior)
                {
                    return false;
                }
                m_friend = warrior->GetObjectGuid();
                warrior->SetLevel(kFriendLevel);
                warrior->InitStatsForLevel(true);
                warrior->SetGroup(m_group.get(), 0);
                return true;
            }

            static constexpr uint32 kWindfuryTotemSpell = 8512;    ///< the summon he casts at himself
            static constexpr uint32 kWindfuryAura = 8515;          ///< what the totem casts: aura 319 and aura 320, +10 each
            static constexpr int32 kHaste = 10;                    ///< the percent of both amounts
            static constexpr float kFriendYards = 30.0f;
            static constexpr uint32 kBeforeMs = 1500;
            static constexpr uint32 kTotemMs = 3000;
            static constexpr uint32 kEndMs = 1500;
            static constexpr uint32 kAfterMs = 1500;
            static constexpr uint32 kBeforeStep = 0;
            static constexpr uint32 kDropStep = 1;
            static constexpr uint32 kWithStep = 2;
            static constexpr uint32 kAfterStep = 3;
            static constexpr size_t kSteps = 4;
        };

        /**
         * S1611 `shaman-earth-shock-attack-speed`: a level 85 dwarf shaman at 3000 spell power, who has learned Earth Shock
         * (8042: damage at effect 1 and, at effect 0, aura 342 at -20 for 8 s, mechanic 8), and a Camel 10 yards ahead,
         * which has him as its victim. He takes Precision (13843, +6% spell hit) before the cast, so that it cannot miss,
         * and his crit aura is at -100, so that it does not crit. Steps:
         *  1. at 0.3 s: the Camel takes him as its victim; its main-hand, off-hand and ranged attack times read;
         *  2. at 1.3 s: Earth Shock at the Camel, read 1.5 s later: the Camel's 8042 and its amount, and its three attack
         *     times;
         *  3. 9.5 s after the cast: the Camel's 8042 and its three attack times read again, 8 s of the aura gone by.
         *
         * `slow`: `slow=main:<before>/<with the aura>/<after>,off:<...>,ranged:<...>,holds=<with>/<after>,amount=<eff 0>`, the
         * times in whole milliseconds as the unit fields the client shows hold them. OK when the Camel holds 8042 at -20
         * after the cast and not at the last read, and each of the three times with the aura is the time before it x 1.20
         * (the engine's Unit::ApplyAttackTimePercentMod at -20, the rule Thunder Clap's 342 gets as well: 2000 -> 2400) and
         * each at the last read is the one before. The master holds the aura without a handler, so the times do not move:
         * BUG at `main:2000/2000/2000`.
         */
        class ShamanEarthShockAttackSpeed : public ShamanProofScenario
        {
        public:
            ShamanEarthShockAttackSpeed() : ShamanProofScenario("shaman-earth-shock-attack-speed", 1611, "slow") {}

        protected:
            std::vector<uint32> Spells() const override { return { kEarthShock }; }
            uint32 CasterAura() const override { return kPrecision; }
            int32 NonCritAuraPoints() const override { return -kCritAuraPoints; }
            uint32 CastReadMs() const override { return kCastReadMsOwn; }
            uint32 CastEveryMs() const override { return kLastMs; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kFirstMs), Cast(kEarthShock, false), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = PrintsFor({});
                prints.insert(prints.end(), EarthShockPrints().begin(), EarthShockPrints().end());
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (!atRead)
                {
                    reads["ran"] = 1;
                    if (k == kBeforeStep)
                    {
                        reads["victim"] = camel->Combat().Attack(p, false) && camel->getVictim() == p ? 1 : 0;
                        ReadAndNote(reads, camel, "before the cast");
                    }
                    else if (k == kAfterStep)
                    {
                        ReadAndNote(reads, camel, "after the aura's 8 s");
                    }
                    return;
                }
                reads["read"] = 1;
                if (k == kCastStep)
                {
                    ReadAndNote(reads, camel, "with the aura");
                }
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                bool ok = Kept(st, kBeforeStep, "victim") == 1 && Kept(st, kBeforeStep, "main") > 0 && Kept(st, kBeforeStep, "holds") == 0 &&
                          Kept(st, kCastStep, "holds") == 1 && Kept(st, kCastStep, "amount0") == kSlow && Kept(st, kAfterStep, "holds") == 0;
                char const* const names[] = { "main", "off", "ranged" };
                std::string value = "slow=";
                for (size_t i = 0; i < 3; ++i)
                {
                    int64 const before = Kept(st, kBeforeStep, names[i]);
                    ok = ok && Scaled(Kept(st, kCastStep, names[i]), before, 100.0 - double(kSlow), 100.0) &&
                         Scaled(Kept(st, kAfterStep, names[i]), before, 1.0, 1.0);
                    value += std::string(i ? "," : "") + names[i] + ":" +
                             Trio(before, Kept(st, kCastStep, names[i]), Kept(st, kAfterStep, names[i]));
                }
                value += ",holds=" + std::to_string(Kept(st, kCastStep, "holds")) + "/" + std::to_string(Kept(st, kAfterStep, "holds")) +
                         ",amount=" + std::to_string(Kept(st, kCastStep, "amount0"));
                std::string const detail =
                    "Earth Shock's aura (" + U(kEarthShock) + " effect 0: 342 at -20 for 8 s) makes each of the Camel's three attack times 1.20 "
                    "times as long while it holds, as Unit::ApplyAttackTimePercentMod at -20 gives them, and the end of the aura gives them "
                    "back; the master holds the aura but moves no time";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// What the Camel holds of Earth Shock and of its attack times, kept in `reads` and noted under `when`.
            void ReadAndNote(std::map<std::string, int64>& reads, Creature* camel, char const* when)
            {
                ReadTimes(reads, camel);
                reads["holds"] = Holds(camel, kEarthShock);
                reads["amount0"] = AmountOf(camel, kEarthShock, EFFECT_INDEX_0);
                m_rec.Note(std::string(when) + ": the Camel " + (reads["holds"] ? "holds" : "does not hold") + " " + U(kEarthShock) + " (amount " +
                           std::to_string(reads["amount0"]) + "); its main-hand time " + Whole(reads["main"]) + " ms, off-hand " +
                           Whole(reads["off"]) + ", ranged " + Whole(reads["ranged"]));
            }

            static constexpr uint32 kEarthShock = 8042;
            static constexpr uint32 kPrecision = 13843;            ///< +6% spell hit: the cast cannot miss
            static constexpr int32 kSlow = -20;                    ///< effect 0's amount, -20 percent
            static constexpr uint32 kFirstMs = 1000;
            static constexpr uint32 kCastReadMsOwn = 1500;
            static constexpr uint32 kLastMs = 9500;                ///< from the cast's act to the last read's: 8 s of aura and 1.5 s over
            static constexpr uint32 kEndMs = 1000;
            static constexpr uint32 kBeforeStep = 0;
            static constexpr uint32 kCastStep = 1;
            static constexpr uint32 kAfterStep = 2;
            static constexpr size_t kSteps = 3;
        };
    }

    void RegisterShamanAttackSpeedScenarios(Runner& r)
    {
        r.Register(new ShamanWindfuryTotemHaste());
        r.Register(new ShamanEarthShockAttackSpeed());
    }
}
