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

#ifndef MANGOS_HARNESS_STAGEDWARRIORSCENARIO_H
#define MANGOS_HARNESS_STAGEDWARRIORSCENARIO_H

#include "StagedCasterScenario.h"
#include "combat/ForcedMeleeOutcome.h"
#include "combat/ForcedProcRoll.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

/**
 * @file StagedWarriorScenario.h
 * @brief StagedWarriorScenario, the base of every warrior scenario: a StagedCasterScenario that stages a human warrior
 * (CLASS_WARRIOR) at level 85 with the weapon skills taught, in a stance, with rage set and gear on him, and a Camel
 * three yards ahead (within melee reach), with the melee outcomes forced through the seam of combat/ForcedMeleeOutcome.h.
 * Every ScenariosWarrior<Topic>.cpp under Harness/scenarios/warrior/ derives from it (through WarriorScenarioHelpers.h).
 *
 * It names no spells/classes/warrior/ header and calls no Warrior:: leaf, so that it builds on master as on the head.
 *
 * The forced outcomes are the only way a scenario of the warrior makes a melee roll land as it wants: Force arms one
 * outcome for the next roll of an attacker and a kind (a white swing's outcome, a special attack's hit, block or crit),
 * the roll takes it once, and the roll after it is drawn as the game draws it. No scenario swings again until a roll
 * lands, and no aura stands in for a forced roll. The seam is set in Prepare and taken off by the scenario's Own, or at
 * Prepare when the base stage already finished the run (EndForced). A stage refused later (Finish returning before
 * Own) or a run abandoned before its verdict leaves it set. A source with nothing armed answers none; an answer a step
 * armed before the run was abandoned can stay armed, but it is keyed on the harness player and a talent aura only a
 * staged warrior holds, and every warrior Prepare empties the store first.
 *
 * The forced proc rolls (ForceProc) work the same way through the seam of combat/ForcedProcRoll.h: one answer, landed or
 * failed, armed for the next roll of an aura's chance held by a unit, taken once, and the roll after it is drawn as the
 * game draws it; the seam is set in Prepare and taken off with the outcomes. The Arms services of the fixture are the Arms
 * staging (ArmsTalents, TeachRank), the enemy's own cast at him (EnemyCastsAt), his health (StageMaxHealth) and his
 * mastery (MasteryText). The Fury services are the Fury staging (FuryTalents, FuryPath), the Titan's Grip gear set
 * (GiveTitanGrip), the outcomes of both hands (ForceHands), a swing read (StrikeRead), the enraged state (EnrageBy),
 * the enemy's cast left running (EnemyStartsCast, EnemyCastDone), combat held (HoldInCombat) and a cast made ready
 * again (ReadyAgain). The Protection services are the Protection staging (ProtectionTalents, ProtectionPath), the
 * Camel's swing at him, made and read from its own log (CamelDamage, NoArmor, CamelSwingsAt), a critical block forced
 * and the chance a roll told read back (ForceCriticalBlock, AskedChance), a blow and an environmental hit with his
 * health read in the same act (BlowAt, EnvironmentalHit) and his Vengeance read (VengeanceRead). The class-free ones
 * are public statics: a scenario that derives from StagedCasterScenario calls them as StagedWarriorScenario::BlowAt.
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
     * What every warrior scenario shares: a human warrior at level 85 with no talents, taught the weapon skills (the
     * one-handed and two-handed axes, maces and swords, shields and dual wield) and the three stances, and a Camel
     * three yards ahead of him (TargetDistance), so that his melee casts reach it. Besides that,
     *  - a stance entered by its spell as a triggered self-cast (EnterStance), the stance read back (StanceName), and rage
     *    set by call (SetRage; the engine holds rage in tenths: 10 is one rage);
     *  - gear: nothing in either hand, a two-hander (3.6 s), a one-hander (2.6 s) with a shield, a one-hander in each
     *    hand, each set equipped through Player::CanEquipNewItem and EquipNewItem (GiveItem) after both hands are
     *    emptied and the weapon-change timer cleared before each weapon, with the swing delays noted;
     *  - the forced outcomes (Force, ForceCleanHit, DropForced, ForcedLog), set in Prepare and taken off by EndForced;
     *  - the forced proc rolls (ForceProc, DropForcedProcs, ClearForced), set and taken off with them;
     *  - the Arms services: ArmsTalents (the talent pairs of rank spells, for Talents()), TeachRank (a rank spell taught
     *    by call), EnemyCastsAt (the Camel's own cast at him by call), StageMaxHealth and MasteryText;
     *  - the Fury services: FuryTalents and FuryPath (the Fury staging: the primary tree is Fury), GiveTitanGrip (a
     *    two-hander in each hand), ForceHands (the outcomes of both hands, in roll order), StrikeRead (one white swing
     *    of a hand and what it did), EnrageBy (an enrage cast at himself, the Enrage state read), EnemyStartsCast and
     *    EnemyCastDone (the Camel's own cast left running, its faction put back), HoldInCombat (threat and combat both
     *    ways) and ReadyAgain (a cast's cooldown, its category's and the global cooldown taken off);
     *  - the Protection services: ProtectionTalents and ProtectionPath (the Protection staging: the primary tree is
     *    Protection), CamelDamage and NoArmor (the Camel's swing carries a known total), CamelSwingsAt (one white swing
     *    of the Camel at him, made, and read from its own log with his health and rage before and after),
     *    ForceCriticalBlock (the blocked swing's critical block forced) and AskedChance (the chance a roll told the
     *    seam), BlowAt and EnvironmentalHit (a hit on a unit, its health set to the maximum before and read in the same
     *    act, its absorbed part read) and VengeanceRead (the Vengeance holder, its three amounts and his attack
     *    power); all of them but the staging are public statics (see the public block before TalentPairsOf). The
     *    scenario's own spells go in KitSpells; the casts run at CastEveryMs (2.5 s) and are read at CastReadMs
     *    (1.8 s). No pet number or guid reaches a trace or a note.
     */
    class StagedWarriorScenario : public StagedCasterScenario
    {
    public:
        StagedWarriorScenario(char const* name, int order, char const* ownCategory)
            : StagedCasterScenario(name, order, ownCategory, CLASS_WARRIOR) {}

        /// The seam set and the store emptied, then the stage.
        void Prepare() override
        {
            ForcedOutcomes::Install();
            ForcedProcs::Install();
            EnemyNatives().clear();
            StagedCasterScenario::Prepare();
            if (Finished())
            {
                EndForced();    // the base stage finished the run: Own is never reached (a later refusal leaves it set, unarmed)
            }
        }

    protected:
        /// The three stances, as Spell.dbc holds them (aura 36, misc 17, 18 and 19), and the passives each casts.
        static constexpr uint32 kBattleStance = 2457;
        static constexpr uint32 kDefensiveStance = 71;
        static constexpr uint32 kBerserkerStance = 2458;
        static constexpr uint32 kBattlePassive = 21156;
        static constexpr uint32 kDefensivePassive = 7376;
        static constexpr uint32 kBerserkerPassive = 7381;

        /// Monster (FactionTemplate 14): hostile to players; the caster of EnemyCastsAt holds it for its cast alone.
        static constexpr uint32 kHostileCasterFaction = 14;

        /// The weapon skills a warrior of level 85 knows in play: the one-handed and two-handed axes, maces and swords,
        /// shields and dual wield (Spell.dbc 196, 197, 198, 199, 201, 202, 9116 and 674).
        static constexpr uint32 kWeaponSkills[] = { 196, 197, 198, 199, 201, 202, 9116, 674 };

        /// The gear, by item entry: a two-handed mace of 3.6 s, a one-handed sword of 2.6 s, a shield and a one-handed mace
        /// of 2.6 s (the weapons' delays are item_template's, the sniff's visible
        /// main-hand entries being transmog appearances).
        static constexpr uint32 kTwoHander = 70224;
        static constexpr uint32 kOneHander = 70229;
        static constexpr uint32 kShield = 73446;
        static constexpr uint32 kOffHander = 63799;

        /// The Titan's Grip gear: a two-handed axe (item level 378, 3.6 s, no unique cap) in the off hand, beside the
        /// two-handed mace (kTwoHander) in the main hand.
        static constexpr uint32 kTitanOffHander = 72814;

        /// Titan's Grip (46917: its first effect, TITAN_GRIP, names 49152) and the penalty spell the engine casts at
        /// him once a two-hander is in one hand and Titan's Grip is on.
        static constexpr uint32 kTitansGrip = 46917;
        static constexpr uint32 kTitansGripPenalty = 49152;

        /// The spells his stage teaches besides the weapon skills and the stances: the scenario's own.
        virtual std::vector<uint32> KitSpells() const { return std::vector<uint32>(); }

        std::vector<std::pair<uint32, uint32> > Talents() const override
        {
            return std::vector<std::pair<uint32, uint32> >();
        }

        std::vector<uint32> Spells() const override
        {
            std::vector<uint32> spells(std::begin(kWeaponSkills), std::end(kWeaponSkills));
            spells.push_back(kBattleStance);
            spells.push_back(kDefensiveStance);
            spells.push_back(kBerserkerStance);
            std::vector<uint32> const own = KitSpells();
            for (uint32 spell : own)
            {
                if (std::find(spells.begin(), spells.end(), spell) == spells.end())
                {
                    spells.push_back(spell);
                }
            }
            return spells;
        }

        float TargetDistance() const override { return 3.0f; }
        uint32 CastEveryMs() const override { return 2500; }
        uint32 CastReadMs() const override { return 1800; }

        /// The shapeshift form of a stance spell: Battle 17, Defensive 18, Berserker 19 (SpellShapeshiftForm); 0 for any
        /// other spell.
        static ShapeshiftForm FormOf(uint32 stanceSpell)
        {
            switch (stanceSpell)
            {
                case kBattleStance:     return FORM_BATTLESTANCE;
                case kDefensiveStance:  return FORM_DEFENSIVESTANCE;
                case kBerserkerStance:  return FORM_BERSERKERSTANCE;
                default:                return FORM_NONE;
            }
        }

        /// His stance's name as a trace prints it: battle, defensive, berserker, or none (form `form` otherwise).
        static std::string StanceName(ShapeshiftForm form)
        {
            switch (form)
            {
                case FORM_NONE:             return "none";
                case FORM_BATTLESTANCE:     return "battle";
                case FORM_DEFENSIVESTANCE:  return "defensive";
                case FORM_BERSERKERSTANCE:  return "berserker";
                default:                    return "form" + U(uint32(form));
            }
        }

        /// He enters the stance of `stanceSpell` by a triggered self-cast (it applies the stance's passive too); true when
        /// he is in that stance afterwards. The three stances' shared cooldown (category 47, 1 s) is cleared first: it is
        /// stored on the wall clock, which the stepped clock never runs out, and a triggered cast is still refused by it.
        static bool EnterStance(Player& p, uint32 stanceSpell)
        {
            static uint32 const stances[] = { 2457, 71, 2458 };
            for (uint32 stance : stances)
            {
                p.RemoveSpellCooldown(stance, true);
            }
            p.CastSpell(&p, stanceSpell, true);
            return p.GetShapeshiftForm() == FormOf(stanceSpell);
        }

        /// His rage set to `rage` tenths of a point (10 is one rage, 1000 the most), after the stance: a switch trims it.
        static void SetRage(Player& p, uint32 rage)
        {
            p.SetPower(POWER_RAGE, std::min<uint32>(rage, p.GetMaxPower(POWER_RAGE)));
        }

        /// A white swing of his `hand` at `victim` by call (Unit::AttackerStateUpdate), and his own attack stopped after it.
        /// A swing that deals damage starts his auto-attack when he has no victim (Unit::DealDamage, Attack), which swings
        /// again on the next tick (its own SMSG_ATTACKERSTATEUPDATE, its rage, the Camel's health), so that a step reads
        /// a swing it did not make; the Camel's own AI is off (Scenario::Silence) and it never answers.
        static void StrikeAt(Player& p, Unit* victim, WeaponAttackType hand = BASE_ATTACK)
        {
            p.AttackerStateUpdate(victim, hand);
            p.AttackStop();
        }

        /// The entry of the item in his equipment slot `slot`; 0 for an empty slot.
        static uint32 HeldIn(Player& p, uint8 slot)
        {
            Item* held = p.GetInventoryMgr().GetItemByPos(INVENTORY_SLOT_BAG_0, slot);
            return held ? held->GetEntry() : 0;
        }

        /// Whether his main hand holds `mainEntry` and his off hand `offEntry` (0 for none).
        static bool HandsHold(Player& p, uint32 mainEntry, uint32 offEntry)
        {
            return HeldIn(p, EQUIPMENT_SLOT_MAINHAND) == mainEntry && HeldIn(p, EQUIPMENT_SLOT_OFFHAND) == offEntry;
        }

        /// Both hands emptied (the main hand and the off hand destroyed). The start outfit's two-hander holds his main
        /// hand and so the off hand, and no gear set equips under it: every set starts here. Player::DestroyItem keeps
        /// Titan's Grip's penalty 49152 (only Player::RemoveItem takes it off), so a 49152 left by the Titan's Grip set
        /// is taken off by call, noted: staging only.
        void EmptyHands(Player& p)
        {
            for (uint8 slot : { uint8(EQUIPMENT_SLOT_MAINHAND), uint8(EQUIPMENT_SLOT_OFFHAND) })
            {
                if (Item* held = p.GetInventoryMgr().GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
                {
                    m_rec.Note("his " + U(held->GetEntry()) + " at equipment slot " + U(uint32(slot)) + " goes, so that the set takes the slot");
                    p.DestroyItem(INVENTORY_SLOT_BAG_0, slot, true);
                }
            }
            if (p.HasAura(kTitansGripPenalty))
            {
                p.RemoveAurasDueToSpell(kTitansGripPenalty);
                m_rec.Note("49152 taken off by call: Player::DestroyItem keeps it (only Player::RemoveItem takes it off)");
            }
        }

        /// The swing delays of his two hands, as the set left them, noted.
        void NoteDelays(Player& p, char const* set)
        {
            m_rec.Note(std::string("gear ") + set + ": main hand " + U(HeldIn(p, EQUIPMENT_SLOT_MAINHAND)) + ", off hand " +
                       U(HeldIn(p, EQUIPMENT_SLOT_OFFHAND)) + "; attack time main " + U(p.GetAttackTime(BASE_ATTACK)) + " ms, off " +
                       U(p.GetAttackTime(OFF_ATTACK)) + " ms");
        }

        /// A weapon equipped by Player::CanEquipNewItem and EquipNewItem (GiveItem). In combat an equipped weapon sets his
        /// weapon-change timer to the global cooldown, and while it runs CanEquipItem refuses any other weapon (inventory
        /// result 39, EQUIP_ERR_CANT_DO_RIGHT_NOW); the stepped clock never runs it out, so it is cleared before each
        /// weapon, staging only.
        Item* GiveWeapon(Player& p, uint32 entry)
        {
            p.setWeaponChangeTimer(0);
            return GiveItem(&p, entry);
        }

        /// Nothing in either hand; true when both hands are empty.
        bool GiveUnarmed(Player& p)
        {
            EmptyHands(p);
            NoteDelays(p, "unarmed");
            return HandsHold(p, 0, 0);
        }

        /// A two-hander (3.6 s) in his main hand, both hands emptied first; the item, NULL when it did not hold there.
        Item* GiveTwoHander(Player& p)
        {
            EmptyHands(p);
            Item* weapon = GiveWeapon(p, kTwoHander);
            NoteDelays(p, "two-hander");
            return weapon && HandsHold(p, kTwoHander, 0) ? weapon : NULL;
        }

        /// A one-hander (2.6 s) in his main hand and a shield, both hands emptied first; true when both were equipped.
        bool GiveOneHandAndShield(Player& p)
        {
            EmptyHands(p);
            GiveWeapon(p, kOneHander);
            GiveItem(&p, kShield);
            NoteDelays(p, "one-hander and shield");
            return HandsHold(p, kOneHander, kShield);
        }

        /// A one-hander in each hand, both hands emptied first; true when both were equipped.
        bool GiveDualWield(Player& p)
        {
            EmptyHands(p);
            if (!p.CanDualWield())
            {
                p.SetCanDualWield(true);
                m_rec.Note("dual wield turned on by call (no Dual Wield spell taught)");
            }
            GiveWeapon(p, kOneHander);
            GiveWeapon(p, kOffHander);
            NoteDelays(p, "dual wield");
            return HandsHold(p, kOneHander, kOffHander);
        }

        /// The Titan's Grip set: both hands emptied first, then the two-handed mace (3.6 s) in his main hand and the
        /// two-handed axe (kTitanOffHander, 3.6 s) in his off hand; true when both were equipped. Equipping the second
        /// takes Player::CanEquipNewItem's Titan's Grip branches (CanDualWield and CanTitanGrip both on), and the
        /// engine then casts 49152 at him (Player::EquipNewItem, a two-hander in one hand with Titan's Grip on).
        /// Titan's Grip comes from the talent 46917 taught with his stage (a rank in Talents(), or in KitSpells); when
        /// it is not taught it is turned on by call (SetCanTitanGrip, noted), and so is dual wield. When 46917 is
        /// taught and the flag is still off, the flag stays off (noted) and the set fails. In combat the weapon-change
        /// timer is cleared before each weapon (GiveWeapon does).
        bool GiveTitanGrip(Player& p)
        {
            EmptyHands(p);
            if (!p.CanTitanGrip())
            {
                if (p.HasSpell(kTitansGrip))
                {
                    m_rec.Note("Titan's Grip 46917 taught but its flag is off: not turned on by call");
                }
                else
                {
                    p.SetCanTitanGrip(true);
                    m_rec.Note("Titan's Grip turned on by call (no Titan's Grip spell taught)");
                }
            }
            if (!p.CanDualWield())
            {
                p.SetCanDualWield(true);
                m_rec.Note("dual wield turned on by call (no Dual Wield spell taught)");
            }
            GiveWeapon(p, kTwoHander);
            GiveWeapon(p, kTitanOffHander);
            NoteDelays(p, "titan's grip");
            return HandsHold(p, kTwoHander, kTitanOffHander);
        }

        /// Arms `outcome` for the next roll of kind `roll` by `attacker`: the roll takes it once, then draws as it does.
        static void Force(Unit const& attacker, Combat::ForcedRoll roll, Combat::ForcedOutcome outcome)
        {
            ForcedOutcomes::Arm(attacker.GetObjectGuid(), roll, outcome);
        }

        /// Arms a hit, no block and no crit for the next special attack of `attacker`, so that a cast of his lands as a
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

        /// The (talent id, rank index) pairs of the talent rank spells `rankSpells`, from Talent.dbc, in their order: the
        /// answer of a scenario's Talents(). The first is an Arms talent of the first tier, so that the primary tree is
        /// Arms (Mortal Strike 12294, Anger Management 12296, Two-Handed Weapon Specialization 12712 and Strikes of
        /// Opportunity 76838, and the mastery, are taught with it); a talent of a deeper tier needs five points in the
        /// tree before it (Player::LearnTalent), the points of the ranks named before it counting. A spell that is no
        /// talent's rank answers (0, 0), which the stage refuses as an unknown talent. FuryTalents is the same body for
        /// a Fury staging: its first is a Fury tier-0 rank, so the primary tree is Fury.
        static std::vector<std::pair<uint32, uint32> > ArmsTalents(std::vector<uint32> const& rankSpells)
        {
            return TalentPairsOf(rankSpells);
        }

        /// The (talent id, rank index) pairs of the rank spells `rankSpells`, as ArmsTalents answers them (the same
        /// body), for a Fury staging: the first must be a rank of a Fury tier-0 talent (Cruelty 12852, Blood Craze
        /// 16492 or Battle Trance 85742), so that the primary tree is Fury, and the stage teaches Bloodthirst 23881,
        /// Dual Wield Specialization 23588, Precision 29592 and the mastery Unshackled Fury 76856 with it
        /// (ApplyPrimaryTalentTree). The rank spell named is the rank taken: its pair spends rank index + 1 points. The
        /// Fury path and a tier-6 talent (Titan's Grip 46917 or Single-Minded Fury 81099, 30 points before it) go
        /// through here: `FuryTalents(FuryPath())`, or a copy of the path with the talent's rank appended.
        static std::vector<std::pair<uint32, uint32> > FuryTalents(std::vector<uint32> const& rankSpells)
        {
            return TalentPairsOf(rankSpells);
        }

        /// The Fury path, as the rank spells of Talent.dbc's tab 815 that FuryTalents turns into pairs: 30 points
        /// through tier 5 in the tier order of the tab, holding no talent that changes a hit's damage by chance (no
        /// Enrage, no Battle Trance). Each entry names the rank taken, the points in brackets:
        ///  - tier 0 (5): Cruelty 12852 (2), Blood Craze 16492 (3);
        ///  - tier 1 (6): Booming Voice 12835 (2), Piercing Howl 12323 (1), Executioner 20503 (2), Rude Interruption
        ///    61216 (1);
        ///  - tier 2 (4): Death Wish 12292 (1), Flurry 12972 (3);
        ///  - tier 3 (5): Raging Blow 85288 (1), Rampage 29801 (1), Heroic Fury 60970 (1), Die by the Sword 81914 (2);
        ///  - tier 4 (5): Intensify Rage 46909 (2), Meat Cleaver 12950 (2), Furious Attacks 46910 (1);
        ///  - tier 5 (5): Skirmisher 29889 (2), Bloodsurge 46915 (3).
        /// Raging Blow needs Death Wish (its prerequisite), and Rampage and Bloodsurge need Raging Blow, so each comes
        /// after it.
        /// Each tier holds at least five times its index in points before it (Player::LearnTalent), so a tier-6 talent
        /// can follow. His mastery is 0 with it, and the mastery raises nothing, unless the scenario lists Mastery
        /// 86479 in KitSpells: then it is 2.00 at no rating (Mastery 8, Precision -6). A scenario that reads Slam,
        /// Cleave or Whirlwind damage says what Bloodsurge and Meat Cleaver add, or forces their procs to fail. A rank
        /// beyond the path that a step teaches later (TeachRank) is listed in SpellsLearnedLater.
        static std::vector<uint32> FuryPath()
        {
            return {
                12852, 16492,
                12835, 12323, 20503, 61216,
                12292, 12972,
                85288, 29801, 60970, 81914,
                46909, 12950, 46910,
                29889, 46915
            };
        }

        /// The (talent id, rank index) pairs of the rank spells `rankSpells`, as ArmsTalents answers them (the same
        /// body), for a Protection staging: the first must be a rank of a Protection tier-0 talent (Incite 50686,
        /// Toughness 12762 or Blood and Thunder 84615), so that the primary tree is Protection, and the stage teaches
        /// Shield Slam 23922, Sentinel 29144 and Vengeance 93098 and the mastery Critical Block 76857 with it
        /// (TalentTreePrimarySpells of tab 845; ApplyPrimaryTalentTree). The rank spell named is the rank taken: its
        /// pair spends rank index + 1 points. The Protection path goes through here:
        /// `ProtectionTalents(ProtectionPath())`, or a copy of the path with a rank appended.
        static std::vector<std::pair<uint32, uint32> > ProtectionTalents(std::vector<uint32> const& rankSpells)
        {
            return TalentPairsOf(rankSpells);
        }

        /// The Protection path, as the rank spells of Talent.dbc's tab 845 that ProtectionTalents turns into pairs: 34
        /// points through tier 6 in the tier order of the tab, holding no talent that changes a hit's damage by chance
        /// (no Bastion of Defense, whose enrage proc adds 5 or 10% physical damage; no Blood and Thunder, whose roll
        /// spreads Rend). Each entry names the rank taken, the points in brackets:
        ///  - tier 0 (5): Incite 50686 (2), Toughness 12762 (3);
        ///  - tier 1 (10): Shield Specialization 12725 (3), Shield Mastery 84608 (3), Hold the Line 84621 (2), Gag
        ///    Order 12958 (2);
        ///  - tier 2 (3): Last Stand 12975 (1), Concussion Blow 12809 (1), Warbringer 57499 (1);
        ///  - tier 3 (5): Improved Revenge 12799 (2), Devastate 20243 (1), Impending Victory 80129 (2);
        ///  - tier 4 (5): Thunderstruck 80980 (2), Vigilance 50720 (1), Heavy Repercussions 86896 (2);
        ///  - tier 5 (5): Safeguard 46949 (2), Sword and Board 46953 (3);
        ///  - tier 6 (1): Shockwave 46968 (1). Vigilance needs Concussion Blow, and Sword and Board and Impending
        ///    Victory need Devastate (their prerequisites), so each comes after it. Each tier holds at least five times
        ///    its index in points before it (5, 15, 18, 23, 28, 33: Player::LearnTalent), so the next tier can follow.
        ///    His mastery is 0 with it, and the mastery raises nothing, unless the scenario lists Mastery 86479 in
        ///    KitSpells: then it is 8 points at no rating (86479 effect 0, base points 8), which Critical Block 76857
        ///    turns into 12% critical block (effect 0, aura 253) and 12% block (effect 1, aura 51), coefficient 1.5 for
        ///    each. A scenario appends Bastion of Defense 29594, Blood and Thunder 84615 or its own ranks; one that
        ///    reads Devastate or Revenge damage forces Sword and Board's roll to fail, one that casts Thunder Clap says
        ///    what Thunderstruck adds, and one that is hit says what Vengeance and Hold the Line add. A rank beyond the
        ///    path that a step teaches later (TeachRank) is listed in SpellsLearnedLater.
        static std::vector<uint32> ProtectionPath()
        {
            return {
                50686, 12762,
                12725, 84608, 84621, 12958,
                12975, 12809, 57499,
                12799, 20243, 80129,
                80980, 50720, 86896,
                46949, 46953,
                46968
            };
        }

        /// The rank spell `rankSpell`, one that his stage does not teach (Battle Trance, Blood Craze, Executioner, Incite,
        /// Piercing Howl, or a rank of a talent past the points staged), taught by call (Player::learnSpell); true when he
        /// knows it afterwards. A talent rank spends talent points that the stage read counts only for the ranks of
        /// Talents() and Spells(): call it from a step (after the stage read) and list the rank in SpellsLearnedLater, or
        /// list the rank in KitSpells instead of calling it; never from AfterStage, which runs before the stage read.
        static bool TeachRank(Player& p, uint32 rankSpell)
        {
            p.learnSpell(rankSpell, false);
            return p.HasSpell(rankSpell);
        }

        /// `caster` casts `spellId` at `victim` by call, as its own triggered cast (its original caster is itself), so that
        /// the victim's procs see another unit's spell: Charge Stun 7922, Frost Nova 122, Hamstring 1715, Disarm 676. Its
        /// hit roll is made certain: the caster's spell hit chance is raised by 100 for the cast, and (the caster's own
        /// armed outcomes dropped first) a plain hit is armed for the hit roll of a melee-class spell and taken back when
        /// no roll took it; the outcomes armed for other attackers (his) stay. An area spell around the caster (Frost
        /// Nova's UNIT_SRC_AREA_ENEMY) takes only the units the caster is hostile to, and the Camel (faction 7) has no
        /// enemy group: the caster is made hostile (faction 14, Monster) for the cast alone and put back.
        static void EnemyCastsAt(Unit& caster, Unit& victim, uint32 spellId)
        {
            float const owned = caster.m_modSpellHitChance;
            uint32 const native = caster.getFaction();
            caster.m_modSpellHitChance = owned + 100.0f;
            caster.setFaction(kHostileCasterFaction);
            ForcedOutcomes::DropArmedOf(caster.GetObjectGuid());
            Force(caster, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
            caster.CastSpell(&victim, spellId, true, NULL, NULL, caster.GetObjectGuid());
            ForcedOutcomes::DropArmedOf(caster.GetObjectGuid());
            caster.setFaction(native);
            caster.m_modSpellHitChance = owned;
        }

        /// `caster` begins its own cast of `spellId` at `victim` and leaves it running: made hostile (faction 14)
        /// first, as EnemyCastsAt makes it, and kept hostile until EnemyCastDone puts its native faction back; a plain
        /// cast, not a triggered one, which keeps its cast time (a triggered cast does too, but only this one is the
        /// caster's own current generic spell) as Spark 32110 does (2000 ms, Nature, no cost, interruptible). It makes
        /// no outcome certain and drops none of the armed ones: his armed hit for a Pummel at the cast stays armed
        /// (EnemyCastsAt drops its caster's own). True when the caster's current generic spell is `spellId` afterwards.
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

        /// He and `foe` held in combat with each other: threat on `foe` and combat set both ways, so that his rage does
        /// not decay before a read and a cast that regenerates first (a power cost) finds him in combat. Rage decays
        /// only out of combat; a cast with a power cost regenerates first (Spell::CheckPower), so out of combat the
        /// rage a scenario set is trimmed inside the cast's own step. Call it in the act that sets his rage and casts.
        static void HoldInCombat(Player& p, Unit& foe)
        {
            foe.AddThreat(&p, 100.0f);
            p.SetInCombatWith(&foe);
            foe.SetInCombatWith(&p);
        }

        /// The cooldown of `spellId` taken off him as it was started: its own entry, the entries of every spell of its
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

        /// Casts the enrage `enrageSpell` at himself as a triggered self-cast (Death Wish 12292, Berserker Rage 18499,
        /// the Enrage buff 14202, Unholy Frenzy 49016: each dispel type 9), his cooldown of it taken off first (it is
        /// stored on the wall clock, which the stepped clock never runs out, and a triggered cast is still refused by
        /// it); answers whether his Enrage aura state is set. The state is set at the holder's apply
        /// (Aura::ApplyModifier), so it reads in the same act.
        static bool EnrageBy(Player& p, uint32 enrageSpell)
        {
            p.RemoveSpellCooldown(enrageSpell, true);
            p.CastSpell(&p, enrageSpell, true);
            return p.HasAuraState(AURA_STATE_ENRAGE);
        }

        /// Arms `main` and then `off` for the next two rolls of kind `roll` by `attacker`, in that order, behind
        /// whatever is armed already (nothing is dropped: an outcome armed for a cast's own roll before it stays first
        /// in line). The seam hands an armed outcome to the first roll that asks for the attacker and the kind, so the
        /// roll made first takes `main` and the second `off`. The main hand's roll asks first: a white swing of the
        /// main hand comes before the off hand's, and a cast that strikes with both hands rolls the main hand's blow
        /// first (Slam's 50782 before its 81101). The kind is the special attack's hit roll by default (a cast's blows;
        /// Hit, Miss, Dodge and Parry decide it), ForcedRoll::WhiteSwing for two white swings (StrikeRead reads them).
        /// A cast that rolls once takes the first outcome in line and leaves the others armed: Raging Blow's two hits
        /// roll nothing of their own after WR23, so a pair armed behind the blow's own forced hit stays untaken. The
        /// caller drops what no roll took (DropForced), and arms the pair after ForceCleanHit or ForceCleanHits, which
        /// drop everything armed first.
        static void ForceHands(Unit const& attacker, Combat::ForcedOutcome main, Combat::ForcedOutcome off,
                               Combat::ForcedRoll roll = Combat::ForcedRoll::SpecialHit)
        {
            Force(attacker, roll, main);
            Force(attacker, roll, off);
        }

        /// What one white swing by call did, read by StrikeRead.
        struct SwingRead
        {
            bool answered = false;                      ///< the seam handed the swing an armed outcome
            Combat::ForcedOutcome forced = Combat::ForcedOutcome::Hit;  ///< that outcome, when answered
            int64 damage = 0;                           ///< the health the victim lost to the swing
            int64 rage = 0;                             ///< the rage he gained by it, in tenths (10 is one rage)
        };

        /// One white swing of his `hand` at `victim` by call (StrikeAt: his own attack stopped after it), read: the
        /// outcome the seam forced for it when one was armed (ForceHands with ForcedRoll::WhiteSwing arms both hands'),
        /// the damage the victim lost (its health before less after, read inside the act: no regeneration comes
        /// between) and the rage he gained (his rage after less before). A swing that misses, is dodged or is parried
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

    public:
        // The class-free services of the Protection fixture: CamelDamage, NoArmor, CamelSwingsAt, ForceCriticalBlock,
        // AskedChance, BlowAt, EnvironmentalHit and VengeanceRead, with the types they answer. They are public
        // statics so that a scenario that is no staged warrior (the druid's, the paladin's and the death knight's
        // Vengeance scenarios derive from StagedCasterScenario, as 1807 does) calls them as
        // StagedWarriorScenario::BlowAt(...). Each acts on the units it is given and reads nothing of a warrior's
        // staging.

        /// What AskedChance answers when no ask of the attacker and the roll kind is in the log.
        static constexpr int32 kChanceNotAsked = -2;

        /// The Camel's white damage pinned to `amount`: its minimum and maximum (UNIT_FIELD_MINDAMAGE and MAXDAMAGE,
        /// which Unit::CalculateDamage rolls between) both set to it, so that each white swing of it carries `amount`
        /// before armor, block and the taken modifiers. Its own stat update (UpdateDamagePhysical) writes the fields
        /// again: call this in the act that swings, after anything that updates the Camel's stats. True when both
        /// fields hold it.
        static bool CamelDamage(Unit& camel, uint32 amount)
        {
            camel.SetFloatValue(UNIT_FIELD_MINDAMAGE, float(amount));
            camel.SetFloatValue(UNIT_FIELD_MAXDAMAGE, float(amount));
            return uint32(camel.GetFloatValue(UNIT_FIELD_MINDAMAGE)) == amount &&
                   uint32(camel.GetFloatValue(UNIT_FIELD_MAXDAMAGE)) == amount;
        }

        /// The armor of `unit` set to 0 by call (UNIT_FIELD_RESISTANCES of the physical school), so that a swing at it
        /// is not reduced by armor (Unit::CalcArmorReducedDamage). Any stat update of the unit (a gear change, an aura
        /// that changes stats) writes its armor again: call this in the act that swings. True when its armor reads 0.
        static bool NoArmor(Unit& unit)
        {
            unit.SetArmor(0);
            return unit.GetArmor() == 0;
        }

        /// What one white swing of the Camel at him did, read by CamelSwingsAt: the swing as the log it sent to his
        /// client shows it (its SMSG_ATTACKERSTATEUPDATE), and his health and rage before and after it.
        struct CamelSwing
        {
            bool answered = false;                      ///< the seam handed the swing's outcome roll an armed outcome
            bool logged = false;                        ///< its log was found (outcome to total come from it)
            MeleeHitOutcome outcome = MELEE_HIT_NORMAL; ///< the outcome the log shows (its hit info and victim state)
            VictimState state = VICTIMSTATE_UNAFFECTED; ///< the victim state the log carries
            int64 damage = 0;                           ///< the logged damage: what the swing took off his health
            int64 absorbed = 0;                         ///< the logged absorbed part (0 when the log has none)
            int64 blocked = 0;                          ///< the logged blocked part: what his shield blocked
            int64 resisted = 0;                         ///< the logged resisted part (0 when the log has none)
            int64 total = 0;                            ///< damage, absorbed, blocked and resisted added up
            int64 healthBefore = 0;                     ///< his health just before the swing
            int64 healthAfter = 0;                      ///< his health just after it
            int64 rageBefore = 0;                       ///< his rage just before it, the engine's units (tenths)
            int64 rageAfter = 0;                        ///< his rage just after it, the engine's units (tenths)
        };

        /// One white swing of `camel` at `victim`, made (Unit::AttackerStateUpdate: its damage is dealt, its log sent
        /// and its procs run, then the Camel's own attack stopped, as StrikeAt stops his), `forced` armed for its
        /// outcome roll, and read in the same act: whether the seam answered the roll, the outcome (the victim state),
        /// the damage, absorbed, blocked and resisted parts and the total as the swing's own log shows them (`log`: the
        /// scenario's recorder, which holds the packet his client was sent; `logged` is false when no such packet came,
        /// a swing the engine refused or a victim that is no recorded player: the armed outcome then stays armed), and
        /// his health and rage before and after it. The total is the Camel's damage after armor and the taken
        /// modifiers, before the block (CamelDamage and NoArmor make it a known number). A blocked swing asks the
        /// critical block roll too (ForceCriticalBlock arms it; unarmed it draws against the aura 253 total, 0 for a
        /// warrior with no mastery). His health is not set first: a swing that must not kill him is the caller's to
        /// make safe (StageMaxHealth).
        static CamelSwing CamelSwingsAt(Unit& camel, Unit& victim, Combat::ForcedOutcome forced, Recorder const& log)
        {
            CamelSwing read;
            size_t const asked = ForcedOutcomes::LogSize();
            size_t const packets = log.Packets().size();
            read.healthBefore = int64(victim.GetHealth());
            read.rageBefore = int64(victim.GetPower(POWER_RAGE));
            Force(camel, Combat::ForcedRoll::WhiteSwing, forced);
            camel.AttackerStateUpdate(&victim);
            camel.AttackStop();
            read.healthAfter = int64(victim.GetHealth());
            read.rageAfter = int64(victim.GetPower(POWER_RAGE));
            uint64 const mine = camel.GetObjectGuid().GetRawValue();
            for (ForcedOutcomes::Asked const& ask : ForcedOutcomes::LogFrom(asked))
            {
                if (ask.attacker == mine && ask.roll == Combat::ForcedRoll::WhiteSwing)
                {
                    read.answered = ask.answered;
                    break;
                }
            }
            ReadSwingLog(log, packets, mine, victim.GetObjectGuid().GetRawValue(), read);
            return read;
        }

        /// Arms the critical block roll of `attacker`'s next blocked white swing: a critical block when `critical` (the
        /// blocked amount doubles), none when not (the roll takes no draw). The roll takes it once.
        static void ForceCriticalBlock(Unit const& attacker, bool critical)
        {
            Force(attacker, Combat::ForcedRoll::CriticalBlock,
                  critical ? Combat::ForcedOutcome::Crit : Combat::ForcedOutcome::Hit);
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

        /// What a blow or an environmental hit did to its victim, read in the act that made it.
        struct HitRead
        {
            int64 before = 0;                           ///< the victim's health after it was set to the maximum
            int64 after = 0;                            ///< the victim's health after the hit
            int64 lost = 0;                             ///< before less after
            int64 absorbed = 0;                         ///< the absorbed part (a blow); what took no health (a fall)
        };

        /// `attacker` strikes `victim` for `amount` of the school `school` by call, as the harness's blow step does
        /// through the calls the `.damage <amount> <school>` command makes: the victim's health set to its maximum
        /// first, then its CalculateDamageAbsorbAndResist, and, when anything is left, the attacker's DealDamageMods,
        /// DealDamage and SendAttackStateUpdate (no armor step: `amount` is what the victim takes before absorbs). The
        /// victim's health is read before and after in the same act (no regeneration, no aura state is read). The
        /// damage starts the attacker's own auto-attack (Unit::DealDamage, Attack), which would swing again on the next
        /// tick: it is stopped after the hit, as StrikeAt stops his. No duel starts. The combat state is what
        /// Unit::DealDamage made and is left so (the tank scenarios hold combat on purpose): a player source leaves
        /// both units in combat with each other and the source in contested PvP; a scenario that needs otherwise ends
        /// it itself.
        static HitRead BlowAt(Unit& attacker, Unit& victim, uint32 amount, SpellSchoolMask school)
        {
            HitRead read;
            victim.SetHealth(victim.GetMaxHealth());
            read.before = int64(victim.GetHealth());
            uint32 absorb = 0;
            uint32 resist = 0;
            victim.CalculateDamageAbsorbAndResist(&attacker, school, SPELL_DIRECT_DAMAGE, amount, &absorb, &resist);
            if (amount > absorb + resist)
            {
                uint32 left = amount - absorb - resist;
                attacker.DealDamageMods(&victim, left, &absorb);
                attacker.DealDamage(&victim, left, NULL, DIRECT_DAMAGE, school, NULL, false);
                attacker.SendAttackStateUpdate(HITINFO_NORMALSWING2, &victim, school, left, absorb, resist,
                                               VICTIMSTATE_NORMAL, 0);
            }
            attacker.AttackStop();
            read.after = int64(victim.GetHealth());
            read.lost = read.before - read.after;
            read.absorbed = int64(absorb);
            return read;
        }

        /// An environmental hit of `amount` on `p` by call (Player::EnvironmentalDamage of `type`: fire, lava, slime,
        /// fall, drowning), his health set to the maximum first and read before and after in the same act. The hit
        /// deals no proc; it takes lava's and slime's absorbs and resists and the DealDamageMods the blow takes, and it
        /// sends the log to his client. `absorbed` is the part of `amount` that took no health.
        static HitRead EnvironmentalHit(Player& p, EnviromentalDamage type, uint32 amount)
        {
            HitRead read;
            p.SetHealth(p.GetMaxHealth());
            read.before = int64(p.GetHealth());
            p.EnvironmentalDamage(type, amount);
            read.after = int64(p.GetHealth());
            read.lost = read.before - read.after;
            read.absorbed = int64(amount) - read.lost;
            return read;
        }

        /// What VengeanceRead found on a unit: Vengeance's buff 76691 held or not, the amounts of its three effects
        /// (MOD_ATTACK_POWER, MOD_RANGED_ATTACK_POWER and the 2 s PERIODIC_DUMMY), each 0 when it is not held, and the
        /// unit's attack power.
        struct VengeanceState
        {
            bool held = false;
            int32 melee = 0;                            ///< effect 0's amount
            int32 ranged = 0;                           ///< effect 1's amount
            int32 periodic = 0;                         ///< effect 2's amount
            int32 attackPower = 0;                      ///< GetTotalAttackPowerValue(BASE_ATTACK), truncated
        };

        /// Vengeance's buff 76691 on `unit` (any caster), whether it is held, the amounts of its three effects, and the
        /// unit's attack power (the main hand's, held or not), all read in the act that calls it.
        static VengeanceState VengeanceRead(Unit const& unit)
        {
            VengeanceState state;
            state.attackPower = int32(unit.GetTotalAttackPowerValue(BASE_ATTACK));
            SpellAuraHolder const* holder = unit.GetSpellAuraHolder(76691);
            if (!holder)
            {
                return state;
            }
            state.held = true;
            if (Aura const* melee = holder->GetAuraByEffectIndex(EFFECT_INDEX_0))
            {
                state.melee = melee->GetModifier()->m_amount;
            }
            if (Aura const* ranged = holder->GetAuraByEffectIndex(EFFECT_INDEX_1))
            {
                state.ranged = ranged->GetModifier()->m_amount;
            }
            if (Aura const* periodic = holder->GetAuraByEffectIndex(EFFECT_INDEX_2))
            {
                state.periodic = periodic->GetModifier()->m_amount;
            }
            return state;
        }

    protected:
        /// The u32 at `pos` of a recorded packet's `payload` (little endian), `pos` moved past it; false when it does
        /// not fit.
        static bool LogWord(std::vector<uint8> const& payload, size_t& pos, uint32& word)
        {
            if (pos + 4 > payload.size())
            {
                return false;
            }
            word = uint32(payload[pos]) | (uint32(payload[pos + 1]) << 8) | (uint32(payload[pos + 2]) << 16) |
                   (uint32(payload[pos + 3]) << 24);
            pos += 4;
            return true;
        }

        /// A guid packed at `pos` of `payload` (a mask byte, then a byte for each bit set), `pos` moved past it; false
        /// when it does not fit.
        static bool LogGuid(std::vector<uint8> const& payload, size_t& pos, uint64& guid)
        {
            if (pos >= payload.size())
            {
                return false;
            }
            uint8 const mask = payload[pos++];
            guid = 0;
            for (uint32 bit = 0; bit < 8; ++bit)
            {
                if ((mask >> bit) & 1u)
                {
                    if (pos >= payload.size())
                    {
                        return false;
                    }
                    guid |= uint64(payload[pos++]) << (bit * 8);
                }
            }
            return true;
        }

        /// The first SMSG_ATTACKERSTATEUPDATE `log` recorded from its `from`th packet on whose attacker and target are
        /// `attacker` and `target`, read into `read` (CamelSwingsAt's reads of the log): the hit info and victim state
        /// give the outcome, and the damage, the absorbed, resisted and blocked parts the amounts, as
        /// BuildAttackerStateUpdatePacket writes them (the hit info, the two packed guids, the damage and the overkill,
        /// the sub damage count and its 12 bytes each, the absorb and resist words when the hit info carries them, the
        /// victim state, two words, then the blocked word when the hit info carries it). False when no such packet
        /// came.
        static bool ReadSwingLog(Recorder const& log, size_t from, uint64 attacker, uint64 target, CamelSwing& read)
        {
            std::vector<Recorder::Seen> const& packets = log.Packets();
            for (size_t i = from; i < packets.size(); ++i)
            {
                if (packets[i].opcode != SMSG_ATTACKERSTATEUPDATE)
                {
                    continue;
                }
                std::vector<uint8> const& payload = packets[i].payload;
                size_t pos = 0;
                uint32 hitInfo = 0;
                uint32 damage = 0;
                uint32 word = 0;
                uint64 from64 = 0;
                uint64 to64 = 0;
                if (!LogWord(payload, pos, hitInfo) || !LogGuid(payload, pos, from64) || !LogGuid(payload, pos, to64) ||
                    from64 != attacker || to64 != target || !LogWord(payload, pos, damage) ||
                    !LogWord(payload, pos, word) || pos >= payload.size())
                {
                    continue;
                }
                size_t const count = payload[pos++];
                pos += count * 12;
                uint32 absorbed = 0;
                uint32 resisted = 0;
                uint32 blocked = 0;
                bool fits = true;
                if (hitInfo & (HITINFO_ABSORB | HITINFO_ABSORB2))
                {
                    fits = fits && LogWord(payload, pos, absorbed);
                    pos += count > 1 ? (count - 1) * 4 : 0;
                }
                if (hitInfo & (HITINFO_RESIST | HITINFO_RESIST2))
                {
                    fits = fits && LogWord(payload, pos, resisted);
                    pos += count > 1 ? (count - 1) * 4 : 0;
                }
                if (!fits || pos >= payload.size())
                {
                    continue;
                }
                VictimState const state = VictimState(payload[pos++]);
                if (!LogWord(payload, pos, word) || !LogWord(payload, pos, word) ||
                    ((hitInfo & HITINFO_BLOCK) && !LogWord(payload, pos, blocked)))
                {
                    continue;
                }
                read.logged = true;
                read.state = state;
                read.outcome = OutcomeOfLog(hitInfo, state);
                read.damage = int64(damage);
                read.absorbed = int64(absorbed);
                read.blocked = int64(blocked);
                read.resisted = int64(resisted);
                read.total = read.damage + read.absorbed + read.blocked + read.resisted;
                return true;
            }
            return false;
        }

        /// The outcome a swing's log shows, as Unit::CalculateMeleeDamage sets the hit info and the victim state for
        /// each outcome: an evade or an immune target (the outcome stays an evade there), a dodge, a parry, a miss, a
        /// block, a critical hit, a glancing blow, a crushing blow, else a normal hit.
        static MeleeHitOutcome OutcomeOfLog(uint32 hitInfo, VictimState state)
        {
            if (state == VICTIMSTATE_EVADES || state == VICTIMSTATE_IS_IMMUNE)
            {
                return MELEE_HIT_EVADE;
            }
            if (state == VICTIMSTATE_DODGE)
            {
                return MELEE_HIT_DODGE;
            }
            if (state == VICTIMSTATE_PARRY)
            {
                return MELEE_HIT_PARRY;
            }
            if (hitInfo & HITINFO_MISS)
            {
                return MELEE_HIT_MISS;
            }
            if (hitInfo & HITINFO_BLOCK)
            {
                return MELEE_HIT_BLOCK;
            }
            if (hitInfo & HITINFO_CRITICALHIT)
            {
                return MELEE_HIT_CRIT;
            }
            if (hitInfo & HITINFO_GLANCING)
            {
                return MELEE_HIT_GLANCING;
            }
            if (hitInfo & HITINFO_CRUSHING)
            {
                return MELEE_HIT_CRUSHING;
            }
            return MELEE_HIT_NORMAL;
        }

        /// The shared body of ArmsTalents and FuryTalents: the (talent id, rank index) pair of each rank spell of
        /// `rankSpells`, in its order.
        static std::vector<std::pair<uint32, uint32> > TalentPairsOf(std::vector<uint32> const& rankSpells)
        {
            std::vector<std::pair<uint32, uint32> > talents;
            for (uint32 spell : rankSpells)
            {
                TalentSpellPos const* pos = GetTalentSpellPos(spell);
                talents.push_back(std::make_pair(pos ? uint32(pos->talent_id) : 0u, pos ? uint32(pos->rank) : 0u));
            }
            return talents;
        }

        /// His maximum and current health set to `value` after the stage, for the reads of a heal: a later stat update
        /// resets the maximum, so the maximum is answered back to be read before the value is used.
        static uint32 StageMaxHealth(Player& p, uint32 value)
        {
            p.SetMaxHealth(value);
            p.SetHealth(value);
            return p.GetMaxHealth();
        }

        /// His mastery (PLAYER_MASTERY) in hundredths, the field's float rounded. The stage teaches no Mastery passive, and
        /// with none held the field is 0 whatever the rating (Player::UpdateMasteryAuras): a scenario that stages a
        /// rating (MasteryRating) lists the warrior's Mastery 86479 (aura 318) in its KitSpells.
        static int64 MasteryHundredths(Player const& p)
        {
            return int64(std::llround(double(p.GetFloatValue(PLAYER_MASTERY)) * 100.0));
        }

        /// His mastery as a trace prints it: the hundredths as a decimal with two places.
        static std::string MasteryText(Player const& p)
        {
            int64 const hundredths = MasteryHundredths(p);
            char text[32];
            snprintf(text, sizeof(text), "%lld.%02lld", (long long)(hundredths / 100), (long long)(std::llabs(hundredths) % 100));
            return text;
        }

        /// A forced outcome as a trace prints it.
        static char const* ForcedName(Combat::ForcedOutcome outcome)
        {
            switch (outcome)
            {
                case Combat::ForcedOutcome::Hit:    return "hit";
                case Combat::ForcedOutcome::Miss:   return "miss";
                case Combat::ForcedOutcome::Dodge:  return "dodge";
                case Combat::ForcedOutcome::Parry:  return "parry";
                case Combat::ForcedOutcome::Block:  return "block";
                case Combat::ForcedOutcome::Crit:   return "crit";
                case Combat::ForcedOutcome::Resist: return "resist";
            }
            return "?";
        }

        /// A white swing's outcome as a trace prints it.
        static char const* SwingName(MeleeHitOutcome outcome)
        {
            switch (outcome)
            {
                case MELEE_HIT_EVADE:       return "evade";
                case MELEE_HIT_MISS:        return "miss";
                case MELEE_HIT_DODGE:       return "dodge";
                case MELEE_HIT_BLOCK:       return "block";
                case MELEE_HIT_PARRY:       return "parry";
                case MELEE_HIT_GLANCING:    return "glancing";
                case MELEE_HIT_CRIT:        return "crit";
                case MELEE_HIT_CRUSHING:    return "crushing";
                case MELEE_HIT_NORMAL:      return "hit";
            }
            return "?";
        }

        /// A special attack's hit result as a trace prints it.
        static char const* MissName(SpellMissInfo result)
        {
            switch (result)
            {
                case SPELL_MISS_NONE:   return "hit";
                case SPELL_MISS_MISS:   return "miss";
                case SPELL_MISS_DODGE:  return "dodge";
                case SPELL_MISS_PARRY:  return "parry";
                default:                return "other";
            }
        }
    };
}

#endif
