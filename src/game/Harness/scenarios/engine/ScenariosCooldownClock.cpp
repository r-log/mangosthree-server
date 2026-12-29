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

/**
 * @file ScenariosCooldownClock.cpp
 * @brief A spell cooldown runs out on the server's clock (the clock a run steps), and nothing shortens it.
 */

#include "Harness/StagedCasterScenario.h"
#include "Utilities/WorldClock.h"
#include "entities/item/Item.h"
#include "entities/player/inventory/InventoryMgr.h"
#include "entities/player/Player.h"
#include "spells/SpellCooldownMgr.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

namespace Harness
{
    using namespace SpellScenarioTools;

    namespace
    {
        /**
         * S3940 `engine-cooldown-clock`: a level 85 human mage casts Frost Nova (122, 25 s) at 0 s, at 12 s and at
         * 26 s of the run, each time through the cast handler's calls, and before and after each cast the server's
         * cooldown of it is read.
         *
         * `nova`: `held=<0 or 1 before each cast>,left=<seconds left after each>`. OK at `held=0/1/0` with 25 s left,
         * then 13, then 25: a cooldown that ends on a clock the run does not step is still held at the third cast
         * (`held=0/1/1`).
         */
        class EngineCooldownClock : public StagedCasterScenario
        {
        public:
            EngineCooldownClock()
                : StagedCasterScenario("engine-cooldown-clock", 3940, "nova", CLASS_MAGE) {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return std::vector<std::pair<uint32, uint32> >();
            }

