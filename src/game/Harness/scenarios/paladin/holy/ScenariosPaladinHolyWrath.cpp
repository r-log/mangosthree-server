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

#include "scenarios/paladin/PaladinScenarioHelpers.h"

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
         * five
         * hostile creatures of level 85 within 10 yards of him, each of a type the stun answers to (every one has no
         * AI,
         * no script and no spell of its own; the notes print each one's entry and type): an Undead (Restless Infantry
         * 46823), a Demon (Horrorguard 39724), a Dragonkin (Twilight Spellbinder 53423), an Elemental (Burning Treant
         * 53832) and a Humanoid (Sand Pygmy 45190), and a hostile player (a mage of level 85 with that level's stats,
         * made hostile by his faction). Three steps, each acting at its start: the units that step is about made
         * attackable and hostile and the others unattackable (the unit flags: the area fill takes only the units that
         * can be attacked), every roll of the cast made a plain hit (magic hit, no resist, no partial resist, no crit),
         * his mana full and Holy Wrath ready, and the cast made as the cast handler makes it (CastAsHandler); it is
         * instant, so the damage logs fall in the step's own windows and the stuns (3 s) are read at its read:
         *  - step 0: the Undead alone;
         *  - step 1: the Undead, the Elemental, the Humanoid and the player, no glyph;
         *  - step 2: the five creatures and the player, Glyph of Holy Wrath (56420) put on him by call.
         *
         * `holyWrath`: `hits=<units struck>,dmg=<each step's damage>,stun=<units stunned>`; a unit's letter is U
         * (Undead), D (Demon), K (Dragonkin), E (Elemental), H (Humanoid) and P (the player), in that order. OK at
         * `hits=1/4/6,dmg=exact/exact/exact,stun=U/U/UDKE` (one line): each unit the cast hits takes one log of the
         * base the client's scaling gives (the table's value times 2.333, no variance) plus 0.61 of his Holy spell
         * power
         * (2812's text: "${0.61 x $SPH + m1} Holy damage divided among all targets") divided by the number of units
         * struck, whole (the creatures' logs are judged; the player's is counted: his taken modifiers are not the
         * creatures'), and only the Undead is stunned without the glyph, and with it the Demon, the Dragonkin and the
         * Elemental too, never the Humanoid or the player (the stun is 3 s, read 0.3 s after the cast). At the master
         * (the W1 top with world 22.16.046, which has taken the spell_bonus_data row of 2812 off) each unit takes the
         * base whole (`dmg=<amount>of<wanted>/...`, BUG) and every unit it strikes is stunned (`stun=U/UEHP/UDKEHP`,
         * BUG). INVALID when the spellbook refuses a cast, a creature or the player did not spawn or was not struck.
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

            /// The five creatures, each at its offset from the Camel (ahead of it, then across his front): all within
            /// 10 yards of him.
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { 1.0f, 3.0f }, { 1.0f, -3.0f }, { 3.0f, 5.0f }, { 3.0f, -5.0f }, { 0.0f, 6.0f } };
            }

            std::pair<uint32, uint32> ExtraTarget(size_t camel) const override
            {
                return std::make_pair(camel < kUnits - 1 ? kEntries[camel] : kEntries[0], uint32(85));
            }

            void AfterStage(Player& /*p*/) override
            {
                m_helper = ObjectGuid();
                float const y = P0.y + kHelperSide;
                if (Player* other = SpawnPlayer(P0.x, y, Ground(P0.x, y, P0.z), PlayerFacing(), CLASS_MAGE))
                {
                    other->SetLevel(kHelperLevel);
                    other->InitStatsForLevel(true);
                    other->setFaction(kMonsterFaction);
                    m_helper = other->GetObjectGuid();
                }
                m_rec.Note(std::string("a hostile player of level 85: ") + (m_helper ? "spawned" : "NOT spawned"));
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kStepMs));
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
                if (!p || !camel || st.targets.size() < kUnits)
                {
                    return;
                }
                Player* helper = m_helper ? sPlayerRegistry.Find(m_helper) : NULL;
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    // the stun of each unit, 0.3 s after the cast
                    for (uint32 unit = 0; unit < kUnits; ++unit)
                    {
                        Unit* held = UnitAt(st, unit, helper);
                        reads[std::string("stun") + kLetters[unit]] = held ? Holds(held, kHolyWrath) : -1;
                    }
                    return;
                }

                // the stage of the step: the units it is about attackable and hostile, the others not attackable
                camel->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
                uint32 mask = 0;
                for (uint32 unit = 0; unit < kUnits; ++unit)
                {
                    Unit* held = UnitAt(st, unit, helper);
                    if (!held)
                    {
                        continue;
                    }
                    held->RemoveAurasDueToSpell(kHolyWrath);
                    held->SetHealth(held->GetMaxHealth());
                    bool const in = (kIncluded[k] >> unit) & 1u;
                    if (in)
                    {
                        held->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);
                    }
                    else
                    {
                        held->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
                    }
                    held->setFaction(kMonsterFaction);
                    mask |= in ? (1u << unit) : 0u;
                }
                reads["mask"] = int64(mask);
                p->RemoveAurasDueToSpell(kGlyph);
                if (k == kGlyphStep)
                {
                    PutAura(p, kGlyph, p);
                    reads["glyph"] = Holds(p, kGlyph);
                }
                reads["sp"] = int64(std::max(p->SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_HOLY), 0));
                ReadyCast(*p, kHolyWrath);
                ArmMagicRolls(*p);
                reads["cast"] = CastAsHandler(p, kHolyWrath, p, uint8(k + 1)) ? 1 : 0;
                m_rec.Note("step " + U(k + 1) + ": Holy spell power " + U(uint32(reads["sp"])) + ", units in reach " +
                           U(uint32(Count(mask))) + ", the cast " +
                           (reads["cast"] ? "was taken" : "was refused by the spellbook") +
                           (k == kGlyphStep ? ", Glyph of Holy Wrath on him" : ""));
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
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    cast = cast && Kept(st, k, "cast") == 1;
                }
                if (!cast)
                {
                    return "INVALID(the spellbook refused Holy Wrath)";
                }
                if (Kept(st, kGlyphStep, "glyph") != 1)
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
                for (uint32 k = 0; k < kSteps; ++k)
                {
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
                        return "INVALID(step " + U(k + 1) + " did not strike the units it is about, and those alone: " +
                               U(uint32(logs.size())) + " logs for " + U(struck) + " units; the damage logs name them)";
                    }
                    int64 const share = int64(kSpellPowerShare * float(Kept(st, k, "sp")));
                    int64 const wanted = (int64(points) + share) / int64(std::max(struck, 1u));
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
                    hits += (k ? "/" : "") + U(struck);
                    damage += (k ? "/" : "") + (exact ? std::string("exact") : std::to_string(worst) + "of" +
                                                                                 std::to_string(wanted));
                    std::string stunned;
                    for (uint32 unit = 0; unit < kUnits; ++unit)
                    {
                        if (Kept(st, k, (std::string("stun") + kLetters[unit]).c_str()) == 1)
                        {
                            stunned += kLetters[unit];
                        }
                    }
                    stuns += (k ? "/" : "") + (stunned.empty() ? std::string("-") : stunned);
                    ok = ok && exact && stunned == kStunned[k];
                    detail += "step " + U(k + 1) + ": " + U(struck) + " struck, each creature wanted " +
                              std::to_string(wanted) + " ((" + std::to_string(points) + " + " + std::to_string(share) +
                              ") / " + U(struck) + "), stunned " + (stunned.empty() ? std::string("none") : stunned) +
                              "; ";
                }
                std::string const value = "hits=" + hits + ",dmg=" + damage + ",stun=" + stuns;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Holy Wrath divides its base and 0.61 of his spell power among the units it strikes and "
                       "stuns only Demons and Undead, and with the glyph Dragonkin and Elementals too; " + detail +
                       "the notes print each creature's entry and type)";
            }

        private:
            /// Every creature the scenario spawned has a letter, the hostile player the last: U, D, K, E, H, P.
            static constexpr uint32 kUnits = 6;
            static constexpr char kLetters[kUnits + 1] = "UDKEHP";
            /// The creatures' entries, in the letters' order, after the Camel: Restless Infantry (Undead), Horrorguard
            /// (Demon), Twilight Spellbinder (Dragonkin), Burning Treant (Elemental) and Sand Pygmy (Humanoid).
            static constexpr uint32 kEntries[kUnits - 1] = { 46823, 39724, 53423, 53832, 45190 };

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
            /// the
            /// gtSpellScaling value, its integer; the row has no variance): false when the data holds no such row.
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
            /// rolls
            /// and the crit roll of each unit the cast strikes (kMagicSets sets), whatever was armed before dropped.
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
            /// Enough sets for the six units of the last step.
            static constexpr uint32 kMagicSets = 8;
            static constexpr uint32 kStepMs = 2500;
            static constexpr size_t kSteps = 3;
            static constexpr uint32 kGlyphStep = 2;
            /// The units each step is about, by letter bits (U 1, D 2, K 4, E 8, H 16, P 32): the Undead; the Undead,
            /// the Elemental, the Humanoid and the player; every one.
            static constexpr uint32 kIncluded[kSteps] = { 1u, 1u | 8u | 16u | 32u, 63u };
            /// The letters of the units each step stuns.
            static constexpr char const* kStunned[kSteps] = { "U", "U", "UDKE" };

            ObjectGuid m_helper;
        };
    }

    void RegisterPaladinHolyWrathScenarios(Runner& r)
    {
        r.Register(new PaladinHolyWrath());
    }
}
