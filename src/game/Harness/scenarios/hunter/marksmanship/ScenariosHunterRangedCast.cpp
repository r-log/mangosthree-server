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

#include "Harness/scenarios/hunter/HunterScenarioHelpers.h"
#include "entities/player/Player.h"
#include "spells/pipeline/Spell.h"

#include <map>
#include <memory>
#include <string>
#include <vector>

/**
 * @file ScenariosHunterRangedCast.cpp
 * @brief The cast times of ranged abilities (2571) and the range inside which a player cannot shoot (2572).
 */

namespace Harness
{
    namespace
    {
        /**
         * S2571 `hunter-cast-times`: the cast time SMSG_SPELL_START carries. The hunter casts Arcane Shot (3044),
         * Concussive Shot (5116), Steady Shot (56641), Aimed Shot (19434) and Steady Shot under Rapid Fire (3045, 40%
         * ranged haste) at a Camel 25 yards ahead; a rogue friend with a thrown weapon casts Fan of Knives (51723); a
         * warrior friend casts Shoot (3018) with a bow and Throw (2764) with a thrown weapon.
         *
         * OK at `arcane=0,concussive=0,steady=2000,aimed=2900,rapid=1428,knives=0,shoot=1500,throw=500`: the client's
         * cast times, 2000 / 1.4 cut under Rapid Fire. BUG with 500 ms added to every ranged ability:
         * `arcane=500,concussive=500,steady=2500,aimed=3400,rapid=1928,knives=500,shoot=2000,throw=1000`.
         */
        class HunterCastTimes : public HunterProofScenario
        {
        public:
            HunterCastTimes() : HunterProofScenario("hunter-cast-times", 2571, "hunterCastTimes") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kAimed }; }

            std::vector<Step> Steps() const override
            {
                return std::vector<Step>(kSteps, WaitRead(kActMs, kReadAtMs));
            }

