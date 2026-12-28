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

#include "Harness/scenarios/deathknight/pets/DeathKnightGhoulScalingHelpers.h"
#include "data/dbc/DBCStores.h"
#include "spells/SpellScriptQueries.h"
#include "entities/unit/UnitCombat.h"
#include "entities/unit/UnitAuras.h"
#include "combat/ThreatManager.h"

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosDeathKnightArmyOfTheDead.cpp
 * @brief Army of the Dead: the eight ghouls, their numbers and the damage the channelling knight takes (2285), and
 * their taunt (2286).
 */

namespace Harness
{
    namespace
    {
        /// What the two Army scenarios share: the channel, its ghouls and their end.
        class DeathKnightArmyScenario : public DeathKnightProofScenario
        {
        public:
            DeathKnightArmyScenario(char const* name, int order, char const* ownCategory)
                : DeathKnightProofScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kArmy = 42650;
            static constexpr uint32 kArmyGhoul = 24207;

            std::vector<uint32> KitSpells() const override { return { kArmy }; }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> const own =
                {
// 42650: 72 fields, fnv 7d0fe6ce
{ 42650, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 23 }, { "eff0.EffectAuraPeriod", 500 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 42651 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 87 }, { "eff1.EffectBasePoints", -50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 77 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 42651: 49 fields, fnv 11e37deb
{ 42651, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 18 }, { "eff0.ImplicitTarget_0", 72 }, { "eff1.present", 1 }, { "eff1.Effect", 28 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 24207 }, { "eff1.EffectMiscValue_1", 687 }, { "eff1.EffectRadiusIndex_0", 36 }, { "eff1.ImplicitTarget_0", 86 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 43263: 49 fields, fnv e02cd1d8
{ 43263, { { "eff0.present", 1 }, { "eff0.Effect", 114 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 18 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 63 }, { "eff1.EffectBasePoints", 1100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 18 }, { "eff1.EffectRealPointsPerLevel", 1103626240 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 56222: 49 fields, fnv f85d673f
{ 56222, { { "eff0.present", 1 }, { "eff0.Effect", 114 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 11 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 110474: 49 fields, fnv fa8c4885
{ 110474, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 290 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 123 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 126 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 54566: 72 fields, fnv 7318f286
{ 54566, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 29 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 29 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 13 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 126 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 51996: 72 fields, fnv b46333f1
{ 51996, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 193 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 77 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 1 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 61697: 72 fields, fnv d6871f75
{ 61697, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 77 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 10 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                };
                return DeathKnightPrints(own);
            }

            /// His living Army ghouls.
            static std::vector<Pet*> Army(Player& p)
            {
                std::vector<Pet*> found;
                p.CallForAllControlledUnits([&found](Unit* unit)
                {
                    Pet* pet = unit->GetEntry() == kArmyGhoul && unit->IsAlive()
                                   ? unit->GetMap()->GetPet(unit->GetObjectGuid())
                                   : NULL;
                    if (pet)
                    {
                        found.push_back(pet);
                    }
                }, CONTROLLED_GUARDIANS);
                return found;
            }

            /// Army of the Dead cast as the client's handler casts it, its cooldown and runes made ready.
            void Summon(Player& p, uint32 k)
            {
                ReadyAgain(p, kArmy);
                ReadyRunes(p);
                CastAsHandler(&p, kArmy, &p, uint8(k + 1));
            }

            /// Every Army ghoul unsummoned.
            static void EndArmy(Player& p)
            {
                for (Pet* ghoul : Army(p))
                {
                    ghoul->Unsummon(PET_SAVE_AS_DELETED, &p);
                }
            }
        };

        /**
         * S2285 `deathknight-army`: Army of the Dead with his dodge set to 20 and his parry to 10. During the channel a
         * blow of 10000 is reckoned on him; after it the ghouls are counted, their first and last summon told apart by
         * the time they have left, and their level and health read.
         *
         * `ghouls=<count>,span=<ms from the first to the last>,level=<theirs>,health=<all fit the Risen Ghoul's numbers
         * from his stamina>,taken=<of 10000>`. OK at `ghouls=8,span=3500,level=85,health=fits,taken=7000`; with no
         * handler the health does not fit and he takes 5000 (the data's -50).
         */
        class DeathKnightArmy : public DeathKnightArmyScenario
        {
        public:
            DeathKnightArmy() : DeathKnightArmyScenario("deathknight-army", 2285, "deathknightArmy") {}

        protected:
            std::vector<Step> Steps() const override { return { WaitRead(2500, 2000), WaitRead(4000, 3000) }; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!p || !camel || !Mark(st, k, atRead))
                {
                    return;
                }
                if (!atRead)
                {
                    if (k == 0)
                    {
                        p->SetFloatValue(PLAYER_DODGE_PERCENTAGE, 20.0f);
                        p->SetFloatValue(PLAYER_PARRY_PERCENTAGE, 10.0f);
                        Summon(*p, k);
                    }
                    return;
                }
                if (k == 0)
                {
                    m_taken = p->Combat().MeleeDamageBonusTaken(camel, 10000, BASE_ATTACK);
                    return;
                }
                std::vector<Pet*> const ghouls = Army(*p);
                m_count = uint32(ghouls.size());
                int32 least = 0;
                int32 most = 0;
                bool health = !ghouls.empty();
                uint32 level = 0;
                for (Pet* ghoul : ghouls)
                {
                    int32 const left = ghoul->GetDuration();
                    least = least ? std::min(least, left) : left;
                    most = std::max(most, left);
                    health = health && ghoul->GetMaxHealth() == ExpectedGhoulHealth(*p, 0.0);
                    level = ghoul->getLevel();
                }
                m_span = uint32(most - least + 50) / 100 * 100;
                m_level = level;
                m_health = health;
                EndArmy(*p);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                std::string const value = "ghouls=" + std::to_string(m_count) + ",span=" + std::to_string(m_span) +
                                          ",level=" + std::to_string(m_level) + ",health=" +
                                          (m_health ? "fits" : "no") + ",taken=" + std::to_string(m_taken);
                bool const ok = m_count == 8 && m_span == 3500 && m_level == 85 && m_health && m_taken == 7000;
                std::string const detail = "eight ghouls of his level and numbers come, and he takes less "
                                           "damage by his dodge and parry while he channels";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr size_t kSteps = 2;

            uint32 m_count = 0;
            uint32 m_span = 0;
            uint32 m_level = 0;
            uint32 m_taken = 0;
            bool m_health = false;
        };

        /**
         * S2286 `deathknight-army-taunt`: the Camel (made hostile) and a world boss (47120, eight yards to its side),
         * each attacking a friend who has ten million threat on it. The knight attacks the Camel and calls the Army;
         *
         * two seconds in he turns to the boss, so that the later ghouls take it. The creature's victim is read two seconds
         * in, while its first taunt stands (when the taunt ends the friend keeps it, the ghoul not being ten percent
         * above him on the threat list); the boss's at the end of the channel.
         *
         * `creature=<ghoul or mate>,boss=<ghoul, mate or taunted>`. OK at `creature=ghoul,boss=mate` with a ghoul on the
         * boss; with no taunt both read `mate`. The boss reads `taunted` when it carries a taunt aura or a ghoul has as
         * much threat on it as the friend, which only a taunt gives.
         */
        class DeathKnightArmyTaunt : public DeathKnightArmyScenario
        {
        public:
            DeathKnightArmyTaunt() : DeathKnightArmyScenario("deathknight-army-taunt", 2286, "deathknightArmyTaunt") {}

            bool TakesDamage() const override { return true; }

        protected:
            std::vector<Step> Steps() const override { return { WaitRead(2500, 2000), WaitRead(5000, 4000) }; }

            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { std::make_pair(0.0f, 8.0f) };
            }

            std::pair<uint32, uint32> ExtraTarget(size_t /*camel*/) const override
            {
                return std::make_pair(kWorldBoss, kBossLevel);
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!p || !camel || !Mark(st, k, atRead) || st.targets.size() < 2)
                {
                    return;
                }
                Creature* boss = p->GetMap()->GetCreature(st.targets[1]);
                if (!boss)
                {
                    return;
                }
                if (!atRead)
                {
                    if (k == 0)
                    {
                        Player* mate = FriendCaster(CLASS_WARRIOR);
                        if (!mate)
                        {
                            m_rec.Note("no friend");
                            return;
                        }
                        m_mate = mate->GetObjectGuid();
                        mate->SetMaxHealth(kMateHealth);
                        mate->SetHealth(kMateHealth);
                        camel->setFaction(kHostileCasterFaction);
                        Hold(*camel, *mate);
                        Hold(*boss, *mate);
                        m_rec.Note(std::string("he attacks the creature: ") + Word(p->Combat().Attack(camel, false)));
                        Summon(*p, k);
                    }
                    else
                    {
                        m_rec.Note(std::string("he turns to the boss: ") + Word(p->Combat().Attack(boss, false)));
                    }
                    return;
                }
                if (k == 0)
                {
                    m_creature = VictimName(*camel);
                    return;
                }
                m_boss = VictimName(*boss);
                bool taunted = !boss->Auras().GetAurasByType(SPELL_AURA_MOD_TAUNT).empty();
                for (Pet* ghoul : Army(*p))
                {
                    m_bossTaken = m_bossTaken || ghoul->getVictim() == boss;
                    taunted = taunted || boss->Combat().GetThreatManager().getThreat(ghoul) >= kMateThreat;
                }
                if (taunted)
                {
                    m_boss = "taunted";
                }
                EndArmy(*p);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                std::string const value = "creature=" + m_creature + ",boss=" + m_boss;
                bool const ok = m_creature == "ghoul" && m_boss == "mate" && m_bossTaken;
                std::string const detail = std::string("the Army taunts what is no boss; a ghoul fights the boss: ") +
                                           Word(m_bossTaken);
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr size_t kSteps = 2;
            static constexpr uint32 kWorldBoss = 47120;             ///< Argaloth: rank boss, no script
            static constexpr uint32 kBossLevel = 88;
            static constexpr uint32 kCreatureHealth = 50000000;
            static constexpr uint32 kMateHealth = 10000000;
            static constexpr float kMateThreat = 10000000.0f;

            /// `creature` given its own AI back and made to fight `mate`, its blows of 1.
            static void Hold(Creature& creature, Player& mate)
            {
                creature.AIM_Initialize();
                creature.SetMaxHealth(kCreatureHealth);
                creature.SetHealth(kCreatureHealth);
                CamelDamage(creature, 1);
                creature.Combat().AddThreat(&mate, kMateThreat);
                creature.Combat().SetInCombatWith(&mate);
                mate.Combat().SetInCombatWith(&creature);
                creature.Combat().Attack(&mate, false);
                creature.SelectHostileTarget();
            }

            /// `ghoul`, `mate`, `other` or `none`: whom `creature` fights.
            std::string VictimName(Creature& creature) const
            {
                creature.SelectHostileTarget();
                Unit const* victim = creature.getVictim();
                if (!victim)
                {
                    return "none";
                }
                if (victim->GetObjectGuid() == m_mate)
                {
                    return "mate";
                }
                return victim->GetEntry() == kArmyGhoul ? "ghoul" : "other";
            }

            ObjectGuid m_mate;
            bool m_bossTaken = false;
            std::string m_creature = "none";
            std::string m_boss = "none";
        };
    }

    namespace
    {
        /**
         * S3733 `deathknight-army-avoidance`: Army of the Dead, then the share of an area attack a ghoul takes, of the
         * Camel's and of the knight's own, read by call.
         *
         * `army=<camel>/<his>`, percents. OK at `army=10/100`: creatures' area damage is cut to a tenth, a player's is
         * not. BUG where the ghouls hold no avoidance: `army=100/100`.
         */
        class DeathKnightArmyAvoidance : public DeathKnightArmyScenario
        {
        public:
            DeathKnightArmyAvoidance()
                : DeathKnightArmyScenario("deathknight-army-avoidance", 3733, "deathknightArmyAvoidance") {}

        protected:
            std::vector<Step> Steps() const override { return { WaitRead(6000, 5000) }; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!p || !camel || !Mark(st, k, atRead))
                {
                    return;
                }
                if (!atRead)
                {
                    Summon(*p, k);
                    return;
                }
                std::vector<Pet*> const ghouls = Army(*p);
                if (!ghouls.empty())
                {
                    m_army = std::to_string(AreaTaken(*ghouls.front(), *camel)) + "/" +
                             std::to_string(AreaTaken(*ghouls.front(), *p));
                }
                EndArmy(*p);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1))
                {
                    return "BUG(a step did not run)";
                }
                std::string const value = "army=" + m_army;
                bool const ok = m_army == "10/100";
                return value + (ok ? "(OK: " : "(BUG: ") + "a tenth of a creature's area damage, a player's whole)";
            }

        private:
            /// The percent of an area attack's damage (Arcane Explosion 1449) of `caster` that `victim` takes.
            static int32 AreaTaken(Unit& victim, Unit const& caster)
            {
                SpellEntry const* blast = sSpellStore.LookupEntry(1449);
                return blast ? int32(Spells::DamageTakenMultiplier(victim, caster, *blast) * 100.0f + 0.5f) : -1;
            }

            std::string m_army = "none";
        };
    }

    void RegisterDeathKnightArmyOfTheDeadScenarios(Runner& r)
    {
        r.Register(new DeathKnightArmy());
        r.Register(new DeathKnightArmyTaunt());
        r.Register(new DeathKnightArmyAvoidance());
    }
}
