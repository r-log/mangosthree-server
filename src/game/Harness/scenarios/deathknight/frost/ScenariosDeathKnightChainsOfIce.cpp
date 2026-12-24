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

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosDeathKnightChainsOfIce.cpp
 * @brief Chains of Ice (2272): damage only with the glyph, Frost Fever on a hit, a snare-immune target too.
 */

namespace Harness
{
    namespace
    {
        /// The fingerprints of Chains of Ice, Frost Fever and the glyph, as prints.py writes them from the client data.
        std::vector<SpellPrint> const& ChainsOfIcePrints()
        {
            static std::vector<SpellPrint> const prints =
            {
// 45524: 72 fields, fnv de508580
{ 45524, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -60 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 11 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 2 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 55095: 49 fields, fnv 2afaf84b
{ 55095, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1050924810 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 342 }, { "eff1.EffectBasePoints", -20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 8 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 58620: 26 fields, fnv 05ea3152
{ 58620, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 143 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 13 }, { "eff0.EffectMiscValue_0", 23 }, { "eff0.EffectSpellClassMask.Flags", 70368744177664 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S2272 `deathknight-chains-of-ice`: a level 85 human death knight at 10000 attack power, Camel `plain` 3 yards
         * ahead and Camel `immune` 4 yards beside it, made immune to snares. Four triggered casts of Chains of Ice
         * (45524), each with the rolls forced (no crit): at the first Camel without the glyph; at it with the Glyph of
         * Chains of Ice (58620), its Frost Fever taken off first; at the immune Camel without the glyph; and, Frost
         * Fever taken off again, at the first Camel with the cast made to miss.
         *
         * `plain=<damage or none>,glyph=<damage or none>,fever=<a Frost Fever 55095 of his after both first casts>,
         * immune=<Frost Fever on the immune Camel, which is not slowed>,missed=<Frost Fever after the miss>`. OK at
         * `plain=none,glyph=944..956` (the glyph's 144 to 156 and 0.08 of 10000 attack power), `fever=yes,immune=yes,
         * missed=no`.
         */
        class DeathKnightChainsOfIce : public DeathKnightProofScenario
        {
        public:
            DeathKnightChainsOfIce() : DeathKnightProofScenario("deathknight-chains-of-ice", 2272, "chainsOfIce") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kChains }; }

            std::vector<std::pair<float, float> > ExtraTargets() const override { return { { 0.0f, 4.0f } }; }

            std::vector<Step> Steps() const override
            {
                return { WaitRead(2500, 1500), WaitRead(2500, 1500), WaitRead(2500, 1500), WaitRead(2500, 1500) };
            }

            std::vector<SpellPrint> Prints() const override { return DeathKnightPrints(ChainsOfIcePrints()); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                Creature* plain = st.targets.size() == 2 ? Get(st.targets[0]) : NULL;
                Creature* immune = st.targets.size() == 2 ? Get(st.targets[1]) : NULL;
                if (!p || !plain || !immune)
                {
                    return;
                }
                Creature* aim = k == 2 ? immune : plain;
                if (atRead)
                {
                    st.seen[k].reads["fever"] =
                        aim->Auras().GetSpellAuraHolder(kFrostFever, p->GetObjectGuid()) ? 1 : 0;
                    st.seen[k].reads["slowed"] = Holds(aim, kChains);
                    st.seen[k].reads["damage"] = DamageSince(*aim);
                    return;
                }
                p->SetInt32Value(UNIT_FIELD_ATTACK_POWER, kAttackPower);
                p->SetInt32Value(UNIT_FIELD_ATTACK_POWER_MOD_POS, 0);
                p->SetFloatValue(UNIT_FIELD_ATTACK_POWER_MULTIPLIER, 0.0f);
                aim->SetMaxHealth(kCamelHealth);
                aim->SetHealth(kCamelHealth);
                aim->Auras().RemoveAurasDueToSpell(kChains);
                aim->Auras().RemoveAurasDueToSpell(kFrostFever);
                p->Auras().RemoveAurasDueToSpell(kGlyph);
                if (k == 1)
                {
                    PutAura(p, kGlyph, p);
                }
                if (k == 2)
                {
                    immune->Auras().ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_SNARE, true);
                }
                DropForced();
                if (k == 3)
                {
                    Force(*p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Miss);
                }
                for (uint32 n = 0; n < kRolls; ++n)
                {
                    Force(*p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                    Force(*p, Combat::ForcedRoll::MagicResist, Combat::ForcedOutcome::Hit);
                    Force(*p, Combat::ForcedRoll::PartialResist, Combat::ForcedOutcome::Hit);
                    Force(*p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                }
                ReadyCast(*p, kChains);
                m_from = m_rec.Packets().size();
                p->CastSpell(aim, kChains, true);
                m_rec.Note("Chains of Ice cast " + std::string(k == 1 ? "with" : "without") + " the glyph");
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || Kept(st, 0, "damage") < 0)
                {
                    return "BUG(a step did not run or a Camel was not spawned)";
                }
                int64 const plain = Kept(st, 0, "damage");
                int64 const glyph = Kept(st, 1, "damage");
                bool const fever = Kept(st, 0, "fever") == 1 && Kept(st, 1, "fever") == 1;
                bool const immune = Kept(st, 2, "fever") == 1 && Kept(st, 2, "slowed") == 0;
                bool const missed = Kept(st, 3, "fever") == 1;
                std::string const value = "plain=" + Amount(plain) + ",glyph=" + Amount(glyph) + ",fever=" +
                                          Word(fever) + ",immune=" + Word(immune) + ",missed=" + Word(missed);
                bool const ok = plain == 0 && glyph >= 944 && glyph <= 956 && fever && immune && !missed;
                std::string const detail = "Chains of Ice deals damage only with its glyph, and a target it hits takes "
                                           "Frost Fever, immune to snares or not";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kChains = 45524;
            static constexpr uint32 kFrostFever = 55095;
            static constexpr uint32 kGlyph = 58620;
            static constexpr int32 kAttackPower = 10000;
            static constexpr uint32 kCamelHealth = 1000000;
            static constexpr uint32 kRolls = 6;
            static constexpr size_t kSteps = 4;

            static std::string Amount(int64 amount) { return amount ? std::to_string(amount) : std::string("none"); }

            /// The whole amount of Chains of Ice's damage logs at `camel` since the step's cast.
            int64 DamageSince(Unit const& camel) const
            {
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                int64 total = 0;
                for (size_t i = m_from; i < packets.size(); ++i)
                {
                    Trace::SpellDamageLog log;
                    if (packets[i].opcode == SMSG_SPELLNONMELEEDAMAGELOG && !packets[i].payload.empty() &&
                        Trace::ReadSpellDamageLog(&packets[i].payload[0], packets[i].payload.size(), log) &&
                        log.spell == kChains && log.target == camel.GetObjectGuid().GetRawValue())
                    {
                        total += int64(log.damage) + int64(log.absorb) + int64(log.resist);
                    }
                }
                return total;
            }

            size_t m_from = 0;
        };
    }

    void RegisterDeathKnightChainsOfIceScenarios(Runner& r)
    {
        r.Register(new DeathKnightChainsOfIce());
    }
}
