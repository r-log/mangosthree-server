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

#include "Harness/scenarios/paladin/holy/HolyScenarioHelpers.h"
#include "entities/player/PlayerRegistry.h"

#include <cmath>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPaladinBeaconOfLight.cpp
 * @brief The scenarios of Beacon of Light (2096 to 2098): the share of a heal its holder gets back, the number the
 * share is made from, and the rows that already work.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        constexpr uint32 kBeaconArea = 53651;       ///< Beacon of Light's area aura, on the group
        constexpr uint32 kBeaconCopy = 53652;       ///< the heal the holder gets
        constexpr uint32 kFlashOfLight = 19750;
        constexpr uint32 kHolyLight = 635;
        constexpr uint32 kDivineLight = 82326;
        constexpr uint32 kWordOfGlory = 85673;
        constexpr uint32 kLayOnHands = 633;
        constexpr uint32 kHolyRadiance = 82327;

        /// The fingerprints of the spells the three scenarios cast or read, beside HolyPrints' own: Beacon of Light
        /// and its two spells (53563 triggers 53651), the heals, the two healing-taken holders and the heal absorb,
        /// and Holy Radiance's pulse (86452, triggered by 82327's periodic effect).
        inline std::vector<SpellPrint> BeaconPrints()
        {
            return
            {
// 53563: 26 fields, fnv a9e83fec
{ 53563, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 23 }, { "eff0.EffectAuraPeriod", 1500 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 53651 }, { "eff0.ImplicitTarget_0", 57 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53651: 26 fields, fnv a3f72b96
{ 53651, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 48 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53652: 26 fields, fnv 5018fb79
{ 53652, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 635: 26 fields, fnv 5cada969
{ 635, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 49 }, { "eff0.EffectBonusCoefficient", 1054682907 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 11 }, { "eff0.EffectRealPointsPerLevel", 1061997773 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 633: 26 fields, fnv 97926bf8
{ 633, { { "eff0.present", 1 }, { "eff0.Effect", 67 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 19750: 26 fields, fnv aa15475e
{ 19750, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 80 }, { "eff0.EffectBonusCoefficient", 1063054737 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 13 }, { "eff0.EffectRealPointsPerLevel", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 82326: 26 fields, fnv 6570111f
{ 82326, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 49 }, { "eff0.EffectBonusCoefficient", 1066636673 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 11 }, { "eff0.EffectRealPointsPerLevel", 1061997773 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 82327: 72 fields, fnv bdf01644
{ 82327, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 226 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 10 }, { "eff1.EffectBasePoints", 48 }, { "eff1.EffectBonusCoefficient", 1048877990 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 12 }, { "eff1.EffectRadiusIndex_1", 13 }, { "eff1.EffectRealPointsPerLevel", 1061997773 }, { "eff1.ImplicitTarget_0", 63 }, { "eff1.ImplicitTarget_1", 31 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 30 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 9 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 85673: 49 fields, fnv f03171dd
{ 85673, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 49 }, { "eff0.EffectBonusCoefficient", 1045824537 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 11 }, { "eff0.EffectRealPointsPerLevel", 1061997773 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 8 }, { "eff1.EffectAuraPeriod", 2000 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1024363122 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 47179: 26 fields, fnv 24ea8990
{ 47179, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 118 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 25646: 26 fields, fnv a032742c
{ 25646, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 118 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 73975: 72 fields, fnv 5378e48b
{ 73975, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 301 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 216 }, { "eff2.EffectBasePoints", -30 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 86452: 26 fields, fnv ac1a9d42
{ 86452, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectBonusCoefficient", 1027906470 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.ImplicitTarget_0", 63 }, { "eff0.ImplicitTarget_1", 31 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
        }

        /// The percent `part` is of `whole`, to the nearest whole one; an exact half and the hundredth above it count
        /// down (37.5 reads 37, 37.55 reads 38): a copy that is whole points of a heal that is whole points leaves a
        /// half-percent to rounding, and the line must not depend on which way it fell. 0 when `whole` is 0.
        inline int64 SharePercent(int64 part, int64 whole)
        {
            return (ShareHundredths(part, whole) + 45) / 100;
        }

        /**
         * What the three Beacon scenarios share: a level 85 human paladin with the Holy talents of HolyDeepPath
         * (Beacon of Light among them), the mastery and the heals of the kit; his crit taken to none; a mage friend
         * of his group 8 yards ahead of him and a mage, the holder of his Beacon, 20 yards behind him (out of Holy
         * Radiance's reach), each at half health. Step 0 puts the Beacon on the holder; the area aura 53651 is on the
         * group after its first pulse (1.5 s), well before the end of the step, and every step is five seconds, long
         * enough for the longest cast.
         */
        class BeaconBase : public PaladinHolyScenario
        {
        public:
            BeaconBase(char const* name, int order, char const* category)
                : PaladinHolyScenario(name, order, category) {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return PaladinTalents(HolyDeepPath()); }
            std::vector<uint32> KitSpells() const override
            {
                std::vector<uint32> kit = HolyMasteryKit();
                for (uint32 spell : { kFlashOfLight, kHolyLight, kDivineLight, kWordOfGlory, kLayOnHands,
                                      kHolyRadiance })
                {
                    kit.push_back(spell);
                }
                return kit;
            }
            std::vector<SpellPrint> Prints() const override { return HolyPrints(BeaconPrints()); }

            void AfterStage(Player& p) override
            {
                m_rec.Note(std::string("his spell crit taken to none: ") + (NoCrit(p) ? "held" : "not held"));
                m_friend = ObjectGuid();
                m_holder = ObjectGuid();
                if (Player* mate = InjuredFriend(CLASS_MAGE, kFriendYards, 0.0f, kHalf))
                {
                    m_friend = mate->GetObjectGuid();
                }
                if (Player* holder = InjuredFriend(CLASS_MAGE, kHolderYards, 180.0f, kHalf))
                {
                    m_holder = holder->GetObjectGuid();
                }
                AfterBeaconStage(p);
                m_rec.Note(std::string("the friend ") + (m_friend ? "spawned" : "not spawned") + ", the holder " +
                           (m_holder ? "spawned" : "not spawned"));
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < StepCount(); ++k)
                {
                    steps.push_back(WaitRead(kStepMs, kReadMs));
                }
                return steps;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= StepCount())
                {
                    return;
                }
                Mark(st, k, atRead);
                Player* mate = m_friend ? sPlayerRegistry.Find(m_friend) : NULL;
                Player* holder = m_holder ? sPlayerRegistry.Find(m_holder) : NULL;
                if (atRead)
                {
                    if (p && mate && holder)
                    {
                        ReadAtEnd(st, k, *p, *mate, *holder);
                    }
                    if (k == StepCount() - 1 && p)
                    {
                        GroupBreak(*p);
                    }
                    return;
                }
                if (!p || !mate || !holder)
                {
                    return;
                }
                DropForced();
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (k == 0)
                {
                    reads["beacon"] = BeaconOn(*p, *holder) ? 1 : 0;
                    m_rec.Note("step 0: his Beacon of Light on the holder: " + std::string(Word(reads["beacon"] == 1)));
                    return;
                }
                HealthTo(*mate, kHalf);
                HealthTo(*holder, kHalf);
                HealthTo(*p, kHalf);
                Act(st, k, *p, *mate, *holder);
            }

            /// The number of steps, step 0 (the Beacon) included.
            virtual uint32 StepCount() const = 0;
            /// What a scenario stages beyond the three units.
            virtual void AfterBeaconStage(Player& /*p*/) {}
            /// What step `k` (not 0) does at its start, the friend and the holder at half health.
            virtual void Act(St& st, uint32 k, Player& p, Player& mate, Player& holder) = 0;
            /// What a scenario reads at the end of step `k`.
            virtual void ReadAtEnd(St& /*st*/, uint32 /*k*/, Player& /*p*/, Player& /*mate*/, Player& /*holder*/) {}

            /// `spell` cast at `target` as the cast handler makes the cast, ready again and with his mana full; the
            /// spell cast is kept as "cast".
            void CastAt(St& st, uint32 k, Player& p, uint32 spell, Unit* target)
            {
                ReadyAgain(p, spell);
                SetMana(p, p.GetMaxPower(POWER_MANA));
                st.seen[k].reads["cast"] = int64(CastAsHandler(&p, spell, target, uint8(k + 1)));
            }

            /// The whole of what the paladin healed `target` with `spell` in step `k`, overheal and heal absorb
            /// included.
            int64 HealedWhole(St const& st, uint32 k, ObjectGuid target, uint32 spell) const
            {
                return HealsBy(k, st.player, target, spell).whole;
            }
            /// The whole of the copies the holder got in step `k`.
            int64 CopiedWhole(St const& st, uint32 k) const
            {
                return HealsBy(k, st.player, m_holder, kBeaconCopy).whole;
            }
            /// Whether the staging and the Beacon held for every step: the two units, the Beacon on the holder.
            bool Staged(St const& st) const
            {
                return m_friend && m_holder && Kept(st, 0, "beacon") == 1;
            }

            static constexpr float kHalf = 50.0f;
            static constexpr float kFriendYards = 8.0f;
            static constexpr float kHolderYards = 20.0f;
            static constexpr uint32 kStepMs = 5000;
            static constexpr uint32 kReadMs = 4500;     ///< after the longest cast; the last read ends the group

            ObjectGuid m_friend;
            ObjectGuid m_holder;
        };

        /**
         * S2096 `paladin-beacon-share`: one step for each heal on the friend, a Word of Glory with three Holy Power
         * (SetHolyPower), a Holy Shock, a Flash of Light, a Divine Light, a Holy Light, a Lay on Hands and a Holy
         * Radiance, after the step that puts the Beacon on the holder. No modifier stands on either unit. The line
         * names the copy the holder got, whole, as a share of the whole of what the paladin healed with the spell on
         * the friend and on himself (Holy Radiance heals him too, and a heal on him is copied like one on the friend);
         * Holy Shock's heal is the spell 25914, and Holy Radiance's pulses (86452) are aura triggers that start no
         * proc, so its share is of its direct heal alone.
         *
         * `beaconShare`: `copies=<heal><percent>,...`, the heals wog, shock, flash, divine, holy, loh and radiance,
         * each followed by the copy as a percent of the heal. The BUG base copies half of every heal; retail copies
         * all of a Holy Light and half of the other named heals (Word of Glory, Holy Shock, Flash of Light, Divine
         * Light, Light of Dawn) and none of Lay on Hands and Holy Radiance (the client's text of 53563).
         * Light of Dawn is not cast here: its copies are read by paladin-light-of-dawn-carry.
         */
        class PaladinBeaconShare : public BeaconBase
        {
        public:
            PaladinBeaconShare() : BeaconBase("paladin-beacon-share", 2096, "beaconShare") {}

        protected:
            uint32 StepCount() const override { return 1 + kHeals; }

            void Act(St& st, uint32 k, Player& p, Player& mate, Player& /*holder*/) override
            {
                Heal const& heal = kList[k - 1];
                if (heal.cast == kWordOfGlory)
                {
                    SetHolyPower(p, 3);
                }
                CastAt(st, k, p, heal.cast, &mate);
                m_rec.Note(std::string("step ") + U(k) + ": " + heal.name + " at the friend: cast " +
                           std::to_string(st.seen[k].reads["cast"]));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, StepCount()))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(StepCount()) + ")";
                }
                if (!Staged(st))
                {
                    return "INVALID(the friend or the holder was not staged, or the Beacon is not on the holder)";
                }
                std::string line = "copies=";
                bool ok = true;
                for (uint32 i = 0; i < kHeals; ++i)
                {
                    uint32 const k = i + 1;
                    Heal const& heal = kList[i];
                    if (Kept(st, k, "cast") != int64(heal.cast))
                    {
                        return "INVALID(step " + U(k) + ": the " + heal.name + " was refused by the spellbook)";
                    }
                    int64 const healed = HealedWhole(st, k, m_friend, heal.healed) +
                                         HealedWhole(st, k, st.player, heal.healed);
                    if (healed <= 0)
                    {
                        return "INVALID(step " + U(k) + ": the " + heal.name + " healed nobody)";
                    }
                    int64 const share = SharePercent(CopiedWhole(st, k), healed);
                    line += (i ? "," : "") + std::string(heal.name) + std::to_string(share);
                    ok = ok && share == heal.share;
                }
                return line + (ok ? "(OK: " : "(BUG: ") +
                       "the holder gets all of a Holy Light's heal and half of a Word of Glory's, Holy Shock's, Flash of "
                       "Light's and Divine Light's, and nothing of a Lay on Hands or a Holy Radiance)";
            }

        private:
            struct Heal
            {
                char const* name;
                uint32 cast;        ///< the spell cast
                uint32 healed;      ///< the spell its heal is logged under
                int64 share;        ///< the percent of the heal the holder gets back
            };
            static constexpr uint32 kHeals = 7;
            static constexpr Heal kList[kHeals] =
            {
                { "wog", kWordOfGlory, kWordOfGlory, 50 },
                { "shock", kHolyShockSpell, kHolyShockHealSpell, 50 },
                { "flash", kFlashOfLight, kFlashOfLight, 50 },
                { "divine", kDivineLight, kDivineLight, 50 },
                { "holy", kHolyLight, kHolyLight, 100 },
                { "loh", kLayOnHands, kLayOnHands, 0 },
                { "radiance", kHolyRadiance, kHolyRadiance, 0 },
            };
        };

        /**
         * S2097 `paladin-beacon-before-taken`: five Flashes of Light on the friend, after the step that puts the Beacon
         * on the holder: with nothing on him; with 10 percent more healing taken (HealingTaken); with 25 percent less;
         * with 25 percent less and his next heal a crit (NextHealCrits); and with a heal absorb of 1000 on him
         * (HealAbsorbOn). The holder has no modifier. Each share is the copy over the heal as the paladin gave it, that
         * is the heal the friend took divided by his taken factor (the factor in percent, 100 and 110 and 75 and 75
         * and 100), the crit and the absorbed part included: a retail copy is half of that number whatever the friend
         * took (the sniffed ratios .4818 = .53 / 1.1 and .7066 = .53 / .75), so every step reads 50.
         *
         * `beaconBase`: `share=<a>/<b>/<c>/<d>/<e>`. The BUG base copies half of the heal the friend took, so the
         * shares of the two steps with a factor are the half of the factor.
         */
        class PaladinBeaconBeforeTaken : public BeaconBase
        {
        public:
            PaladinBeaconBeforeTaken() : BeaconBase("paladin-beacon-before-taken", 2097, "beaconBase") {}

        protected:
            uint32 StepCount() const override { return 1 + kCases; }

            void Act(St& st, uint32 k, Player& p, Player& mate, Player& /*holder*/) override
            {
                Case const& one = kList[k - 1];
                bool const taken = HealingTaken(mate, one.taken);
                bool const absorb = one.absorb ? HealAbsorbOn(mate, kAbsorbPoints) : true;
                Reads(st, k)["set"] = taken && absorb ? 1 : 0;
                if (one.crit)
                {
                    NextHealCrits(p);
                }
                else
                {
                    NextHealPlain(p);
                }
                CastAt(st, k, p, kFlashOfLight, &mate);
                m_rec.Note(std::string("step ") + U(k) + ": Flash of Light at the friend, " + one.words +
                           ": cast " + std::to_string(Reads(st, k)["cast"]));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, StepCount()))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(StepCount()) + ")";
                }
                if (!Staged(st))
                {
                    return "INVALID(the friend or the holder was not staged, or the Beacon is not on the holder)";
                }
                std::vector<int64> shares;
                bool ok = true;
                for (uint32 i = 0; i < kCases; ++i)
                {
                    uint32 const k = i + 1;
                    Case const& one = kList[i];
                    if (Kept(st, k, "cast") != int64(kFlashOfLight) || Kept(st, k, "set") != 1)
                    {
                        return "INVALID(step " + U(k) + ": the cast was refused, or the friend's modifier was not set)";
                    }
                    int64 const healed = HealedWhole(st, k, m_friend, kFlashOfLight);
                    if (healed <= 0)
                    {
                        return "INVALID(step " + U(k) + ": the Flash of Light healed nobody)";
                    }
                    if (one.crit && !HealsBy(k, st.player, m_friend, kFlashOfLight).crit)
                    {
                        return "INVALID(step " + U(k) + ": the heal that was to crit did not)";
                    }
                    // the copy over the heal before the friend's taken factor: copy / (healed * 100 / percent)
                    int64 const share = SharePercent(CopiedWhole(st, k) * one.percent, healed * 100);
                    shares.push_back(share);
                    ok = ok && share == 50;
                }
                return "share=" + Slashed(shares) + (ok ? "(OK: " : "(BUG: ") +
                       "the holder's copy is half of the heal as the paladin gave it, whatever the friend takes more or "
                       "less, a crit or a heal absorb on him)";
            }

        private:
            struct Case
            {
                char const* words;
                int32 taken;        ///< the friend's healing taken in percent, 0 for none
                int32 percent;      ///< the factor of that in percent
                bool crit;
                bool absorb;
            };
            static constexpr uint32 kCases = 5;
            static constexpr int32 kAbsorbPoints = 1000;
            static constexpr Case kList[kCases] =
            {
                { "nothing on him", 0, 100, false, false },
                { "10 percent more healing taken", 10, 110, false, false },
                { "25 percent less healing taken", -25, 75, false, false },
                { "25 percent less healing taken and a crit", -25, 75, true, false },
                { "a heal absorb of 1000", 0, 100, false, true },
            };

            static std::map<std::string, int64>& Reads(St& st, uint32 k) { return st.seen[k].reads; }
        };

        /**
         * S2098 `paladin-beacon-holder`: what a Beacon of Light does already and must go on doing. Step 0 puts the
         * Beacon on the holder; the line is read from what follows:
         *  - `stand`: at the end of step 0 the holder holds both 53563 and the area aura 53651 (the stacking rule of
         *    icon 3032, then Spells::PaladinSpellsStack);
         *  - `onHolder`: step 1, a Flash of Light on the holder: the copies of it the holder got (none);
         *  - `overheal`: step 2, a Flash of Light on the friend at full health: the copy over the heal, overheal
         *    included, in percent (50);
         *  - `holderTaken`: step 3, a Flash of Light on the friend with 6 percent more healing taken on the holder:
         *    the copy over half of the heal in percent (106: the copy takes the holder's modifier once);
         *  - `secondBeacon`: step 4, a second Holy paladin's Beacon on the same holder: `replaces` when the holder
         *    holds it from the second and no longer from the first, `both` when from both, `none` when from neither.
         *
         * `beaconHolder`: `onHolder=<copies>,overheal=<percent>,stand=<yes|no>,holderTaken=<percent>,
         * secondBeacon=<replaces|both|none>`. OK at `onHolder=0,overheal=50,stand=yes,holderTaken=106,
         * secondBeacon=replaces`, the same on the base and on the head.
         */
        class PaladinBeaconHolder : public BeaconBase
        {
        public:
            PaladinBeaconHolder() : BeaconBase("paladin-beacon-holder", 2098, "beaconHolder") {}

        protected:
            uint32 StepCount() const override { return 5; }

            void AfterBeaconStage(Player& /*p*/) override
            {
                m_second = ObjectGuid();
                if (Player* second = SecondHolyPaladin({ kBeaconSpell }, kSecondYards, 90.0f))
                {
                    m_second = second->GetObjectGuid();
                }
                m_rec.Note(std::string("the second paladin ") + (m_second ? "spawned" : "not spawned"));
            }

            void Act(St& st, uint32 k, Player& p, Player& mate, Player& holder) override
            {
                if (k == 1)
                {
                    CastAt(st, k, p, kFlashOfLight, &holder);
                }
                else if (k == 2)
                {
                    HealthTo(mate, 100.0f);
                    CastAt(st, k, p, kFlashOfLight, &mate);
                }
                else if (k == 3)
                {
                    st.seen[k].reads["taken"] = HealingTaken(holder, 6) ? 1 : 0;
                    CastAt(st, k, p, kFlashOfLight, &mate);
                }
                else
                {
                    HealingTaken(holder, 0);
                    Player* second = m_second ? sPlayerRegistry.Find(m_second) : NULL;
                    st.seen[k].reads["second"] = second && BeaconOn(*second, holder) ? 1 : 0;
                }
                m_rec.Note(std::string("step ") + U(k) + ": cast " + std::to_string(st.seen[k].reads["cast"]));
            }

            void ReadAtEnd(St& st, uint32 k, Player& p, Player& /*mate*/, Player& holder) override
            {
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (k == 0)
                {
                    reads["stand"] = holder.Auras().HasAura(kBeaconSpell) && holder.Auras().HasAura(kBeaconArea) ? 1 : 0;
                }
                else if (k == 4)
                {
                    reads["first"] = holder.Auras().GetSpellAuraHolder(kBeaconSpell, p.GetObjectGuid()) ? 1 : 0;
                    reads["secondHeld"] = m_second && holder.Auras().GetSpellAuraHolder(kBeaconSpell, m_second) ? 1 : 0;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, StepCount()))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(StepCount()) + ")";
                }
                if (!Staged(st) || !m_second || Kept(st, 4, "second") != 1)
                {
                    return "INVALID(the friend, the holder or the second paladin was not staged, or a Beacon is not "
                           "on the holder)";
                }
                for (uint32 k = 1; k <= 3; ++k)
                {
                    if (Kept(st, k, "cast") != int64(kFlashOfLight))
                    {
                        return "INVALID(step " + U(k) + ": the Flash of Light was refused by the spellbook)";
                    }
                }
                if (Kept(st, 3, "taken") != 1 ||
                    HealedWhole(st, 1, m_holder, kFlashOfLight) <= 0 ||
                    HealedWhole(st, 2, m_friend, kFlashOfLight) <= 0 || HealedWhole(st, 3, m_friend, kFlashOfLight) <= 0)
                {
                    return "INVALID(a Flash of Light healed nobody, or the holder's healing taken was not set)";
                }
                int64 const onHolder = int64(HealsBy(1, st.player, m_holder, kBeaconCopy).count);
                int64 const overheal = SharePercent(CopiedWhole(st, 2), HealedWhole(st, 2, m_friend, kFlashOfLight));
                bool const stand = Kept(st, 0, "stand") == 1;
                int64 const holderTaken = SharePercent(CopiedWhole(st, 3) * 2, HealedWhole(st, 3, m_friend, kFlashOfLight));
                bool const first = Kept(st, 4, "first") == 1;
                bool const second = Kept(st, 4, "secondHeld") == 1;
                char const* const replaces = first && second ? "both" : (second ? "replaces" : (first ? "first" : "none"));
                std::string const value = "onHolder=" + std::to_string(onHolder) + ",overheal=" +
                                          std::to_string(overheal) + ",stand=" + Word(stand) + ",holderTaken=" +
                                          std::to_string(holderTaken) + ",secondBeacon=" + replaces;
                bool const ok = onHolder == 0 && overheal == 50 && stand && holderTaken == 106 &&
                                std::string(replaces) == "replaces";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "a heal on the holder copies nothing, a heal that is all overheal copies half of itself, the "
                       "Beacon and its area aura stand together, the copy takes the holder's modifier once and a "
                       "later paladin's Beacon replaces the earlier)";
            }

        private:
            static constexpr float kSecondYards = 10.0f;
            ObjectGuid m_second;
        };
    }

    void RegisterPaladinBeaconOfLightScenarios(Runner& r)
    {
        r.Register(new PaladinBeaconShare());
        r.Register(new PaladinBeaconBeforeTaken());
        r.Register(new PaladinBeaconHolder());
    }
}
