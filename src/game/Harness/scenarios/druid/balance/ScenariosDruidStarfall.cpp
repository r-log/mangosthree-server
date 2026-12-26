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
#include "entities/creature/Creature.h"

#include <string>
#include <vector>

/**
 * @file ScenariosDruidStarfall.cpp
 * @brief Starfall: the enemies its stars fall on (2458) and what ends or holds it (2459).
 */

namespace Harness
{
    namespace
    {
        /// What both Starfall scenarios share: Starfall cast, the creatures put around him and the stars counted.
        class DruidStarfallScenario : public DruidProofScenario
        {
        public:
            DruidStarfallScenario(char const* name, int order, char const* ownCategory)
                : DruidProofScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kStarfall = 48505;
            static constexpr uint32 kWave = 50286;
            static constexpr uint32 kStar = 50288;
            static constexpr uint32 kRabbit = 721;                  ///< a critter
            static constexpr uint32 kCreatureHealth = 10000000;
            static constexpr float kYards = 10.0f;                  ///< where a creature in reach stands, ahead of him
            static constexpr float kAway = 70.0f;                   ///< beyond the 40 yards of a wave

            /// The fixture's Camel moved out of the reach of every wave.
            void CamelAway(Creature& camel)
            {
                float const y = P0.y - kAway;
                camel.NearTeleportTo(P0.x, y, Ground(P0.x, y, P0.z), camel.Where().Facing());
            }

            /// A creature of `entry` at `level` ahead of him, `side` yards to his side, that nothing kills.
            Creature* Stand(uint32 entry, uint32 level, float side)
            {
                float const x = P0.x + kYards;
                float const y = P0.y + side;
                Creature* creature = SpawnTarget(entry, level, x, y, Ground(x, y, P0.z), PlayerFacing());
                if (creature)
                {
                    creature->SetMaxHealth(kCreatureHealth);
                    creature->SetHealth(kCreatureHealth);
                }
                return creature;
            }

            /// `creature` has `enemy` on its threat list and is in combat with him.
            static void Fights(Creature& creature, Unit& enemy)
            {
                creature.Combat().AddThreat(&enemy, 100.0f);
                creature.Combat().SetInCombatWith(&enemy);
                enemy.Combat().SetInCombatWith(&creature);
            }

            static void CastStarfall(Player& p)
            {
                ReadyAgain(p, kStarfall);
                p.CastSpell(&p, kStarfall, true);
            }

            /// The stars that damaged `target` since packet `from`.
            static int64 StarsOn(Recorder const& log, size_t from, Unit const& target)
            {
                std::vector<Recorder::Seen> const& packets = log.Packets();
                int64 stars = 0;
                for (size_t i = from; i < packets.size(); ++i)
                {
                    Trace::SpellDamageLog hit;
                    if (packets[i].opcode == SMSG_SPELLNONMELEEDAMAGELOG && !packets[i].payload.empty() &&
                        Trace::ReadSpellDamageLog(&packets[i].payload[0], packets[i].payload.size(), hit) &&
                        hit.spell == kStar && hit.target == target.GetObjectGuid().GetRawValue())
                    {
                        ++stars;
                    }
                }
                return stars;
            }
        };

