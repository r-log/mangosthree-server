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

#include "Harness/scenarios/deathknight/DeathKnightScenarioHelpers.h"
#include "entities/creature/Creature.h"
#include "entities/creature/Pet.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"
#include "maps/Map.h"

#include <algorithm>
#include <string>
#include <vector>

/**
 * @file ScenariosDeathKnightBloodworm.cpp
 * @brief Blood Parasite's bloodworm: what calls it and what it takes of the knight (2326), and its burst (2327).
 */

namespace Harness
{
    namespace
    {
        /// What the two scenarios share: the spells, the prints, the worms and their end.
        class DeathKnightBloodwormScenario : public DeathKnightProofScenario
        {
        public:
            DeathKnightBloodwormScenario(char const* name, int order, char const* ownCategory)
                : DeathKnightProofScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kBloodParasite = 49542;
            static constexpr uint32 kSummon = 50452;
            static constexpr uint32 kGorged = 81277;
            static constexpr uint32 kBurst = 81280;
            static constexpr uint32 kBloodStrike = 45902;
            static constexpr uint32 kDarkCommand = 56222;
            static constexpr uint32 kWorm = 28017;
            static constexpr uint32 kHealth = 100000;

            std::vector<uint32> KitSpells() const override { return { kBloodParasite, kBloodStrike, kDarkCommand }; }

