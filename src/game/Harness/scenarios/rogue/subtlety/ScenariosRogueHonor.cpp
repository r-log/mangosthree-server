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

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosRogueHonor.cpp
 * @brief The scenarios of Honor Among Thieves (2930, 2931).
 */

namespace Harness
{
    namespace
    {
        constexpr uint32 kHonor = 51701;            ///< rank 3: 100%, one point each 2 s
        constexpr uint32 kPoint = 51699;
        constexpr uint32 kStealthSpell = 1784;
        constexpr uint32 kHemorrhage = 16511;
        constexpr uint32 kEviscerate = 2098;
        constexpr uint32 kPain = 589;               ///< Shadow Word: Pain
        constexpr uint32 kFireBlast = 2136;
        constexpr uint32 kFlashHeal = 2061;

        /**
         * What the two Honor Among Thieves scenarios share: a level 85 orc Subtlety rogue with 51701, friends in his
         * group whose spells are cast triggered with their rolls forced, and no cooldown of 51699 left over from the
         * step before (it ends on time(NULL), which a stepped run does not move).
         */
        class RogueHonorScenario : public RogueProofScenario
        {
        public:
            RogueHonorScenario(char const* name, int order) : RogueProofScenario(name, order, "rogue-honor") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kSubtlety, { kHonor });
            }

