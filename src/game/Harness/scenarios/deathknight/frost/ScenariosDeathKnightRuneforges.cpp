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
#include "entities/player/Player.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"
#include "spells/data/SpellMgr.h"

#include <cmath>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosDeathKnightRuneforges.cpp
 * @brief The scenarios of the death knight's runeforges: how often Fallen Crusader and Cinderglacier proc from a strike
 * (2250), which abilities take Cinderglacier's charges (2251) and what two death knights keep on one target (2253).
 */

namespace Harness
{
    namespace
    {
        /**
         * S2250 `deathknight-runeforge-rate`: Rune of the Fallen Crusader, then Rune of Cinderglacier, each on three
         * weapons: a two-hander (3.6 s), the main hand of two one-handers (2.6 s) and their off hand. For each, the
         * chance the engine computes for a landed strike while the swing timers run, and the casts of one roll of
         * Player::CastItemCombatSpell with that hand, its proc forced to land.
         *
         * `runeforgeRate`: `crusader=<two>/<one>/<off>,cinder=<the same>,casts=<six digits>`, the chances in percent.
         * 2 procs a minute give speed * 2 / 60: BUG `crusader=0.00/0.00/0.00,cinder=0.00/0.00/0.00,casts=000000` (the
         * chance comes from the swing timer, which runs), OK
         * `crusader=12.00/8.67/8.67,cinder=12.00/8.67/8.67,casts=111111`.
         */
        class DeathKnightRuneforgeRate : public DeathKnightProofScenario
        {
        public:
            DeathKnightRuneforgeRate()
                : DeathKnightProofScenario("deathknight-runeforge-rate", 2250, "runeforgeRate") {}

        protected:
            /// Fallen Crusader's buff heals him.
            bool Heals() const override { return true; }

