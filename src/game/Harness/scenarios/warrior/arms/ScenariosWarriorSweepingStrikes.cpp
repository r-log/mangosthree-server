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
#include "Opcodes.h"
#include "spells/SpellCooldownMgr.h"
#include "Utilities/WorldClock.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarriorSweepingStrikes.cpp
 * @brief The scenarios of Sweeping Strikes: the copy of the first target's damage on a second unit, reduced by its
 * armor again and never a crit (1876), and the one copy of a cast that hits several targets (1877).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of 1876: Sweeping Strikes (12328) and its copies (12723, 26654), Mortal Strike (12294) and
        /// Overpower (7384), as prints.py writes them from the client data; the base prints (the stances, Defensive State,
        /// Victorious State and Victorious) come from WarriorPrints.
        std::vector<SpellPrint> const& SweepingStrikesPrints()
        {
            static std::vector<SpellPrint> const prints = WarriorPrints(
            {
// 12328: 26 fields, fnv ba87eed9
{ 12328, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12723: 26 fields, fnv 96468cad
{ 12723, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 26654: 26 fields, fnv 56bff75c
{ 26654, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12294: 72 fields, fnv eec36ce5
{ 12294, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 118 }, { "eff0.EffectBasePoints", -25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 121 }, { "eff1.EffectBasePoints", 94 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 80 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 7384: 49 fields, fnv 3d0de64e
{ 7384, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1062467535 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /// The fingerprints of 1877: Sweeping Strikes (12328) and its copies (12723, 26654), Cleave (845), Whirlwind (1680)
        /// and its off-hand hit (44949), as prints.py writes them.
        std::vector<SpellPrint> const& OncePrints()
        {
            static std::vector<SpellPrint> const prints = WarriorPrints(
            {
// 12328: 26 fields, fnv ba87eed9
{ 12328, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12723: 26 fields, fnv 96468cad
{ 12723, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 26654: 26 fields, fnv 56bff75c
{ 26654, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 845: 49 fields, fnv ed261d3c
{ 845, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectChainTargets", 2 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 1680: 72 fields, fnv a49cb74a
{ 1680, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 46 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_1", 14 }, { "eff1.EffectRealPointsPerLevel", 1054682907 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectBasePoints", 6 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 44949 }, { "eff2.ImplicitTarget_0", 22 }, { "eff2.EffectIndex", 2 } } },
// 44949: 49 fields, fnv cde1b4d1
{ 44949, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 46 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_1", 14 }, { "eff1.EffectRealPointsPerLevel", 1054682907 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /// What the two scenarios share: a level 85 human warrior with a two-hander in Battle Stance and Sweeping Strikes
        /// (12328, 30 rage, 10000 ms and a minute of cooldown, aura 4 with proc flags 0x14) put on him by call as a cast
        /// leaves it (1877 does not judge the cast; 1876 casts it once in its first act and reads it), Camel A three yards
        /// ahead and the others three yards to its side.
        class SweepingScenario : public WarriorStrikeScenario
        {
        public:
            SweepingScenario(char const* name, int order, char const* category) : WarriorStrikeScenario(name, order, category) {}

        protected:
            void AfterStage(Player& p) override
            {
                m_weapon = GiveTwoHander(p) != NULL;
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
                m_rec.Note(std::string("his two-hander: ") + (m_weapon ? "equipped" : "not equipped"));
            }

            /// Sweeping Strikes on him for a minute, ready to proc as a cast leaves it.
            void PutSweepingStrikes(Player& p)
            {
                PutReadyAura(&p, kSweepingStrikes, kMinuteMs, &p);
                m_rec.Note("Sweeping Strikes put on him by call, he its caster: " + HolderOf(&p, kSweepingStrikes));
            }

            /// He and the Camel held in combat with each other (out of combat a decay tick could take rage before a cast).
            static void HoldInCombat(Player& p, Creature& camel)
            {
                camel.Combat().AddThreat(&p, 100.0f);
                p.Combat().SetInCombatWith(&camel);
                camel.Combat().SetInCombatWith(&p);
            }

            /// Rage to the most, a hit, no block and a crit armed for the next special attack of his.
            static void ForceCrit(Player& p)
            {
                SetRage(p, 1000);
                DropForced();
                Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                Force(p, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
                Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Crit);
            }

            static constexpr uint32 kSweepingStrikes = 12328;
            static constexpr uint32 kCopy = 12723;                      ///< SCHOOL_DAMAGE bp 1, cannot crit; in DamageTables.cpp's no-done-percents table
            static constexpr uint32 kOldCopy = 26654;                   ///< NORMALIZED_WEAPON_DMG, the master's copy
            static constexpr int32 kMinuteMs = 60000;

            bool m_weapon = false;
        };

        /**
         * S1876 `warrior-sweeping-strikes`: Camel A three yards ahead of him and Camel B three yards to its side (the same
         * level and armor), Sweeping Strikes on him. Four hits at A, each with the outcome forced:
         *  1. a white swing (a hit);
         *  2. Mortal Strike (12294, a hit);
         *  3. Overpower (7384, a hit, after a dodged swing that makes it castable);
         *  4. Mortal Strike with a crit.
         * Sweeping Strikes' text reads "your melee attacks strike an additional nearby opponent". Its own cast is read first
         * (k0's act, rage 1000, the cast path in Battle Stance): 30 rage spent, the holder's 10000 ms, no charges and the
         * stored cooldown of 60000 ms (counted from the stored entry's end and the clock before and after the cast, never
         * printed as a time); then it is put back by call for the minute, as 1877 has it. Each hit casts 12723 at B
         * with the damage the hit dealt to A as its base points (its own bp 1 is replaced, #1042's rule); 12723 cannot crit
         * (its attributes) and takes no done percents (DamageTables.cpp's DAMAGE_WITHOUT_DONE_BONUS: the dealt damage it copies
         * already holds them), so B takes that damage reduced by B's armor again, which the engine's own
         * UnitCombat::CalcArmorReducedDamage reads (the fraction it keeps of a million, taken at the first act), within a point or
         * 1%. The crit's copy is the crit's dealt damage, not a crit. A white swing's damage is read from the swing's
         * SMSG_ATTACKERSTATEUPDATE (its first word after the two guids), a spell's from its damage log.
         *
         * `sweepingStrikes`: `cast=<rage spent>/<duration>/<charges>/<cooldown>,swing=<w>,mortalStrike=<w>,overpower=<w>,
         * crit=<w>`, <w> `ok` for one log of 12723 within
         * tolerance of A's damage after B's armor and no crit, `fresh` for a copy that is 26654's, `off` for one of 12723
         * outside the tolerance (or a crit), `none` for no copy, `nocrit` for a crit step that did not crit. OK at
         * `cast=300/10000/0/60000` (master's behaviour too) and `ok` four times on the head; the master's arm casts 26654 on
         * B, a fresh normalized weapon hit (`fresh` four times, BUG).
         */
        class WarriorSweepingStrikes : public SweepingScenario
        {
        public:
            WarriorSweepingStrikes() : SweepingScenario("warrior-sweeping-strikes", 1876, "sweepingStrikes") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kMortalStrike, kOverpower, kSweepingStrikes }; }

            std::vector<std::pair<float, float> > ExtraTargets() const override { return NearCamels(1); }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(600));                 // k0: Sweeping Strikes on him; its read arms nothing
                steps.push_back(Wait(1500));                // k1: the white swing, in its act
                Step strike = Cast(kMortalStrike, false);   // k2
                strike.clearCooldown = true;
                steps.push_back(strike);
                steps.push_back(Wait(1200));                // k3: the dodged swing Overpower is usable after, in its act
                Step overpower = Cast(kOverpower, false);   // k4
                overpower.clearCooldown = true;
                overpower.critAllowed = true;
                steps.push_back(overpower);
                Step crit = Cast(kMortalStrike, true);      // k5: the crit
                crit.clearCooldown = true;
                steps.push_back(crit);
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return SweepingStrikesPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel || st.targets.size() < 2)
                {
                    return;
                }
                Mark(st, k, atRead);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                Creature* const second = Get(st.targets[1]);
                if (!atRead)
                {
                    if (k == 0)
                    {
                        m_player = p->GetObjectGuid().GetRawValue();
                        CastSweepingStrikes(*p, reads);
                        PutSweepingStrikes(*p);
                        HoldInCombat(*p, *camel);
                        // the fraction of a hit B's armor lets through, from the engine's own reckoning
                        reads["armor"] = second ? int64(p->Combat().CalcArmorReducedDamage(second, kMillion)) : -1;
                        m_rec.Note("B's armor lets " + std::to_string(reads["armor"]) + " of " + U(kMillion) + " through");
                    }
                    else if (k == 1)
                    {
                        // a white swing at A, a hit: the proc runs inside the swing
                        DropForced();
                        Force(*p, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Hit);
                        StrikeAt(*p, camel);
                    }
                    else if (k == 3)
                    {
                        // a dodged swing: A becomes his combo target, the mark Overpower asks for
                        DropForced();
                        Force(*p, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Dodge);
                        StrikeAt(*p, camel);
                    }
                    return;
                }
                if (k == 1 || k == 3)
                {
                    // the next special attack: all the rage, a plain hit
                    HoldInCombat(*p, *camel);
                    SetRage(*p, 1000);
                    ForceCleanHit(*p);
                }
                else if (k == 4)
                {
                    HoldInCombat(*p, *camel);
                    ForceCrit(*p);
                }
                (void)reads;
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!m_weapon)
                {
                    return "INVALID(his two-hander did not hold in his main hand; the gear notes name what he holds)";
                }
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                int64 const kept = Kept(st, 0, "armor");
                if (kept <= 0)
                {
                    return "INVALID(B's armor reckoning was not read)";
                }
                double const through = double(kept) / double(kMillion);

                std::string value = "cast=" + std::to_string(Kept(st, 0, "spent")) + "/" + std::to_string(Kept(st, 0, "duration")) + "/" +
                                    std::to_string(Kept(st, 0, "charges")) + "/" + std::to_string(Kept(st, 0, "cooldown"));
                value += ",swing=" + Word(1, SwingDamage(1), false, through);
                value += ",mortalStrike=" + Word(2, FirstAmount(2, kMortalStrike), false, through);
                value += ",overpower=" + Word(4, FirstAmount(4, kOverpower), false, through);
                value += ",crit=" + Word(5, FirstAmount(5, kMortalStrike), true, through);
                bool const ok = value == "cast=300/10000/0/60000,swing=ok,mortalStrike=ok,overpower=ok,crit=ok";
                std::string const detail =
                    "Sweeping Strikes costs 30 rage, lasts 10000 ms with no charges and its cooldown is 60000 ms; each hit of his on A (a "
                    "white swing, Mortal Strike, Overpower and a Mortal Strike crit) casts 12723 on B for the damage the hit dealt A, "
                    "reduced by B's armor again and never a crit; the master casts 26654, a fresh normalized weapon hit";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// 12328 cast by the cast path in Battle Stance with all his rage, in this act: the rage it spent, its holder's
            /// duration and charges, and its stored cooldown in milliseconds. The cooldown is the stored entry's end less the
            /// clock read before the cast and after it (the cast takes no second): 60000 when the whole cooldown fits both, else
            /// the longer of the two; no wall-clock value is kept or printed. The holder is taken off him after it.
            void CastSweepingStrikes(Player& p, std::map<std::string, int64>& reads)
            {
                SetRage(p, 1000);
                int64 const before = WorldClock::NowUnixMs();
                uint32 const cast = CastAsHandler(&p, kSweepingStrikes, &p, 1);
                int64 const after = WorldClock::NowUnixMs();
                SpellAuraHolder* const holder = p.Auras().GetSpellAuraHolder(kSweepingStrikes);
                reads["cast"] = int64(cast);
                reads["spent"] = int64(1000) - int64(p.GetPower(POWER_RAGE));
                reads["duration"] = holder ? int64(holder->GetAuraDuration()) : -1;
                reads["charges"] = holder ? int64(holder->GetAuraCharges()) : -1;
                auto const& stored = p.Casting().GetSpellCooldownMgr().GetSpellCooldownMap();
                auto const entry = stored.find(kSweepingStrikes);
                int64 cooldown = -1;
                if (entry != stored.end())
                {
                    int64 const upTo = (entry->second.endMs - before) / 1000;
                    int64 const from = (entry->second.endMs - after) / 1000;
                    cooldown = (from <= kCooldownSeconds && kCooldownSeconds <= upTo) ? kCooldownSeconds * 1000 : upTo * 1000;
                }
                reads["cooldown"] = cooldown;
                m_rec.Note("his cast of " + U(kSweepingStrikes) + " (spell " + U(cast) + "): rage spent " + std::to_string(reads["spent"]) +
                           ", " + HolderOf(&p, kSweepingStrikes) + ", charges " + std::to_string(reads["charges"]) + ", stored cooldown " +
                           std::to_string(cooldown) + " ms; its holder taken off him");
                p.Auras().RemoveAurasDueToSpell(kSweepingStrikes);
            }

            /// The word of step k: A's damage `dealt` (0 for none) against the copies in its windows.
            std::string Word(uint32 k, int64 dealt, bool wantCrit, double through) const
            {
                std::vector<std::string> const copies = HitAmounts(k, kCopy);
                std::vector<std::string> const fresh = HitAmounts(k, kOldCopy);
                if (dealt <= 0)
                {
                    return "nohit";
                }
                if (wantCrit && !LastCrit(k))
                {
                    return "nocrit";
                }
                if (copies.empty())
                {
                    return fresh.empty() ? "none" : "fresh";
                }
                bool const crit = !copies[0].empty() && copies[0][copies[0].size() - 1] == 'c';
                bool const close = copies.size() == 1 && NearTo(double(AmountOf(copies[0])), double(dealt) * through, 1.0, 2.0);
                return close && !crit && fresh.empty() ? "ok" : "off";
            }

            /// The first damage log of `spell` in step k's windows, its amount; 0 for none.
            int64 FirstAmount(uint32 k, uint32 spell) const
            {
                std::vector<int64> const amounts = AmountsIn(k, spell);
                return amounts.empty() ? 0 : amounts[0];
            }

            /// Whether the damage log of step k's cast carries the crit mark.
            bool LastCrit(uint32 k) const
            {
                std::vector<std::string> const hits = HitAmounts(k, kMortalStrike);
                return !hits.empty() && hits[0][hits[0].size() - 1] == 'c';
            }

            /// The u32 at `pos` of `payload` (little endian), `pos` moved past it; false when it does not fit.
            static bool WordAt(std::vector<uint8> const& payload, size_t& pos, uint32& word)
            {
                if (pos + 4 > payload.size())
                {
                    return false;
                }
                word = uint32(payload[pos]) | uint32(payload[pos + 1]) << 8 | uint32(payload[pos + 2]) << 16 | uint32(payload[pos + 3]) << 24;
                pos += 4;
                return true;
            }

            /// A guid packed at `pos` (a mask byte, then a byte for each bit set), `pos` moved past it.
            static bool PackedAt(std::vector<uint8> const& payload, size_t& pos, uint64& guid)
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

            /// The damage of the first white swing of his in step k's windows (SMSG_ATTACKERSTATEUPDATE: the hit info, the
            /// two packed guids, then the swing's damage); 0 for none.
            int64 SwingDamage(uint32 k) const
            {
                for (std::string const& window : StepWindows(k))
                {
                    for (Recorder::Seen const* seen : m_rec.SeenIn(window, SMSG_ATTACKERSTATEUPDATE))
                    {
                        size_t pos = 0;
                        uint32 hitInfo = 0;
                        uint32 damage = 0;
                        uint64 attacker = 0;
                        uint64 victim = 0;
                        if (WordAt(seen->payload, pos, hitInfo) && PackedAt(seen->payload, pos, attacker) &&
                            PackedAt(seen->payload, pos, victim) && WordAt(seen->payload, pos, damage) && attacker == m_player)
                        {
                            return int64(damage);
                        }
                    }
                }
                return 0;
            }

            static constexpr uint32 kMortalStrike = 12294;
            static constexpr uint32 kOverpower = 7384;
            static constexpr uint32 kMillion = 1000000;
            static constexpr int64 kCooldownSeconds = 60;               ///< 12328's recovery of 60000 ms, in the whole seconds the store keeps
            static constexpr size_t kSteps = 6;

            uint64 m_player = 0;
        };

        /**
         * S1877 `warrior-sweeping-strikes-once`: three Camels within five yards of each other, Sweeping Strikes on him. A
         * cast that hits several targets copies once (section 7 ruling 2): Cleave (845, Battle Stance, hits two Camels), then
         * Whirlwind (1680, Berserker Stance, all three), each hit a plain one, each cast made with its cooldown taken off.
         * The copies of a cast are its logs of 12723 (the master's of 26654) in the cast's windows.
         *
         * `sweepingStrikesOnce`: `cleave=<hits>/<copies>,whirlwind=<hits>/<copies>`. OK at `cleave=2/1,whirlwind=3/1` on the
         * head; the master's arm copies every hit, `cleave=2/2,whirlwind=3/3` (BUG).
         */
        class WarriorSweepingStrikesOnce : public SweepingScenario
        {
        public:
            WarriorSweepingStrikesOnce() : SweepingScenario("warrior-sweeping-strikes-once", 1877, "sweepingStrikesOnce") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kCleave, kWhirlwind }; }

            std::vector<std::pair<float, float> > ExtraTargets() const override { return NearCamels(2); }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(600));                 // k0
                Step cleave = Cast(kCleave, false);         // k1
                cleave.clearCooldown = true;
                steps.push_back(cleave);
                Step whirlwind = Cast(kWhirlwind, false);   // k2
                whirlwind.clearCooldown = true;
                whirlwind.critAllowed = true;
                steps.push_back(whirlwind);
                steps.push_back(Wait(600));                 // k3
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return OncePrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel || st.targets.size() < kCamels)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (!atRead)
                {
                    if (k == 0)
                    {
                        PutSweepingStrikes(*p);
                        HoldInCombat(*p, *camel);
                    }
                    return;
                }
                if (k == 0)
                {
                    // Cleave: all the rage, a plain hit for each of its two targets and for each copy a master would make
                    HoldInCombat(*p, *camel);
                    SetRage(*p, 1000);
                    ForceCleanHits(*p, 4);
                }
                else if (k == 1)
                {
                    // Whirlwind: Berserker Stance (its own), Sweeping Strikes put on again whatever the change did to it
                    bool const stance = EnterStance(*p, kBerserkerStance);
                    PutSweepingStrikes(*p);
                    HoldInCombat(*p, *camel);
                    SetRage(*p, 1000);
                    ForceCleanHits(*p, 6);
                    m_rec.Note(std::string("Berserker Stance ") + (stance ? "entered" : "not entered"));
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!m_weapon)
                {
                    return "INVALID(his two-hander did not hold in his main hand; the gear notes name what he holds)";
                }
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                size_t const cleaveHits = AmountsIn(1, kCleave).size();
                size_t const cleaveCopies = HitAmounts(1, kCopy).size() + HitAmounts(1, kOldCopy).size();
                size_t const whirlHits = AmountsIn(2, kWhirlwind).size();
                size_t const whirlCopies = HitAmounts(2, kCopy).size() + HitAmounts(2, kOldCopy).size();
                std::string const value = "cleave=" + U(uint32(cleaveHits)) + "/" + U(uint32(cleaveCopies)) + ",whirlwind=" +
                                          U(uint32(whirlHits)) + "/" + U(uint32(whirlCopies));
                bool const ok = cleaveHits == 2 && cleaveCopies == 1 && whirlHits == 3 && whirlCopies == 1;
                std::string const detail =
                    "a cast that hits several targets under Sweeping Strikes copies once: Cleave's two hits and Whirlwind's three each "
                    "make one copy; the master copies every hit";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kCleave = 845;
            static constexpr uint32 kWhirlwind = 1680;
            static constexpr uint32 kCamels = 3;
            static constexpr size_t kSteps = 4;
        };
    }

    void RegisterWarriorSweepingStrikesScenarios(Runner& r)
    {
        r.Register(new WarriorSweepingStrikes());
        r.Register(new WarriorSweepingStrikesOnce());
    }
}