        /**
         * S2458 `druid-starfall-targets`: a level 85 night elf druid casts Starfall (48505) six times, each for three
         * waves and each with new creatures 10 yards ahead: a Camel that has him on its threat list; one that has his
         * group mate (a second druid) on it; an idle neutral one; one that has him on it and is under Polymorph (118,
         * his cast); a critter (a Rabbit, 721) with him on its list; and the first two together. The fixture's Camel
         * stands 70 yards off.
         *
         * `mine=<stars>,group=<stars>,idle=<stars>,held=<stars>,critter=<stars>,pair=<stars>/<stars>`. OK at
         * `mine=3,group=3,idle=0,held=0,critter=0,pair=3/3`: a star a wave on each of up to two enemies that fight him
         * or his group, none on an idle creature, a held one or a critter. BUG on a tree whose stars fall on any enemy
         * around: `mine=3,group=3,idle=3,held=3,critter=1,pair=3/3` (the Rabbit runs after the first star).
         */
        class DruidStarfallTargets : public DruidStarfallScenario
        {
        public:
            DruidStarfallTargets() : DruidStarfallScenario("druid-starfall-targets", 2458, "druidStarfallTargets") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return std::vector<Step>(kSteps, WaitRead(kEveryMs, kReadMs));
            }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 48505: 49 fields, fnv b5fceb27
{ 48505, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 23 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBonusCoefficient", 1040321610 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 50286 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 50286: 26 fields, fnv dd9361bf
{ 50286, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 50288 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 23 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 50288: 26 fields, fnv 1a79da54
{ 50288, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1048374673 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 118: 49 fields, fnv ffbe2272
{ 118, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 56 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 16372 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (!p || !camel)
                {
                    return;
                }
                if (atRead)
                {
                    std::vector<int64> stars;
                    for (Creature* creature : m_stood)
                    {
                        stars.push_back(StarsOn(m_rec, m_from, *creature));
                    }
                    st.seen[k].reads["stars"] = stars.empty() ? -1 : stars[0];
                    st.seen[k].reads["second"] = stars.size() < 2 ? -1 : stars[1];
                    p->Auras().RemoveAurasDueToSpell(kStarfall);
                    for (Creature* creature : m_stood)
                    {
                        creature->ForcedDespawn();
                    }
                    m_stood.clear();
                    if (k + 1 == kSteps)
                    {
                        GroupBreak(*p);
                    }
                    return;
                }
                if (k == 0)
                {
                    CamelAway(*camel);
                    p->Combat().m_modSpellHitChance += 100.0f;
                    m_mate = FriendCaster(CLASS_DRUID);
                }
                m_stood.clear();
                bool staged = m_mate != NULL;
                Creature* first = k == 4 ? Stand(kRabbit, 1, 0.0f) : Stand(kCamel, 85, k == 5 ? -5.0f : 0.0f);
                Creature* second = k == 5 ? Stand(kCamel, 85, 5.0f) : NULL;
                staged = staged && first && (k != 5 || second);
                if (staged)
                {
                    m_stood.push_back(first);
                    if (k == 3)
                    {
                        p->CastSpell(first, kPolymorph, true);
                        staged = first->Auras().HasAura(kPolymorph);
                    }
                    if (k == 1)
                    {
                        Fights(*first, *m_mate);
                    }
                    else if (k != 2)
                    {
                        Fights(*first, *p);
                    }
                    if (second)
                    {
                        m_stood.push_back(second);
                        Fights(*second, *m_mate);
                    }
                }
                st.seen[k].reads["staged"] = staged ? 1 : 0;
                m_from = m_rec.Packets().size();
                CastStarfall(*p);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                bool staged = AllStepsRan(st, kSteps);
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    staged = staged && Kept(st, k, "staged") == 1;
                }
                if (!staged)
                {
                    return "BUG(staging: a step did not run, a creature or the second druid was not spawned, or the "
                           "Polymorph did not land)";
                }
                std::string const value = "mine=" + std::to_string(Kept(st, 0, "stars")) +
                                          ",group=" + std::to_string(Kept(st, 1, "stars")) +
                                          ",idle=" + std::to_string(Kept(st, 2, "stars")) +
                                          ",held=" + std::to_string(Kept(st, 3, "stars")) +
                                          ",critter=" + std::to_string(Kept(st, 4, "stars")) +
                                          ",pair=" + std::to_string(Kept(st, 5, "stars")) + "/" +
                                          std::to_string(Kept(st, 5, "second"));
                bool const ok = value == "mine=3,group=3,idle=0,held=0,critter=0,pair=3/3";
                return value + (ok ? "(OK: " : "(BUG: ") + "stars fall only on enemies that fight him or his group, "
                       "no critter and none held by a control damage breaks)";
            }

        private:
            static constexpr uint32 kPolymorph = 118;
            static constexpr uint32 kEveryMs = 4000;
            static constexpr uint32 kReadMs = 3500;                 ///< after the third wave
            static constexpr size_t kSteps = 6;

            std::vector<Creature*> m_stood;
            Player* m_mate = NULL;
            size_t m_from = 0;
        };

        /**
         * S2459 `druid-starfall-ends`: a level 85 night elf druid with Apprentice Riding (33388) casts Starfall in
         * Moonkin Form and leaves the form; casts it and takes Cat Form, read 100 ms later; casts it and mounts
         * (Brown Horse, 458); and casts it at a Camel that fights him while a Hammer of Justice (853) stuns him.
         *
         * `leave=<stays|gone>,cat=<stays|gone>,mount=<stays|gone>,stunned=<stars>`. OK at
         * `leave=stays,cat=gone,mount=gone,stunned=0`. BUG on a tree that ends it only at the next star:
         * `leave=stays,cat=stays,mount=gone,stunned=0`.
         */
        class DruidStarfallEnds : public DruidStarfallScenario
        {
        public:
            DruidStarfallEnds() : DruidStarfallScenario("druid-starfall-ends", 2459, "druidStarfallEnds") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kRiding, kHorse }; }

