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

#ifndef MANGOS_HARNESS_FORCEDSEAMS_H
#define MANGOS_HARNESS_FORCEDSEAMS_H

#include "StagedCasterScenario.h"
#include "combat/ForcedMeleeOutcome.h"
#include "combat/ForcedProcRoll.h"
#include "data/dbc/DBCStores.h"
#include "spells/pipeline/Spell.h"
#include "spells/SpellCooldownMgr.h"
#include "entities/unit/UnitCombat.h"

#include <algorithm>
#include <map>
#include <mutex>
#include <utility>
#include <vector>

/**
 * @file ForcedSeams.h
 * @brief What the staged melee fixtures share: the two stores behind the seams of combat/ForcedMeleeOutcome.h and
 * combat/ForcedProcRoll.h (ForcedOutcomes, ForcedProcs) and StagedMeleeServices, the class-free services that arm them
 * and read what they were asked. StagedWarriorScenario.h and StagedPaladinScenario.h each derive from
 * StagedCasterScenario and from StagedMeleeServices; the warrior's scenarios call the services as they always did
 * (StagedWarriorScenario::Force and the rest), and the paladin's as StagedPaladinScenario::Force.
 *
 * It names no spells/classes/ header and calls no class leaf, so that it builds on master as on the head.
 */

namespace Harness
{
    /**
     * The store behind the seam's source: the outcomes armed for an attacker and a roll kind, in the order they were
     * armed, each handed out once to the first roll that asks for its attacker and kind (the victim does not matter),
     * and a log of every ask by an attacker and a kind that was ever armed (the free roll after a use shows as an ask
     * that was not answered), each with the chance the roll told (AskedChance reads it). One lock guards it: the rolls
     * are made on the map's update.
     */
    class ForcedOutcomes
    {
    public:
        /// One ask of the seam by an attacker and a kind that was armed in this run.
        struct Asked
        {
            uint64 attacker = 0;
            Combat::ForcedRoll roll = Combat::ForcedRoll::WhiteSwing;
            bool answered = false;                      ///< a forced outcome was handed out
            Combat::ForcedOutcome outcome = Combat::ForcedOutcome::Hit;   ///< the one handed out, when answered
            int32 chance = -1;                          ///< the chance the roll told (hundredths of %); -1: none
        };

        /// Empties the store and sets the seam's source to it.
        static void Install()
        {
            Clear();
            Combat::SetForcedOutcomeSource(&Source);
        }

        /// Takes the source off the seam and empties the store.
        static void Remove()
        {
            Combat::SetForcedOutcomeSource(NULL);
            Clear();
        }

        /// Arms `outcome` for the next roll of kind `roll` by `attacker`.
        static void Arm(ObjectGuid attacker, Combat::ForcedRoll roll, Combat::ForcedOutcome outcome)
        {
            std::lock_guard<std::mutex> guard(Lock());
            Armed armed;
            armed.attacker = attacker.GetRawValue();
            armed.roll = roll;
            armed.outcome = outcome;
            ArmedList().push_back(armed);
            Seen().push_back(std::make_pair(armed.attacker, roll));
        }

        /// Drops every armed outcome that no roll took; the log stays.
        static void DropArmed()
        {
            std::lock_guard<std::mutex> guard(Lock());
            ArmedList().clear();
        }

        /// Drops the armed outcomes of `attacker` alone that no roll took; the others and the log stay.
        static void DropArmedOf(ObjectGuid attacker)
        {
            std::lock_guard<std::mutex> guard(Lock());
            std::vector<Armed>& armed = ArmedList();
            uint64 const raw = attacker.GetRawValue();
            armed.erase(std::remove_if(armed.begin(), armed.end(), [raw](Armed const& a) { return a.attacker == raw; }), armed.end());
        }

        /// How many armed outcomes no roll has taken.
        static uint32 Pending()
        {
            std::lock_guard<std::mutex> guard(Lock());
            return uint32(ArmedList().size());
        }

        /// How many asks the log holds.
        static size_t LogSize()
        {
            std::lock_guard<std::mutex> guard(Lock());
            return Log().size();
        }