            std::vector<uint32> KitSpells() const override { return { kHemorrhage, kEviscerate }; }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(kSubtlety, {
// 51701: 72 fields, fnv bad3282c
{ 51701, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 65 }, { "eff1.EffectAura", 290 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 12 }, { "eff1.EffectSpellClassMask.Flags", 33554436 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 107 }, { "eff2.EffectBasePoints", -2000 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 11 }, { "eff2.EffectSpellClassMask.Flags2", 8 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 51699: 26 fields, fnv 535ab52f
{ 51699, { { "eff0.present", 1 }, { "eff0.Effect", 80 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 31665: 26 fields, fnv 4e01b340
{ 31665, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 31666: 26 fields, fnv 722e91fc
{ 31666, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 226 }, { "eff0.EffectAuraPeriod", 6000 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1784: 72 fields, fnv 675dbb43
{ 1784, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 30 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 16 }, { "eff1.EffectBasePoints", 40 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1084227584 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 129 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 98877: 26 fields, fnv fcb99c41
{ 98877, { { "eff0.present", 1 }, { "eff0.Effect", 176 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 31211: 49 fields, fnv 1ac895a9
{ 31211, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 229 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 1000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectSpellClassMask.Flags", 134217728 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 16511: 72 fields, fnv fce42816
{ 16511, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 97 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1066443735 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 255 }, { "eff2.EffectBasePoints", 30 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 15 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 2098: 26 fields, fnv 5d7c86de
{ 2098, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 5 }, { "eff0.EffectPointsPerResource", 1084227584 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 589: 26 fields, fnv cb49aeac
{ 589, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectBonusCoefficient", 1042603311 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 2136: 26 fields, fnv 30ec504c
{ 2136, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 23 }, { "eff0.EffectBonusCoefficient", 1054582243 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 9 }, { "eff0.EffectRealPointsPerLevel", 1058642330 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 2061: 26 fields, fnv b42e3764
{ 2061, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectBonusCoefficient", 1060739482 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.EffectRealPointsPerLevel", 1072902963 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    });
            }

            /// A friend of class `classId` in his group; NULL notes the failure.
            Player* Friend(uint8 classId)
            {
                Player* mate = FriendCaster(classId);
                m_staged = m_staged && mate != NULL;
                return mate;
            }

            /// The spawned player of the guid `guid`; NULL when he is gone.
            Player* FriendOf(ObjectGuid guid) const
            {
                for (OwnedPlayer const& spawned : SpawnedPlayers())
                {
                    if (spawned.guid == guid)
                    {
                        return spawned.player;
                    }
                }
                return NULL;
            }

            /// `friendly` casts `spell` at `target`, triggered and ready, landing, critical when `crit`.
            static void FriendCasts(Player& friendly, Unit& target, uint32 spell, bool crit)
            {
                StagedMeleeServices::ReadyAgain(friendly, spell);
                DropForced();
                Force(friendly, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                Force(friendly, Combat::ForcedRoll::MagicResist, Combat::ForcedOutcome::Hit);
                Force(friendly, Combat::ForcedRoll::SpecialCrit,
                      crit ? Combat::ForcedOutcome::Crit : Combat::ForcedOutcome::Hit);
                friendly.CastSpell(&target, spell, true);
            }

            /// The points he holds on `target`, 0 when they stand elsewhere.
            static int64 PointsOn(Player const& p, Unit const& target)
            {
                return ComboOn(p, target) ? p.GetComboPoints() : 0;
            }

            bool m_staged = true;               ///< false when a friend, a cast or a stage did not come about
        };

        /**
         * S2930 `rogue-honor-crits`: a friend mage and priest in his group, the Camel selected, and the points each
         * event gives: a friend's critical Fire Blast (`spell`), a second one 500 ms later (`soon`), a friend's
         * critical Flash Heal on the rogue (`heal`), a critical tick of a friend's Shadow Word: Pain (`tick`), his own
         * critical Hemorrhage, with its own point (`own`), his own critical 5-point Eviscerate (`finisher`), his
         * own critical white swing (`white`) and a friend's Fire Blast that is not critical (`plain`).
         *
         * OK `spell=1,soon=0,heal=1,tick=1,own=2,finisher=1,white=0,plain=0`; before the talent works only Hemorrhage's
         * own point comes.
         */
        class RogueHonorCrits : public RogueHonorScenario
        {
        public:
            RogueHonorCrits() : RogueHonorScenario("rogue-honor-crits", 2930) {}

        protected:
            /// The friend's Flash Heal is on him.
            bool Heals() const override { return true; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kSetupMs), WaitRead(kSoonMs, kReadMs), Wait(kEveryMs), Wait(kEveryMs),
                         WaitRead(kTickEveryMs, kTickReadMs), Wait(kEveryMs), Wait(kEveryMs), Wait(kEveryMs),
                         Wait(kEveryMs), Wait(kEveryMs) };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || !p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    DropForced();
                    reads["points"] = PointsOn(*p, *camel);
                    if (k == kSetup)
                    {
                        CheckFriends();
                    }
                    else if (k == kTick)
                    {
                        Player* priest = FriendOf(m_priest);
                        m_staged = m_staged && priest &&
                                   !TicksSince(m_rec, m_from, *priest, kPain).empty();
                        camel->Auras().RemoveAurasDueToSpell(kPain);
                    }
                    m_rec.Note("step " + U(k + 1) + ": " + std::to_string(reads["points"]) + " points");
                    return;
                }
                if (k == kSetup)
                {
                    Player* mage = Friend(CLASS_MAGE);
                    Player* priest = Friend(CLASS_PRIEST);
                    if (mage && priest)
                    {
                        m_mage = mage->GetObjectGuid();
                        m_priest = priest->GetObjectGuid();
                    }
                    p->SetSelectionGuid(camel->GetObjectGuid());
                    return;
                }
                if (k == kTeardown)
                {
                    GroupBreak(*p);
                    return;
                }
                Player* mage = FriendOf(m_mage);
                Player* priest = FriendOf(m_priest);
                if (!mage || !priest)
                {
                    m_staged = false;
                    return;
                }
                camel->SetHealth(camel->GetMaxHealth());
                ReadyAgain(*p, kPoint);
                SetCombo(*p, *camel, 0);
                m_from = m_rec.Packets().size();
                switch (k)
                {
                    case kSpell:
                    case kSoon:
                        FriendCasts(*mage, *camel, kFireBlast, true);
                        break;
                    case kPlain:
                        FriendCasts(*mage, *camel, kFireBlast, false);
                        break;
                    case kHeal:
                    {
                        uint32 const hurt = p->GetMaxHealth() / 2;
                        p->SetHealth(hurt);
                        FriendCasts(*priest, *p, kFlashHeal, true);
                        m_staged = m_staged && p->GetHealth() > hurt;
                        break;
                    }
                    case kTick:
                        FriendCasts(*priest, *camel, kPain, true);
                        // a second crit for the tick, should the cast take the first
                        Force(*priest, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Crit);
                        m_staged = m_staged && Holds(camel, kPain) == 1;
                        break;
                    case kOwn:
                        ReadyAgain(*p, kHemorrhage);
                        ArmStrikeCrit(*p, Combat::ForcedOutcome::Hit);
                        m_staged = m_staged && Strike(*p, *camel, kHemorrhage) == SPELL_CAST_OK;
                        p->Combat().CombatStop();
                        break;
                    case kFinisher:
                        m_staged = m_staged && SetCombo(*p, *camel, 5) == 5;
                        ReadyAgain(*p, kEviscerate);
                        ArmStrikeCrit(*p, Combat::ForcedOutcome::Hit);
                        m_staged = m_staged && Strike(*p, *camel, kEviscerate) == SPELL_CAST_OK;
                        p->Combat().CombatStop();
                        break;
                    case kWhite:
                        DropForced();
                        Swing(*p, *camel, BASE_ATTACK, Combat::ForcedOutcome::Crit);
                        break;
                    default:
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_staged)
                {
                    return "INVALID(a friend, his aura, a cast or a strike did not do what the step needs)";
                }
                char const* const names[] = { "spell", "soon", "heal", "tick", "own", "finisher", "white", "plain" };
                std::string value;
                for (uint32 n = 0; n < kEvents; ++n)
                {
                    value += (value.empty() ? "" : ",") + std::string(names[n]) + "=" +
                             std::to_string(Kept(st, kSpell + n, "points"));
                }
                bool const ok = value == "spell=1,soon=0,heal=1,tick=1,own=2,finisher=1,white=0,plain=0";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "critical strikes of abilities, spells, heals and ticks give a point, at most one in 2 s)";
            }

        private:
            /// Both friends hold his aura.
            void CheckFriends()
            {
                Player* mage = FriendOf(m_mage);
                Player* priest = FriendOf(m_priest);
                m_staged = m_staged && mage && priest && Holds(mage, kHonor) == 1 && Holds(priest, kHonor) == 1;
            }

            enum : uint32
            {
                kSetup, kSpell, kSoon, kHeal, kTick, kOwn, kFinisher, kWhite, kPlain, kTeardown, kSteps
            };

            static constexpr uint32 kEvents = kTeardown - kSpell;
            static constexpr uint32 kSetupMs = 3000;
            static constexpr uint32 kEveryMs = 2500;
            static constexpr uint32 kSoonMs = 500;
            static constexpr uint32 kReadMs = 300;
            static constexpr uint32 kTickEveryMs = 6000;
            static constexpr uint32 kTickReadMs = 4000;

            ObjectGuid m_mage;
            ObjectGuid m_priest;
            size_t m_from = 0;
        };

        /**
         * S2931 `rogue-honor-target`: where the point goes, a friend mage's critical Fire Blast each time.
         * `holder`: 2 points on the Camel, the friend selected. `none`: nobody selected, no points; `clock`: the Camel
         * selected 100 ms after that. `other`: a second creature selected, 2 points on the Camel. `stealth`: in Stealth
         * out of combat, the Camel selected. `hidden`: a hostile rogue in Stealth holds his points, nobody selected:
         * his Stealth. `two`: a second rogue with 51701 in the group, both with the Camel selected, one critical
         * strike: the points of each. `raid`: the friend's sum of the all-crit auras with both rogues there.
         *
         * OK `holder=3,none=0,clock=1,other=second:1,stealth=1:kept,hidden=kept,two=1/1,raid=5`.
         */
        class RogueHonorTarget : public RogueHonorScenario
        {
        public:
            RogueHonorTarget() : RogueHonorScenario("rogue-honor-target", 2931) {}

        protected:
            uint32 TargetCount() const override { return 2; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kSetupMs), Wait(kEveryMs), WaitRead(kShortMs, kShortReadMs), Wait(kEveryMs),
                         Wait(kEveryMs), Wait(kEveryMs), Wait(kEveryMs), Wait(kEveryMs), Wait(kEveryMs) };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || !p || !camel || st.targets.size() < TargetCount())
                {
                    return;
                }
                Creature* second = Get(st.targets[1]);
                if (!second)
                {
                    m_staged = false;
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    DropForced();
                    Read(*p, *camel, *second, k, reads);
                    return;
                }
                if (k == kSetup)
                {
                    Setup(*p);
                    return;
                }
                if (k == kTeardown)
                {
                    GroupBreak(*p);
                    return;
                }
                Player* mage = FriendOf(m_mage);
                Player* mate = FriendOf(m_mate);
                Player* foe = FriendOf(m_foe);
                if (!mage || !mate || !foe)
                {
                    m_staged = false;
                    return;
                }
                camel->SetHealth(camel->GetMaxHealth());
                ReadyAgain(*p, kPoint);
                switch (k)
                {
                    case kHolder:
                        m_staged = m_staged && SetCombo(*p, *camel, 2) == 2;
                        p->SetSelectionGuid(mage->GetObjectGuid());
                        break;
                    case kNone:
                        SetCombo(*p, *camel, 0);
                        p->SetSelectionGuid(ObjectGuid());
                        break;
                    case kClock:
                        SetCombo(*p, *camel, 0);
                        p->SetSelectionGuid(camel->GetObjectGuid());
                        break;
                    case kOther:
                        m_staged = m_staged && SetCombo(*p, *camel, 2) == 2;
                        p->SetSelectionGuid(second->GetObjectGuid());
                        break;
                    case kStealthed:
                        SetCombo(*p, *camel, 0);
                        m_staged = m_staged && EnterStealth(*p);
                        p->SetSelectionGuid(camel->GetObjectGuid());
                        break;
                    case kHidden:
                        LeaveStealth(*p);
                        p->SetSelectionGuid(ObjectGuid());
                        m_staged = m_staged && !p->IsFriendlyTo(foe) && foe->IsTargetableForAttack() &&
                                   SetCombo(*p, *foe, 1) == 1;
                        foe->Combat().CombatStop();
                        foe->CastSpell(foe, kStealthSpell, true);
                        m_staged = m_staged && InStealth(*foe);
                        break;
                    case kTwo:
                        SetCombo(*p, *camel, 0);
                        p->SetSelectionGuid(camel->GetObjectGuid());
                        ReadyAgain(*mate, kPoint);
                        mate->ClearComboPoints();
                        mate->SetSelectionGuid(camel->GetObjectGuid());
                        m_staged = m_staged && Holds(mate, kHonor) == 1;
                        break;
                    default:
                        break;
                }
                FriendCasts(*mage, *camel, kFireBlast, true);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_staged)
                {
                    return "INVALID(a friend, his aura, the points or a stealth were not staged)";
                }
                int64 const where = Kept(st, kOther, "where");
                std::string const value =
                    "holder=" + std::to_string(Kept(st, kHolder, "points")) +
                    ",none=" + std::to_string(Kept(st, kNone, "points")) +
                    ",clock=" + std::to_string(Kept(st, kClock, "points")) +
                    ",other=" + (where == 2 ? "second:" : where == 1 ? "camel:" : "none:") +
                    std::to_string(Kept(st, kOther, "points")) +
                    ",stealth=" + std::to_string(Kept(st, kStealthed, "points")) + ":" +
                    (Kept(st, kStealthed, "kept") == 1 ? "kept" : "lost") +
                    ",hidden=" + (Kept(st, kHidden, "kept") == 1 ? "kept" : "lost") +
                    ",two=" + Slashed({ Kept(st, kTwo, "points"), Kept(st, kTwo, "mate") }) +
                    ",raid=" + std::to_string(Kept(st, kTwo, "raid"));
                // the hidden enemy's stealth says nothing when the point never reached him
                if (Kept(st, kClock, "points") == 1 && Kept(st, kHidden, "points") != 2)
                {
                    return "INVALID(no point reached the hidden rogue: " + value + ")";
                }
                bool const ok =
                    value == "holder=3,none=0,clock=1,other=second:1,stealth=1:kept,hidden=kept,two=1/1,raid=5";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "the point goes to the selected enemy, else to the one holding the points, for each rogue)";
            }

        private:
            /// A friend mage, a second rogue with 51701 and a hostile rogue of the other side a few yards off.
            void Setup(Player& p)
            {
                Player* mage = Friend(CLASS_MAGE);
                Player* mate = Friend(CLASS_ROGUE);
                float const y = P0.y - 6.0f;
                Player* foe = SpawnPlayer(P0.x, y, Ground(P0.x, y, P0.z), PlayerFacing(), CLASS_ROGUE);
                if (!mage || !mate || !foe)
                {
                    m_staged = false;
                    return;
                }
                mate->learnSpell(kHonor, false);
                foe->setFactionForRace(RACE_HUMAN);
                foe->SetLevel(85);
                foe->InitStatsForLevel(true);
                m_mage = mage->GetObjectGuid();
                m_mate = mate->GetObjectGuid();
                m_foe = foe->GetObjectGuid();
                p.SetSelectionGuid(ObjectGuid());
            }

            /// What step k left: the points, where they stand, the stealth it is about, the second rogue's points and
            /// the friend's crit.
            void Read(Player& p, Creature& camel, Creature& second, uint32 k, std::map<std::string, int64>& reads)
            {
                Player* mage = FriendOf(m_mage);
                Player* mate = FriendOf(m_mate);
                Player* foe = FriendOf(m_foe);
                if (k == kSetup)
                {
                    m_staged = m_staged && mage && mate && Holds(mage, kHonor) == 1 && Holds(mate, kHonor) == 1;
                    return;
                }
                if (!mage || !mate || !foe)
                {
                    return;
                }
                reads["points"] = p.GetComboPoints();
                reads["where"] = ComboOn(p, second) ? 2 : ComboOn(p, camel) ? 1 : 0;
                if (k == kStealthed)
                {
                    reads["kept"] = InStealth(p) ? 1 : 0;
                }
                else if (k == kHidden)
                {
                    reads["kept"] = InStealth(*foe) ? 1 : 0;
                }
                else if (k == kTwo)
                {
                    reads["points"] = PointsOn(p, camel);
                    reads["mate"] = PointsOn(*mate, camel);
                    reads["raid"] = mage->Auras().GetTotalAuraModifier(SPELL_AURA_MOD_ALL_CRIT_CHANCE);
                }
                m_rec.Note("step " + U(k + 1) + ": " + std::to_string(reads["points"]) + " points");
            }

            enum : uint32
            {
                kSetup, kHolder, kNone, kClock, kOther, kStealthed, kHidden, kTwo, kTeardown, kSteps
            };

            static constexpr uint32 kSetupMs = 3000;
            static constexpr uint32 kEveryMs = 2500;
            static constexpr uint32 kShortMs = 100;
            static constexpr uint32 kShortReadMs = 50;

            ObjectGuid m_mage;
            ObjectGuid m_mate;
            ObjectGuid m_foe;
        };
    }

    void RegisterRogueHonorScenarios(Runner& r)
    {
        r.Register(new RogueHonorCrits());
        r.Register(new RogueHonorTarget());
    }
}
