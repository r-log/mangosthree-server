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

#include <string>
#include <vector>

/**
 * @file ScenariosDeathKnightEbonPlaguebringer.cpp
 * @brief The scenario of Ebon Plaguebringer (2345).
 */

namespace Harness
{
    namespace
    {
        /**
         * S2345 `deathknight-ebon-plaguebringer`: a two-hander, Ebon Plaguebringer 2 (51160) unless said, 10000
         * attack power. `strike`, `touch`, `chains`, `outbreak`: the share his diseases gain (65142's first effect) on
         * the Camel after Plague Strike, Icy Touch, Chains of Ice or Outbreak alone; `one`: after Icy Touch with rank 1
         * (51099); `tick`: a Frost Fever tick in percent of the same tick without the plague; `longer`: the seconds
         * Festering Strike adds to a plague with 10 s left; `scourge`: Scourge Strike's Shadow part in thousandths of
         * the weapon hit, after Outbreak.
         *
         * OK at `strike=30,touch=30,chains=30,outbreak=30,one=15,tick=140,longer=6,scourge=583`: 140 is 1.30 x 1.08,
         * 583 is three diseases at 18% each, then the 8% of magic damage taken (the part takes no other step of the
         * target's).
         */
        class DeathKnightEbonPlaguebringer : public DeathKnightProofScenario
        {
        public:
            DeathKnightEbonPlaguebringer()
                : DeathKnightProofScenario("deathknight-ebon-plaguebringer", 2345, "deathknightEbonPlaguebringer") {}

        protected:
            std::vector<uint32> KitSpells() const override
            {
                return { kPlagueStrike, kIcyTouch, kChainsOfIce, kOutbreak, kFesteringStrike, kScourgeStrike };
            }

