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

#include "Harness/scenarios/warrior/WarriorScenarioHelpers.h"
#include "Utilities/WorldClock.h"

#include <ctime>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarriorHeroicFury.cpp
 * @brief The scenario of Heroic Fury (1934): the root it removes, the snare it leaves, Intercept's cooldown it resets
 * and its own cooldown.
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of Heroic Fury (60970), Intercept (20252) and its stun (20253), the Camel's Frost Nova
        /// (122) and Hamstring (1715), as prints.py writes them from the client data, besides the Fury path's
        /// (FuryPathPrints, which holds Heroic Fury: printed once).
        std::vector<SpellPrint> const& HeroicFuryPrints()
        {
            static std::vector<SpellPrint> const prints = FuryPathPrints(
            {
// 60970: 26 fields, fnv 99e621e0
{ 60970, { { "eff0.present", 0 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 77 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 7 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 20252: 49 fields, fnv 473bb6be
{ 20252, { { "eff0.present", 1 }, { "eff0.Effect", 96 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 20253 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 20253: 49 fields, fnv 783ac60a
{ 20253, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 12 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 122: 49 fields, fnv 2ec0d9e1
{ 122, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 18 }, { "eff0.EffectBonusCoefficient", 1044750795 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.EffectRadiusIndex_1", 32 }, { "eff0.EffectRealPointsPerLevel", 1056964608 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 26 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 7 }, { "eff1.EffectRadiusIndex_1", 32 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 1715: 26 fields, fnv 5ca4e43e
{ 1715, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1934 `warrior-heroic-fury`: a level 85 human warrior in Berserker Stance staged as a Fury warrior
         * (FuryPath(), which holds Heroic Fury, 60970), Intercept (20252) in his kit, a level 81 Camel kCamelYards
         * yards ahead (as 1816 stages it, so that Intercept's stun cannot miss). Heroic Fury (cooldown 30000 ms, effect
         * 2 only: a root immunity of 100 ms that removes the roots on him, Attr Ex 0x8000) is read in three steps, each
         * a wait whose act is:
         *  1. his Intercept at the Camel, as 1816 casts it (his rage at its maximum, the area of his landing planned):
         *     the cooldown it stores (category 1158, 30000 ms less the 10000 of Skirmisher rank 2, which the path
         *     holds: 20000) read from the stored entry against the clock read before and after the cast, and Intercept
         *     on cooldown;
         *  2. the Camel's Frost Nova (122) at him (EnemyCastsAt: the Camel made hostile for the cast, its hit made
         *     certain): he is rooted; then its Hamstring (1715): he is snared. Heroic Fury is cast after both, never
         *     inside its own 100 ms, where a Frost Nova would miss as IMMUNE2 (8);
         *  3. his Heroic Fury at himself by the cast handler (its cooldown and the global cooldown taken off first):
         *     the root is gone, the Hamstring snare (mechanic 11, not 7) stands, Intercept's cooldown is off (its
         *     stored entry removed on the immunity's apply: `SpellAuraControl.cpp`), and Heroic Fury's own 30000 ms are
         *     stored.
         *
         * `heroicFury`: `before=<Frost Nova held>/<Hamstring held>/<Intercept's stored ms>/<Intercept on
         * cooldown>,after=<Frost Nova held>/<Hamstring held>/<Intercept on cooldown>/<Heroic Fury held>,own=<Heroic
         * Fury's stored ms>`. OK at `before=1/1/20000/1,after=0/1/0/1,own=30000` on both trees (the root removal and
         * the Intercept reset are the engine's own and WR23 keeps them where they are).
         */
        class WarriorHeroicFury : public WarriorFuryScenario
        {
        public:
            WarriorHeroicFury() : WarriorFuryScenario("warrior-heroic-fury", 1934, "heroicFury") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kIntercept }; }
            float TargetDistance() const override { return kCamelYards; }
            uint32 TargetLevel() const override { return kCamelLevel; }
            bool TakesDamage() const override { return true; }

            void AfterStage(Player& p) override
            {
                EnterStance(p, kBerserkerStance);
                SetRage(p, kMaxRage);
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps(kSteps);
                steps[kStage] = Wait(kShortMs);
                for (uint32 k = kIntercepts; k < kSteps; ++k)
                {
                    steps[k] = Wait(kStepMs);
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return HeroicFuryPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                switch (k)
                {
                    case kStage:
                        reads["level"] = int64(camel->getLevel());
                        break;
                    case kIntercepts:
                    {
                        SetRage(*p, kMaxRage);
                        ReadyAgain(*p, kIntercept);
                        PlanExploration(st, camel->Where().X(), camel->Where().Y(), camel->Where().Z());
                        int64 const before = WorldClock::NowUnixMs();
                        reads["cast"] = int64(CastAsHandler(p, kIntercept, camel, uint8(k + 1)));
                        int64 const after = WorldClock::NowUnixMs();
                        reads["interceptMs"] = StoredCooldownMsOf(*p, kIntercept, before, after, kInterceptSeconds);
                        reads["interceptOn"] = p->HasSpellCooldown(kIntercept) ? 1 : 0;
                        m_rec.Note("his Intercept at the Camel: cast " + std::to_string(reads["cast"]) + ", stored " +
                                   std::to_string(reads["interceptMs"]) + " ms, on cooldown " + std::to_string(reads["interceptOn"]));
                        break;
                    }
                    case kRoots:
                        EnemyCastsAt(*camel, *p, kFrostNova);
                        reads["rooted"] = Holds(p, kFrostNova);
                        EnemyCastsAt(*camel, *p, kHamstring);
                        reads["snared"] = Holds(p, kHamstring);
                        reads["interceptOn"] = p->HasSpellCooldown(kIntercept) ? 1 : 0;
                        m_rec.Note("the Camel's Frost Nova on him: " + HolderOf(p, kFrostNova) + "; its Hamstring: " + HolderOf(p, kHamstring) +
                                   "; Intercept on cooldown " + std::to_string(reads["interceptOn"]));
                        break;
                    default:
                    {
                        ReadyAgain(*p, kHeroicFury);
                        int64 const before = WorldClock::NowUnixMs();
                        reads["cast"] = int64(CastAsHandler(p, kHeroicFury, p, uint8(k + 1)));
                        int64 const after = WorldClock::NowUnixMs();
                        reads["rootedAfter"] = Holds(p, kFrostNova);
                        reads["snaredAfter"] = Holds(p, kHamstring);
                        reads["interceptOn"] = p->HasSpellCooldown(kIntercept) ? 1 : 0;
                        reads["furyHeld"] = Holds(p, kHeroicFury);
                        reads["ownMs"] = StoredCooldownMsOf(*p, kHeroicFury, before, after, kHeroicFurySeconds);
                        m_rec.Note("his Heroic Fury: cast " + std::to_string(reads["cast"]) + ", Frost Nova " + HolderOf(p, kFrostNova) +
                                   ", Hamstring " + HolderOf(p, kHamstring) + ", Intercept on cooldown " + std::to_string(reads["interceptOn"]) +
                                   ", Heroic Fury's own cooldown stored " + std::to_string(reads["ownMs"]) + " ms");
                        break;
                    }
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                auto read = [&st](uint32 k, char const* name) { return std::to_string(Kept(st, k, name)); };
                std::string const value = "before=" + read(kRoots, "rooted") + "/" + read(kRoots, "snared") + "/" + read(kIntercepts, "interceptMs") +
                                          "/" + read(kIntercepts, "interceptOn") + ",after=" + read(kFury, "rootedAfter") + "/" +
                                          read(kFury, "snaredAfter") + "/" + read(kFury, "interceptOn") + "/" + read(kFury, "furyHeld") +
                                          ",own=" + read(kFury, "ownMs");
                bool const staged = Kept(st, kStage, "level") == kCamelLevel && Kept(st, kRoots, "interceptOn") == 1 &&
                                    Kept(st, kIntercepts, "cast") == kIntercept && Kept(st, kFury, "cast") == kHeroicFury;
                if (!staged)
                {
                    return "INVALID(the Camel was not at the level the scenario needs, a cast was not taken by the spellbook, or Intercept was not on "
                           "cooldown when the Camel cast: " + value + ")";
                }
                std::string const want = "before=1/1/" + std::to_string(kInterceptSeconds * 1000) + "/1,after=0/1/0/1,own=" +
                                         std::to_string(kHeroicFurySeconds * 1000);
                bool const ok = value == want;
                std::string const detail =
                    "Heroic Fury removes the root (Frost Nova) and leaves the snare (Hamstring), resets Intercept's cooldown (30 s less "
                    "Skirmisher's 10 s, category 1158) and stores its own 30 s";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The steps, in order.
            enum : uint32
            {
                kStage, kIntercepts, kRoots, kFury,
                kSteps
            };

            static constexpr uint32 kIntercept = 20252;
            static constexpr uint32 kFrostNova = 122;
            static constexpr uint32 kHamstring = 1715;
            static constexpr uint32 kHeroicFury = 60970;
            /// Intercept's category cooldown (1158, 30000 ms) less Skirmisher rank 2's 10000, and Heroic Fury's own
            /// (30000 ms), in whole seconds.
            static constexpr int64 kInterceptSeconds = 20;
            static constexpr int64 kHeroicFurySeconds = 30;
            static constexpr uint32 kMaxRage = 1000;
            /// The Camel stands where 1816 puts it, four levels below him, so that Intercept's stun (a magic spell)
            /// cannot miss.
            static constexpr float kCamelYards = 20.0f;
            static constexpr uint32 kCamelLevel = 81;
            static constexpr uint32 kShortMs = 500;
            static constexpr uint32 kStepMs = 2500;
        };
    }

    void RegisterWarriorHeroicFuryScenarios(Runner& r)
    {
        r.Register(new WarriorHeroicFury());
    }
}