            std::vector<Step> Steps() const override
            {
                return { WaitRead(kShortEveryMs, kShortReadMs), WaitRead(kShortEveryMs, kShortReadMs),
                         WaitRead(kMountEveryMs, kMountReadMs), WaitRead(kEveryMs, kReadMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 48505: 49 fields, fnv b5fceb27
{ 48505, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 23 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBonusCoefficient", 1040321610 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 50286 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 50286: 26 fields, fnv dd9361bf
{ 50286, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 50288 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 23 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 50288: 26 fields, fnv 1a79da54
{ 50288, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1048374673 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 768: 72 fields, fnv 1e7e342b
{ 768, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 23 }, { "eff2.EffectAuraPeriod", 5000 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 3025: 26 fields, fnv 1b2f1172
{ 3025, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 24858: 49 fields, fnv 3dcc313a
{ 24858, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 31 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 24905: 72 fields, fnv 16ff8bb9
{ 24905, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 137 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 3 }, { "eff1.EffectMiscValue_1", 8 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 79 }, { "eff2.EffectBasePoints", 10 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 72 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 24907: 26 fields, fnv f53b5ad7
{ 24907, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 65 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 33388: 49 fields, fnv 7598ba78
{ 33388, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff1.present", 1 }, { "eff1.Effect", 118 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 762 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 458: 26 fields, fnv 2242680f
{ 458, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 78 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 284 }, { "eff0.EffectMiscValue_1", 230 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 853: 26 fields, fnv 67da24d9
{ 853, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (!p || !camel)
                {
                    return;
                }
                if (atRead)
                {
                    if (k < 3)
                    {
                        st.seen[k].reads["held"] = Holds(p, kStarfall);
                        if (k == 2 && !p->IsMounted())
                        {
                            st.seen[k].reads["staged"] = 0;
                        }
                    }
                    else
                    {
                        st.seen[k].reads["held"] = m_creature ? StarsOn(m_rec, m_from, *m_creature) : -1;
                        p->Auras().RemoveAurasDueToSpell(kHammer);
                    }
                    p->Auras().RemoveAurasDueToSpell(kStarfall);
                    p->Auras().RemoveSpellsCausingAura(SPELL_AURA_MOUNTED);
                    EnterForm(*p, 0);
                    return;
                }
                bool staged = true;
                if (k == 0)
                {
                    CamelAway(*camel);
                    staged = EnterForm(*p, kMoonkin);
                    CastStarfall(*p);
                    staged = staged && Holds(p, kStarfall) && EnterForm(*p, 0);
                }
                else if (k == 1)
                {
                    CastStarfall(*p);
                    staged = Holds(p, kStarfall) && EnterForm(*p, kCat);
                }
                else if (k == 2)
                {
                    CastStarfall(*p);
                    staged = Holds(p, kStarfall) != 0;
                    p->CastSpell(p, kHorse, true);
                }
                else
                {
                    p->Combat().m_modSpellHitChance += 100.0f;
                    m_creature = Stand(kCamel, 85, 0.0f);
                    if (m_creature)
                    {
                        Fights(*m_creature, *p);
                        m_from = m_rec.Packets().size();
                        CastStarfall(*p);
                        EnemyCastsAt(*m_creature, *p, kHammer);
                    }
                    staged = m_creature && Holds(p, kStarfall) && Holds(p, kHammer);
                }
                st.seen[k].reads["staged"] = staged ? 1 : 0;
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                bool staged = AllStepsRan(st, kSteps);
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    staged = staged && Kept(st, k, "staged") == 1;
                }
                if (!staged)
                {
                    return "BUG(staging: a step did not run, or Starfall, a form, the mount or the stun did not land)";
                }
                std::string const value = std::string("leave=") + Stays(Kept(st, 0, "held")) +
                                          ",cat=" + Stays(Kept(st, 1, "held")) +
                                          ",mount=" + Stays(Kept(st, 2, "held")) +
                                          ",stunned=" + std::to_string(Kept(st, 3, "held"));
                bool const ok = value == "leave=stays,cat=gone,mount=gone,stunned=0";
                return value + (ok ? "(OK: " : "(BUG: ") + "an animal form or a mount ends Starfall at once, leaving "
                       "Moonkin Form does not, and no star falls while he is stunned)";
            }

        private:
            static constexpr uint32 kRiding = 33388;
            static constexpr uint32 kHorse = 458;
            static constexpr uint32 kHammer = 853;                  ///< a 6 s stun
            static constexpr uint32 kShortEveryMs = 600;
            static constexpr uint32 kShortReadMs = 100;             ///< before the first wave
            static constexpr uint32 kMountEveryMs = 2400;
            static constexpr uint32 kMountReadMs = 1900;            ///< the horse is a cast of 1.5 s, triggered or not
            static constexpr uint32 kEveryMs = 4000;
            static constexpr uint32 kReadMs = 3500;                 ///< after the third wave, the stun still on him
            static constexpr size_t kSteps = 4;

            Creature* m_creature = NULL;
            size_t m_from = 0;

            static char const* Stays(int64 held) { return held == 1 ? "stays" : "gone"; }
        };
    }

    void RegisterDruidStarfallScenarios(Runner& r)
    {
        r.Register(new DruidStarfallTargets());
        r.Register(new DruidStarfallEnds());
    }
}
