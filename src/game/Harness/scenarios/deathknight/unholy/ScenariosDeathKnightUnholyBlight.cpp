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
 * @file ScenariosDeathKnightUnholyBlight.cpp
 * @brief The scenario of Unholy Blight (2346).
 */

namespace Harness
{
    namespace
    {
        /**
         * S2346 `deathknight-unholy-blight`: a level 85 human death knight who holds the talent 49194 (put on him by a
         * triggered self cast), his attack power set to 100000 before each coil so that a tick's rounding does not
         * show, and a Camel three yards ahead. Every roll is forced: no miss, no resist, no crit unless a step says so.
         * Each Death Coil is read 2.2 s after it is cast, its first tick dealt.
         *  - `share`: ten ticks in percent of the coil, rounded;
         *  - `critical`: the same after a critical coil;
         *  - `magic`: the same with Curse of the Elements (1490) on the Camel;
         *  - `crit`: a tick under an armed critical roll was critical;
         *  - `second`: after a second coil a step later, the aura's amount is what the second coil's ten ticks and the
         *    first's ticks still to come make over the ticks of the new aura;
         *  - `cure`: Blood Plague on the Camel after it casts Cure Disease (528) on itself under the blight.
         *
         * OK at `share=10,critical=10,magic=10,crit=no,second=yes,cure=held`.
         */
        class DeathKnightUnholyBlight : public DeathKnightProofScenario
        {
        public:
            DeathKnightUnholyBlight()
                : DeathKnightProofScenario("deathknight-unholy-blight", 2346, "deathknightUnholyBlight") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kDeathCoil }; }
            bool TakesDamage() const override { return true; }

