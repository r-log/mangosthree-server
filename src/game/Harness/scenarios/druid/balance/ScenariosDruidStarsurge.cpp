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
#include "spells/SpellCooldownMgr.h"
#include "Utilities/WorldClock.h"

#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosDruidStarsurge.cpp
 * @brief Shooting Stars (2444) and Glyph of Starsurge (2445).
 */

namespace Harness
{
    namespace
    {
        /// What the two share: a Balance druid who casts Starsurge at a Camel that does not die of it.
        class DruidStarsurgeScenario : public DruidProofScenario
        {
        public:
            DruidStarsurgeScenario(char const* name, int order, char const* ownCategory)
                : DruidProofScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kStarsurge = 78674;
            static constexpr uint32 kCamelHealth = 1000000;

            bool TakesDamage() const override { return true; }      // the Camel he damages may swing at him

            std::vector<std::pair<uint32, uint32> > Talents() const override { return TreeTalents(kBalance); }

            static void Steady(Creature& camel)
            {
                camel.SetMaxHealth(kCamelHealth);
                camel.SetHealth(kCamelHealth);
            }

            /// His cooldowns of `spell` off and its cast at `target`, its hit roll answering `hit`.
            static void Surge(Player& p, Unit& target, uint32 spell, bool triggered,
                              Combat::ForcedOutcome hit = Combat::ForcedOutcome::Hit)
            {
                ReadyCast(p, spell);
                DropForced();
                Force(p, Combat::ForcedRoll::MagicHit, hit);
                p.CastSpell(&target, spell, triggered);
            }
        };

        /**
         * S2444 `druid-shooting-stars`: a level 85 night elf druid of the Balance tree with Shooting Stars (93399) on
         * him. A cast Starsurge (78674), which starts its cooldown; a Moonfire (8921) whose first tick is forced to
         * proc; then, the cooldown cleared by hand, a Starsurge; then, the buff taken off by hand, a Moonfire, and one
         * second later a Starsurge that casts for 2 s while the Moonfire's forced tick lands.
         *
         * `reset=<whether the proc left no cooldown of Starsurge>,left=<whether he still holds 93400 after the second
         * Starsurge>,underway=<whether he holds 93400 after the Starsurge under way>,ready=<whether that Starsurge left
         * no cooldown>`. OK at `reset=yes,left=no,underway=yes,ready=yes`. BUG on a tree with no rule for the proc:
         * `reset=no,left=yes,underway=yes,ready=no`.
         */
        class DruidShootingStars : public DruidStarsurgeScenario
        {
        public:
            DruidShootingStars() : DruidStarsurgeScenario("druid-shooting-stars", 2444, "druidShootingStars") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kStarsurge, kMoonfire }; }

