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

#include <string>
#include <vector>

/**
 * @file ScenariosDruidForms.cpp
 * @brief The models a form shows by race (2387), the flight capability a flight form holds (2388) and what of the Cat
 * Form's own spells a leave or a shift keeps (2389).
 */

namespace Harness
{
    namespace
    {
        /// What the three scenarios share: one step, everything done at its act, the value and whether it was staged.
        class DruidFormScenario : public DruidProofScenario
        {
        public:
            DruidFormScenario(char const* name, int order, char const* ownCategory)
                : DruidProofScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kActMs = 1500;
            static constexpr size_t kSteps = 1;

            /// Flight Master's License: without it a flight form is refused on Kalimdor.
            static constexpr uint32 kFlightLicense = 90267;

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            /// The step's act: sets m_value and m_staged.
            virtual void Act(Player& p) = 0;

            /// The line the value reads OK at.
            virtual char const* Expected() const = 0;

            /// The rule the line quotes.
            virtual char const* Rule() const = 0;

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p)
                {
                    return;
                }
                Act(*p);
                m_rec.Note(m_value);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || !m_staged)
                {
                    return "INVALID(the step did not run, or a form, a spell or a druid was not staged)";
                }
                bool const ok = m_value == Expected();
                return m_value + (ok ? "(OK: " : "(BUG: ") + Rule() + ")";
            }

            std::string m_value;
            bool m_staged = false;
        };

        /**
         * S2387 `druid-form-models`: three level 85 druids with no talents, a night elf, a troll and a worgen (the two
         * friends as FriendCaster builds them, their race set), each taught Flight Master's License (90267). Each
         * enters Cat Form, Bear Form and Swift Flight Form and his display id is read in each.
         *
         * `nightelf=<cat>/<bear>/<flight>,troll=...,worgen=...`. OK at
         * `nightelf=892/2281/21243,troll=33666/33657/37730,worgen=33660/33650/37729`: a troll and a worgen take their
         * own race's models and a night elf, who has no row, the form's. BUG on a tree that asks for a race's model
         * for Horde players only, with the old rows: a troll takes the tauren's and a worgen the night elf's.
         */
        class DruidFormModels : public DruidFormScenario
        {
        public:
            DruidFormModels() : DruidFormScenario("druid-form-models", 2387, "druidFormModels") {}

        protected:
            /// Cat (768), Bear (5487) and Swift Flight Form (40120) and what each casts beside itself: 3025; 1178 and
            /// 21178; 40122 and 40121. Flight Master's License (90267).
            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 768: 72 fields, fnv 1e7e342b
{ 768, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 23 }, { "eff2.EffectAuraPeriod", 5000 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 3025: 26 fields, fnv 1b2f1172
{ 3025, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5487: 72 fields, fnv 0ad8ba6e
{ 5487, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 142 }, { "eff2.EffectBasePoints", 120 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 1 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 1178: 26 fields, fnv 708e0e18
{ 1178, { { "eff0.present", 0 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 137 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 2 }, { "eff1.EffectMiscValue_1", 4 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 21178: 49 fields, fnv 6307d4e3
{ 21178, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 10 }, { "eff0.EffectBasePoints", 400 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 49 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 40120: 72 fields, fnv 09b8fa90
{ 40120, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 27 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 201 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 90267: 26 fields, fnv 1b2f1172
{ 90267, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 40122: 26 fields, fnv 576cade2
{ 40122, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 40121: 49 fields, fnv de5e45b4
{ 40121, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 31 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 206 }, { "eff1.EffectBasePoints", 280 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            char const* Expected() const override
            {
                return "nightelf=892/2281/21243,troll=33666/33657/37730,worgen=33660/33650/37729";
            }

            char const* Rule() const override { return "a form shows the model of the druid's race"; }

            void Act(Player& p) override
            {
                bool staged = true;
                std::string const nightElf = Shown(p, staged);
                Player* troll = FriendCaster(CLASS_DRUID, 85, RACE_TROLL);
                Player* worgen = FriendCaster(CLASS_DRUID, 85, RACE_WORGEN);
                staged = staged && troll && troll->getRace() == RACE_TROLL;
                staged = staged && worgen && worgen->getRace() == RACE_WORGEN;
                std::string const trollModels = troll ? Shown(*troll, staged) : "none";
                std::string const worgenModels = worgen ? Shown(*worgen, staged) : "none";
                GroupBreak(p);
                m_value = "nightelf=" + nightElf + ",troll=" + trollModels + ",worgen=" + worgenModels;
                m_staged = staged;
            }

        private:
            /// `<cat>/<bear>/<flight>` display ids of `druid`, who is taught the flight license and left in caster form;
            /// `staged` falls when a form is not worn.
            static std::string Shown(Player& druid, bool& staged)
            {
                druid.learnSpell(kFlightLicense, false);
                std::vector<int64> shown;
                for (uint32 form : { kCat, kBear, kSwiftFlight })
                {
                    staged = EnterForm(druid, form) && staged;
                    shown.push_back(int64(druid.GetDisplayId()));
                }
                staged = EnterForm(druid, 0) && staged;
                return Slashed(shown);
            }
        };

        /**
         * S2388 `druid-flight-capability`: a level 85 night elf druid with Artisan Riding (34091, riding 300), Flight
         * Master's License (90267) and Swift Flight Form (40120), on Kalimdor, where the license lets him fly. He
         * enters Swift Flight Form and the amount of its first effect is read against the capability of its mount type
         * 246 (SpellShapeshiftForm.dbc, form 27).
         *
         * `amount=<capability|n>`. OK at `amount=capability`: the aura holds the mount capability's id, as a mount's
         * does, and the client is sent it. BUG on a tree that leaves the amount at the client data's 0.
         */
        class DruidFlightCapability : public DruidFormScenario
        {
        public:
            DruidFlightCapability() : DruidFormScenario("druid-flight-capability", 2388, "druidFlightCapability") {}

        protected:
            static constexpr uint32 kArtisanRiding = 34091;
            static constexpr uint32 kEpicFlightMountType = 246;     ///< SpellShapeshiftForm.dbc MountTypeID of form 27

            std::vector<uint32> KitSpells() const override { return { kArtisanRiding, kFlightLicense, kSwiftFlight }; }

            /// Artisan Riding (34091), Flight Master's License (90267), Swift Flight Form (40120) and what it casts
            /// (40122, 40121).
            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 34091: 49 fields, fnv 3a42d841
{ 34091, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff1.present", 1 }, { "eff1.Effect", 118 }, { "eff1.EffectBasePoints", 4 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 762 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 90267: 26 fields, fnv 1b2f1172
{ 90267, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 40120: 72 fields, fnv 09b8fa90
{ 40120, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 27 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 201 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 40122: 26 fields, fnv 576cade2
{ 40122, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 40121: 49 fields, fnv de5e45b4
{ 40121, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 31 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 206 }, { "eff1.EffectBasePoints", 280 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            char const* Expected() const override { return "amount=capability"; }

            char const* Rule() const override { return "a flight form holds its mount capability"; }

            void Act(Player& p) override
            {
                bool const worn = EnterForm(p, kSwiftFlight);
                MountCapabilityEntry const* capability = p.GetMountCapability(kEpicFlightMountType);
                int32 const amount = AmountOf(p, kSwiftFlight, EFFECT_INDEX_0);
                m_staged = worn && capability && amount >= 0 && p.HasSpell(kFlightLicense);
                bool const holds = capability && amount == int32(capability->ID);
                m_value = "amount=" + (holds ? std::string("capability") : std::to_string(amount));
                m_rec.Note("capability " + U(capability ? capability->ID : 0u) + ", riding " +
                           U(uint32(p.GetSkillValue(SKILL_RIDING))));
                EnterForm(p, 0);
            }
        };

        /**
         * S2389 `druid-form-guard`: a level 85 night elf druid with Prowl (5215), Track Humanoids (5225) and Dash
         * (1850). In Cat Form he casts Prowl and leaves the form as the client's cancel does; in Cat Form again he
         * casts Track Humanoids and leaves it; in Cat Form a third time he casts Dash and enters Bear Form over it.
         *
         * `prowl=<yes|no>,left=<yes|no>,track=<yes|no>,dash=<yes|no>`: Prowl held in Cat Form, Prowl and then Track
         * Humanoids held after the form is left, Dash held in Bear Form. A guard, OK on both trees at
         * `prowl=yes,left=no,track=no,dash=yes`: Prowl and Track Humanoids need Cat Form (their ShapeshiftMask) and
         * end with it; Dash names no form and stays.
         */
        class DruidFormGuard : public DruidFormScenario
        {
        public:
            DruidFormGuard() : DruidFormScenario("druid-form-guard", 2389, "druidFormGuard") {}

        protected:
            static constexpr uint32 kProwl = 5215;
            static constexpr uint32 kTrackHumanoids = 5225;
            static constexpr uint32 kDash = 1850;

            std::vector<uint32> KitSpells() const override { return { kProwl, kTrackHumanoids, kDash }; }

            /// Cat Form (768, 3025), Bear Form (5487, 1178, 21178), Prowl (5215), Track Humanoids (5225) and Dash
            /// (1850).
            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 768: 72 fields, fnv 1e7e342b
{ 768, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 23 }, { "eff2.EffectAuraPeriod", 5000 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 3025: 26 fields, fnv 1b2f1172
{ 3025, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5487: 72 fields, fnv 0ad8ba6e
{ 5487, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 142 }, { "eff2.EffectBasePoints", 120 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 1 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 1178: 26 fields, fnv 708e0e18
{ 1178, { { "eff0.present", 0 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 137 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 2 }, { "eff1.EffectMiscValue_1", 4 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 21178: 49 fields, fnv 6307d4e3
{ 21178, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 10 }, { "eff0.EffectBasePoints", 400 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 49 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 5215: 49 fields, fnv 80b832da
{ 5215, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 16 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1084227584 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 33 }, { "eff1.EffectBasePoints", -30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 5225: 26 fields, fnv 151f1846
{ 5225, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 44 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1850: 26 fields, fnv 017eb7d4
{ 1850, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 31 }, { "eff0.EffectBasePoints", 70 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            char const* Expected() const override { return "prowl=yes,left=no,track=no,dash=yes"; }

            char const* Rule() const override { return "a form's own spells end with it, Dash does not"; }

            void Act(Player& p) override
            {
                bool staged = InCat(p, kProwl);
                bool const prowl = p.Auras().HasAura(kProwl);
                CancelForm(p);
                bool const left = p.Auras().HasAura(kProwl);
                staged = InCat(p, kTrackHumanoids) && p.Auras().HasAura(kTrackHumanoids) && staged;
                CancelForm(p);
                bool const track = p.Auras().HasAura(kTrackHumanoids);
                staged = InCat(p, kDash) && p.Auras().HasAura(kDash) && staged;
                staged = SwapForm(p, kBear) && staged;
                bool const dash = p.Auras().HasAura(kDash);
                m_value = std::string("prowl=") + Word(prowl) + ",left=" + Word(left) + ",track=" + Word(track) +
                          ",dash=" + Word(dash);
                m_staged = staged;
            }

        private:
            /// Cat Form entered alone and `spell` cast on himself, its cooldown cleared first; true when he wears the
            /// form.
            static bool InCat(Player& p, uint32 spell)
            {
                bool const worn = EnterForm(p, kCat);
                ReadyAgain(p, spell);
                p.CastSpell(&p, spell, true);
                return worn;
            }
        };
    }

    void RegisterDruidFormsScenarios(Runner& r)
    {
        r.Register(new DruidFormModels());
        r.Register(new DruidFlightCapability());
        r.Register(new DruidFormGuard());
    }
}