            std::vector<Step> Steps() const override
            {
                return std::vector<Step>(kSteps, WaitRead(kActMs, kReadAtMs));
            }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 49194: 26 fields, fnv fb66c962
{ 49194, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 50536: 26 fields, fnv 42335ac9
{ 50536, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 47541: 26 fields, fnv 00dd029a
{ 47541, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 167 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 47632: 26 fields, fnv 111117a2
{ 47632, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 600 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1490: 72 fields, fnv 4bc3085d
{ 1490, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 22 }, { "eff0.EffectBasePoints", -45 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 87 }, { "eff1.EffectBasePoints", 8 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 226 }, { "eff2.EffectAuraPeriod", 2000 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 528: 26 fields, fnv a72aa106
{ 528, { { "eff0.present", 1 }, { "eff0.Effect", 38 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 55078: 49 fields, fnv 4d09f4ba
{ 55078, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1053407838 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    Read(k, *p, *camel);
                }
                else
                {
                    Act(k, *p, *camel);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run)";
                }
                if (!m_held)
                {
                    return "INVALID(a talent, debuff or disease did not hold)";
                }
                if (!m_coils || !m_critical)
                {
                    return "INVALID(a Death Coil dealt nothing or the forced critical one was not critical)";
                }
                std::string const value = "share=" + std::to_string(m_share) + ",critical=" +
                                          std::to_string(m_criticalShare) + ",magic=" + std::to_string(m_magic) +
                                          ",crit=" + Word(m_tickCrit) + ",second=" + Word(m_second) +
                                          ",cure=" + (m_cured ? "gone" : "held");
                bool const ok = value == "share=10,critical=10,magic=10,crit=no,second=yes,cure=held";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "a Death Coil leaves a tenth of its damage over 10 seconds, what is left is added and his "
                       "diseases on the target stay)";
            }

        private:
            static constexpr uint32 kDeathCoil = 47541;
            static constexpr uint32 kCoilDamage = 47632;
            static constexpr uint32 kTalent = 49194;
            static constexpr uint32 kBlight = 50536;
            static constexpr uint32 kCurseOfTheElements = 1490;
            static constexpr uint32 kBloodPlague = 55078;
            static constexpr uint32 kCureDisease = 528;
            static constexpr uint32 kPercent = 10;
            static constexpr uint32 kTicks = 10;
            static constexpr uint32 kPower = 1000;
            static constexpr int32 kAttackPower = 100000;
            static constexpr uint32 kCamelHealth = 50000000;
            static constexpr uint32 kActMs = 2500;
            static constexpr uint32 kReadAtMs = 2200;
            static constexpr size_t kSteps = 8;

            enum StepNumber : uint32
            {
                SHARE, CRITICAL, MAGIC, CRIT, FIRST, SECOND, DISEASE, CURE
            };

            /// A tick of a tenth of `coil` over ten ticks, to the nearest point: the talent's text.
            static int64 TenthTick(int64 coil) { return (coil * kPercent + 500) / (100 * kTicks); }

            void Act(uint32 k, Player& p, Creature& camel)
            {
                DropForced();
                if (k == SHARE)
                {
                    camel.SetMaxHealth(kCamelHealth);
                    camel.SetHealth(kCamelHealth);
                    p.CastSpell(&p, kTalent, true);
                    m_held = p.Auras().HasAura(kTalent);
                }
                if (k != CRIT && k != SECOND && k != CURE)
                {
                    camel.Auras().RemoveAurasDueToSpell(kBlight);
                }
                if (k == MAGIC)
                {
                    if (Player* other = FriendCaster(CLASS_WARLOCK))
                    {
                        Force(*other, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                        other->CastSpell(&camel, kCurseOfTheElements, true);
                        DropForced();
                    }
                    m_held = m_held && camel.Auras().HasAura(kCurseOfTheElements);
                }
                if (k == CRIT)
                {
                    camel.Auras().RemoveAurasDueToSpell(kCurseOfTheElements);
                    Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Crit);
                    m_blighted = camel.Auras().HasAura(kBlight);
                    m_from = m_rec.Packets().size();
                    return;
                }
                if (k == DISEASE)
                {
                    Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                    p.CastSpell(&camel, kBloodPlague, true);
                    DropForced();
                    m_held = m_held && camel.Auras().HasAura(kBloodPlague);
                }
                if (k == CURE)
                {
                    camel.CastSpell(&camel, kCureDisease, true);
                    m_cured = !camel.Auras().HasAura(kBloodPlague);
                    GroupBreak(p);
                    return;
                }
                Coil(p, camel, k == CRITICAL);
            }

            /// A Death Coil at the Camel with no miss and no resist, critical when `crit`.
            void Coil(Player& p, Creature& camel, bool crit)
            {
                ReadyCast(p, kDeathCoil);
                SetRunicPower(p, kPower);
                p.SetInt32Value(UNIT_FIELD_ATTACK_POWER, kAttackPower);
                p.SetInt32Value(UNIT_FIELD_ATTACK_POWER_MOD_POS, 0);
                p.SetInt32Value(UNIT_FIELD_ATTACK_POWER_MOD_NEG, 0);
                for (uint32 n = 0; n < 2; ++n)
                {
                    Force(p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::PartialResist, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::SpecialCrit,
                          crit ? Combat::ForcedOutcome::Crit : Combat::ForcedOutcome::Hit);
                }
                m_from = m_rec.Packets().size();
                p.CastSpell(&camel, kDeathCoil, false);
            }

            /// The blight's ticks dealt to the Camel since packet `from` and before packet `to`: each amount, and
            /// whether one was critical.
            std::vector<int64> Ticks(size_t from, size_t to, bool& crit) const
            {
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                std::vector<int64> ticks;
                for (size_t i = from; i < to && i < packets.size(); ++i)
                {
                    Trace::PeriodicAuraLog log;
                    if (packets[i].opcode != SMSG_PERIODICAURALOG || packets[i].payload.empty() ||
                        !Trace::ReadPeriodicAuraLog(&packets[i].payload[0], packets[i].payload.size(), log) ||
                        log.spell != kBlight)
                    {
                        continue;
                    }
                    for (Trace::PeriodicAuraLogEntry const& entry : log.entries)
                    {
                        ticks.push_back(int64(entry.amount));
                        crit = crit || entry.critical != 0;
                    }
                }
                return ticks;
            }

            /// The packet number of the first coil damage line since `from`; the packet count when there is none.
            size_t CoilLine(size_t from) const
            {
                size_t const end = m_rec.Packets().size();
                for (size_t i = from; i < end; ++i)
                {
                    Trace::SpellDamageLog hit;
                    std::vector<uint8> const& payload = m_rec.Packets()[i].payload;
                    if (m_rec.Packets()[i].opcode == SMSG_SPELLNONMELEEDAMAGELOG && !payload.empty() &&
                        Trace::ReadSpellDamageLog(&payload[0], payload.size(), hit) && hit.spell == kCoilDamage)
                    {
                        return i;
                    }
                }
                return end;
            }

            void Read(uint32 k, Player& p, Creature& camel)
            {
                bool crit = false;
                if (k == CRIT)
                {
                    std::vector<int64> const ticks = Ticks(m_from, m_rec.Packets().size(), crit);
                    m_tickCrit = crit;
                    m_held = m_held && (!m_blighted || !ticks.empty());
                    m_rec.Note("ticks under the armed critical roll: " + std::to_string(ticks.size()) +
                               (crit ? ", one critical" : ", none critical"));
                    DropForced();
                    return;
                }
                if (k == DISEASE || k == CURE)
                {
                    return;
                }
                std::vector<HitLine> const lines = HitLinesSince(m_rec, m_from, { kCoilDamage });
                int64 const coil = lines.empty() ? 0 : lines.front().amount;
                if (coil <= 0)
                {
                    m_coils = false;
                    return;
                }
                Aura const* aura = NULL;
                if (SpellAuraHolder const* holder = camel.Auras().GetSpellAuraHolder(kBlight, p.GetObjectGuid()))
                {
                    aura = holder->GetAuraByEffectIndex(EFFECT_INDEX_0);
                }
                std::vector<int64> const ticks = Ticks(m_from, m_rec.Packets().size(), crit);
                int64 const share = aura && !ticks.empty()
                    ? (ticks.front() * aura->GetAuraMaxTicks() * 100 + coil / 2) / coil : 0;
                m_rec.Note("coil " + std::to_string(coil) + (lines.front().crit ? " critical" : "") + ", first tick " +
                           std::to_string(ticks.empty() ? 0 : ticks.front()) + ", held amount " +
                           std::to_string(aura ? aura->GetModifier()->m_amount : -1) + " over " +
                           std::to_string(aura ? aura->GetAuraMaxTicks() : 0u) + " ticks");
                switch (k)
                {
                    case SHARE:
                        m_share = share;
                        break;
                    case CRITICAL:
                        m_critical = lines.front().crit;
                        m_criticalShare = share;
                        break;
                    case MAGIC:
                        m_magic = share;
                        break;
                    case FIRST:
                        m_firstCoil = coil;
                        m_firstFrom = m_from;
                        break;
                    case SECOND:
                    {
                        // the first blight's ticks dealt before the second coil landed are not left over
                        int64 const dealt = int64(Ticks(m_firstFrom, CoilLine(m_from), crit).size());
                        int64 const left = int64(kTicks) - dealt;
                        int64 const total = TenthTick(coil) * kTicks + TenthTick(m_firstCoil) * left;
                        uint32 const newTicks = aura ? aura->GetAuraMaxTicks() : 0;
                        m_second = newTicks && aura->GetModifier()->m_amount == total / newTicks;
                        m_rec.Note("first coil " + std::to_string(m_firstCoil) + ", " + std::to_string(left) +
                                   " ticks of it left, the sum " + std::to_string(total));
                        break;
                    }
                    default:
                        break;
                }
            }

            size_t m_from = 0;
            size_t m_firstFrom = 0;
            int64 m_firstCoil = 0;
            int64 m_share = 0;
            int64 m_criticalShare = 0;
            int64 m_magic = 0;
            bool m_tickCrit = false;
            bool m_second = false;
            bool m_cured = false;
            bool m_blighted = false;
            bool m_held = false;
            bool m_coils = true;
            bool m_critical = false;
        };
    }

    void RegisterDeathKnightUnholyBlightScenarios(Runner& r)
    {
        r.Register(new DeathKnightUnholyBlight());
    }
}