        /// The asks logged from the `from`th on.
        static std::vector<Asked> LogFrom(size_t from)
        {
            std::lock_guard<std::mutex> guard(Lock());
            std::vector<Asked> out;
            for (size_t i = from; i < Log().size(); ++i)
            {
                out.push_back(Log()[i]);
            }
            return out;
        }

    private:
        struct Armed
        {
            uint64 attacker = 0;
            Combat::ForcedRoll roll = Combat::ForcedRoll::WhiteSwing;
            Combat::ForcedOutcome outcome = Combat::ForcedOutcome::Hit;
        };

        static std::mutex& Lock()
        {
            static std::mutex lock;
            return lock;
        }
        static std::vector<Armed>& ArmedList()
        {
            static std::vector<Armed> armed;
            return armed;
        }
        static std::vector<Asked>& Log()
        {
            static std::vector<Asked> log;
            return log;
        }
        /// The attackers and kinds armed in this run: only their asks are logged.
        static std::vector<std::pair<uint64, Combat::ForcedRoll> >& Seen()
        {
            static std::vector<std::pair<uint64, Combat::ForcedRoll> > seen;
            return seen;
        }

        static void Clear()
        {
            std::lock_guard<std::mutex> guard(Lock());
            ArmedList().clear();
            Log().clear();
            Seen().clear();
        }

        /// The seam's source: the first armed outcome of the attacker and the kind, taken out of the store.
        static bool Source(ObjectGuid attacker, ObjectGuid /*victim*/, Combat::ForcedRoll roll,
                           Combat::ForcedOutcome& outcome, int32 chance)
        {
            std::lock_guard<std::mutex> guard(Lock());
            uint64 const raw = attacker.GetRawValue();
            Asked asked;
            asked.attacker = raw;
            asked.roll = roll;
            asked.chance = chance;
            std::vector<Armed>& armed = ArmedList();
            for (size_t i = 0; i < armed.size(); ++i)
            {
                if (armed[i].attacker == raw && armed[i].roll == roll)
                {
                    outcome = armed[i].outcome;
                    asked.answered = true;
                    asked.outcome = armed[i].outcome;
                    armed.erase(armed.begin() + i);
                    break;
                }
            }
            if (std::find(Seen().begin(), Seen().end(), std::make_pair(raw, roll)) != Seen().end())
            {
                Log().push_back(asked);
            }
            return asked.answered;
        }
    };

    /**
     * The store behind the proc seam's source: the answers armed for an owner and an aura (landed or failed), in the order
     * they were armed, each handed out once to the first roll that asks for that owner and aura, and a log of every ask by
     * an owner and an aura that was ever armed (the roll after a use shows as an ask that was not answered, and drew).
     * One lock guards it: the rolls are made on the map's update.
     */
    class ForcedProcs
    {
    public:
        /// One ask of the seam by an owner and an aura that were armed in this run.
        struct Asked
        {
            uint64 owner = 0;
            uint32 aura = 0;
            bool answered = false;                      ///< a forced answer was handed out
            bool lands = false;                         ///< the one handed out, when answered
        };

        /// Empties the store and sets the seam's source to it.
        static void Install()
        {
            Clear();
            Combat::SetForcedProcSource(&Source);
        }

        /// Takes the source off the seam and empties the store.
        static void Remove()
        {
            Combat::SetForcedProcSource(NULL);
            Clear();
        }

        /// Arms `lands` for the next roll of the chance of `aura` held by `owner`.
        static void Arm(ObjectGuid owner, uint32 aura, bool lands)
        {
            std::lock_guard<std::mutex> guard(Lock());
            Armed armed;
            armed.owner = owner.GetRawValue();
            armed.aura = aura;
            armed.lands = lands;
            ArmedList().push_back(armed);
            Seen().push_back(std::make_pair(armed.owner, aura));
        }

        /// Drops every armed answer that no roll took; the log stays.
        static void DropArmed()
        {
            std::lock_guard<std::mutex> guard(Lock());
            ArmedList().clear();
        }

        /// How many armed answers no roll has taken.
        static uint32 Pending()
        {
            std::lock_guard<std::mutex> guard(Lock());
            return uint32(ArmedList().size());
        }