            void AfterStage(Player& p) override
            {
                m_hands = GiveTwoHander(p) != NULL;
            }

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 51099: 26 fields, fnv 31733dac
{ 51099, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7282 }, { "eff0.EffectSpellClassMask.Flags", 8796093022208 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 51160: 26 fields, fnv dede521f
{ 51160, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7282 }, { "eff0.EffectSpellClassMask.Flags", 8796093022208 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 65142: 49 fields, fnv f1ec3a27
{ 65142, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 271 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 22 }, { "eff0.EffectSpellClassMask.Flags2", 2 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectBasePoints", 8 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 40515 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 45462: 72 fields, fnv abc4dd2e
{ 45462, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 125 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 55078 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 45477: 49 fields, fnv 9456ea33
{ 45477, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 126 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 11 }, { "eff0.EffectSpellClassMask.Flags", 14684919 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 12589815 }, { "eff1.EffectTriggerSpell", 55095 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 45524: 72 fields, fnv de508580
{ 45524, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -60 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 11 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 2 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 77575: 49 fields, fnv 12cc3cf4
{ 77575, { { "eff0.present", 1 }, { "eff0.Effect", 64 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 55078 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 55095 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 55078: 49 fields, fnv 4d09f4ba
{ 55078, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1053407838 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 55095: 49 fields, fnv 2afaf84b
{ 55095, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1050924810 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 342 }, { "eff1.EffectBasePoints", -20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 8 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 85948: 72 fields, fnv eab1b184
{ 85948, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 248 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 150 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 77 }, { "eff2.EffectBasePoints", 6 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 55090: 72 fields, fnv e49e10dc
{ 55090, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 340 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 18 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 70890: 26 fields, fnv 35fff313
{ 70890, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 40515: not in Spell.dbc
{ 40515, { { "absent", 1 } } },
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
                camel->SetMaxHealth(kCamelHealth);
                camel->SetHealth(kCamelHealth);
                p->HandleStatModifier(UNIT_MOD_ATTACK_POWER, TOTAL_VALUE,
                                      float(kAttackPower) - p->GetTotalAttackPowerValue(BASE_ATTACK), true);
                PutAura(p, kRankTwo, p);

                m_strike = Alone(*p, *camel, kPlagueStrike, true, false);
                m_touch = Alone(*p, *camel, kIcyTouch, false, true);
                m_chains = Alone(*p, *camel, kChainsOfIce, false, true);
                m_outbreak = Alone(*p, *camel, kOutbreak, true, true);

                p->Auras().RemoveAurasDueToSpell(kRankTwo);
                PutAura(p, kRankOne, p);
                m_one = Alone(*p, *camel, kIcyTouch, false, true);
                p->Auras().RemoveAurasDueToSpell(kRankOne);
                PutAura(p, kRankTwo, p);

                ReadTick(*p, *camel);
                ReadLonger(*p, *camel);
                ReadScourge(*p, *camel);

                Clear(*camel);
                p->Auras().RemoveAurasDueToSpell(kRankTwo);
                m_done = true;
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || !m_done)
                {
                    return "BUG(the step did not run)";
                }
                if (!m_hands)
                {
                    return "INVALID(his two-hander did not hold)";
                }
                if (!m_landed)
                {
                    return "INVALID(an ability did not put its disease or lengthen Frost Fever)";
                }
                if (!m_power)
                {
                    return "INVALID(his attack power moved between the two ticks)";
                }
                if (m_tick < 0 || m_scourge < 0)
                {
                    return "INVALID(a Frost Fever tick or a Scourge Strike part made no single line)";
                }
                std::string const value = "strike=" + std::to_string(m_strike) + ",touch=" + std::to_string(m_touch) +
                                          ",chains=" + std::to_string(m_chains) + ",outbreak=" +
                                          std::to_string(m_outbreak) + ",one=" + std::to_string(m_one) + ",tick=" +
                                          std::to_string(m_tick) + ",longer=" + std::to_string(m_longer) +
                                          ",scourge=" + std::to_string(m_scourge);
                bool const ok = value == "strike=30,touch=30,chains=30,outbreak=30,one=15,tick=140,longer=6,"
                                         "scourge=583";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "the talent puts Ebon Plague, which counts as a disease of his)";
            }

        private:
            static constexpr uint32 kRankOne = 51099;
            static constexpr uint32 kRankTwo = 51160;
            static constexpr uint32 kEbonPlague = 65142;
            static constexpr uint32 kPlagueStrike = 45462;
            static constexpr uint32 kIcyTouch = 45477;
            static constexpr uint32 kChainsOfIce = 45524;
            static constexpr uint32 kOutbreak = 77575;
            static constexpr uint32 kBloodPlague = 55078;
            static constexpr uint32 kFrostFever = 55095;
            static constexpr uint32 kFesteringStrike = 85948;
            static constexpr uint32 kScourgeStrike = 55090;
            static constexpr uint32 kScourgeShadow = 70890;
            static constexpr int32 kAttackPower = 10000;
            static constexpr int32 kLeftMs = 10000;
            static constexpr uint32 kCamelHealth = 50000000;
            static constexpr uint32 kActMs = 1500;
            static constexpr size_t kSteps = 1;

            static void Clear(Unit& camel)
            {
                for (uint32 spell : { kBloodPlague, kFrostFever, kChainsOfIce, kEbonPlague })
                {
                    camel.Auras().RemoveAurasDueToSpell(spell);
                }
            }

            static bool Has(Player const& p, Unit const& camel, uint32 spell)
            {
                return camel.Auras().GetSpellAuraHolder(spell, p.GetObjectGuid()) != NULL;
            }

            /// A cast of `spell` at the Camel as a player's own, runes and cooldowns ready, every roll a plain hit
            /// (twice, for a strike with a second damage part).
            static void Cast(Player& p, Creature& camel, uint32 spell)
            {
                ReadyCast(p, spell);
                DropForced();
                for (uint32 n = 0; n < 2; ++n)
                {
                    Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::MagicResist, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::PartialResist, Combat::ForcedOutcome::Hit);
                }
                p.CastSpell(&camel, spell, false);
                DropForced();
                p.Combat().AttackStop();
            }

            /// Ebon Plague's share on the Camel after `spell` alone (0: none); m_landed falls when `spell` did not put
            /// the diseases it puts.
            int64 Alone(Player& p, Creature& camel, uint32 spell, bool plague, bool fever)
            {
                Clear(camel);
                Cast(p, camel, spell);
                bool const landed = (!plague || Has(p, camel, kBloodPlague)) && (!fever || Has(p, camel, kFrostFever));
                m_landed = m_landed && landed;
                int32 const share = AmountOf(camel, kEbonPlague, EFFECT_INDEX_0, p.GetObjectGuid());
                m_rec.Note("after " + U(spell) + ": Ebon Plague " + std::to_string(share) +
                           (landed ? "" : ", its disease missing"));
                return share < 0 ? 0 : share;
            }

            /// One tick of his Frost Fever, by call; the amount of its line, -1 when there is not exactly one.
            int64 Tick(Player& p, Creature& camel)
            {
                SpellAuraHolder* holder = camel.Auras().GetSpellAuraHolder(kFrostFever, p.GetObjectGuid());
                Aura* aura = holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
                if (!aura)
                {
                    return -1;
                }
                size_t const from = m_rec.Packets().size();
                DropForced();
                Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                Force(p, Combat::ForcedRoll::PartialResist, Combat::ForcedOutcome::Hit);
                aura->UpdateAura(uint32(aura->GetModifier()->periodictime));
                DropForced();
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                std::vector<int64> amounts;
                for (size_t i = from; i < packets.size(); ++i)
                {
                    Trace::PeriodicAuraLog log;
                    if (packets[i].opcode != SMSG_PERIODICAURALOG || packets[i].payload.empty() ||
                        !Trace::ReadPeriodicAuraLog(&packets[i].payload[0], packets[i].payload.size(), log) ||
                        log.spell != kFrostFever)
                    {
                        continue;
                    }
                    for (Trace::PeriodicAuraLogEntry const& entry : log.entries)
                    {
                        if (entry.aura == SPELL_AURA_PERIODIC_DAMAGE)
                        {
                            amounts.push_back(int64(entry.amount));
                        }
                    }
                }
                return amounts.size() == 1 ? amounts.front() : -1;
            }

            /// A fresh Frost Fever's tick without the plague, then one with the plague that Icy Touch put.
            void ReadTick(Player& p, Creature& camel)
            {
                Clear(camel);
                m_landed = m_landed && PutDiseases(p, camel) == 2;
                int32 const before = int32(p.GetTotalAttackPowerValue(BASE_ATTACK));
                int64 const clean = Tick(p, camel);
                Clear(camel);
                Cast(p, camel, kIcyTouch);
                camel.Auras().RemoveAurasDueToSpell(kBloodPlague);
                camel.Auras().RemoveAurasDueToSpell(kFrostFever);
                m_landed = m_landed && PutDiseases(p, camel) == 2;
                m_power = before == int32(p.GetTotalAttackPowerValue(BASE_ATTACK));
                int64 const raised = Tick(p, camel);
                m_tick = clean > 0 && raised >= 0 ? (raised * 100 + clean / 2) / clean : -1;
                m_rec.Note("Frost Fever tick " + std::to_string(clean) + ", with the plague " + std::to_string(raised));
            }

            /// The seconds Festering Strike adds to the plague when it has 10 s left, as Frost Fever has too.
            void ReadLonger(Player& p, Creature& camel)
            {
                Clear(camel);
                Cast(p, camel, kIcyTouch);
                SpellAuraHolder* fever = camel.Auras().GetSpellAuraHolder(kFrostFever, p.GetObjectGuid());
                SpellAuraHolder* plague = camel.Auras().GetSpellAuraHolder(kEbonPlague, p.GetObjectGuid());
                if (!fever)
                {
                    m_landed = false;
                    return;
                }
                fever->SetAuraDuration(kLeftMs);
                if (plague)
                {
                    plague->SetAuraDuration(kLeftMs);
                }
                Cast(p, camel, kFesteringStrike);
                m_landed = m_landed && fever->GetAuraDuration() > kLeftMs;
                m_longer = plague ? (plague->GetAuraDuration() - kLeftMs + 500) / 1000 : 0;
            }

            /// Outbreak, then Scourge Strike: its Shadow part's line over its weapon line.
            void ReadScourge(Player& p, Creature& camel)
            {
                Clear(camel);
                Cast(p, camel, kOutbreak);
                m_landed = m_landed && Has(p, camel, kBloodPlague) && Has(p, camel, kFrostFever);
                NoArmor(camel);
                HoldWeaponDamage(p, BASE_ATTACK);
                size_t const from = m_rec.Packets().size();
                Cast(p, camel, kScourgeStrike);
                std::vector<HitLine> const weapon = HitLinesSince(m_rec, from, { kScourgeStrike });
                std::vector<HitLine> const shadow = HitLinesSince(m_rec, from, { kScourgeShadow });
                if (weapon.size() == 1 && shadow.size() == 1 && weapon.front().amount > 0)
                {
                    m_scourge = (shadow.front().amount * 1000 + weapon.front().amount / 2) / weapon.front().amount;
                    m_rec.Note("Scourge Strike " + std::to_string(weapon.front().amount) + ", Shadow part " +
                               std::to_string(shadow.front().amount));
                }
            }

            int64 m_strike = -1;
            int64 m_touch = -1;
            int64 m_chains = -1;
            int64 m_outbreak = -1;
            int64 m_one = -1;
            int64 m_tick = -1;
            int64 m_longer = -1;
            int64 m_scourge = -1;
            bool m_hands = false;
            bool m_landed = true;
            bool m_power = false;
            bool m_done = false;
        };
    }

    void RegisterDeathKnightEbonPlaguebringerScenarios(Runner& r)
    {
        r.Register(new DeathKnightEbonPlaguebringer());
    }
}
