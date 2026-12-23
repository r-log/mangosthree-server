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
#include "combat/ArmorReduction.h"
#include "entities/player/PlayerRegistry.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarriorColossusSmash.cpp
 * @brief The scenarios of Colossus Smash's armor bypass and its glyph (1846) and of its own blow, which the bypass does
 * not reach (1901).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of Colossus Smash (86346), Glyph of Colossus Smash (89003), Sunder Armor (58567) and Heroic
        /// Strike (78), as prints.py writes them from the client data; the base prints (the stances, Defensive State,
        /// Victorious State and Victorious) come from WarriorPrints.
        std::vector<SpellPrint> const& ColossusSmashPrints()
        {
            static std::vector<SpellPrint> const prints = WarriorPrints(
            {
// 86346: 72 fields, fnv 6a817714
{ 86346, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 120 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 345 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 150 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 89003: 26 fields, fnv 95f7a02f
{ 89003, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", -1000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 8589934592 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 58567: 72 fields, fnv d76dbc39
{ 58567, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 101 }, { "eff0.EffectBasePoints", -4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 63 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 4 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 78: 49 fields, fnv 9ebf1251
{ 78, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 60 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1056964608 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1846 `warrior-colossus-smash`: a level 85 human warrior in Battle Stance with a Camel three yards ahead and a
         * hostile level 85 human player (his enemy by free-for-all PvP) three yards ahead and two to the side. Each of the
         * two has armor put on by call when it holds little (the Camel up to 8000, the player up to 12000), so that the
         * armor factor is large enough to read. Every cast has a plain hit forced for it and rage set to its maximum.
         * Steps:
         *  0. a wait: the armor factor of each victim read, as the engine reckons it for his blows (UnitCombat::CalcArmorReducedDamage
         *     of 100000 damage, so the answer is the damage left of 100000);
         *  1. Heroic Strike (78) at the Camel, before any Smash;
         *  2. Glyph of Colossus Smash (89003) put on him by call, he its caster, then Colossus Smash (86346) at the Camel:
         *     the Camel's factor read again, and the stacks of Sunder Armor (58567) it holds;
         *  3. Heroic Strike at the Camel, inside the 6 s of the Smash;
         *  4. a wait whose act is Heroic Strike at the player, before any Smash;
         *  5. a wait whose act is Colossus Smash at the player: his factor read again;
         *  6. a wait whose act is Heroic Strike at the player, inside the 6 s of the Smash;
         *  7. a wait that marks the end.
         *
         * The client's text of Colossus Smash reads "allowing your attacks to entirely bypass 100% of their armor for 6 sec.
         * Bypasses less armor on players" (aura 345, 100); patch 4.1.0 made it 50% of a player's armor, a ruling of medium
         * confidence the plan keeps. So inside the window the Camel's factor leaves all 100000 and the player's leaves what
         * half his armor leaves (Combat::ArmorReducedDamage, the pinned leaf, at half his armor), and a Heroic Strike deals
         * the ratio of those two factors more than the one before the Smash. The glyph's text is "also applies the Sunder
         * Armor effect to your target": one stack on the Camel.
         *
         * `colossusSmash`: `camel=<left before>/<left inside>,player=<left before>/<left inside>/<wanted>,hits=<Camel
         * before>/<inside>,<player before>/<inside>,stacks=<Sunder Armor on the Camel>`. OK when the Camel keeps part of
         * 100000 before and all of it inside, the player's inside is the wanted number and is more than before, each pair of
         * hits is in the ratio of its pair of factors to 1.5%, and one stack stands. The master's Smash changes no factor
         * (inside equals before) and puts no stack on: BUG.
         */
        class WarriorColossusSmash : public WarriorStrikeScenario
        {
        public:
            WarriorColossusSmash() : WarriorStrikeScenario("warrior-colossus-smash", 1846, "colossusSmash") {}

            void Prepare() override
            {
                m_hostile = ObjectGuid();
                WarriorStrikeScenario::Prepare();
            }

        protected:
            std::vector<uint32> KitSpells() const override { return { kHeroicStrike, kColossusSmash }; }

            void AfterStage(Player& p) override
            {
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
                m_hostile = StageHostile(p);
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(600));
                Step before = Cast(kHeroicStrike, false);
                before.clearCooldown = true;
                steps.push_back(before);
                Step smash = Cast(kColossusSmash, false);
                smash.clearCooldown = true;
                smash.critAllowed = true;
                steps.push_back(smash);
                Step inside = Cast(kHeroicStrike, false);
                inside.clearCooldown = true;
                steps.push_back(inside);
                steps.push_back(Wait(kPlayerStepMs));
                steps.push_back(Wait(kPlayerStepMs));
                steps.push_back(Wait(kPlayerStepMs));
                steps.push_back(Wait(600));
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return ColossusSmashPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                Player* hostile = sPlayerRegistry.Find(m_hostile);
                if (!hostile)
                {
                    m_rec.Note("the hostile player did not spawn");
                    return;
                }
                if (!atRead)
                {
                    if (k == 0)
                    {
                        AddArmorWhenLow(*camel, kCamelArmor, "the Camel");
                        AddArmorWhenLow(*hostile, kPlayerArmor, "the hostile player");
                    }
                    else if (k == 4 || k == 6)
                    {
                        reads["cast"] = int64(PlayerCast(*p, kHeroicStrike, hostile, k, 1));
                    }
                    else if (k == 5)
                    {
                        reads["cast"] = int64(PlayerCast(*p, kColossusSmash, hostile, k, 2));
                    }
                    return;
                }
                switch (k)
                {
                    case 0:
                        reads["camel"] = LeftOf(*p, camel);
                        reads["player"] = LeftOf(*p, hostile);
                        m_rec.Note("the armor factor before any Smash, of 100000 damage left: Camel " + std::to_string(reads["camel"]) +
                                   ", player " + std::to_string(reads["player"]));
                        ArmCast(*p, 1);
                        break;
                    case 1:
                        // the glyph, then the Smash
                        PutAura(p, kGlyph, p);
                        m_rec.Note("Glyph of Colossus Smash put on him by call, he its caster: " + HolderOf(p, kGlyph));
                        ArmCast(*p, 2);
                        break;
                    case 2:
                    {
                        reads["camel"] = LeftOf(*p, camel);
                        SpellAuraHolder* sunder = camel->Auras().GetSpellAuraHolder(kSunderArmor);
                        reads["stacks"] = sunder ? int64(sunder->GetStackAmount()) : 0;
                        reads["smash"] = Holds(camel, kColossusSmash);
                        m_rec.Note("after the Smash on the Camel: its factor " + std::to_string(reads["camel"]) + ", Smash held " +
                                   std::to_string(reads["smash"]) + ", Sunder Armor stacks " + std::to_string(reads["stacks"]));
                        ArmCast(*p, 1);
                        break;
                    }
                    case 5:
                        reads["player"] = LeftOf(*p, hostile);
                        reads["wanted"] = HalfArmorLeft(*p, *hostile);
                        reads["smash"] = Holds(hostile, kColossusSmash);
                        m_rec.Note("after the Smash on the player: his factor " + std::to_string(reads["player"]) + " (wanted " +
                                   std::to_string(reads["wanted"]) + "), Smash held " + std::to_string(reads["smash"]));
                        break;
                    default:
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(kSteps) + ")";
                }
                int64 const camelBefore = Kept(st, 0, "camel");
                int64 const camelInside = Kept(st, 2, "camel");
                int64 const playerBefore = Kept(st, 0, "player");
                int64 const playerInside = Kept(st, 5, "player");
                int64 const playerWanted = Kept(st, 5, "wanted");
                int64 const stacks = Kept(st, 2, "stacks");
                int64 const hitCamelBefore = FirstAmount(st, 1);
                int64 const hitCamelInside = FirstAmount(st, 3);
                int64 const hitPlayerBefore = FirstAmount(st, 4);
                int64 const hitPlayerInside = FirstAmount(st, 6);
                std::string const value = "camel=" + std::to_string(camelBefore) + "/" + std::to_string(camelInside) + ",player=" +
                                          std::to_string(playerBefore) + "/" + std::to_string(playerInside) + "/" + std::to_string(playerWanted) +
                                          ",hits=" + std::to_string(hitCamelBefore) + "/" + std::to_string(hitCamelInside) + "," +
                                          std::to_string(hitPlayerBefore) + "/" + std::to_string(hitPlayerInside) + ",stacks=" + std::to_string(stacks);
                bool const camelFactors = camelBefore > 0 && camelBefore < kProbe && camelInside == kProbe;
                bool const playerFactors = playerBefore > 0 && playerBefore < kProbe && playerInside == playerWanted && playerInside > playerBefore;
                bool const hitsHeld = hitCamelBefore > 0 && hitCamelInside > 0 && hitPlayerBefore > 0 && hitPlayerInside > 0;
                bool const camelHits = hitsHeld && camelBefore > 0 &&
                                       NearTo(double(hitCamelInside) / double(hitCamelBefore), double(camelInside) / double(camelBefore), 1.5, 0.0);
                bool const playerHits = hitsHeld && playerBefore > 0 &&
                                        NearTo(double(hitPlayerInside) / double(hitPlayerBefore), double(playerInside) / double(playerBefore), 1.5, 0.0);
                bool const ok = camelFactors && playerFactors && camelHits && playerHits && stacks == 1;
                std::string const detail =
                    "Colossus Smash (86346) makes his attacks bypass all of a creature's armor and, by patch 4.1.0, half of a player's for 6 s "
                    "(aura 345, 100), and with Glyph of Colossus Smash (89003) puts one Sunder Armor (58567) on the target; the master "
                    "reads the same armor inside the window as before and puts no stack on";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kHeroicStrike = 78;
            static constexpr uint32 kColossusSmash = 86346;
            static constexpr uint32 kGlyph = 89003;
            static constexpr uint32 kSunderArmor = 58567;
            static constexpr uint32 kProbe = 100000;            ///< the damage whose armor-reduced answer is the factor
            static constexpr uint32 kCamelArmor = 8000;
            static constexpr uint32 kPlayerArmor = 12000;
            static constexpr uint32 kPlayerStepMs = 2500;
            static constexpr uint32 kSteps = 8;

            ObjectGuid m_hostile;                               ///< the hostile player

            /// What of kProbe damage `victim` leaves his blows, as the engine reckons it (UnitCombat::CalcArmorReducedDamage).
            static int64 LeftOf(Player& p, Unit* victim)
            {
                return int64(p.Combat().CalcArmorReducedDamage(victim, kProbe));
            }

            /// What of kProbe damage half of `victim`'s armor leaves: the pinned leaf with his own level, resistance
            /// modifier and armor penetration, at half the armor (the player's half of patch 4.1.0).
            static int64 HalfArmorLeft(Player& p, Unit& victim)
            {
                uint32 const armor = victim.GetArmor();
                return int64(Combat::ArmorReducedDamage(kProbe, armor - armor / 2,
                                                        p.Auras().GetTotalAuraModifierByMiscMask(SPELL_AURA_MOD_TARGET_RESISTANCE, SPELL_SCHOOL_MASK_NORMAL),
                                                        true, p.getLevel(), victim.getLevel(), p.GetArmorPenetrationPct()));
            }

            /// The armor of `unit` raised by `armor` through its total-value modifier when it holds less than that.
            void AddArmorWhenLow(Unit& unit, uint32 armor, char const* who)
            {
                uint32 const held = unit.GetArmor();
                if (held < armor)
                {
                    unit.HandleStatModifier(UNIT_MOD_ARMOR, TOTAL_VALUE, float(armor - held), true);
                }
                m_rec.Note(std::string(who) + "'s armor: " + (held < armor ? "raised by call to " : "kept at ") + U(unit.GetArmor()));
            }

            /// Rage to its maximum and `sets` plain hits forced, for the next cast.
            static void ArmCast(Player& p, uint32 sets)
            {
                SetRage(p, 1000);
                ForceCleanHits(p, sets);
            }

            /// His cast of `spell` at `target` as the cast handler makes it, prepared as ArmCast does, with his cooldown of
            /// the spell taken off first; the spell id the handler cast.
            uint32 PlayerCast(Player& p, uint32 spell, Player* target, uint32 k, uint32 sets)
            {
                p.Casting().RemoveSpellCooldown(spell, true);
                ArmCast(p, sets);
                uint32 const cast = CastAsHandler(&p, spell, target, uint8(k + 1));
                m_rec.Note("his " + U(spell) + " at the hostile player: cast " + U(cast));
                return cast;
            }

            /// The amount of the first damage log of Heroic Strike in step k; 0 for none.
            int64 FirstAmount(St const& st, uint32 k) const
            {
                if (k >= st.seen.size())
                {
                    return 0;
                }
                std::vector<int64> const amounts = AmountsIn(k, kHeroicStrike);
                return amounts.empty() ? 0 : amounts[0];
            }

            /// A level 85 human player three yards ahead and two to the side, staged as the other players are, and his
            /// enemy: both in free-for-all PvP. The guid of the player; none when he did not spawn.
            ObjectGuid StageHostile(Player& p)
            {
                float const x = P0.x + 3.0f;
                float const y = P0.y + 2.0f;
                Player* hostile = SpawnPlayer(x, y, Ground(x, y, P0.z), 0.0f);
                if (!hostile)
                {
                    m_rec.Note("the hostile player did not spawn");
                    return ObjectGuid();
                }
                StagePlan plan;
                plan.level = 85;
                bool const staged = StagePlayer(*hostile, plan);
                p.SetFFAPvP(true);
                hostile->SetFFAPvP(true);
                m_rec.Note(std::string("the hostile player: level ") + U(hostile->getLevel()) + (staged ? ", staged" : ", not staged") +
                           "; his enemy: " + (p.IsHostileTo(hostile) ? "yes" : "no"));
                return hostile->GetObjectGuid();
            }
        };

        /**
         * S1901 `warrior-colossus-smash-own-blow`: a level 85 human warrior in Battle Stance with a Camel three yards
         * ahead whose armor is put up to 8000 by call when it holds less (so that the factor is large enough to read),
         * he and the Camel held in combat. Every white swing and every Smash has a plain hit forced for it (no miss, no
         * block, no crit). Steps:
         *  0. a wait: the armor factor of the Camel read, as the engine reckons it for his blows
         *     (UnitCombat::CalcArmorReducedDamage of 100000 damage, so the answer is the damage left of 100000);
         *  1. a white swing at the Camel, before any Smash;
         *  2. Colossus Smash (86346) at the Camel, its cooldown off and rage full: its own blow, and the factor read
         *     again;
         *  3. a white swing at the Camel inside the Smash's 6 s;
         *  4. a second Smash 3.4 s after the first, while the first's aura stands;
         *  5. a wait that marks the end.
         *
         * The client's text of Colossus Smash reads "allowing your attacks to entirely bypass 100% of their armor for 6
         * sec" (aura 345, 100, put on by the Smash's own hit). The aura is not there for the blow that puts it on: that
         * blow is mitigated in full (retail 4.3.4 sniff, build 15595, 2012-05-28: for the same Smash and target, Smash
         * over swings before 1.50, n=21, and after 1.11, n=12, so swings after over before 1.33), and the warrior's
         * next attack is the first to ignore the armor. So the first Smash deals the factor's share of the second's
         * (the aura stands for the second, a hit that held the aura before), and the swing after the first Smash deals
         * the factor's inverse of the one before it.
         *
         * `colossusSmashOwnBlow`: `camel=<left before>/<left inside>,smash=<first>/<second>,swings=<before>/<after>`.
         * OK when the Camel keeps part of 100000 before and all of it inside, the first Smash over the second is the
         * factor to 1.5%, and the swing after over the swing before is the factor's inverse to 1.5%. The master's Smash
         * ignores the armor already in its own blow (the two Smashes equal): BUG.
         */
        class WarriorColossusSmashOwnBlow : public WarriorStrikeScenario
        {
        public:
            WarriorColossusSmashOwnBlow() : WarriorStrikeScenario("warrior-colossus-smash-own-blow", 1901, "colossusSmashOwnBlow") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kColossusSmash }; }

            void AfterStage(Player& p) override
            {
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(600));                 // k0: the armor and the factor before any Smash
                steps.push_back(Wait(1500));                // k1: the swing before
                steps.push_back(Wait(1700));                // k2: the first Smash and the factor inside
                steps.push_back(Wait(1700));                // k3: the swing inside
                steps.push_back(Wait(800));                 // k4: the second Smash
                steps.push_back(Wait(600));                 // k5
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return ColossusSmashPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    if (k == 0 || k == 2)
                    {
                        reads["factor"] = int64(p->Combat().CalcArmorReducedDamage(camel, kProbe));
                        m_rec.Note(std::string("the Camel's armor factor ") + (k == 0 ? "before any Smash" : "inside the first Smash") +
                                   ", of 100000 damage left: " + std::to_string(reads["factor"]));
                    }
                    return;
                }
                if (k == 0)
                {
                    uint32 const held = camel->GetArmor();
                    if (held < kCamelArmor)
                    {
                        camel->HandleStatModifier(UNIT_MOD_ARMOR, TOTAL_VALUE, float(kCamelArmor - held), true);
                    }
                    m_rec.Note(std::string("the Camel's armor: ") + (held < kCamelArmor ? "raised by call to " : "kept at ") + U(camel->GetArmor()));
                    HoldInCombat(*p, *camel);
                }
                else if (k == 1 || k == 3)
                {
                    HoldInCombat(*p, *camel);
                    DropForced();
                    Force(*p, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Hit);
                    StrikeAt(*p, camel);
                }
                else if (k == 2 || k == 4)
                {
                    HoldInCombat(*p, *camel);
                    p->Casting().RemoveSpellCooldown(kColossusSmash, true);
                    SetRage(*p, 1000);
                    ForceCleanHits(*p, 1);
                    reads["cast"] = int64(CastAsHandler(p, kColossusSmash, camel, uint8(k + 1)));
                    m_rec.Note("his Colossus Smash at the Camel: cast " + std::to_string(reads["cast"]) + ", Smash held on it " +
                               std::to_string(Holds(camel, kColossusSmash)));
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                int64 const before = Kept(st, 0, "factor");
                int64 const inside = Kept(st, 2, "factor");
                std::vector<int64> const first = AmountsIn(2, kColossusSmash);
                std::vector<int64> const second = AmountsIn(4, kColossusSmash);
                int64 const smashA = first.empty() ? 0 : first[0];
                int64 const smashB = second.empty() ? 0 : second[0];
                int64 const swingA = SwingDamageIn(1);
                int64 const swingB = SwingDamageIn(3);
                std::string const value = "camel=" + std::to_string(before) + "/" + std::to_string(inside) + ",smash=" + std::to_string(smashA) +
                                          "/" + std::to_string(smashB) + ",swings=" + std::to_string(swingA) + "/" + std::to_string(swingB);
                bool const factors = before > 0 && before < int64(kProbe) && inside == int64(kProbe);
                bool const held = smashA > 0 && smashB > 0 && swingA > 0 && swingB > 0 && before > 0;
                bool const ownBlow = held && NearTo(double(smashA) / double(smashB), double(before) / double(kProbe), 1.5, 0.0);
                bool const nextAttack = held && NearTo(double(swingB) / double(swingA), double(kProbe) / double(before), 1.5, 0.0);
                bool const ok = factors && ownBlow && nextAttack;
                std::string const detail =
                    "Colossus Smash (86346) puts its armor-ignoring aura (aura 345, 100) on the target with its hit, and that hit's own blow "
                    "is reckoned against the target's full armor: the first Smash deals the factor's share of a second Smash's (the aura "
                    "stands for it) and the white swing after it deals the factor's inverse of the one before; the master's own blow already "
                    "ignores the armor";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kColossusSmash = 86346;
            static constexpr uint32 kProbe = 100000;            ///< the damage whose armor-reduced answer is the factor
            static constexpr uint32 kCamelArmor = 8000;
            static constexpr uint32 kSteps = 6;

            /// The u32 at `pos` of `payload` (little endian), `pos` moved past it; false when it does not fit.
            static bool Word(std::vector<uint8> const& payload, size_t& pos, uint32& word)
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
            static bool SkipPacked(std::vector<uint8> const& payload, size_t& pos)
            {
                if (pos >= payload.size())
                {
                    return false;
                }
                uint8 const mask = payload[pos++];
                for (uint32 bit = 0; bit < 8; ++bit)
                {
                    pos += size_t((mask >> bit) & 1u);
                }
                return pos <= payload.size();
            }

            /// The total damage of the first swing packet (SMSG_ATTACKERSTATEUPDATE: the hit info, the attacker's and
            /// the victim's packed guids, then the damage) in step k's windows; 0 for none.
            int64 SwingDamageIn(uint32 k) const
            {
                for (std::string const& window : StepWindows(k))
                {
                    for (Recorder::Seen const* seen : m_rec.SeenIn(window, SMSG_ATTACKERSTATEUPDATE))
                    {
                        size_t pos = 0;
                        uint32 hitInfo = 0;
                        uint32 damage = 0;
                        if (Word(seen->payload, pos, hitInfo) && SkipPacked(seen->payload, pos) && SkipPacked(seen->payload, pos) &&
                            Word(seen->payload, pos, damage))
                        {
                            return int64(damage);
                        }
                    }
                }
                return 0;
            }

            /// He and the Camel held in combat with each other, out of combat a decay tick could take his rage.
            static void HoldInCombat(Player& p, Creature& camel)
            {
                camel.Combat().AddThreat(&p, 100.0f);
                p.Combat().SetInCombatWith(&camel);
                camel.Combat().SetInCombatWith(&p);
            }
        };
    }

    void RegisterWarriorColossusSmashScenarios(Runner& r)
    {
        r.Register(new WarriorColossusSmash());
        r.Register(new WarriorColossusSmashOwnBlow());
    }
}