        /// How many asks the log holds.
        static size_t LogSize()
        {
            std::lock_guard<std::mutex> guard(Lock());
            return Log().size();
        }

        /// The asks logged from the `from`th on.
        static std::vector<Asked> LogFrom(size_t from)
        {
            std::lock_guard<std::mutex> guard(Lock());
            std::vector<Asked> out;
            for (size_t i = from; i < Log().size(); ++i)
            {
                out.push_back(Log()[i]);
            }
            return out;
        }

    private:
        struct Armed
        {
            uint64 owner = 0;
            uint32 aura = 0;
            bool lands = false;
        };

        static std::mutex& Lock()
        {
            static std::mutex lock;
            return lock;
        }
        static std::vector<Armed>& ArmedList()
        {
            static std::vector<Armed> armed;
            return armed;
        }
        static std::vector<Asked>& Log()
        {
            static std::vector<Asked> log;
            return log;
        }
        /// The owners and auras armed in this run: only their asks are logged.
        static std::vector<std::pair<uint64, uint32> >& Seen()
        {
            static std::vector<std::pair<uint64, uint32> > seen;
            return seen;
        }

        static void Clear()
        {
            std::lock_guard<std::mutex> guard(Lock());
            ArmedList().clear();
            Log().clear();
            Seen().clear();
        }

        /// The seam's source: the first armed answer of the owner and the aura, taken out of the store.
        static bool Source(ObjectGuid owner, uint32 aura, bool& lands)
        {
            std::lock_guard<std::mutex> guard(Lock());
            uint64 const raw = owner.GetRawValue();
            Asked asked;
            asked.owner = raw;
            asked.aura = aura;
            std::vector<Armed>& armed = ArmedList();
            for (size_t i = 0; i < armed.size(); ++i)
            {
                if (armed[i].owner == raw && armed[i].aura == aura)
                {
                    lands = armed[i].lands;
                    asked.answered = true;
                    asked.lands = armed[i].lands;
                    armed.erase(armed.begin() + i);
                    break;
                }
            }
            if (std::find(Seen().begin(), Seen().end(), std::make_pair(raw, aura)) != Seen().end())
            {
                Log().push_back(asked);
            }
            return asked.answered;
        }
    };

    /**
     * The class-free services of the staged melee fixtures, statics only: the forced outcomes and procs (Force,
     * ForceCleanHit, DropForced, EndForced, ForceProc, DropForcedProcs, ClearForced, AskedChance), a white swing made
     * and read (StrikeAt, StrikeRead), the Camel's damage and armor (CamelDamage, NoArmor), a unit's health
     * (StageMaxHealth), combat held (HoldInCombat), a cast made ready again (ReadyAgain) and the enemy's own cast at
     * the player (EnemyCastsAt, EnemyStartsCast, EnemyCastDone). Each acts on the units it is given and reads nothing
     * of a class's staging. The seams themselves are set by the fixture's Prepare (ForcedOutcomes::Install,
     * ForcedProcs::Install) and taken off by EndForced; a source with nothing armed answers none.
     */
    class StagedMeleeServices
    {
    public:
        /// Monster (FactionTemplate 14): hostile to players; the caster of EnemyCastsAt holds it for its cast alone.
        static constexpr uint32 kHostileCasterFaction = 14;

        /// What AskedChance answers when no ask of the attacker and the roll kind is in the log.
        static constexpr int32 kChanceNotAsked = -2;

        /// Arms `outcome` for the next roll of kind `roll` by `attacker`: the roll takes it once, then draws as it does.
        static void Force(Unit const& attacker, Combat::ForcedRoll roll, Combat::ForcedOutcome outcome)
        {
            ForcedOutcomes::Arm(attacker.GetObjectGuid(), roll, outcome);
        }