            std::vector<Step> Steps() const override { return { Wait(kStepMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 53365: 49 fields, fnv 25dae5ec
{ 53365, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 137 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_1", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 136 }, { "eff1.EffectBasePoints", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 53386: 26 fields, fnv a413ca29
{ 53386, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 48 }, { "eff0.EffectSpellClassMask.Flags", 1922032631591 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p || !camel)
                {
                    return;
                }
                m_held = true;
                for (uint32 forge = 0; forge < kForges; ++forge)
                {
                    for (uint32 weapon = 0; weapon < kWeapons; ++weapon)
                    {
                        Roll(*p, *camel, forge, weapon);
                    }
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the step did not run)";
                }
                if (!m_held)
                {
                    return "INVALID(a weapon or a runeforge did not hold)";
                }
                std::string const value = "crusader=" + Chances(0) + ",cinder=" + Chances(1) + ",casts=" + m_casts;
                bool const ok = value == "crusader=12.00/8.67/8.67,cinder=12.00/8.67/8.67,casts=111111";
                std::string const detail = "both runes proc twice a minute at each hand's own speed, from a strike "
                                           "while the swing timers run";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The runeforge `forge` on the weapon of case `weapon` (two-hander, one-hander, off hand): the chance the
            /// engine computes for a strike of that hand, and the casts of one roll with its proc forced to land.
            void Roll(Player& p, Creature& camel, uint32 forge, uint32 weapon)
            {
                uint32 const enchant = forge == 0 ? kFallenCrusader : kCinderglacierForge;
                uint32 const buff = forge == 0 ? kUnholyStrength : kCinderglacier;
                WeaponAttackType const hand = weapon == kOffHand ? OFF_ATTACK : BASE_ATTACK;
                bool const geared = weapon == kTwoHand ? GiveTwoHander(p) != NULL : GiveDualWield(p);
                if (!geared || !Runeforge(p, enchant, hand))
                {
                    m_held = false;
                    return;
                }
                p.Combat().setAttackTimer(BASE_ATTACK, kTimerMs);
                p.Combat().setAttackTimer(OFF_ATTACK, kTimerMs);
                Item* item = p.GetWeaponForAttack(hand, true, false);
                if (!item)
                {
                    m_held = false;
                    return;
                }
                // as CastItemCombatSpell reckons it for an enchantment with no chance of its own
                float const rate = sSpellMgr.GetItemEnchantProcChance(buff);
                float const chance = rate ? p.Auras().GetPPMProcChance(item->GetProto()->Delay, rate)
                                          : p.Auras().GetWeaponProcChance();
                m_chance[forge][weapon] = int64(std::lround(double(chance) * 100.0));
                DropForcedProcs();
                ForceProc(p, buff, true);
                size_t const from = m_rec.Packets().size();
                p.CastItemCombatSpell(&camel, hand);
                m_casts += std::to_string(CastsSince(m_rec, from, p, buff));
                DropForcedProcs();
                p.Auras().RemoveAurasDueToSpell(buff);
            }

            /// The three chances of runeforge `forge`, in percent with two decimals.
            std::string Chances(uint32 forge) const
            {
                std::string text;
                for (int64 hundredths : m_chance[forge])
                {
                    std::string const cents = std::to_string(hundredths % 100);
                    text += (text.empty() ? "" : "/") + std::to_string(hundredths / 100) + "." +
                            (cents.size() < 2 ? "0" + cents : cents);
                }
                return text;
            }

            static constexpr uint32 kFallenCrusader = 3368;
            static constexpr uint32 kCinderglacierForge = 3369;
            static constexpr uint32 kUnholyStrength = 53365;
            static constexpr uint32 kCinderglacier = 53386;
            static constexpr uint32 kTimerMs = 2000;
            static constexpr uint32 kStepMs = 1500;
            static constexpr size_t kSteps = 1;
            static constexpr uint32 kForges = 2;
            enum : uint32
            {
                kTwoHand, kOneHand, kOffHand,
                kWeapons
            };

            int64 m_chance[kForges][kWeapons] = {};
            std::string m_casts;
            bool m_held = false;
        };

        /**
         * S2251 `deathknight-cinderglacier-charges`: a two-hander, the buff 53386 put on him, and five steps, the
         * buff's charges read at each: Plague Strike (physical), a Frost Fever tick, Chains of Ice (no glyph: no
         * damage), Frost Strike and Death Coil (its cast and its damage spell).
         *
         * `cinderglacierCharges`: `plague=<charges>,tick=..,chains=..,frost=..,coil=..`. BUG
         * `plague=1,tick=1,chains=0,frost=0,coil=0` (no proc row), OK `plague=2,tick=2,chains=2,frost=1,coil=0`.
         */
        class DeathKnightCinderglacierCharges : public DeathKnightProofScenario
        {
        public:
            DeathKnightCinderglacierCharges()
                : DeathKnightProofScenario("deathknight-cinderglacier-charges", 2251, "cinderglacierCharges") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { WaitRead(2500, 1800), WaitRead(4500, 3800), WaitRead(2500, 1800), WaitRead(2500, 1800),
                         WaitRead(2500, 1800) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 53386: 26 fields, fnv a413ca29
{ 53386, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 48 }, { "eff0.EffectSpellClassMask.Flags", 1922032631591 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 45462: 72 fields, fnv abc4dd2e
{ 45462, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 125 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 55078 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 55078: 49 fields, fnv 4d09f4ba
{ 55078, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1053407838 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 55095: 49 fields, fnv 2afaf84b
{ 55095, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1050924810 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 342 }, { "eff1.EffectBasePoints", -20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 8 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 45524: 72 fields, fnv de508580
{ 45524, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -60 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 11 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 2 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 49143: 49 fields, fnv f6964980
{ 49143, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 87 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 130 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 47541: 26 fields, fnv 00dd029a
{ 47541, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 167 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 47632: 26 fields, fnv 111117a2
{ 47632, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 600 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (!p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    SpellAuraHolder const* buff = p->Auras().GetSpellAuraHolder(kCinderglacier);
                    reads["charges"] = buff ? int64(buff->GetAuraCharges()) : 0;
                    reads["health"] = int64(camel->GetHealth());
                    reads["coilHits"] = k == kCoil ? int64(HitsSince(m_rec, m_from, kDeathCoilDamage)) : 0;
                    p->Combat().AttackStop();
                    DropForced();
                    return;
                }
                m_from = m_rec.Packets().size();
                switch (k)
                {
                    case kPlague:
                        reads["hands"] = GiveTwoHander(*p) != NULL ? 1 : 0;
                        PutAura(p, kCinderglacier);
                        {
                            SpellAuraHolder const* buff = p->Auras().GetSpellAuraHolder(kCinderglacier);
                            reads["put"] = buff ? int64(buff->GetAuraCharges()) : 0;
                        }
                        reads["before"] = int64(camel->GetHealth());
                        ForceCleanHit(*p);
                        p->CastSpell(camel, kPlagueStrike, true);
                        reads["after"] = int64(camel->GetHealth());
                        break;
                    case kTick:
                        camel->Auras().RemoveAurasDueToSpell(kBloodPlague);
                        PutAura(camel, kFrostFever, p);
                        reads["before"] = int64(camel->GetHealth());
                        break;
                    case kChains:
                        camel->Auras().RemoveAurasDueToSpell(kFrostFever);
                        ForceMagicHit(*p);
                        p->CastSpell(camel, kChainsOfIce, true);
                        reads["landed"] = Holds(camel, kChainsOfIce);
                        break;
                    case kFrost:
                        reads["before"] = int64(camel->GetHealth());
                        ForceCleanHit(*p);
                        p->CastSpell(camel, kFrostStrike, true);
                        reads["after"] = int64(camel->GetHealth());
                        break;
                    default:
                        // the cast's own hit roll, then its damage spell's
                        ForceMagicHit(*p);
                        Force(*p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                        p->CastSpell(camel, kDeathCoil, true);
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run)";
                }
                if (Kept(st, kPlague, "hands") != 1 || Kept(st, kPlague, "put") != 2)
                {
                    return "INVALID(the two-hander did not hold or the buff was not put with 2 charges)";
                }
                if (Kept(st, kPlague, "after") >= Kept(st, kPlague, "before") ||
                    Kept(st, kTick, "health") >= Kept(st, kTick, "before") || Kept(st, kChains, "landed") != 1 ||
                    Kept(st, kFrost, "after") >= Kept(st, kFrost, "before") || Kept(st, kCoil, "coilHits") < 1)
                {
                    return "INVALID(Plague Strike, the tick, Chains of Ice, Frost Strike or Death Coil did not land)";
                }
                std::string const value = "plague=" + std::to_string(Kept(st, kPlague, "charges")) +
                                          ",tick=" + std::to_string(Kept(st, kTick, "charges")) +
                                          ",chains=" + std::to_string(Kept(st, kChains, "charges")) +
                                          ",frost=" + std::to_string(Kept(st, kFrost, "charges")) +
                                          ",coil=" + std::to_string(Kept(st, kCoil, "charges"));
                bool const ok = value == "plague=2,tick=2,chains=2,frost=1,coil=0";
                std::string const detail = "only an ability that deals Frost or Shadow damage takes a charge, Death "
                                           "Coil one of them";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static void ForceMagicHit(Player& p)
            {
                DropForced();
                Force(p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
            }

            static constexpr uint32 kCinderglacier = 53386;
            static constexpr uint32 kPlagueStrike = 45462;
            static constexpr uint32 kBloodPlague = 55078;
            static constexpr uint32 kFrostFever = 55095;
            static constexpr uint32 kChainsOfIce = 45524;
            static constexpr uint32 kFrostStrike = 49143;
            static constexpr uint32 kDeathCoil = 47541;
            static constexpr uint32 kDeathCoilDamage = 47632;
            enum : uint32
            {
                kPlague, kTick, kChains, kFrost, kCoil,
                kSteps
            };

            size_t m_from = 0;
        };

        /**
         * S2253 `deathknight-razorice`: a two-hander with Rune of Razorice and five white swings forced to hit (the
         * enchantment holds its own 100 percent for its spells); then a second death knight of his group, his own
         * two-hander forged the same, swings once. Frost Vulnerability (51714) on the Camel is read by its caster. Then
         * each of the two puts Blood Plague and Frost Fever on it, and the Camel's attack time is read before them,
         * after his and after the second's.
         *
         * `razorice`: `stacks=<his>,second=<the second knight's>,fever=<his>+<second's>,plague=<the same>,slow=<none,
         * once or twice>`. BUG `stacks=0,second=1,fever=0+1,plague=1+1,slow=once` (the second knight's debuff and
         * Frost Fever take the first one's place), OK `stacks=5,second=1,fever=1+1,plague=1+1,slow=once`.
         */
        class DeathKnightRazorice : public DeathKnightProofScenario
        {
        public:
            DeathKnightRazorice() : DeathKnightProofScenario("deathknight-razorice", 2253, "razorice") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(kStepMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 55078: 49 fields, fnv 4d09f4ba
{ 55078, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1053407838 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 55095: 49 fields, fnv 2afaf84b
{ 55095, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1050924810 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 342 }, { "eff1.EffectBasePoints", -20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 8 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 50401: 26 fields, fnv 91bc09f8
{ 50401, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 51714: 26 fields, fnv 31f1d2fc
{ 51714, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 271 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 16 }, { "eff0.EffectSpellClassMask.Flags", 289497043611681794 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p || !camel)
                {
                    return;
                }
                if (!GiveTwoHander(*p) || !Runeforge(*p, kRazoriceForge))
                {
                    return;
                }
                for (uint32 n = 0; n < kHits; ++n)
                {
                    Swing(*p, *camel);
                }
                Player* mate = FriendCaster(CLASS_DEATH_KNIGHT);
                if (mate)
                {
                    for (uint32 skill : kWeaponSkills)
                    {
                        mate->learnSpell(skill, false);
                    }
                    if (GiveTwoHander(*mate) && Runeforge(*mate, kRazoriceForge))
                    {
                        Swing(*mate, *camel);
                        m_second = Stacks(*mate, *camel);
                        Diseases(*p, *mate, *camel);
                    }
                }
                m_stacks = Stacks(*p, *camel);
                GroupBreak(*p);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the step did not run)";
                }
                if (m_stacks < 0 || m_second < 0)
                {
                    return "INVALID(a death knight, his two-hander or his runeforge did not hold)";
                }
                std::string const value = "stacks=" + std::to_string(m_stacks) + ",second=" + std::to_string(m_second) +
                                          ",fever=" + m_fever + ",plague=" + m_plague + ",slow=" + m_slow;
                bool const ok = value == "stacks=5,second=1,fever=1+1,plague=1+1,slow=once";
                std::string const detail = "every landed hit adds a stack, up to 5, each death knight's debuff and "
                                           "diseases are his own, and two Frost Fevers slow once";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// One white swing of `p` at the Camel, the swing and the runeforge's spells forced to hit.
            static void Swing(Player& p, Creature& camel)
            {
                ForceCleanHit(p);
                Force(p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                Force(p, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Hit);
                StrikeAt(p, &camel);
                DropForced();
            }

            /// Both knights' diseases put on the Camel, his first: who holds each after both, and how often the Camel's
            /// attack time grew.
            void Diseases(Player& p, Player& mate, Creature& camel)
            {
                float const before = camel.GetFloatValue(UNIT_FIELD_BASEATTACKTIME);
                PutDiseases(p, camel);
                float const one = camel.GetFloatValue(UNIT_FIELD_BASEATTACKTIME);
                PutDiseases(mate, camel);
                float const two = camel.GetFloatValue(UNIT_FIELD_BASEATTACKTIME);
                m_slow = one <= before ? "none" : (two > one + 1.0f ? "twice" : "once");
                m_fever = Held(p, camel, kFrostFever) + "+" + Held(mate, camel, kFrostFever);
                m_plague = Held(p, camel, kBloodPlague) + "+" + Held(mate, camel, kBloodPlague);
                m_rec.Note("the Camel's attack time " + std::to_string(int64(before)) + " ms, " +
                           std::to_string(int64(one)) + " with his diseases, " + std::to_string(int64(two)) +
                           " with both");
            }

            static std::string Held(Player const& caster, Creature const& camel, uint32 spell)
            {
                return camel.Auras().GetSpellAuraHolder(spell, caster.GetObjectGuid()) ? "1" : "0";
            }

            static int64 Stacks(Player const& caster, Creature const& camel)
            {
                SpellAuraHolder const* holder = camel.Auras().GetSpellAuraHolder(kFrostVulnerability,
                                                                                 caster.GetObjectGuid());
                return holder ? int64(holder->GetStackAmount()) : 0;
            }

            static constexpr uint32 kRazoriceForge = 3370;
            static constexpr uint32 kFrostVulnerability = 51714;
            static constexpr uint32 kBloodPlague = 55078;
            static constexpr uint32 kFrostFever = 55095;
            static constexpr uint32 kHits = 5;
            static constexpr uint32 kStepMs = 1500;
            static constexpr size_t kSteps = 1;

            int64 m_stacks = -1;
            int64 m_second = -1;
            std::string m_fever;
            std::string m_plague;
            std::string m_slow;
        };
    }

    void RegisterDeathKnightRuneforgesScenarios(Runner& r)
    {
        r.Register(new DeathKnightRuneforgeRate());
        r.Register(new DeathKnightCinderglacierCharges());
        r.Register(new DeathKnightRazorice());
    }
}