            std::vector<uint32> Spells() const override
            {
                return { kFrostNova };
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(12000), Wait(14000), Wait(600) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return {
// the mage's own passives that can proc, and what they trigger
// 71761: 26 fields, fnv 6b2bec1a
{ 71761, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 71757 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 71757: 26 fields, fnv 73f2d232
{ 71757, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1468 }, { "eff0.EffectBonusCoefficient", 1073985094 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 273 }, { "eff0.EffectRealPointsPerLevel", 1110704128 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 79684: 26 fields, fnv 8068d7f8
{ 79684, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 79683 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 79683: 26 fields, fnv 0d0f7f9c
{ 79683, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 122: 49 fields, fnv 2ec0d9e1
{ 122, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 18 }, { "eff0.EffectBonusCoefficient", 1044750795 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.EffectRadiusIndex_1", 32 }, { "eff0.EffectRealPointsPerLevel", 1056964608 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 26 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 7 }, { "eff1.EffectRadiusIndex_1", 32 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (atRead || !p)
                {
                    return;
                }
                st.seen[k].reads["held"] = p->HasSpellCooldown(kFrostNova) ? 1 : 0;
                st.seen[k].reads["cast"] = int64(CastAsHandler(p, kFrostNova, p, uint8(k + 1)));
                st.seen[k].reads["left"] = int64(p->GetSpellCooldownDelay(kFrostNova));
                m_rec.Note("cast " + U(k + 1) + " of Frost Nova: held before it " +
                           std::to_string(st.seen[k].reads["held"]) + ", seconds left after it " +
                           std::to_string(st.seen[k].reads["left"]));
            }

            std::string Own(St const& st) const override
            {
                std::string held;
                std::string left;
                std::vector<int64> heldAt;
                std::vector<int64> leftAt;
                for (size_t k = 0; k < st.seen.size(); ++k)
                {
                    std::map<std::string, int64> const& reads = st.seen[k].reads;
                    if (!reads.count("held") || !reads.count("left"))
                    {
                        return "BUG(a step did not run)";
                    }
                    heldAt.push_back(reads.find("held")->second);
                    leftAt.push_back(reads.find("left")->second);
                    held += (k ? "/" : "") + std::to_string(heldAt.back());
                    left += (k ? "/" : "") + std::to_string(leftAt.back());
                }
                bool const ok = heldAt.size() == 3 && heldAt[0] == 0 && heldAt[1] == 1 && heldAt[2] == 0 &&
                                leftAt[0] == 25 && leftAt[1] >= 12 && leftAt[1] <= 14 && leftAt[2] == 25;
                std::string const value = "held=" + held + ",left=" + (ok ? std::string("25/13/25") : left);
                return value + (ok ? "(OK: " : "(BUG: ") + "Frost Nova's 25 s run out as the server's clock moves)";
            }

        private:
            static constexpr uint32 kFrostNova = 122;
        };
        /**
         * S3941 `engine-cooldown-lockout`: a level 85 human mage holds 170 s of cooldown on Frost Nova (122, put there
         * by call) and none on Frostbolt (116), and his frost school is locked for 7 s (Player::ProhibitSpellSchool),
         * as an interrupt locks it.
         *
         * `lockout`: `<ms left of Frost Nova>/<ms left of Frostbolt>`. OK at `170000/7000`: a lockout never shortens
         * a cooldown.
         */
        class EngineCooldownLockout : public StagedCasterScenario
        {
        public:
            EngineCooldownLockout()
                : StagedCasterScenario("engine-cooldown-lockout", 3941, "lockout", CLASS_MAGE) {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return std::vector<std::pair<uint32, uint32> >();
            }

            std::vector<uint32> Spells() const override
            {
                return { kFrostNova, kFrostbolt };
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(600) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return {
// the mage's own passives that can proc, and what they trigger
// 71761: 26 fields, fnv 6b2bec1a
{ 71761, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 71757 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 71757: 26 fields, fnv 73f2d232
{ 71757, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1468 }, { "eff0.EffectBonusCoefficient", 1073985094 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 273 }, { "eff0.EffectRealPointsPerLevel", 1110704128 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 79684: 26 fields, fnv 8068d7f8
{ 79684, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 79683 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 79683: 26 fields, fnv 0d0f7f9c
{ 79683, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 122: 49 fields, fnv 2ec0d9e1
{ 122, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 18 }, { "eff0.EffectBonusCoefficient", 1044750795 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.EffectRadiusIndex_1", 32 }, { "eff0.EffectRealPointsPerLevel", 1056964608 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 26 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 7 }, { "eff1.EffectRadiusIndex_1", 32 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 116: 72 fields, fnv e7ba11a7
{ 116, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 17 }, { "eff1.EffectBonusCoefficient", 1064396915 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 3 }, { "eff1.EffectRealPointsPerLevel", 1056964608 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 118 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (atRead || !p)
                {
                    return;
                }
                SpellCooldownMgr& cooldowns = p->Casting().GetSpellCooldownMgr();
                int64 const now = WorldClock::NowUnixMs();
                cooldowns.AddSpellCooldown(kFrostNova, 0, now + 170000);
                p->ProhibitSpellSchool(SPELL_SCHOOL_MASK_FROST, 7000);
                st.seen[k].reads["nova"] = cooldowns.GetSpellCooldownDelayMs(kFrostNova, now);
                st.seen[k].reads["bolt"] = cooldowns.GetSpellCooldownDelayMs(kFrostbolt, now);
            }

            std::string Own(St const& st) const override
            {
                if (st.seen.empty() || !st.seen[0].reads.count("nova"))
                {
                    return "BUG(the step did not run)";
                }
                int64 const nova = st.seen[0].reads.find("nova")->second;
                int64 const bolt = st.seen[0].reads.find("bolt")->second;
                std::string const value = std::to_string(nova) + "/" + std::to_string(bolt);
                return value + (nova == 170000 && bolt == 7000 ? "(OK: " : "(BUG: ") +
                       "a 7 s school lockout leaves a longer cooldown as it is)";
            }

        private:
            static constexpr uint32 kFrostNova = 122;
            static constexpr uint32 kFrostbolt = 116;
        };
        /**
         * S3942 `engine-cooldown-equip`: a level 85 human mage wears Energy Cloak (9397, use spell 5405), put on at
         * the stage. 5405's cooldown is taken off and the cloak's equip cooldown applied again
         * (Player::ApplyEquipCooldown, 30 s on that spell); then 5405 is given 120 s by call and it is applied again,
         * then 10 s and again.
         *
         * `equip`: `<ms left after putting it on>/<after 120 s held>/<after 10 s held>`. OK at `30000/120000/30000`:
         * putting an item on starts 30 s and never shortens a longer cooldown.
         */
        class EngineCooldownEquip : public StagedCasterScenario
        {
        public:
            EngineCooldownEquip()
                : StagedCasterScenario("engine-cooldown-equip", 3942, "equip", CLASS_MAGE) {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return std::vector<std::pair<uint32, uint32> >();
            }

            void AfterStage(Player& p) override
            {
                GiveItem(&p, kEnergyCloak);
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(600) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return {
// the mage's own passives that can proc, and what they trigger
// 71761: 26 fields, fnv 6b2bec1a
{ 71761, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 71757 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 71757: 26 fields, fnv 73f2d232
{ 71757, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1468 }, { "eff0.EffectBonusCoefficient", 1073985094 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 273 }, { "eff0.EffectRealPointsPerLevel", 1110704128 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 79684: 26 fields, fnv 8068d7f8
{ 79684, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 79683 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 79683: 26 fields, fnv 0d0f7f9c
{ 79683, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5405: 26 fields, fnv 3e48a6cf
{ 5405, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 389 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 21 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (atRead || !p)
                {
                    return;
                }
                Item* cloak = p->GetInventoryMgr().GetItemByEntry(kEnergyCloak);
                if (!cloak || !cloak->IsEquipped())
                {
                    return;
                }
                SpellCooldownMgr& cooldowns = p->Casting().GetSpellCooldownMgr();
                int64 const now = WorldClock::NowUnixMs();
                p->Casting().RemoveSpellCooldown(kReplenishMana);
                p->ApplyEquipCooldown(cloak);
                st.seen[k].reads["on"] = cooldowns.GetSpellCooldownDelayMs(kReplenishMana, now);
                cooldowns.AddSpellCooldown(kReplenishMana, kEnergyCloak, now + 120000);
                p->ApplyEquipCooldown(cloak);
                st.seen[k].reads["long"] = cooldowns.GetSpellCooldownDelayMs(kReplenishMana, now);
                cooldowns.AddSpellCooldown(kReplenishMana, kEnergyCloak, now + 10000);
                p->ApplyEquipCooldown(cloak);
                st.seen[k].reads["short"] = cooldowns.GetSpellCooldownDelayMs(kReplenishMana, now);
            }

            std::string Own(St const& st) const override
            {
                if (st.seen.empty() || !st.seen[0].reads.count("on"))
                {
                    return "INVALID(the step did not run or the cloak was not put on)";
                }
                int64 const on = st.seen[0].reads.find("on")->second;
                int64 const held = st.seen[0].reads.find("long")->second;
                int64 const again = st.seen[0].reads.find("short")->second;
                std::string const value =
                    std::to_string(on) + "/" + std::to_string(held) + "/" + std::to_string(again);
                return value + (on == 30000 && held == 120000 && again == 30000 ? "(OK: " : "(BUG: ") +
                       "putting an item on starts 30 s and never shortens a longer cooldown)";
            }

        private:
            static constexpr uint32 kEnergyCloak = 9397;
            static constexpr uint32 kReplenishMana = 5405;
        };
    }

    void RegisterCooldownClockScenarios(Runner& r)
    {
        r.Register(new EngineCooldownClock());
        r.Register(new EngineCooldownLockout());
        r.Register(new EngineCooldownEquip());
    }
}