            std::vector<Step> Steps() const override
            {
                // a cast Starsurge is read late enough for the Camel's swings to have pushed it back
                return { WaitRead(3500, 3300), WaitRead(2700, 2500), WaitRead(1500, 900), WaitRead(1000, 900),
                         WaitRead(3800, 3500) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 93399: 26 fields, fnv 6b09d98a
{ 93399, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 22 }, { "eff0.EffectSpellClassMask.Flags", 288230444873286354 }, { "eff0.EffectTriggerSpell", 93400 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 93400: 26 fields, fnv 7a121da8
{ 93400, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags2", 33554432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 78674: 72 fields, fnv 221ecc66
{ 78674, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1067265819 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 12 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 10 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 8921: 49 fields, fnv 1aa220b6
{ 8921, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1043878380 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1043878380 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 86605: 26 fields, fnv c9a1ca96
{ 86605, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || !p || !camel)
                {
                    return;
                }
                bool const cooling = p->Casting().GetSpellCooldownMgr().HasSpellCooldown(kStarsurge, WorldClock::NowUnixMs());
                if (atRead)
                {
                    st.seen[k].reads["cooling"] = cooling ? 1 : 0;
                    st.seen[k].reads["buff"] = Holds(p, kBuff);
                    st.seen[k].reads["hits"] = HitsSince(m_rec, m_from, kStarsurge);
                    if (k == 1)
                    {
                        camel->Auras().RemoveAurasDueToSpell(kMoonfire);
                    }
                    return;
                }
                Steady(*camel);
                m_from = m_rec.Packets().size();
                switch (k)
                {
                    case 0:
                        p->CastSpell(p, kTalent, true);
                        DropForcedProcs();
                        ForceProcs(*p, kTalent, false);
                        Surge(*p, *camel, kStarsurge, false);
                        break;
                    case 1:
                    case 3:
                        p->Auras().RemoveAurasDueToSpell(kBuff);
                        DropForcedProcs();
                        ForceProc(*p, kTalent, true);
                        ForceProcs(*p, kTalent, false);
                        Surge(*p, *camel, kMoonfire, true);
                        break;
                    default:
                        st.seen[k].reads["held"] = Holds(p, kBuff);
                        Surge(*p, *camel, kStarsurge, false);
                        break;
                }
                st.seen[k].reads["staged"] = Holds(p, kTalent);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 5))
                {
                    return "BUG(staging: a step did not run)";
                }
                for (uint32 k = 0; k < 5; ++k)
                {
                    if (Kept(st, k, "staged") != 1)
                    {
                        return "INVALID(Shooting Stars did not hold)";
                    }
                }
                if (Kept(st, 0, "cooling") != 1 || Kept(st, 1, "buff") != 1 || Kept(st, 2, "held") != 1 ||
                    Kept(st, 2, "hits") != 1 || Kept(st, 4, "hits") != 1)
                {
                    return "INVALID(no cooldown ran, a proc did not land or a Starsurge did not hit)";
                }
                std::string const value = std::string("reset=") + Word(Kept(st, 1, "cooling") == 0) + ",left=" +
                                          Word(Kept(st, 2, "buff") == 1) + ",underway=" +
                                          Word(Kept(st, 4, "buff") == 1) + ",ready=" +
                                          Word(Kept(st, 4, "cooling") == 0);
                bool const ok = value == "reset=yes,left=no,underway=yes,ready=yes";
                return value + (ok ? "(OK: " : "(BUG: ") + "Shooting Stars ends Starsurge's cooldown and the next "
                       "Starsurge spends it, one already under way leaves it ready)";
            }

        private:
            static constexpr uint32 kMoonfire = 8921;
            static constexpr uint32 kTalent = 93399;
            static constexpr uint32 kBuff = 93400;

            size_t m_from = 0;
        };

        /**
         * S2445 `druid-glyph-of-starsurge`: a level 85 night elf druid of the Balance tree with Glyph of Starsurge
         * (62971) on him casts Starfall (48505), whose aura is then taken off so that no star falls, and three
         * Starsurges (78674): one that hits, one that misses, one that hits.
         *
         * `cut=<seconds off Starfall's cooldown by each>`. OK at `cut=5/0/5`; BUG on a tree with no rule for the
         * glyph: `cut=0/0/0`.
         */
        class DruidGlyphOfStarsurge : public DruidStarsurgeScenario
        {
        public:
            DruidGlyphOfStarsurge()
                : DruidStarsurgeScenario("druid-glyph-of-starsurge", 2445, "druidGlyphOfStarsurge") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kStarsurge, kStarfall }; }

            std::vector<Step> Steps() const override
            {
                return std::vector<Step>(kSteps, WaitRead(1500, 900));
            }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 62971: 26 fields, fnv 0214518b
{ 62971, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags2", 64 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 48505: 49 fields, fnv b5fceb27
{ 48505, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 23 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBonusCoefficient", 1040321610 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 50286 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 50286: 26 fields, fnv dd9361bf
{ 50286, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 50288 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 23 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 50288: 26 fields, fnv 1a79da54
{ 50288, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1048374673 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 78674: 72 fields, fnv 221ecc66
{ 78674, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1067265819 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 12 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 10 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 86605: 26 fields, fnv c9a1ca96
{ 86605, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || !p || !camel)
                {
                    return;
                }
                if (atRead)
                {
                    if (k == 0)
                    {
                        p->Auras().RemoveAurasDueToSpell(kStarfall);
                        st.seen[k].reads["end"] = End(*p);
                        return;
                    }
                    st.seen[k].reads["cut"] = Kept(st, k, "before") - End(*p);
                    st.seen[k].reads["hits"] = HitsSince(m_rec, m_from, kStarsurge);
                    return;
                }
                Steady(*camel);
                if (k == 0)
                {
                    p->CastSpell(p, kGlyph, true);
                    ReadyCast(*p, kStarfall);
                    p->CastSpell(p, kStarfall, false);
                    return;
                }
                st.seen[k].reads["staged"] = Holds(p, kGlyph);
                st.seen[k].reads["before"] = End(*p);
                m_from = m_rec.Packets().size();
                Surge(*p, *camel, kStarsurge, true,
                      k == 2 ? Combat::ForcedOutcome::Miss : Combat::ForcedOutcome::Hit);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || Kept(st, 0, "end") <= 0)
                {
                    return "BUG(staging: a step did not run, or Starfall started no cooldown)";
                }
                for (uint32 k = 1; k < kSteps; ++k)
                {
                    if (Kept(st, k, "staged") != 1 || Kept(st, k, "hits") != (k == 2 ? 0 : 1))
                    {
                        return "INVALID(the glyph did not hold, or a Starsurge did not hit or miss as armed)";
                    }
                }
                std::string const value = "cut=" + Slashed({ Kept(st, 1, "cut"), Kept(st, 2, "cut"),
                                                             Kept(st, 3, "cut") });
                return value + (value == "cut=5/0/5" ? "(OK: " : "(BUG: ") +
                       "a Starsurge that hits takes 5 s off Starfall's cooldown)";
            }

        private:
            static constexpr uint32 kStarfall = 48505;
            static constexpr uint32 kGlyph = 62971;
            static constexpr size_t kSteps = 4;

            size_t m_from = 0;

            /// The second at which his cooldown of Starfall ends; 0 when none runs.
            static int64 End(Player& p)
            {
                SpellCooldowns const& stored = p.Casting().GetSpellCooldownMgr().GetSpellCooldownMap();
                SpellCooldowns::const_iterator itr = stored.find(kStarfall);
                return itr == stored.end() ? 0 : int64(itr->second.endMs) / 1000;
            }
        };
    }

    void RegisterDruidStarsurgeScenarios(Runner& r)
    {
        r.Register(new DruidShootingStars());
        r.Register(new DruidGlyphOfStarsurge());
    }
}