        /// Arms a hit, no block and no crit for the next special attack of `attacker`, so that a cast of its lands as a
        /// plain hit; whatever was armed and not taken is dropped first.
        static void ForceCleanHit(Unit const& attacker)
        {
            ForcedOutcomes::DropArmed();
            Force(attacker, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
            Force(attacker, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
            Force(attacker, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
        }

        /// Every armed outcome that no roll took dropped.
        static void DropForced() { ForcedOutcomes::DropArmed(); }

        /// The two seams taken off and the stores emptied; the scenario's Own calls it first.
        static void EndForced()
        {
            ForcedOutcomes::Remove();
            ForcedProcs::Remove();
        }

        /// Arms `lands` for the next roll of the chance of the aura `auraSpellId` held by `owner`: the roll takes it once,
        /// then draws as it does. A chance of 100 or more, or of 0 or less, never asks the seam and so spends nothing.
        static void ForceProc(Unit const& owner, uint32 auraSpellId, bool lands)
        {
            ForcedProcs::Arm(owner.GetObjectGuid(), auraSpellId, lands);
        }

        /// Every armed proc answer that no roll took dropped.
        static void DropForcedProcs() { ForcedProcs::DropArmed(); }

        /// Every armed melee outcome and every armed proc answer that no roll took dropped.
        static void ClearForced()
        {
            ForcedOutcomes::DropArmed();
            ForcedProcs::DropArmed();
        }

        /// A white swing of `p`'s `hand` at `victim` by call (UnitCombat::AttackerStateUpdate), and `p`'s own attack
        /// stopped after it. A swing that deals damage starts the auto-attack when `p` has no victim
        /// (UnitCombat::DealDamage, Attack), which swings again on the next tick (its own SMSG_ATTACKERSTATEUPDATE, its
        /// power, the Camel's health), so that a step reads a swing it did not make; the Camel's own AI is off
        /// (Scenario::Silence) and it never answers.
        static void StrikeAt(Player& p, Unit* victim, WeaponAttackType hand = BASE_ATTACK)
        {
            p.Combat().AttackerStateUpdate(victim, hand);
            p.Combat().AttackStop();
        }

        /// What one white swing by call did, read by StrikeRead.
        struct SwingRead
        {
            bool answered = false;                      ///< the seam handed the swing an armed outcome
            Combat::ForcedOutcome forced = Combat::ForcedOutcome::Hit;  ///< that outcome, when answered
            int64 damage = 0;                           ///< the health the victim lost to the swing
            int64 rage = 0;                             ///< the rage `p` gained by it, in tenths (0: none)
        };

        /// One white swing of `p`'s `hand` at `victim` by call (StrikeAt: `p`'s own attack stopped after it), read: the
        /// outcome the seam forced for it when one was armed (ForceHands with ForcedRoll::WhiteSwing arms both hands'),
        /// the damage the victim lost (its health before less after, read inside the act: no regeneration comes
        /// between) and the rage `p` gained (its rage after less before). A swing that misses, is dodged or is parried
        /// deals no damage and gives no rage (the packet shows rage 0 on a miss, the retail 4.3.4 sniff); a swing
        /// nothing armed draws its outcome and answers `answered` false.
        static SwingRead StrikeRead(Player& p, Unit* victim, WeaponAttackType hand = BASE_ATTACK)
        {
            SwingRead read;
            size_t const logged = ForcedOutcomes::LogSize();
            uint32 const healthBefore = victim->GetHealth();
            uint32 const rageBefore = p.GetPower(POWER_RAGE);
            StrikeAt(p, victim, hand);
            std::vector<ForcedOutcomes::Asked> const asks = ForcedOutcomes::LogFrom(logged);
            uint64 const mine = p.GetObjectGuid().GetRawValue();
            for (ForcedOutcomes::Asked const& ask : asks)
            {
                if (ask.attacker == mine && ask.roll == Combat::ForcedRoll::WhiteSwing)
                {
                    read.answered = ask.answered;
                    read.forced = ask.outcome;
                    break;
                }
            }
            read.damage = int64(healthBefore) - int64(victim->GetHealth());
            read.rage = int64(p.GetPower(POWER_RAGE)) - int64(rageBefore);
            return read;
        }

        /// The chance the last ask of `attacker`'s roll of kind `roll` told the seam (in hundredths of a percent: the
        /// critical block roll tells 100 times the aura 253 total, the special attacks' block roll 100 times its
        /// percent; -1 when the roll told none), from the `from`th ask of the log on (ForcedOutcomes::LogSize before
        /// the act); kChanceNotAsked when the log holds no ask of the attacker and the kind there. Only asks of an
        /// attacker and a kind that was armed in this run are logged: arm one (ForceCriticalBlock) before the roll is
        /// read.
        static int32 AskedChance(Unit const& attacker, Combat::ForcedRoll roll, size_t from = 0)
        {
            int32 chance = kChanceNotAsked;
            uint64 const mine = attacker.GetObjectGuid().GetRawValue();
            for (ForcedOutcomes::Asked const& ask : ForcedOutcomes::LogFrom(from))
            {
                if (ask.attacker == mine && ask.roll == roll)
                {
                    chance = ask.chance;
                }
            }
            return chance;
        }

        /// The Camel's white damage pinned to `amount`: its minimum and maximum (UNIT_FIELD_MINDAMAGE and MAXDAMAGE,
        /// which UnitCombat::CalculateDamage rolls between) both set to it, so that each white swing of it carries
        /// `amount` before armor, block and the taken modifiers. Its own stat update (UpdateDamagePhysical) writes the
        /// fields again: call this in the act that swings, after anything that updates the Camel's stats. True when
        /// both fields hold it.
        static bool CamelDamage(Unit& camel, uint32 amount)
        {
            camel.SetFloatValue(UNIT_FIELD_MINDAMAGE, float(amount));
            camel.SetFloatValue(UNIT_FIELD_MAXDAMAGE, float(amount));
            return uint32(camel.GetFloatValue(UNIT_FIELD_MINDAMAGE)) == amount &&
                   uint32(camel.GetFloatValue(UNIT_FIELD_MAXDAMAGE)) == amount;
        }

        /// The armor of `unit` set to 0 by call (UNIT_FIELD_RESISTANCES of the physical school), so that a swing at it
        /// is not reduced by armor (UnitCombat::CalcArmorReducedDamage). Any stat update of the unit (a gear change, an
        /// aura that changes stats) writes its armor again: call this in the act that swings. True when its armor reads
        /// 0.
        static bool NoArmor(Unit& unit)
        {
            unit.SetArmor(0);
            return unit.GetArmor() == 0;
        }

        /// `p`'s maximum and current health set to `value` after the stage, for the reads of a heal: a later stat
        /// update resets the maximum, so the maximum is answered back to be read before the value is used.
        static uint32 StageMaxHealth(Player& p, uint32 value)
        {
            p.SetMaxHealth(value);
            p.SetHealth(value);
            return p.GetMaxHealth();
        }

        /// `p` and `foe` held in combat with each other: threat on `foe` and combat set both ways, so that the power
        /// `p` holds (rage, Holy Power) does not decay before a read and a cast that regenerates first (a power cost)
        /// finds `p` in combat. Rage and Holy Power decay only out of combat; a cast with a power cost regenerates
        /// first (Spell::CheckPower), so out of combat the power a scenario set is trimmed inside the cast's own step.
        /// Call it in the act that sets the power and casts.
        static void HoldInCombat(Player& p, Unit& foe)
        {
            foe.Combat().AddThreat(&p, 100.0f);
            p.Combat().SetInCombatWith(&foe);
            foe.Combat().SetInCombatWith(&p);
        }

        /// The cooldown of `spellId` taken off `p` as it was started: its own entry, the entries of every spell of its
        /// category (Bloodthirst's category 971 holds Mortal Strike and Shield Slam too), and the global cooldown of
        /// its start recovery category, so that the same cast can be made in the next step. Each is stored on a clock
        /// the stepped harness never runs out (the spell store on time(NULL)) or runs on while the step waits (the
        /// global cooldown on the game clock): a cooldown taken off the spell alone leaves its category's other spells
        /// on cooldown, and a recast in the next step is refused NOT_READY (69) while the global cooldown stands. It
        /// reads none of the clocks. True when the store holds no entry of the spell afterwards and the global cooldown
        /// is 0.
        static bool ReadyAgain(Player& p, uint32 spellId)
        {
            SpellEntry const* info = sSpellStore.LookupEntry(spellId);
            if (!info)
            {
                return false;
            }
            p.RemoveSpellCooldown(spellId, true);
            if (uint32 const category = info->GetCategory())
            {
                p.RemoveSpellCategoryCooldown(category, true);
            }
            p.GetGlobalCooldownMgr().CancelGlobalCooldown(info);
            auto const& stored = p.GetSpellCooldownMgr().GetSpellCooldownMap();
            return stored.find(spellId) == stored.end() && p.GetGlobalCooldownMgr().GetGlobalCooldown(info) == 0;
        }

        /// `caster` casts `spellId` at `victim` by call, as its own triggered cast (its original caster is itself), so that
        /// the victim's procs see another unit's spell: Charge Stun 7922, Frost Nova 122, Hamstring 1715, Disarm 676. Its
        /// hit roll is made certain: the caster's spell hit chance is raised by 100 for the cast, and (the caster's own
        /// armed outcomes dropped first) a plain hit is armed for the hit roll of a melee-class spell and taken back when
        /// no roll took it; the outcomes armed for other attackers (the player's) stay. An area spell around the caster
        /// (Frost Nova's UNIT_SRC_AREA_ENEMY) takes only the units the caster is hostile to, and the Camel (faction 7)
        /// has no enemy group: the caster is made hostile (faction 14, Monster) for the cast alone and put back.
        static void EnemyCastsAt(Unit& caster, Unit& victim, uint32 spellId)
        {
            float const owned = caster.Combat().m_modSpellHitChance;
            uint32 const native = caster.getFaction();
            caster.Combat().m_modSpellHitChance = owned + 100.0f;
            caster.setFaction(kHostileCasterFaction);
            ForcedOutcomes::DropArmedOf(caster.GetObjectGuid());
            Force(caster, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
            caster.CastSpell(&victim, spellId, true, NULL, NULL, caster.GetObjectGuid());
            ForcedOutcomes::DropArmedOf(caster.GetObjectGuid());
            caster.setFaction(native);
            caster.Combat().m_modSpellHitChance = owned;
        }

        /// `caster` begins its own cast of `spellId` at `victim` and leaves it running: made hostile (faction 14)
        /// first, as EnemyCastsAt makes it, and kept hostile until EnemyCastDone puts its native faction back; a plain
        /// cast, not a triggered one, which keeps its cast time (a triggered cast does too, but only this one is the
        /// caster's own current generic spell) as Spark 32110 does (2000 ms, Nature, no cost, interruptible). It makes
        /// no outcome certain and drops none of the armed ones: the player's armed hit for a Pummel at the cast stays
        /// armed (EnemyCastsAt drops its caster's own). True when the caster's current generic spell is `spellId`
        /// afterwards.
        /// Call EnemyCastDone in the act of the step whose cast interrupts it (after that cast), or in the read the
        /// cast is for, whatever the cast did (an interrupt included). The cast runs its cast time (Spark's 2000 ms) on
        /// the game clock, which must cover the time from the start to that act.
        static bool EnemyStartsCast(Unit& caster, Unit& victim, uint32 spellId)
        {
            std::map<uint64, uint32>& natives = EnemyNatives();
            uint64 const key = caster.GetObjectGuid().GetRawValue();
            if (!natives.count(key))
            {
                natives[key] = caster.getFaction();
            }
            caster.setFaction(kHostileCasterFaction);
            caster.CastSpell(&victim, spellId, false);
            Spell const* cast = caster.GetCurrentSpell(CURRENT_GENERIC_SPELL);
            return cast && cast->m_spellInfo->ID == spellId;
        }

        /// The native faction of `caster` put back after EnemyStartsCast; nothing when it holds none.
        static void EnemyCastDone(Unit& caster)
        {
            std::map<uint64, uint32>& natives = EnemyNatives();
            std::map<uint64, uint32>::iterator held = natives.find(caster.GetObjectGuid().GetRawValue());
            if (held != natives.end())
            {
                caster.setFaction(held->second);
                natives.erase(held);
            }
        }

        /// The factions EnemyStartsCast changed, by the caster's guid, to put back: emptied in Prepare.
        static std::map<uint64, uint32>& EnemyNatives()
        {
            static std::map<uint64, uint32> natives;
            return natives;
        }

    protected:
        StagedMeleeServices() = default;
        ~StagedMeleeServices() = default;
    };
}

#endif
