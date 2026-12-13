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

#include "scenarios/warrior/WarriorScenarioHelpers.h"
#include "combat/ArmorReduction.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarriorColossusSmash.cpp
 * @brief The scenario of Colossus Smash's armor bypass and its glyph (1846).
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
         *  0. a wait: the armor factor of each victim read, as the engine reckons it for his blows (Unit::CalcArmorReducedDamage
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
                        SpellAuraHolder* sunder = camel->GetSpellAuraHolder(kSunderArmor);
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

            /// What of kProbe damage `victim` leaves his blows, as the engine reckons it (Unit::CalcArmorReducedDamage).
            static int64 LeftOf(Player& p, Unit* victim)
            {
                return int64(p.CalcArmorReducedDamage(victim, kProbe));
            }

            /// What of kProbe damage half of `victim`'s armor leaves: the pinned leaf with his own level, resistance
            /// modifier and armor penetration, at half the armor (the player's half of patch 4.1.0).
            static int64 HalfArmorLeft(Player& p, Unit& victim)
            {
                uint32 const armor = victim.GetArmor();
                return int64(Combat::ArmorReducedDamage(kProbe, armor - armor / 2,
                                                        p.GetTotalAuraModifierByMiscMask(SPELL_AURA_MOD_TARGET_RESISTANCE, SPELL_SCHOOL_MASK_NORMAL),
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
                p.RemoveSpellCooldown(spell, true);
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
    }

    void RegisterWarriorColossusSmashScenarios(Runner& r)
    {
        r.Register(new WarriorColossusSmash());
    }
}