            std::vector<SpellPrint> Prints() const override
            {
                return HunterPrints({
// 3044: 49 fields, fnv a152202d
{ 3044, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 61 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1056763281 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 5116: 49 fields, fnv 739527f9
{ 5116, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 191 }, { "eff1.EffectBasePoints", 7 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 56641: 72 fields, fnv 88fc46be
{ 56641, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 62 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1056763281 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 19434: 49 fields, fnv 639e3d4d
{ 19434, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 132 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1053609165 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 3045: 26 fields, fnv c9d22e32
{ 3045, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 140 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 51723: 26 fields, fnv 3eabfb83
{ 51723, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 80 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 14 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 3018: 26 fields, fnv 7bac6bf5
{ 3018, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 2764: 26 fields, fnv 7bac6bf5
{ 2764, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || k >= kSteps || !p)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (!atRead)
                {
                    if (camel)
                    {
                        Cast(*p, *camel, k, reads);
                    }
                }
                else if (m_caster)
                {
                    reads["ms"] = StartedCastTime(m_rec, m_from, *m_caster, SpellOf(k));
                    m_rec.Note("cast time of " + std::to_string(SpellOf(k)) + ": " + std::to_string(reads["ms"]));
                }
                if (atRead && k + 1 == kSteps)
                {
                    GroupBreak(*p);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run)";
                }
                static char const* const kNames[] = { "arcane", "concussive", "steady", "aimed", "rapid",
                                                      "knives", "shoot", "throw" };
                std::string value;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    if (Kept(st, k, "staged") != 1 || Kept(st, k, "ms") < 0)
                    {
                        return "INVALID(the caster, his weapon, Rapid Fire or the cast's start of step " +
                               std::to_string(k) + " is missing)";
                    }
                    value += std::string(k ? "," : "") + kNames[k] + "=" + std::to_string(Kept(st, k, "ms"));
                }
                bool const ok = value == "arcane=0,concussive=0,steady=2000,aimed=2900,rapid=1428,"
                                         "knives=0,shoot=1500,throw=500";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "a ranged ability takes the client's cast time over ranged haste, nothing added)";
            }

        private:
            static constexpr uint32 kArcane = 3044;
            static constexpr uint32 kConcussive = 5116;
            static constexpr uint32 kSteady = 56641;
            static constexpr uint32 kAimed = 19434;
            static constexpr uint32 kRapidFire = 3045;
            static constexpr uint32 kKnives = 51723;
            static constexpr uint32 kShoot = 3018;
            static constexpr uint32 kThrow = 2764;
            static constexpr uint32 kThrown = 29007;        ///< Weighted Throwing Axe
            static constexpr uint32 kBowSkill = 264;
            static constexpr uint32 kThrownSkill = 2567;
            static constexpr size_t kSteps = 8;
            static constexpr uint32 kActMs = 4500;
            static constexpr uint32 kReadAtMs = 4000;

            static uint32 SpellOf(uint32 k)
            {
                static uint32 const kSpellOfStep[] = { kArcane, kConcussive, kSteady, kAimed, kSteady,
                                                       kKnives, kShoot, kThrow };
                return k < kSteps ? kSpellOfStep[k] : 0;
            }

            /// Step k's cast, untriggered, by the hunter (0 to 4), the rogue (5) or the warrior (6 and 7).
            void Cast(Player& p, Creature& camel, uint32 k, std::map<std::string, int64>& reads)
            {
                uint32 const spell = SpellOf(k);
                Unit* target = &camel;
                bool staged = true;
                m_caster = &p;
                if (k == 4)
                {
                    ReadyAgain(p, kRapidFire);
                    p.CastSpell(&p, kRapidFire, true);
                    staged = Holds(&p, kRapidFire) == 1;
                }
                else if (k == 5)
                {
                    m_caster = FriendCaster(CLASS_ROGUE);
                    if (m_caster)
                    {
                        m_caster->learnSpell(kThrownSkill, false);
                        staged = GiveRanged(*m_caster, kThrown) != NULL;
                        m_caster->SetPower(POWER_ENERGY, m_caster->GetMaxPower(POWER_ENERGY));
                        target = m_caster;
                    }
                }
                else if (k == 6)
                {
                    m_warrior = FriendCaster(CLASS_WARRIOR);
                    m_caster = m_warrior;
                    if (m_caster)
                    {
                        m_caster->learnSpell(kBowSkill, false);
                        m_caster->learnSpell(kThrownSkill, false);
                        staged = GiveRanged(*m_caster, kBow) != NULL;
                    }
                }
                else if (k == 7)
                {
                    m_caster = m_warrior;
                    if (m_caster)
                    {
                        staged = GiveRanged(*m_caster, kThrown) != NULL;
                    }
                }
                reads["staged"] = m_caster && staged ? 1 : 0;
                if (!m_caster)
                {
                    return;
                }
                ReadyAgain(*m_caster, spell);
                if (m_caster == &p)
                {
                    SetFocus(p, 100);
                }
                m_from = m_rec.Packets().size();
                m_caster->CastSpell(target, spell, false);
            }

            Player* m_caster = NULL;
            Player* m_warrior = NULL;
            size_t m_from = 0;
        };

        /**
         * S2572 `hunter-dead-zone`: the Camel 3 yards ahead of the hunter, inside melee reach: Arcane Shot (3044), Auto
         * Shot (75) and, with a polearm, Raptor Strike (2973); then the Camel at 10 yards: Arcane Shot. A shot reads
         * `ok` when its SPELL_GO came, else the refusal; Auto Shot reads `ok` when it shot and stays armed, and for a
         * disarmed one what the engine's own strict check answers him there.
         *
         * OK at `near=too-close/too-close/ok,far=ok`: rows 197 and 2 of SpellRange.dbc, a ranged row and the melee row.
         * BUG with no range inside which a shot is refused: `near=ok/ok/ok,far=ok`.
         */
        class HunterDeadZone : public HunterProofScenario
        {
        public:
            HunterDeadZone() : HunterProofScenario("hunter-dead-zone", 2572, "hunterDeadZone") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return std::vector<Step>(kSteps, WaitRead(kActMs, kReadAtMs));
            }

            std::vector<SpellPrint> Prints() const override
            {
                return HunterPrints({
// 3044: 49 fields, fnv a152202d
{ 3044, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 61 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1056763281 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 75: 26 fields, fnv 7bac6bf5
{ 75, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 2973: 26 fields, fnv 595315ad
{ 2973, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || k >= kSteps || !p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (!atRead)
                {
                    Cast(*p, *camel, k, reads);
                    return;
                }
                uint32 const spell = SpellOf(k);
                int64 const went = CastsSince(m_rec, m_from, *p, spell) ? 1 : 0;
                int32 result = CastFailedResult(k, spell);
                if (spell == kAutoShot)
                {
                    bool const on = AutoShotOn(*p);
                    reads["kept"] = on == (went == 1) ? 1 : 0;
                    if (!on && !went)
                    {
                        result = AutoShotRefusal(*p, *camel);
                    }
                    StopAutoShot(*p);
                }
                reads["went"] = went;
                reads["result"] = result;
                m_rec.Note(std::to_string(spell) + ": " + (went ? "went" : "did not go") + ", " + RefusalName(result));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run)";
                }
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    if (Kept(st, k, "reach") != (k + 1 < kSteps ? 1 : 0) || Kept(st, k, "weapon") != 1)
                    {
                        return "INVALID(the Camel's distance or the polearm of step " + std::to_string(k) +
                               " did not hold)";
                    }
                }
                std::string const value = "near=" + Answer(st, 0) + "/" + Answer(st, 1) + "/" + Answer(st, 2) +
                                          ",far=" + Answer(st, 3);
                return value + (value == "near=too-close/too-close/ok,far=ok" ? "(OK: " : "(BUG: ") +
                       "a player cannot shoot a target in melee reach, and can strike it)";
            }

        private:
            static constexpr uint32 kArcane = 3044;
            static constexpr uint32 kRaptorStrike = 2973;
            static constexpr size_t kSteps = 4;
            static constexpr uint32 kActMs = 2500;
            static constexpr uint32 kReadAtMs = 1800;
            static constexpr float kNear = 3.0f;
            static constexpr float kFar = 10.0f;

            static uint32 SpellOf(uint32 k)
            {
                return k == 1 ? kAutoShot : k == 2 ? kRaptorStrike : kArcane;
            }

            /// `ok` for a cast that went, else the refusal; `disarmed` for an Auto Shot that shot and was then taken
            /// off, or stayed armed without a shot.
            static std::string Answer(St const& st, uint32 k)
            {
                if (SpellOf(k) == kAutoShot && Kept(st, k, "kept") != 1)
                {
                    return Kept(st, k, "went") == 1 ? "disarmed" : "no-shot";
                }
                int32 const result = int32(Kept(st, k, "result"));
                return result >= 0 ? RefusalName(result) : Kept(st, k, "went") == 1 ? "ok" : "none";
            }

            /// Step k's act: the Camel placed, then the shot or the strike.
            void Cast(Player& p, Creature& camel, uint32 k, std::map<std::string, int64>& reads)
            {
                if (k == 0)
                {
                    GiveMelee(p, kPolearm);
                }
                PlaceTarget(p, camel, k + 1 < kSteps ? kNear : kFar);
                reads["reach"] = InMeleeReach(p, camel) ? 1 : 0;
                reads["weapon"] = HeldIn(p, EQUIPMENT_SLOT_MAINHAND) == kPolearm ? 1 : 0;
                uint32 const spell = SpellOf(k);
                ReadyCast(p, spell);
                m_from = m_rec.Packets().size();
                if (spell == kAutoShot)
                {
                    StartAutoShot(p, camel);
                }
                else
                {
                    p.CastSpell(&camel, spell, false);
                }
            }

            /// What the strict check of an armed Auto Shot, the one that disarms it, answers him now.
            static int32 AutoShotRefusal(Player& p, Unit& target)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(kAutoShot);
                if (!info)
                {
                    return -1;
                }
                SpellCastTargets targets;
                targets.setUnitTarget(&target);
                std::unique_ptr<Spell> probe(new Spell(&p, info, false));
                probe->m_targets = targets;
                return int32(probe->CheckCast(true));
            }

            size_t m_from = 0;
        };
    }

    void RegisterHunterRangedCastScenarios(Runner& r)
    {
        r.Register(new HunterCastTimes());
        r.Register(new HunterDeadZone());
    }
}
