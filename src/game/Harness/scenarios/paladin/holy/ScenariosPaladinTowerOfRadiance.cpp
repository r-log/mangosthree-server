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

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPaladinTowerOfRadiance.cpp
 * @brief The scenarios of Tower of Radiance and of the heal prediction on the Beacon's holder (2109 and 2110).
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        constexpr uint32 kTowerRank2 = 85511;       ///< Tower of Radiance, rank 2 (66 percent)
        constexpr uint32 kTowerRank3 = 85512;       ///< Tower of Radiance, rank 3 (100 percent)
        constexpr uint32 kFlashOfLight = 19750;
        constexpr uint32 kHolyLight = 635;
        constexpr uint32 kDivineLight = 82326;
        constexpr uint32 kHolyRadiance = 82327;
        constexpr uint32 kRenew = 139;              ///< Renew, a heal over time with no direct heal

        /// The fingerprints of the spells the two scenarios cast or read, beside HolyPrints' own: Tower of Radiance's
        /// three ranks and the energize they name (88852), the four heals, Holy Radiance's pulse (86452, triggered
        /// by 82327's periodic effect) and Renew (139), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& TowerPrints()
        {
            static std::vector<SpellPrint> const prints = HolyPrints(
            {
// 84800: 49 fields, fnv 49d6daa1
{ 84800, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 33 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 281478200033280 }, { "eff0.EffectSpellClassMask.Flags2", 1024 }, { "eff0.EffectTriggerSpell", 88852 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 23 }, { "eff1.EffectSpellClassMask.Flags2", 512 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 85511: 49 fields, fnv 7797ac8b
{ 85511, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 66 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 281478200033280 }, { "eff0.EffectSpellClassMask.Flags2", 1024 }, { "eff0.EffectTriggerSpell", 88852 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 23 }, { "eff1.EffectSpellClassMask.Flags2", 512 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 85512: 49 fields, fnv 6a7a62ac
{ 85512, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 281478200033280 }, { "eff0.EffectSpellClassMask.Flags2", 1024 }, { "eff0.EffectTriggerSpell", 88852 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 23 }, { "eff1.EffectSpellClassMask.Flags2", 512 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 88852: 26 fields, fnv aaddb678
{ 88852, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 9 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 19750: 26 fields, fnv aa15475e
{ 19750, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 80 }, { "eff0.EffectBonusCoefficient", 1063054737 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 13 }, { "eff0.EffectRealPointsPerLevel", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 82326: 26 fields, fnv 6570111f
{ 82326, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 49 }, { "eff0.EffectBonusCoefficient", 1066636673 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 11 }, { "eff0.EffectRealPointsPerLevel", 1061997773 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 635: 26 fields, fnv 5cada969
{ 635, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 49 }, { "eff0.EffectBonusCoefficient", 1054682907 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 11 }, { "eff0.EffectRealPointsPerLevel", 1061997773 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 82327: 72 fields, fnv bdf01644
{ 82327, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 226 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 10 }, { "eff1.EffectBasePoints", 48 }, { "eff1.EffectBonusCoefficient", 1048877990 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 12 }, { "eff1.EffectRadiusIndex_1", 13 }, { "eff1.EffectRealPointsPerLevel", 1061997773 }, { "eff1.ImplicitTarget_0", 63 }, { "eff1.ImplicitTarget_1", 31 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 30 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 9 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 86452: 26 fields, fnv ac1a9d42
{ 86452, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectBonusCoefficient", 1027906470 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.ImplicitTarget_0", 63 }, { "eff0.ImplicitTarget_1", 31 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 139: 26 fields, fnv 96b2b033
{ 139, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 8 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1040590045 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * What the two scenarios share: a level 85 human paladin with the Holy talents of HolyDeepPath (Beacon of
         * Light among them) and Tower of Radiance's third rank, the mastery and the heals of the kit; a mage friend of
         * his group 8 yards ahead of him and a mage, the holder of his Beacon, 20 yards behind him (out of Holy
         * Radiance's reach). Step 0 puts the Beacon on the holder; every step after it acts at its start and is read
         * at the end of its cast, after the heal landed (WaitRead: a wait is read 300 ms after it acts, before a cast
         * with a cast time ends).
         */
        class TowerBase : public PaladinHolyScenario
        {
        public:
            TowerBase(char const* name, int order, char const* category)
                : PaladinHolyScenario(name, order, category) {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return PaladinTalents(Appended(HolyDeepPath(), { kTowerRank3 }));
            }

            std::vector<uint32> KitSpells() const override
            {
                return Appended(HolyMasteryKit(), { kFlashOfLight, kHolyLight, kDivineLight, kHolyRadiance });
            }

            std::vector<SpellPrint> Prints() const override { return TowerPrints(); }

            void AfterStage(Player& p) override
            {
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
                m_rec.Note(std::string("he holds Tower of Radiance rank 3: ") +
                           (p.HasSpell(kTowerRank3) ? "yes" : "no") + "; the friend " +
                           (m_friend ? "spawned" : "not spawned") + ", the holder " +
                           (m_holder ? "spawned" : "not spawned"));
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < StepCount(); ++k)
                {
                    steps.push_back(WaitRead(StepMs(k), StepMs(k) - kReadBeforeEndMs));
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
                if (!p || !mate || !holder)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    DropForcedProcs();
                    ReadAtEnd(st, k, *p, *mate, *holder);
                    reads["power"] = int64(HolyPower(*p));
                    if (k + 1 == StepCount())
                    {
                        GroupBreak(*p);
                    }
                    return;
                }
                DropForced();
                DropForcedProcs();
                if (k == 0)
                {
                    reads["beacon"] = BeaconOn(*p, *holder) ? 1 : 0;
                    m_rec.Note("step 0: his Beacon of Light on the holder: " + std::string(Word(reads["beacon"] == 1)));
                    return;
                }
                SetMana(*p, p->GetMaxPower(POWER_MANA));
                SetHolyPower(*p, 0);
                HealthTo(*mate, kHalf);
                HealthTo(*holder, kHalf);
                Act(st, k, *p, *mate, *holder);
            }

            /// The number of steps, step 0 (the Beacon) included.
            virtual uint32 StepCount() const = 0;
            /// What step `k` (not 0) does at its start, the friend and the holder at half health, his Holy Power 0.
            virtual void Act(St& st, uint32 k, Player& p, Player& mate, Player& holder) = 0;
            /// What a scenario reads at the end of step `k` besides the Holy Power (kept as "power").
            virtual void ReadAtEnd(St& /*st*/, uint32 /*k*/, Player& /*p*/, Player& /*mate*/, Player& /*holder*/) {}
            virtual uint32 StepMs(uint32 /*k*/) const { return kStepMs; }

            /// `spell` cast by `caster` at `target` as the cast handler makes the cast, ready again; the spell cast is
            /// kept as "cast" (0 when the spellbook refused it).
            void CastBy(St& st, uint32 k, Player& caster, uint32 spell, Unit* target)
            {
                ReadyAgain(caster, spell);
                st.seen[k].reads["cast"] = int64(CastAsHandler(&caster, spell, target, uint8(k + 1)));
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
            static constexpr uint32 kReadBeforeEndMs = 500;    ///< the read, after the longest cast of a step

            ObjectGuid m_friend;
            ObjectGuid m_holder;
        };

        /**
         * S2109 `paladin-tower-of-radiance`: the Holy Power he gains from heals and its rank 3 (100 percent), then rank
         * 2 (66 percent), his Beacon of Light on the holder and his Holy Power taken to 0 before each act. Step 0 puts
         * the Beacon on the holder and:
         *  - 1: Flash of Light on the holder; 2: Divine Light on the holder; 3: Flash of Light on the friend (no
         *    Beacon there); 4: Holy Light on the holder (not named by the talent); 5: Flash of Light on the holder at
         *    full health, all of it overheal;
         *  - 6: Holy Radiance at the friend: the talent's flat point on its energize (82327's own energize holds 0
         *    base points in the client data, so the point is the talent's alone);
         *  - 7 and 8: the third rank taken off and the second given by a triggered cast, then Flash of Light on the
         *    holder with the roll of 85511 forced to land (7) and forced not to land (8). The check refuses the cast
         *    end of a heal before it rolls and the row's chance of 100 asks no forced answer, so one answer is taken
         *    by each cast; an answer no roll takes is dropped at the read of its step.
         * Each step's heal is proved to have landed: one heal of the cast spell on its target in the step's packets
         * (step 5 all of it overheal, step 6 at least one on the friend), else INVALID.
         *
         * `tower`: `power=<1>/<2>/<3>/<4>/<5>,radiance=<n>,rank2=<7>/<8>`, the Holy Power he holds at the end of the
         * step after each act. OK at `power=1/1/0/0/1,radiance=1,rank2=1/0`. BUG on the base of the wave (world 049
         * holds the row, the script is missing: the row alone gives the point on any unit and at every roll):
         * `power=1/1/1/0/1,radiance=1,rank2=1/1`. BUG on a world without the row (the talent's aura is never entered
         * by a heal): `power=0/0/0/0/0,radiance=1,rank2=0/0`. INVALID when a cast is refused by the spellbook, a unit
         * did not spawn, the Beacon is not on the holder or a heal did not land.
         */
        class PaladinTowerOfRadiance : public TowerBase
        {
        public:
            PaladinTowerOfRadiance() : TowerBase("paladin-tower-of-radiance", 2109, "tower") {}

        protected:
            uint32 StepCount() const override { return 9; }

            uint32 StepMs(uint32 k) const override { return k == kRadianceStep ? kRadianceMs : kStepMs; }

            void Act(St& st, uint32 k, Player& p, Player& mate, Player& holder) override
            {
                switch (k)
                {
                    case 1:     CastBy(st, k, p, kFlashOfLight, &holder); break;
                    case 2:     CastBy(st, k, p, kDivineLight, &holder); break;
                    case 3:     CastBy(st, k, p, kFlashOfLight, &mate); break;
                    case 4:     CastBy(st, k, p, kHolyLight, &holder); break;
                    case 5:
                        holder.SetHealth(holder.GetMaxHealth());
                        CastBy(st, k, p, kFlashOfLight, &holder);
                        break;
                    case kRadianceStep:
                        CastBy(st, k, p, kHolyRadiance, &mate);
                        break;
                    case 7:
                        GiveRankTwo(st, k, p);
                        FlashWithRoll(st, k, p, holder, true);
                        break;
                    case 8:
                        FlashWithRoll(st, k, p, holder, false);
                        break;
                    default:
                        break;
                }
                m_rec.Note("step " + U(k) + ": cast " + std::to_string(st.seen[k].reads["cast"]));
            }

            void ReadAtEnd(St& st, uint32 k, Player& p, Player& mate, Player& holder) override
            {
                if (k == 0)
                {
                    return;
                }
                uint32 const spell = kHeals[k].spell;
                Player const& target = kHeals[k].onFriend ? mate : holder;
                HealSum const sum = HealsBy(k, p.GetObjectGuid(), target.GetObjectGuid(), spell);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["heals"] = int64(sum.count);
                reads["allOver"] = sum.whole > 0 && sum.overheal == sum.whole ? 1 : 0;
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
                for (uint32 k = 1; k < StepCount(); ++k)
                {
                    if (Kept(st, k, "cast") != int64(kHeals[k].spell))
                    {
                        return "INVALID(step " + U(k) + ": the cast was refused by the spellbook)";
                    }
                    int64 const heals = Kept(st, k, "heals");
                    bool const landed = k == kRadianceStep ? heals >= 1 : heals == 1;
                    if (!landed)
                    {
                        return "INVALID(step " + U(k) + ": the heal did not land once, " + std::to_string(heals) +
                               " of them came)";
                    }
                }
                if (Kept(st, 5, "allOver") != 1)
                {
                    return "INVALID(step 5: the heal on the holder at full health was not all overheal)";
                }
                if (Kept(st, 7, "rank2") != 1)
                {
                    return "INVALID(the second rank's aura did not stand for steps 7 and 8)";
                }
                int64 const power[5] = { Kept(st, 1, "power"), Kept(st, 2, "power"), Kept(st, 3, "power"),
                                         Kept(st, 4, "power"), Kept(st, 5, "power") };
                int64 const radiance = Kept(st, kRadianceStep, "power");
                int64 const rank2[2] = { Kept(st, 7, "power"), Kept(st, 8, "power") };
                std::string const value =
                    "power=" + Slashed({ power[0], power[1], power[2], power[3], power[4] }) + ",radiance=" +
                    std::to_string(radiance) + ",rank2=" + Slashed({ rank2[0], rank2[1] });
                bool const ok = power[0] == 1 && power[1] == 1 && power[2] == 0 && power[3] == 0 && power[4] == 1 &&
                                radiance == 1 && rank2[0] == 1 && rank2[1] == 0;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "a Flash of Light or a Divine Light on the holder of his Beacon gives him a point of Holy "
                       "Power, even at full health; a Flash of Light on another unit and a Holy Light on the holder "
                       "give none; a Holy Radiance gives one point, the talent's; rank 2 gives the point when "
                       "its roll lands and none when it does not)";
            }

        private:
            static constexpr uint32 kRadianceStep = 6;
            static constexpr uint32 kRadianceMs = 6000;

            /// The heal each step casts and whether its target is the friend (else the holder).
            struct StepHeal
            {
                uint32 spell;
                bool onFriend;
            };
            static constexpr StepHeal kHeals[9] =
            {
                { 0, false },
                { kFlashOfLight, false },
                { kDivineLight, false },
                { kFlashOfLight, true },
                { kHolyLight, false },
                { kFlashOfLight, false },
                { kHolyRadiance, true },
                { kFlashOfLight, false },
                { kFlashOfLight, false },
            };

            /// The third rank taken off and the second given by a triggered cast; kept as "rank2" when it stands.
            void GiveRankTwo(St& st, uint32 k, Player& p)
            {
                p.Auras().RemoveAurasDueToSpell(kTowerRank3);
                p.CastSpell(&p, kTowerRank2, true);
                st.seen[k].reads["rank2"] = Holds(&p, kTowerRank2);
            }

            /// Flash of Light at the holder with the roll of rank 2 forced to land or not to land.
            void FlashWithRoll(St& st, uint32 k, Player& p, Player& holder, bool lands)
            {
                ForceProc(p, kTowerRank2, lands);
                CastBy(st, k, p, kFlashOfLight, &holder);
            }
        };

        /// What the tail of a spell start says of its heal prediction: the type the packet carries and the unit it
        /// names.
        struct PredictionRead
        {
            bool found = false;
            uint8 type = 0;
            uint64 beacon = 0;          ///< the packed guid after a type 2; 0 when it is empty
            bool named = false;         ///< a type 2 with a guid after it
        };

        /// The raw guid of a packed guid starting at `data`, `used` the bytes it takes; 0 and `used` 0 when it does not
        /// fit in `size` bytes or is an impossible one: the writer sends no zero data byte and no empty mask here.
        uint64 UnpackGuid(uint8 const* data, size_t size, size_t& used)
        {
            used = 0;
            if (size < 2 || data[0] == 0)
            {
                return 0;
            }
            uint8 const mask = data[0];
            uint64 guid = 0;
            size_t pos = 1;
            for (uint32 bit = 0; bit < 8; ++bit)
            {
                if (mask & (1u << bit))
                {
                    if (pos >= size || data[pos] == 0)
                    {
                        return 0;
                    }
                    guid |= uint64(data[pos++]) << (bit * 8);
                }
            }
            used = pos;
            return guid;
        }

        /// The heal prediction of a spell start payload that ends with one (the writer puts it last: the amount, the
        /// type and, for a type 2, a packed guid). A tail that ends in a zero byte after a 2 is a type 2 naming nobody;
        /// else the last packed guid that starts one byte after a 2 is read, and a packed guid that has a zero data
        /// byte is no guid, so the zero that ends a type 0 never reads as one; else the type is 0 and none follows.
        PredictionRead PredictionOf(std::vector<uint8> const& payload)
        {
            PredictionRead read;
            size_t const size = payload.size();
            if (size < 6)
            {
                return read;
            }
            if (payload[size - 1] == 0 && payload[size - 2] == 2)
            {
                read.found = true;
                read.type = 2;
                return read;
            }
            for (size_t used = 2; used <= 9 && used + 5 <= size; ++used)
            {
                size_t const at = size - used;
                size_t consumed = 0;
                uint64 const guid = UnpackGuid(&payload[at], used, consumed);
                if (consumed == used && payload[at - 1] == 2)
                {
                    read.found = true;
                    read.type = 2;
                    read.beacon = guid;
                    read.named = true;
                    return read;
                }
            }
            read.found = payload[size - 1] == 0;
            read.type = 0;
            return read;
        }

        /**
         * S2110 `paladin-beacon-prediction`: the spell start of a Flash of Light, read from its packet: step 1 at the
         * friend with his Beacon on the holder, step 2 at the holder himself, step 3 at the friend again after the
         * Beacon is taken off. The heal prediction at the end of the start is of type 2 with the holder's guid for the
         * first, of type 2 with an empty guid for the second, and of type 0 for the third. Step 4: a priest of his
         * group, who knows Renew (139), casts it at the friend; a heal over time with no direct heal has the
         * prediction of type 2 with its caster's guid.
         *
         * `prediction`: `type=<1>/<2>/<3>,beacon=<holder|empty|none|other>/...,hot=<caster|other|empty|none>`: the
         * type of each start and the unit it names (`none` for a start with no guid after its type), and the unit
         * the start of the Renew names. OK at `type=2/2/0,beacon=holder/empty/none,hot=caster`. BUG on the base:
         * `type=0/0/0,beacon=none/none/none,hot=caster` (the periodic start already names its caster there). INVALID
         * when a cast is refused, a unit did not spawn or a start did not come.
         */
        class PaladinBeaconPrediction : public TowerBase
        {
        public:
            PaladinBeaconPrediction() : TowerBase("paladin-beacon-prediction", 2110, "prediction") {}

        protected:
            uint32 StepCount() const override { return 5; }

            void AfterStage(Player& p) override
            {
                TowerBase::AfterStage(p);
                m_priest = ObjectGuid();
                Player* priest = FriendCaster(CLASS_PRIEST);
                if (priest)
                {
                    StagePlan plan;
                    plan.level = p.getLevel();
                    plan.spells = std::vector<uint32>{ kRenew };
                    if (StagePlayer(*priest, plan))
                    {
                        SetMana(*priest, priest->GetMaxPower(POWER_MANA));
                        PlaceAt(p, *priest, 6.0f, 90.0f);
                        m_priest = priest->GetObjectGuid();
                    }
                }
                m_rec.Note(std::string("the priest ") + (m_priest ? "spawned" : "not spawned"));
            }

            void Act(St& st, uint32 k, Player& p, Player& mate, Player& holder) override
            {
                if (k == 4)
                {
                    Player* priest = m_priest ? sPlayerRegistry.Find(m_priest) : NULL;
                    if (priest)
                    {
                        SetMana(*priest, priest->GetMaxPower(POWER_MANA));
                        CastBy(st, k, *priest, kRenew, &mate);
                    }
                    m_rec.Note("step 4: the priest's Renew at the friend: cast " +
                               std::to_string(st.seen[k].reads["cast"]));
                    return;
                }
                if (k == 3)
                {
                    holder.Auras().RemoveAurasDueToSpell(kBeaconSpell);
                    st.seen[k].reads["beaconGone"] = Holds(&holder, kBeaconSpell) == 0 ? 1 : 0;
                }
                Unit* const target = k == 2 ? &holder : &mate;
                CastBy(st, k, p, kFlashOfLight, target);
                m_rec.Note("step " + U(k) + ": cast " + std::to_string(st.seen[k].reads["cast"]));
            }

            void ReadAtEnd(St& st, uint32 k, Player& /*p*/, Player& /*mate*/, Player& /*holder*/) override
            {
                if (k == 0)
                {
                    return;
                }
                PredictionRead const read = FirstStartOf(k, k == 4 ? kRenew : kFlashOfLight);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["start"] = read.found ? 1 : 0;
                reads["type"] = int64(read.type);
                reads["named"] = read.named ? 1 : 0;
                reads["holder"] = read.named && read.beacon == m_holder.GetRawValue() ? 1 : 0;
                reads["priest"] = read.named && read.beacon == m_priest.GetRawValue() ? 1 : 0;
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
                if (!m_priest)
                {
                    return "INVALID(the priest was not staged)";
                }
                if (Kept(st, 3, "beaconGone") != 1)
                {
                    return "INVALID(the Beacon was not taken off the holder for step 3)";
                }
                std::string types;
                std::string names;
                for (uint32 k = 1; k < StepCount(); ++k)
                {
                    uint32 const spell = k == 4 ? kRenew : kFlashOfLight;
                    if (Kept(st, k, "cast") != int64(spell))
                    {
                        return "INVALID(step " + U(k) + ": the cast was refused by the spellbook)";
                    }
                    if (Kept(st, k, "start") != 1)
                    {
                        return "INVALID(step " + U(k) + ": no spell start of the cast came)";
                    }
                    if (k == 4)
                    {
                        continue;
                    }
                    std::string const name = Kept(st, k, "named") == 1
                        ? (Kept(st, k, "holder") == 1 ? "holder" : "other")
                        : (Kept(st, k, "type") == 2 ? "empty" : "none");
                    types += (k > 1 ? "/" : "") + std::to_string(Kept(st, k, "type"));
                    names += (k > 1 ? "/" : "") + name;
                }
                std::string const hot = Kept(st, 4, "named") == 1
                    ? (Kept(st, 4, "priest") == 1 ? "caster" : "other")
                    : (Kept(st, 4, "type") == 2 ? "empty" : "none");
                bool const ok = types == "2/2/0" && names == "holder/empty/none" && hot == "caster";
                return "type=" + types + ",beacon=" + names + ",hot=" + hot + (ok ? "(OK: " : "(BUG: ") +
                       "a Flash of Light cast while his Beacon is out predicts its heal with type 2 and the "
                       "holder's guid, or an empty guid when the holder is the target, and with type 0 when no "
                       "Beacon is out; a heal over time names its caster)";
            }

        private:
            ObjectGuid m_priest;

            /// The prediction of the first SMSG_SPELL_START of `spell` in step k's windows; not found when none came.
            PredictionRead FirstStartOf(uint32 k, uint32 spell) const
            {
                for (std::string const& window : StepWindows(k))
                {
                    for (Recorder::Seen const* seen : m_rec.SeenIn(window, SMSG_SPELL_START))
                    {
                        if (!seen || seen->payload.size() < 12 || StartSpellOf(seen->payload) != spell)
                        {
                            continue;
                        }
                        return PredictionOf(seen->payload);
                    }
                }
                return PredictionRead();
            }

            /// The spell of a spell start payload: after its two packed guids and the cast count.
            static uint32 StartSpellOf(std::vector<uint8> const& payload)
            {
                size_t pos = 0;
                for (uint32 guid = 0; guid < 2; ++guid)
                {
                    size_t used = 0;
                    UnpackGuid(&payload[pos], payload.size() - pos, used);
                    if (used == 0)
                    {
                        return 0;
                    }
                    pos += used;
                }
                ++pos;                                  // the cast count
                if (pos + 4 > payload.size())
                {
                    return 0;
                }
                return uint32(payload[pos]) | (uint32(payload[pos + 1]) << 8) | (uint32(payload[pos + 2]) << 16) |
                       (uint32(payload[pos + 3]) << 24);
            }
        };
    }

    void RegisterPaladinTowerOfRadianceScenarios(Runner& r)
    {
        r.Register(new PaladinTowerOfRadiance());
        r.Register(new PaladinBeaconPrediction());
    }
}
