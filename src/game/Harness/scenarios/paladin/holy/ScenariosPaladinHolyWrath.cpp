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

#include "Harness/scenarios/paladin/PaladinScenarioHelpers.h"
#include "Opcodes.h"
#include "data/dbc/DBCStores.h"
#include "entities/player/PlayerRegistry.h"

#include <algorithm>
#include <cstdlib>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPaladinHolyWrath.cpp
 * @brief The scenario of Holy Wrath (2051): its damage divided among the units it strikes and its stun, which only
 * Demons and Undead take (Dragonkin and Elementals too with Glyph of Holy Wrath).
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2051 casts, puts on him or reaches beyond the base prints: Holy Wrath
        /// (2812), Glyph of Holy Wrath (56420, put on him by call) and the aura the Undead's template carries (33900),
        /// as prints.py writes them from the client data.
        std::vector<SpellPrint> const& HolyWrathPrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
            {
// 2812: 49 fields, fnv 68978e38
{ 2812, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 398 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 73 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.EffectRealPointsPerLevel", 1070386381 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 12 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 12 }, { "eff1.EffectRadiusIndex_0", 13 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 56420: 26 fields, fnv 048cc780
{ 56420, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 9007199254740992 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 33900: 26 fields, fnv ba87eed9
{ 33900, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S2051 `paladin-holy-wrath`: a level 85 human paladin with no talents, taught Holy Wrath (2812), 6000 spell
         * power as an item adds it, the Camel three yards ahead (made unattackable, so that it is never struck) and
         * six hostile creatures of level 85 within 10 yards of him, each of a type the stun answers to or the
         * divisor leaves out (every one has no AI, no script and no spell of its own; the notes print each one's entry
         * and type): an Undead (Restless Infantry 46823), a Demon (Horrorguard 39724), a Dragonkin (Twilight
         * Spellbinder 53423), an Elemental (Burning Treant 53832), a Humanoid (Sand Pygmy 45190) and a Critter (Shore
         * Crab 6827, a creature of type 8), and a hostile player (a mage of level 85 with that level's
         * stats, his enemy by free-for-all PvP: SetFFAPvP(true) on him and on the paladin, taken off again at the
         * last read). A faction would not make him hostile: between two players Unit::IsHostileTo and IsFriendlyTo
         * (UnitHostility.cpp) decide by duel, group, sanctuary, the two FFA flags and then the team, before the faction
         * template is read; both FFA flags make him hostile and not friendly to the paladin (the area fill of a
         * player-controlled caster takes the units he is not friendly to), and the test sits in the player-against-
         * player branch alone, so the creatures, whose side comes from their faction templates, are not touched by it.
         * Six steps: three casts, each in a step of 0.6 s followed by a step of
         * 1.9 s whose act reads the stuns (a cast every 2.5 s). A cast step acts at its start: the units that cast is
         * about made attackable and hostile and the others unattackable (the unit flags: the area fill takes only the
         * units that can be attacked), every roll of the cast made a plain hit (magic hit, no resist, no partial
         * resist, no crit), his mana full and Holy Wrath ready, and the cast made as the cast handler makes it
         * (CastAsHandler). The cast is instant, but its missile flies at 20 yd/s (Spell.dbc speed), so each unit is hit
         * the greater of its distance and 5 / 20 s after it: 0.25 s at 5 yd, 0.34 s at 6.7 yd and 0.39 s at 7.8 yd, the
         * last two after the 0.3 s read a single step would make. The damage logs fall in the cast step's windows (they
         * run to the read step's act); the stuns are read by the read step's act, 0.6 s after the cast, when every unit
         * has been hit and every stun still runs (the shortest, the Undead's third under diminishing returns, lasts
         * 0.75 s from its hit):
         *  - cast 0: the Undead alone;
         *  - cast 1: the Undead, the Elemental, the Humanoid, the Critter and the player, no glyph; the Critter dies of
         *    its hit (any damage kills a critter, UnitCombat::DealDamage, UnitCombatDamage.cpp, whatever its health),
         *    its damage log having been sent first;
         *  - cast 2: the five creatures that are not the Critter and the player (the corpse of the Critter is left
         *    unattackable: the area fill skips the dead), Glyph of Holy Wrath (56420) put on him by call.
         *
         * `holyWrath`: `hits=<units struck>,dmg=<each step's damage>,stun=<units stunned>`; a unit's letter is U
         * (Undead), D (Demon), K (Dragonkin), E (Elemental), H (Humanoid), C (the Critter) and P (the player), in that
         * order. OK at `hits=1/5/6,dmg=exact/exact/exact,stun=U/U/UDKE` (one line): each unit the cast hits takes one
         * log of the base the client's scaling gives (the table's value times 2.333, no variance) plus 0.61 of his
         * Holy spell power (2812's text: "${0.61 x $SPH + m1} Holy damage divided among all targets") divided by the
         * number of units the divisor counts, whole: the units struck but for a Critter (patch 4.0.6: critters no
         * longer count in the split; the Critter is struck and takes the same part as the others), the creatures' logs
         * and the Critter's judged and the player's counted (his taken modifiers are not the creatures'), and only the
         * Undead is stunned without the glyph, and with it the Demon, the Dragonkin and the Elemental too, never the
         * Humanoid, the Critter or the player (the stun is 3 s, less under diminishing returns, read 0.6 s after the
         * cast). At the W3 master (whose divisor counts the Critter) the cast with the Critter divides by one more
         * than it should: `hits=1/5/6,dmg=exact/<amount>of<wanted>/exact,stun=U/U/UDKE` (BUG; the last cast has no
         * Critter, so both trees divide it by the six it strikes). The Critter's death and the kill it credits move
         * this scenario's digest (death packets, a kill-creature criteria update when a criteria names 6827).
         * At the W1 master (world 22.16.046, which has taken the spell_bonus_data row of 2812 off) each unit took the
         * base whole (`dmg=<amount>of<wanted>/...`) and every unit it struck was stunned (`stun=U/UEHP/UDKEHP`).
         * INVALID when the spellbook refuses a cast, a creature or the player did not spawn or was not struck.
         */
        class PaladinHolyWrath : public PaladinSealScenario
        {
        public:
            PaladinHolyWrath() : PaladinSealScenario("paladin-holy-wrath", 2051, "holyWrath") {}

        protected:
            /// Holy Wrath: his stage teaches it.
            std::vector<uint32> KitSpells() const override { return { kHolyWrath }; }

            /// The spell power an item of that much adds, on top of what his intellect gives.
            int32 SpellPower() const override { return kStagedSpellPower; }

            /// The six creatures, each at its offset from the Camel (ahead of it, then across his front): all within
            /// 10 yards of him.
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { 1.0f, 3.0f }, { 1.0f, -3.0f }, { 3.0f, 5.0f }, { 3.0f, -5.0f }, { 0.0f, 6.0f },
                         { 2.0f, 1.0f } };
            }

            std::pair<uint32, uint32> ExtraTarget(size_t camel) const override
            {
                return std::make_pair(camel < kUnits - 1 ? kEntries[camel] : kEntries[0], uint32(85));
            }

            void AfterStage(Player& p) override
            {
                m_helper = ObjectGuid();
                float const y = P0.y + kHelperSide;
                bool hostile = false;
                if (Player* other = SpawnPlayer(P0.x, y, Ground(P0.x, y, P0.z), PlayerFacing(), CLASS_MAGE))
                {
                    other->SetLevel(kHelperLevel);
                    other->InitStatsForLevel(true);
                    p.SetFFAPvP(true);
                    other->SetFFAPvP(true);
                    hostile = p.IsHostileTo(other) && !p.IsFriendlyTo(other);
                    m_helper = other->GetObjectGuid();
                }
                m_rec.Note(std::string("a hostile player of level 85: ") + (m_helper ? "spawned" : "NOT spawned") +
                           "; his enemy by free-for-all PvP: " + (hostile ? "yes" : "no"));
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kStepMs[k]));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return HolyWrathPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                Player* helper = m_helper ? sPlayerRegistry.Find(m_helper) : NULL;
                if (atRead)
                {
                    // every step acts at its start and reads nothing at its read: a cast step's read would cast again
                    // 0.3 s after the cast and a read step's would read the stuns a second time; the last read takes
                    // the free-for-all PvP off him and the hostile player
                    if (k == kSteps - 1)
                    {
                        if (p)
                        {
                            p->SetFFAPvP(false);
                        }
                        if (helper)
                        {
                            helper->SetFFAPvP(false);
                        }
                    }
                    return;
                }
                if (!p || !camel || st.targets.size() < kUnits)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (!IsCastStep(k))
                {
                    // the stun of each unit of the cast before, read at this step's act: 0.6 s after that cast, when
                    // every unit has been hit (the missile flies at 20 yd/s: 0.25 to 0.39 s for the units at 5 to 7.8
                    // yd) and no stun has run out (the shortest, the Undead's third under diminishing returns, is 0.75
                    // s from its hit)
                    for (uint32 unit = 0; unit < kUnits; ++unit)
                    {
                        Unit* held = UnitAt(st, unit, helper);
                        reads[std::string("stun") + kLetters[unit]] = held ? Holds(held, kHolyWrath) : -1;
                    }
                    return;
                }

                // the stage of the cast: the units it is about attackable and hostile, the others not attackable
                uint32 const cast = k / 2;
                camel->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
                uint32 mask = 0;
                for (uint32 unit = 0; unit < kUnits; ++unit)
                {
                    Unit* held = UnitAt(st, unit, helper);
                    if (!held)
                    {
                        continue;
                    }
                    held->Auras().RemoveAurasDueToSpell(kHolyWrath);
                    held->SetHealth(held->GetMaxHealth());
                    bool const in = (kIncluded[cast] >> unit) & 1u;
                    if (in)
                    {
                        held->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);
                    }
                    else
                    {
                        held->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
                    }
                    if (held != helper)
                    {
                        held->setFaction(kMonsterFaction);      // a creature's side; the player's is his FFA flag
                    }
                    mask |= in ? (1u << unit) : 0u;
                }
                reads["mask"] = int64(mask);
                if (cast == 0)
                {
                    NoteUnits(st, helper);
                }
                p->Auras().RemoveAurasDueToSpell(kGlyph);
                if (cast == kGlyphCast)
                {
                    PutAura(p, kGlyph, p);
                    reads["glyph"] = Holds(p, kGlyph);
                }
                reads["sp"] = int64(std::max(p->Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_HOLY), 0));
                ReadyCast(*p, kHolyWrath);
                ArmMagicRolls(*p);
                reads["cast"] = CastAsHandler(p, kHolyWrath, p, uint8(cast + 1)) ? 1 : 0;
                m_rec.Note("cast " + U(cast + 1) + ": Holy spell power " + U(uint32(reads["sp"])) +
                           ", units in reach " + U(uint32(Count(mask))) + ", the cast " +
                           (reads["cast"] ? "was taken" : "was refused by the spellbook") +
                           (cast == kGlyphCast ? ", Glyph of Holy Wrath on him" : ""));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (st.targets.size() < kUnits || !m_helper)
                {
                    return "INVALID(a creature or the hostile player was not spawned; the notes name which)";
                }
                bool cast = true;
                for (uint32 c = 0; c < kCasts; ++c)
                {
                    cast = cast && Kept(st, 2 * c, "cast") == 1;
                }
                if (!cast)
                {
                    return "INVALID(the spellbook refused Holy Wrath)";
                }
                if (Kept(st, 2 * kGlyphCast, "glyph") != 1)
                {
                    return "INVALID(Glyph of Holy Wrath did not stand on him after it was put on)";
                }

                SpellEntry const* info = sSpellStore.LookupEntry(kHolyWrath);
                int32 points = 0;
                if (!info || !ScaledPoints(*info, points))
                {
                    return "INVALID(no scaling row or gtSpellScaling value for Holy Wrath at level 85)";
                }

                std::string hits;
                std::string damage;
                std::string stuns;
                std::string detail;
                bool ok = true;
                for (uint32 c = 0; c < kCasts; ++c)
                {
                    uint32 const k = 2 * c;
                    uint32 const mask = uint32(Kept(st, k, "mask"));
                    uint32 const struck = Count(mask);
                    std::map<uint64, int64> const logs = Logs(st, k);
                    // every unit the step is about was struck once, and no other
                    bool inReach = logs.size() == struck;
                    for (uint32 unit = 0; unit < kUnits; ++unit)
                    {
                        bool const in = (mask >> unit) & 1u;
                        inReach = inReach && (logs.count(RawOf(st, unit)) == (in ? 1u : 0u));
                    }
                    if (!inReach)
                    {
                        return "INVALID(cast " + U(c + 1) + " did not strike the units it is about, and those alone: " +
                               U(uint32(logs.size())) + " logs for " + U(struck) + " units; the damage logs name them)";
                    }
                    int64 const share = int64(kSpellPowerShare * float(Kept(st, k, "sp")));
                    // the Critter is struck and not counted in the divisor (patch 4.0.6)
                    uint32 const counted = struck - ((mask >> kCritterUnit) & 1u);
                    int64 const wanted = (int64(points) + share) / int64(std::max(counted, 1u));
                    bool exact = true;
                    int64 worst = wanted;
                    for (uint32 unit = 0; unit < kUnits - 1; ++unit)
                    {
                        std::map<uint64, int64>::const_iterator seen = logs.find(RawOf(st, unit));
                        if (seen == logs.end())
                        {
                            continue;
                        }
                        bool const matches = std::llabs(seen->second - wanted) <= kSlack;
                        exact = exact && matches;
                        worst = matches ? worst : seen->second;
                    }
                    hits += (c ? "/" : "") + U(struck);
                    damage += (c ? "/" : "") + (exact ? std::string("exact") : std::to_string(worst) + "of" +
                                                                                 std::to_string(wanted));
                    std::string stunned;
                    for (uint32 unit = 0; unit < kUnits; ++unit)
                    {
                        if (Kept(st, k + 1, (std::string("stun") + kLetters[unit]).c_str()) == 1)
                        {
                            stunned += kLetters[unit];
                        }
                    }
                    stuns += (c ? "/" : "") + (stunned.empty() ? std::string("-") : stunned);
                    ok = ok && exact && stunned == kStunned[c];
                    detail += "cast " + U(c + 1) + ": " + U(struck) + " struck, " + U(counted) + " counted, each "
                              "creature wanted " + std::to_string(wanted) + " ((" + std::to_string(points) + " + " +
                              std::to_string(share) + ") / " + U(counted) + "), stunned " +
                              (stunned.empty() ? std::string("none") : stunned) + "; ";
                }
                std::string const value = "hits=" + hits + ",dmg=" + damage + ",stun=" + stuns;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Holy Wrath divides its base and 0.61 of his spell power among the units it strikes but for "
                       "a critter and stuns only Demons and Undead, and with the glyph Dragonkin and Elementals too; " +
                       detail +
                       "the notes print each creature's entry and type)";
            }

        private:
            /// Every creature the scenario spawned has a letter, the hostile player the last: U, D, K, E, H, C, P.
            static constexpr uint32 kUnits = 7;
            static constexpr char kLetters[kUnits + 1] = "UDKEHCP";
            /// The letter index of the Critter, the one unit the divisor leaves out.
            static constexpr uint32 kCritterUnit = 5;
            /// The creatures' entries, in the letters' order, after the Camel: Restless Infantry (Undead), Horrorguard
            /// (Demon), Twilight Spellbinder (Dragonkin), Burning Treant (Elemental), Sand Pygmy (Humanoid) and Shore
            /// Crab (Critter, creature type 8).
            static constexpr uint32 kEntries[kUnits - 1] = { 46823, 39724, 53423, 53832, 45190, 6827 };

            /// Whether step k is a cast's (the even steps); the odd ones read the stuns of the cast before.
            static bool IsCastStep(uint32 k) { return k % 2 == 0; }

            /// Notes each creature's entry and creature type, as the template gives them (no guid).
            void NoteUnits(St const& st, Player* helper)
            {
                for (uint32 unit = 0; unit < kUnits; ++unit)
                {
                    if (Unit* held = UnitAt(st, unit, helper))
                    {
                        m_rec.Note(std::string("unit ") + kLetters[unit] + ": " +
                                   (unit == kUnits - 1 ? std::string("the hostile player")
                                                       : "creature " + U(held->GetEntry())) +
                                   ", creature type " + U(held->GetCreatureType()));
                    }
                }
            }

            /// The unit of letter `unit`: the creature of that extra target (the targets after the Camel), the player
            /// for the last.
            Unit* UnitAt(St const& st, uint32 unit, Player* helper) const
            {
                if (unit == kUnits - 1)
                {
                    return helper;
                }
                return unit + 1 < st.targets.size() ? Get(st.targets[unit + 1]) : NULL;
            }

            /// The raw guid of the unit of letter `unit`, as a damage log names it.
            uint64 RawOf(St const& st, uint32 unit) const
            {
                if (unit == kUnits - 1)
                {
                    return m_helper.GetRawValue();
                }
                return unit + 1 < st.targets.size() ? st.targets[unit + 1].GetRawValue() : 0;
            }

            /// The damage logs of Holy Wrath in step k's windows: the total (damage, absorbed and resisted) of each
            /// victim's first log, by the victim's raw guid.
            std::map<uint64, int64> Logs(St const& /*st*/, uint32 k) const
            {
                std::map<uint64, int64> logs;
                std::vector<std::string> const windows = StepWindows(k);
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    Recorder::Seen const& packet = packets[i];
                    Trace::SpellDamageLog log;
                    if (packet.opcode != SMSG_SPELLNONMELEEDAMAGELOG || packet.payload.empty() ||
                        std::find(windows.begin(), windows.end(), packet.window) == windows.end() ||
                        !Trace::ReadSpellDamageLog(&packet.payload[0], packet.payload.size(), log) ||
                        log.spell != kHolyWrath || logs.count(log.target))
                    {
                        continue;
                    }
                    logs[log.target] = int64(log.damage) + int64(log.absorb) + int64(log.resist);
                }
                return logs;
            }

            /// Holy Wrath's base points at level 85 by the client's rule (Spell_C.cpp: the scaling coefficient times
            /// the gtSpellScaling value, its integer; the row has no variance): false when the data holds no such row.
            static bool ScaledPoints(SpellEntry const& info, int32& points)
            {
                SpellScalingEntry const* scaling = info.GetSpellScaling();
                if (!scaling || !scaling->Coefficient[0])
                {
                    return false;
                }
                uint32 const level = 85;
                uint32 const row = scaling->Class == uint32(-1) ? uint32(MAX_CLASSES - 1) : scaling->Class - 1;
                GtSpellScalingEntry const* gt = sGtSpellScalingStore.LookupEntry(row * GT_MAX_LEVEL + level - 1);
                if (!gt)
                {
                    return false;
                }
                points = int32(scaling->Coefficient[0] * gt->value);
                return true;
            }

            /// How many bits `mask` holds.
            static uint32 Count(uint32 mask)
            {
                uint32 count = 0;
                for (uint32 unit = 0; unit < kUnits; ++unit)
                {
                    count += (mask >> unit) & 1u;
                }
                return count;
            }

            /// A plain hit armed for each roll the next casts of his make: the magic hit, resist and partial-resist
            /// rolls and the crit roll of each unit the cast strikes (kMagicSets sets), whatever was armed before
            /// dropped.
            static void ArmMagicRolls(Player& p)
            {
                DropForced();
                for (uint32 set = 0; set < kMagicSets; ++set)
                {
                    Force(p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::MagicResist, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::PartialResist, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                }
            }

            static constexpr uint32 kHolyWrath = 2812;
            static constexpr uint32 kGlyph = 56420;
            static constexpr uint32 kMonsterFaction = 14;
            static constexpr uint32 kHelperLevel = 85;
            static constexpr float kHelperSide = 5.0f;
            static constexpr int32 kStagedSpellPower = 6000;
            /// 2812's text: 0.61 of the Holy spell power added to the base.
            static constexpr float kSpellPowerShare = 0.61f;
            static constexpr int64 kSlack = 2;
            /// Enough sets for the seven units of the last step.
            static constexpr uint32 kMagicSets = 8;
            /// Three casts, each followed by a step that reads the stuns: the cast's step lasts 0.6 s (the read comes
            /// after the last hit of the missile, which flies at 20 yd/s, and before the shortest stun ends), the read
            /// step 1.9 s, so that a cast comes every 2.5 s.
            static constexpr size_t kCasts = 3;
            static constexpr size_t kSteps = 2 * kCasts;
            static constexpr uint32 kStepMs[kSteps] = { 600, 1900, 600, 1900, 600, 1900 };
            static constexpr uint32 kGlyphCast = 2;
            /// The units each step is about, by letter bits (U 1, D 2, K 4, E 8, H 16, C 32, P 64): the Undead; the
            /// Undead, the Elemental, the Humanoid, the Critter and the player; every one but the Critter, which the
            /// first hit it takes has killed (any damage kills a critter: its corpse is no unit the area fill takes).
            static constexpr uint32 kIncluded[kCasts] = { 1u, 1u | 8u | 16u | 32u | 64u, 127u & ~32u };
            /// The letters of the units each step stuns.
            static constexpr char const* kStunned[kCasts] = { "U", "U", "UDKE" };

            ObjectGuid m_helper;
        };
    }

    void RegisterPaladinHolyWrathScenarios(Runner& r)
    {
        r.Register(new PaladinHolyWrath());
    }
}
