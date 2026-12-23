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

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanTotemicWrath.cpp
 * @brief Totemic Wrath's scenario (1692): the aura every fire totem of a shaman with the talent gives his group.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Totemic Wrath (77746) and its aura (77747), Searing Totem (3599) and its bolt (3606), Magma Totem
        /// (8190) with its passive (8188) and pulse (8187), Flametongue Totem (8227) with its aura (52109), Fire Elemental Totem
        /// (2894) with the spells of the elemental it calls (32982, 57984, 12470, 13376) and the glyph that names it (55455), as
        /// prints.py writes them from the client data.
        std::vector<SpellPrint> const& WrathPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
// 77746: 26 fields, fnv fb66c962
{ 77746, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 77747: 26 fields, fnv 5a5a083f
{ 77747, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 317 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 3599: 26 fields, fnv 16f6ada6
{ 3599, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2523 }, { "eff0.EffectMiscValue_1", 63 }, { "eff0.ImplicitTarget_0", 44 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 3606: 26 fields, fnv 12de2463
{ 3606, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectBonusCoefficient", 1043005964 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 8190: 26 fields, fnv 5ee68945
{ 8190, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5929 }, { "eff0.EffectMiscValue_1", 63 }, { "eff0.ImplicitTarget_0", 44 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 8188: 26 fields, fnv adfba97c
{ 8188, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 23 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 8187 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 8187: 26 fields, fnv 9fb092bf
{ 8187, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 38 }, { "eff0.EffectBonusCoefficient", 1032402764 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 8227: 26 fields, fnv 86f027a1
{ 8227, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5950 }, { "eff0.EffectMiscValue_1", 63 }, { "eff0.ImplicitTarget_0", 44 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 52109: 26 fields, fnv 76cd4814
{ 52109, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 317 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.EffectRadiusIndex_0", 23 }, { "eff0.EffectRadiusIndex_1", 23 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 2894: 26 fields, fnv 1dbabb52
{ 2894, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 3888 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 15439 }, { "eff0.EffectMiscValue_1", 63 }, { "eff0.EffectRadiusIndex_1", 8 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 44 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 32982: 72 fields, fnv b5ac8653
{ 32982, { { "eff0.present", 1 }, { "eff0.Effect", 46 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 32186 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 28 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 15438 }, { "eff2.EffectMiscValue_1", 61 }, { "eff2.EffectRadiusIndex_0", 8 }, { "eff2.ImplicitTarget_0", 32 }, { "eff2.EffectIndex", 2 } } },
// 32186: the spell 32982's first effect triggers; the client's data lacks it, so no cast reaches it
{ 32186, { { "absent", 1 } } },
// 57984: 26 fields, fnv b1b17d3d
{ 57984, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 23 }, { "eff0.EffectBonusCoefficient", 1054582243 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 6 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12470: 26 fields, fnv e26378a3
{ 12470, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 48 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 10 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 13376: 26 fields, fnv 0347e55e
{ 13376, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1023611503 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 8 }, { "eff0.EffectRealPointsPerLevel", 1067030938 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 55455: 49 fields, fnv 4323a565
{ 55455, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -300000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 36028797018963968 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 16384 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1692 `shaman-totemic-wrath`: a level 85 dwarf shaman at 3000 spell power (his crit taken to none), a level 85 human
         * mage, the friend, 30 yards from him in his group with 1000 spell power of his own, and a Camel 30 yards the other
         * way, out of every totem's reach. Totemic Wrath (77746, a dummy aura, put on him by call with him as its caster) is held
         * for the first three fire totems and taken off for the fourth. Each totem is his triggered cast of its summon, and what he and
         * the friend hold, and their fire spell power, is read two seconds after it, before the totem is ended. Steps, each a
         * wait whose act is named:
         *  1. the baselines read (what each holds, the two spell powers), the talent put on him, Searing Totem (3599) dropped;
         *  2. Searing Totem read and ended; Flametongue Totem (8227) dropped;
         *  3. Flametongue Totem read and ended; the talent taken off him; Flametongue Totem dropped again;
         *  4. the plain Flametongue Totem read and ended; the talent put on him again; Magma Totem (8190) dropped;
         *  5. Magma Totem read and ended; Fire Elemental Totem (2894) dropped;
         *  6. Fire Elemental Totem read, and the Fire Elementals he has counted; the elemental and the totem ended;
         *  7. what each holds after the last totem read; he and the friend leave the group.
         *
         * `wrath`: `wrath=searing=<77747 held by him>/<by the friend>,flametongue=<77747 held by him>/<52109 held by him: its id
         * or 0>,plain=<52109 held by him: its id or 0>,magma=<77747 held by him>,fire=<77747 held by him>,sp=<the friend's fire
         * spell power under each of the three totems, in thousandths of his baseline: Searing / Flametongue with the talent /
         * the plain Flametongue>`. OK at `searing=1/1,flametongue=1/0,plain=52109,magma=1,fire=1,sp=1100/1100/1060`: with the
         * talent, each fire totem gives him and his group 77747 (+10 percent spell power, 100 yards: the text's "increases the spell
         * power of all party and raid members within 100 yards"), and Flametongue Totem's own 52109 (+6 percent, 40 yards)
         * is not cast beside it (+10 percent, not +16); without the talent the Flametongue Totem casts 52109 (+6 percent) and
         * no 77747. The friend's spell power is judged against his baseline times the aura's percent as the engine
         * reckons it (each aura multiplies the amount, truncated, a point of room), his own against his. The master's totems
         * cast no 77747 at the world before the database PR: BUG at `searing=0/0,flametongue=0/52109,plain=52109,magma=0,fire=0`.
         */
        class ShamanTotemicWrath : public ShamanProofScenario
        {
        public:
            ShamanTotemicWrath() : ShamanProofScenario("shaman-totemic-wrath", 1692, "wrath") {}

        protected:
            float TargetDistance() const override { return kCamelYards; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(k == kEndStep ? kEndMs : kStepMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = PrintsFor({});
                for (SpellPrint const& print : WrathPrints())
                {
                    bool held = false;
                    for (SpellPrint const& have : prints)
                    {
                        held = held || have.spell == print.spell;
                    }
                    if (!held)
                    {
                        prints.push_back(print);
                    }
                }
                return prints;
            }

            void AfterStage(Player& p) override
            {
                ShamanProofScenario::AfterStage(p);
                bool const staged = StageFriend(p, kFriendYards);
                if (Player* friendPlayer = Friend())
                {
                    friendPlayer->ApplySpellPowerBonus(kFriendPower, true);
                }
                m_rec.Note(std::string("the friend, a level ") + U(kFriendLevel) + " mage, " + (staged ? "spawned" : "was not spawned") +
                           " in his group, " + std::to_string(int(kFriendYards)) + " yards away, with " + std::to_string(kFriendPower) + " spell power");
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
                if (k == kBaselineStep || k == kEndStep)
                {
                    ReadHolds(reads, p, friendPlayer);
                    if (k == kEndStep)
                    {
                        LeaveTheGroup(p);
                        return;
                    }
                    Drop(*p, k);
                    return;
                }
                Totem* standing = TotemIn(*p, kFireSlot);
                reads["entry"] = standing ? int64(standing->GetEntry()) : 0;
                ReadHolds(reads, p, friendPlayer);
                m_rec.Note(TotemText(ReadTotem(standing)));
                if (k == kFireStep)
                {
                    reads["elementals"] = int64(Alive(p, kFireElemental).size());
                    m_rec.Note(U(uint32(reads["elementals"])) + " Fire Elementals of his stand");
                    EndGuardians(p, kFireElemental);
                }
                EndTotems(p);
                ReadHolds(reads, p, friendPlayer, "after");
                Drop(*p, k);
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                int64 const wrathData = DataValue(kTotemicWrathAura);
                int64 const tongueData = DataValue(kFlametongueAura);
                int64 const himBase = Kept(st, kBaselineStep, "power");
                int64 const friendBase = Kept(st, kBaselineStep, "friendPower");
                bool const staged = Kept(st, kBaselineStep, "friend") == 1 && himBase > 0 && friendBase > 0 &&
                                    Kept(st, kBaselineStep, "w1") == 0 && Kept(st, kBaselineStep, "f1") == 0 &&
                                    Kept(st, kBaselineStep, "w2") == 0 && Kept(st, kBaselineStep, "f2") == 0 &&
                                    wrathData == kWrathPercent && tongueData == kTongueWant;
                // searing, flametongue with the talent, the plain flametongue, magma, fire: each totem's read step.
                bool const entries = Kept(st, kSearingStep, "entry") == int64(kSearingTotem) &&
                                     Kept(st, kFlametongueStep, "entry") == int64(kFlametongueTotem) &&
                                     Kept(st, kPlainStep, "entry") == int64(kFlametongueTotem) &&
                                     Kept(st, kMagmaStep, "entry") == int64(kMagmaTotem) &&
                                     Kept(st, kFireStep, "entry") == int64(kFireElementalTotem);
                bool const clean = Clean(st, kSearingStep) && Clean(st, kFlametongueStep) && Clean(st, kPlainStep) &&
                                   Clean(st, kMagmaStep) && Clean(st, kFireStep) && Kept(st, kEndStep, "w1") == 0 &&
                                   Kept(st, kEndStep, "w2") == 0 && Kept(st, kEndStep, "f1") == 0 && Kept(st, kEndStep, "f2") == 0;
                int64 const sSearing = Scaled(friendBase, kWrathPercent);
                int64 const sTongue = Scaled(friendBase, kWrathPercent);
                int64 const sPlain = Scaled(friendBase, tongueData);
                bool const searing = Kept(st, kSearingStep, "w1") == 1 && Kept(st, kSearingStep, "w2") == 1 &&
                                     WithinOne(Kept(st, kSearingStep, "friendPower"), sSearing) && WithinOne(Kept(st, kSearingStep, "power"), Scaled(himBase, kWrathPercent));
                bool const tongue = Kept(st, kFlametongueStep, "w1") == 1 && Kept(st, kFlametongueStep, "w2") == 1 &&
                                    Kept(st, kFlametongueStep, "f1") == 0 && Kept(st, kFlametongueStep, "f2") == 0 &&
                                    WithinOne(Kept(st, kFlametongueStep, "friendPower"), sTongue) && WithinOne(Kept(st, kFlametongueStep, "power"), Scaled(himBase, kWrathPercent));
                bool const plain = Kept(st, kPlainStep, "f1") == 1 && Kept(st, kPlainStep, "f2") == 1 && Kept(st, kPlainStep, "w1") == 0 &&
                                   Kept(st, kPlainStep, "w2") == 0 && WithinOne(Kept(st, kPlainStep, "friendPower"), sPlain) &&
                                   WithinOne(Kept(st, kPlainStep, "power"), Scaled(himBase, tongueData));
                bool const magma = Kept(st, kMagmaStep, "w1") == 1 && Kept(st, kMagmaStep, "w2") == 1;
                bool const fire = Kept(st, kFireStep, "w1") == 1 && Kept(st, kFireStep, "w2") == 1 && Kept(st, kFireStep, "elementals") == 1;
                bool const ok = staged && entries && clean && searing && tongue && plain && magma && fire;
                std::string const value =
                    "wrath=searing=" + std::to_string(Kept(st, kSearingStep, "w1")) + "/" + std::to_string(Kept(st, kSearingStep, "w2")) +
                    ",flametongue=" + std::to_string(Kept(st, kFlametongueStep, "w1")) + "/" +
                    std::to_string(Kept(st, kFlametongueStep, "f1") == 1 ? int64(kFlametongueAura) : 0) +
                    ",plain=" + std::to_string(Kept(st, kPlainStep, "f1") == 1 ? int64(kFlametongueAura) : 0) +
                    ",magma=" + std::to_string(Kept(st, kMagmaStep, "w1")) + ",fire=" + std::to_string(Kept(st, kFireStep, "w1")) +
                    ",sp=" + Thousandths(Kept(st, kSearingStep, "friendPower"), friendBase) + "/" +
                    Thousandths(Kept(st, kFlametongueStep, "friendPower"), friendBase) + "/" + Thousandths(Kept(st, kPlainStep, "friendPower"), friendBase);
                std::string const detail =
                    "with Totemic Wrath (" + U(kTotemicWrath) + ") every fire totem (Searing, Magma, Flametongue and Fire Elemental) casts " +
                    U(kTotemicWrathAura) + " as its second spell, +" + std::to_string(wrathData) + " percent spell power for him and his group, and "
                    "Flametongue Totem's own " + U(kFlametongueAura) + " (+" + std::to_string(tongueData) + " percent) is not cast beside it; without it "
                    "Flametongue Totem casts " + U(kFlametongueAura) + " and no " + U(kTotemicWrathAura) + "; the staging held (the friend, the "
                    "baselines, each totem's entry, nothing left standing after a totem's end): " + (staged && entries && clean ? "yes" : "no");
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kTotemicWrath = 77746;
            static constexpr uint32 kTotemicWrathAura = 77747;
            static constexpr uint32 kFlametongueAura = 52109;
            static constexpr uint32 kSearingTotemSpell = 3599;
            static constexpr uint32 kFlametongueTotemSpell = 8227;
            static constexpr uint32 kMagmaTotemSpell = 8190;
            static constexpr uint32 kFireElementalTotemSpell = 2894;
            static constexpr int64 kWrathPercent = 10;             ///< 77747's effect 0, as the client's data holds it
            static constexpr int64 kTongueWant = 6;                ///< 52109's effect 0
            static constexpr int32 kFriendPower = 1000;
            static constexpr float kFriendYards = 30.0f;
            static constexpr float kCamelYards = 30.0f;
            static constexpr uint32 kFireSlot = 0;
            static constexpr uint32 kStepMs = 2000;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kBaselineStep = 0;
            static constexpr uint32 kSearingStep = 1;
            static constexpr uint32 kFlametongueStep = 2;
            static constexpr uint32 kPlainStep = 3;
            static constexpr uint32 kMagmaStep = 4;
            static constexpr uint32 kFireStep = 5;
            static constexpr uint32 kEndStep = 6;
            static constexpr size_t kSteps = 7;

            /// The value of effect 0 of `spell` in the client's data; 0 when the store lacks it.
            static int64 DataValue(uint32 spell)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                return info ? int64(info->CalculateSimpleValue(EFFECT_INDEX_0)) : 0;
            }

            /// `base` raised by `percent` as UnitCombat::SpellBaseDamageBonusDone reckons one aura of type 317: the float product
            /// truncated.
            static int64 Scaled(int64 base, int64 percent)
            {
                return int64(int32(float(base) * (100.0f + float(percent)) / 100.0f));
            }

            /// Whether `a` and `b` are within a point of each other.
            static bool WithinOne(int64 a, int64 b)
            {
                return a >= b - 1 && a <= b + 1;
            }

            /// `value` over `base` in thousandths, truncated; `none` for no base.
            static std::string Thousandths(int64 value, int64 base)
            {
                return base > 0 ? std::to_string(value * 1000 / base) : std::string("none");
            }

            /// What he and the friend hold of the two auras and their fire spell power, kept under `w1` (77747 on him), `w2` (on
            /// the friend), `f1` (52109 on him), `f2`, `power` and `friendPower`; with `suffix` the names carry it after them.
            void ReadHolds(std::map<std::string, int64>& reads, Player* p, Player* friendPlayer, char const* suffix = "")
            {
                std::string const tail = suffix;
                reads["w1" + tail] = Holds(p, kTotemicWrathAura);
                reads["w2" + tail] = Holds(friendPlayer, kTotemicWrathAura);
                reads["f1" + tail] = Holds(p, kFlametongueAura);
                reads["f2" + tail] = Holds(friendPlayer, kFlametongueAura);
                reads["power" + tail] = int64(p->Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_FIRE));
                reads["friendPower" + tail] = friendPlayer ? int64(friendPlayer->Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_FIRE)) : -1;
                m_rec.Note("77747 held by him " + std::to_string(reads["w1" + tail]) + ", by the friend " + std::to_string(reads["w2" + tail]) +
                           "; 52109 held by him " + std::to_string(reads["f1" + tail]) + ", by the friend " + std::to_string(reads["f2" + tail]) +
                           "; fire spell power: his " + std::to_string(reads["power" + tail]) + ", the friend's " + std::to_string(reads["friendPower" + tail]) +
                           (tail.empty() ? "" : " (after the totem's end)"));
            }

            /// Whether nothing of the two auras stood after the totem of step `k` was ended.
            static bool Clean(St const& st, uint32 k)
            {
                return Kept(st, k, "w1after") == 0 && Kept(st, k, "w2after") == 0 && Kept(st, k, "f1after") == 0 && Kept(st, k, "f2after") == 0;
            }

            /// The act that follows the read of step `k`: the talent put on or taken off him and the next totem dropped.
            void Drop(Player& p, uint32 k)
            {
                if (k == kBaselineStep)
                {
                    PutAura(&p, kTotemicWrath, &p);
                    m_rec.Note(U(kTotemicWrath) + " put on him with him as its caster: " + HolderOf(&p, kTotemicWrath));
                    DropTotem(p, kSearingTotemSpell);
                }
                else if (k == kSearingStep)
                {
                    DropTotem(p, kFlametongueTotemSpell);
                }
                else if (k == kFlametongueStep)
                {
                    p.Auras().RemoveAurasDueToSpell(kTotemicWrath);
                    m_rec.Note(U(kTotemicWrath) + " taken off him: " + HolderOf(&p, kTotemicWrath));
                    DropTotem(p, kFlametongueTotemSpell);
                }
                else if (k == kPlainStep)
                {
                    PutAura(&p, kTotemicWrath, &p);
                    DropTotem(p, kMagmaTotemSpell);
                }
                else if (k == kMagmaStep)
                {
                    DropTotem(p, kFireElementalTotemSpell);
                }
            }
        };
    }

    void RegisterShamanTotemicWrathScenarios(Runner& r)
    {
        r.Register(new ShamanTotemicWrath());
    }
}