            /// The burst heals him, and a taunted Camel may swing at him.
            bool Heals() const override { return true; }
            bool TakesDamage() const override { return true; }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> const own =
                {
// 49027: 26 fields, fnv ca19a3e8
{ 49027, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 231 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7252 }, { "eff0.EffectSpellClassMask.Flags", 8796093022208 }, { "eff0.EffectTriggerSpell", 50452 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 49542: 26 fields, fnv ca19a3e8
{ 49542, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 231 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7252 }, { "eff0.EffectSpellClassMask.Flags", 8796093022208 }, { "eff0.EffectTriggerSpell", 50452 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 50452: 26 fields, fnv e457e8d4
{ 50452, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 28017 }, { "eff0.EffectMiscValue_1", 713 }, { "eff0.ImplicitTarget_0", 53 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 50453: 26 fields, fnv 3b0eb9ae
{ 50453, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 81277 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 81277: 49 fields, fnv e54b8bb2
{ 81277, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 61 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 81280: 49 fields, fnv 1c942ce2
{ 81280, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 18 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 30 }, { "eff1.present", 1 }, { "eff1.Effect", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 45902: 72 fields, fnv e4565b32
{ 45902, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 260 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 80 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 125 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 25 }, { "eff2.EffectIndex", 2 } } },
// 56222: 49 fields, fnv f85d673f
{ 56222, { { "eff0.present", 1 }, { "eff0.Effect", 114 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 11 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                };
                return DeathKnightPrints(own);
            }

            /// His living worms' guids, oldest first.
            static std::vector<ObjectGuid> Worms(Player& p)
            {
                std::vector<ObjectGuid> found;
                for (Pet* worm : GuardiansOf(p, kWorm))
                {
                    found.push_back(worm->GetObjectGuid());
                }
                return found;
            }

            /// His living worm of `guid`; NULL when it is gone.
            static Pet* Worm(Player& p, ObjectGuid guid)
            {
                for (Pet* worm : GuardiansOf(p, kWorm))
                {
                    if (worm->GetObjectGuid() == guid)
                    {
                        return worm;
                    }
                }
                return NULL;
            }

            /// Every worm unsummoned.
            static void EndWorms(Player& p)
            {
                for (Pet* worm : GuardiansOf(p, kWorm))
                {
                    worm->Unsummon(PET_SAVE_AS_DELETED, &p);
                }
            }
        };

        /**
         * S2326 `deathknight-bloodworm`: Blood Parasite's second rank, its roll forced to land, his maximum health
         * 100000, his attack power set to 10000 by call, a two-hander. The new worms of: `white`, a landed white
         * swing; `soon`, another 1.5 s later; `strike`, a Blood Strike 6 s after that (a strike that puts no disease,
         * which would call a worm of its own); `taunt`, a Dark Command 6 s after that. Of the first worm: `health`, its
         * maximum health; `swing`, its swing time; `hit`, its damage field in thousandths of his attack power. Of the
         * newest worm: `gorged`, its stacks of Blood Gorged after one landed swing of it; `lives`, after every other
         * read, whether it takes 100 points of damage from the Camel and lives with exactly 100 less health.
         */
        class DeathKnightBloodworm : public DeathKnightBloodwormScenario
        {
        public:
            DeathKnightBloodworm()
                : DeathKnightBloodwormScenario("deathknight-bloodworm", 2326, "deathknightBloodworm") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { WaitRead(1500, kReadMs), WaitRead(6000, kReadMs), WaitRead(6000, kReadMs),
                         WaitRead(2000, kReadMs), WaitRead(2000, kReadMs) };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel || !Mark(st, k, atRead))
                {
                    return;
                }
                if (atRead)
                {
                    Read(*p, *camel, k);
                    return;
                }
                if (k == 0)
                {
                    m_staged = GiveTwoHander(*p) != NULL && StageMaxHealth(*p, kHealth) == kHealth &&
                               p->Auras().HasAura(kBloodParasite);
                    // one known attack power, which the worm takes its share of
                    p->SetInt32Value(UNIT_FIELD_ATTACK_POWER, kAttackPower);
                    p->SetInt32Value(UNIT_FIELD_ATTACK_POWER_MOD_POS, 0);
                    p->SetFloatValue(UNIT_FIELD_ATTACK_POWER_MULTIPLIER, 0.0f);
                }
                p->SetHealth(p->GetMaxHealth());
                camel->SetHealth(camel->GetMaxHealth());
                if (k == kEvents)
                {
                    Gorge(*p, *camel);
                    return;
                }
                m_before = Worms(*p);
                DropForced();
                DropForcedProcs();
                ForceProcs(*p, kBloodParasite, true);
                size_t const from = m_rec.Packets().size();
                if (k < 2)
                {
                    Force(*p, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Hit);
                    p->Combat().AttackerStateUpdate(camel);
                    p->Combat().AttackStop();
                    m_made = m_made && SwingsSince(m_rec, from, *p) == 1;
                }
                else if (k == 2)
                {
                    ReadyCast(*p, kBloodStrike);
                    ArmStrike(*p, Combat::ForcedOutcome::Hit);
                    CastAsHandler(p, kBloodStrike, camel, uint8(k + 1));
                    m_made = m_made && HitsSince(m_rec, from, kBloodStrike) == 1;
                }
                else
                {
                    ReadyAgain(*p, kDarkCommand);
                    Force(*p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                    CastAsHandler(p, kDarkCommand, camel, uint8(k + 1));
                    m_made = m_made && CastsSince(m_rec, from, *p, kDarkCommand) == 1;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_staged || !m_made || !m_worm)
                {
                    return "INVALID(the stage, one of the four events or the worm's swing did not happen)";
                }
                std::string const value = "white=" + std::to_string(m_gained[0]) + ",soon=" +
                                          std::to_string(m_gained[1]) + ",strike=" + std::to_string(m_gained[2]) +
                                          ",taunt=" + std::to_string(m_gained[3]) + ",health=" +
                                          std::to_string(m_health) + ",swing=" + std::to_string(m_swing) + ",hit=" +
                                          std::to_string(m_hit) + ",gorged=" + std::to_string(m_gorged) +
                                          ",lives=" + m_lives;
                bool const ok = value == "white=1,soon=0,strike=1,taunt=0,health=24500,swing=1400,hit=50,gorged=1,"
                                         "lives=yes";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "swings and strikes call a worm, one every 5 s, with his numbers, and its hits gorge it)";
            }

        private:
            static constexpr size_t kSteps = 5;
            static constexpr uint32 kEvents = 4;
            static constexpr uint32 kReadMs = 1000;
            static constexpr int32 kAttackPower = 10000;

            /// The newest worm, its stacks cleared, lands one swing on the Camel.
            void Gorge(Player& p, Creature& camel)
            {
                std::vector<Pet*> const worms = GuardiansOf(p, kWorm);
                if (worms.empty())
                {
                    m_made = false;
                    return;
                }
                Pet& worm = *worms.back();
                worm.Auras().RemoveAurasDueToSpell(kGorged);
                DropForced();
                size_t const from = m_rec.Packets().size();
                Force(worm, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Hit);
                worm.Combat().AttackerStateUpdate(&camel);
                worm.Combat().AttackStop();
                m_made = m_made && SwingsSince(m_rec, from, worm) == 1;
                SpellAuraHolder const* gorged = worm.Auras().GetSpellAuraHolder(kGorged);
                m_gorged = gorged ? gorged->GetStackAmount() : 0;
            }

            /// The Camel deals the newest worm 100 points of damage: whether it lives with exactly that much less.
            void Strike(Player& p, Creature& camel)
            {
                std::vector<Pet*> const worms = GuardiansOf(p, kWorm);
                if (worms.empty())
                {
                    m_made = false;
                    return;
                }
                Pet& worm = *worms.back();
                uint32 const before = worm.GetHealth();
                camel.Combat().DealDamage(&worm, 100, NULL, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, NULL, false);
                m_lives = Word(worm.IsAlive() && worm.GetHealth() + 100 == before);
            }

            void Read(Player& p, Creature& camel, uint32 k)
            {
                if (k < kEvents)
                {
                    std::vector<ObjectGuid> const worms = Worms(p);
                    for (ObjectGuid const& guid : worms)
                    {
                        m_gained[k] += std::find(m_before.begin(), m_before.end(), guid) == m_before.end() ? 1u : 0u;
                    }
                    Pet* first = k == 0 && !worms.empty() ? Worm(p, worms.front()) : NULL;
                    if (first)
                    {
                        m_worm = true;
                        m_health = first->GetMaxHealth();
                        m_swing = uint32(first->GetFloatValue(UNIT_FIELD_BASEATTACKTIME));
                        float const perMille = first->GetFloatValue(UNIT_FIELD_MINDAMAGE) * 1000.0f;
                        m_hit = uint32(perMille / float(kAttackPower) + 0.5f);
                    }
                    p.Combat().AttackStop();
                    DropForced();
                    DropForcedProcs();
                    return;
                }
                Strike(p, camel);
                EndWorms(p);
            }

            std::vector<ObjectGuid> m_before;
            uint32 m_gained[kEvents] = {};
            uint32 m_health = 0;
            uint32 m_swing = 0;
            uint32 m_hit = 0;
            uint32 m_gorged = 0;
            std::string m_lives;
            bool m_staged = false;
            bool m_made = true;
            bool m_worm = false;
        };

        /**
         * S2327 `deathknight-bloodworm-burst`: worms that cannot swing, given three stacks of Blood Gorged by call, the
         * burst's roll forced to land. `heal`: what he gains from the burst at 50000 of 100000 health; `friend`: what a
         * friend beside him gains at half health, in thousandths of the worm's maximum health; `worm`: the worm after
         * it, `dead` with no health; `full`: a second worm with three stacks, everyone at full health and the roll
         * armed; `late`: what he gains from that worm's burst by the end of its 20 s, at 50000 health.
         */
        class DeathKnightBloodwormBurst : public DeathKnightBloodwormScenario
        {
        public:
            DeathKnightBloodwormBurst()
                : DeathKnightBloodwormScenario("deathknight-bloodworm-burst", 2327, "deathknightBloodworm") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { WaitRead(1500, 1000), WaitRead(2000, 1000), WaitRead(1500, 1000), WaitRead(1500, 1000),
                         WaitRead(22000, 21000) };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel || !Mark(st, k, atRead))
                {
                    return;
                }
                Player* mate = m_friend.IsEmpty() ? NULL : SpawnedPlayer(m_friend);
                if (atRead)
                {
                    Read(*p, mate, k);
                    return;
                }
                if (k == 0)
                {
                    mate = FriendCaster(CLASS_WARRIOR);
                    m_friend = mate ? mate->GetObjectGuid() : ObjectGuid();
                    m_staged = mate && StageMaxHealth(*p, kHealth) == kHealth;
                }
                if (!mate)
                {
                    return;
                }
                p->SetHealth(p->GetMaxHealth());
                mate->SetHealth(mate->GetMaxHealth());
                switch (k)
                {
                    case 0:
                    case 2:
                        Summon(*p, *camel);
                        break;
                    case 1:
                        p->SetHealth(kHealth / 2);
                        mate->SetHealth(mate->GetMaxHealth() / 2);
                        m_from = m_rec.Packets().size();
                        Gorge(*p);
                        break;
                    case 3:
                        Gorge(*p);
                        break;
                    default:
                        p->SetHealth(kHealth / 2);
                        m_from = m_rec.Packets().size();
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
                if (!m_staged || !m_made)
                {
                    return "INVALID(the friend, his health or a worm did not stand)";
                }
                std::string const value = "heal=" + std::to_string(m_heal) + ",friend=" + std::to_string(m_mate) +
                                          ",worm=" + m_after + ",full=" + m_full + ",late=" + std::to_string(m_late);
                bool const ok = value == "heal=3675,friend=150,worm=dead,full=alive,late=0";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "a gorged worm bursts when an ally near it is hurt, heals each and dies)";
            }

        private:
            static constexpr size_t kSteps = 5;

            /// The friend of guid `guid`; NULL when he is not held.
            Player* SpawnedPlayer(ObjectGuid guid)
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

            /// A new worm at the Camel that cannot swing, so that its stacks are the scenario's alone.
            void Summon(Player& p, Creature& camel)
            {
                p.CastSpell(&camel, kSummon, true);
                std::vector<Pet*> const worms = GuardiansOf(p, kWorm);
                m_made = m_made && worms.size() == 1;
                m_worm = worms.empty() ? ObjectGuid() : worms.back()->GetObjectGuid();
                if (!worms.empty())
                {
                    worms.back()->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PACIFIED);
                }
            }

            /// Three stacks on the worm by call, its burst's roll forced to land.
            void Gorge(Player& p)
            {
                Pet* worm = Worm(p, m_worm);
                if (!worm)
                {
                    m_made = false;
                    return;
                }
                m_wormHealth = worm->GetMaxHealth();
                DropForcedProcs();
                ForceProc(*worm, kBurst, true);
                for (uint32 n = 0; n < 3; ++n)
                {
                    worm->CastSpell(worm, kGorged, true);
                }
            }

            /// What the burst's heal logs since `m_from` gave `unit`, overheal left out.
            uint32 Gained(Unit const& unit) const
            {
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                uint32 gained = 0;
                for (size_t i = m_from; i < packets.size(); ++i)
                {
                    Trace::SpellHealLog log;
                    if (packets[i].opcode == SMSG_SPELLHEALLOG && !packets[i].payload.empty() &&
                        Trace::ReadSpellHealLog(&packets[i].payload[0], packets[i].payload.size(), log) &&
                        log.spell == kBurst && log.target == unit.GetObjectGuid().GetRawValue())
                    {
                        gained += log.heal - log.overheal;
                    }
                }
                return gained;
            }

            void Read(Player& p, Player* mate, uint32 k)
            {
                // a corpse the burst healed has health again
                Pet const* corpse = p.GetMap()->GetPet(m_worm);
                char const* const worm = Worm(p, m_worm) ? "alive" : corpse && corpse->GetHealth() ? "healed" : "dead";
                if (k == 1 && mate)
                {
                    m_heal = Gained(p);
                    m_mate = m_wormHealth ? uint32(uint64(Gained(*mate)) * 1000 / m_wormHealth) : 0;
                    m_after = worm;
                    // a worm that did not burst goes now, so that the second one is alone
                    EndWorms(p);
                }
                else if (k == 3)
                {
                    m_full = worm;
                }
                else if (k == 4)
                {
                    m_late = Gained(p);
                    // the worm's time must be over for the read to be of its whole life
                    m_made = m_made && !Worm(p, m_worm);
                    EndWorms(p);
                    DropForced();
                    DropForcedProcs();
                    GroupBreak(p);
                }
            }

            ObjectGuid m_friend;
            ObjectGuid m_worm;
            size_t m_from = 0;
            uint32 m_wormHealth = 0;
            uint32 m_heal = 0;
            uint32 m_mate = 0;
            uint32 m_late = 0;
            std::string m_after;
            std::string m_full;
            bool m_staged = false;
            bool m_made = true;
        };
    }

    void RegisterDeathKnightBloodwormScenarios(Runner& r)
    {
        r.Register(new DeathKnightBloodworm());
        r.Register(new DeathKnightBloodwormBurst());
    }
}
