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

#include "Harness/scenarios/rogue/RoguePartsScenario.h"

#include <string>
#include <vector>

/**
 * @file ScenariosRogueShiv.cpp
 * @brief The scenario of Shiv (2863): the strike with and without a poison, its one roll, its poison's critical
 * strike and the empty off hand.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2863 `rogue-shiv`: Shiv (5938) at the Camel, its own roll forced. (plain) no poison on the off hand: the
         * strike's (5940) damage lines. (fifth) Deadly on the off hand, Instant on the main, five doses: Instant's
         * lines. (second) a second avoidance armed behind the hit: the strike's lines and the doses. (dodged) a
         * dodge armed, which a spell that cannot be avoided (attribute 0x00200000) does not ask for: energy left of
         * 100, doses and the strike's lines. (crit) Instant on the off hand with his
         * spell critical chance raised by 100: whether Instant's line is a critical strike. (bare) the off hand
         * emptied: whether the cast is refused for it.
         */
        class RogueShiv : public RoguePartsScenario
        {
        public:
            RogueShiv()
                : RoguePartsScenario("rogue-shiv", 2863, "rogueShiv", 6,
                                     "plain=1,fifth=1,second=1+1,dodged=66+1+1,crit=0,bare=1",
                                     "Shiv cannot be avoided: it strikes without a poison and brings a fifth dose's "
                                     "main-hand poison, its poison is no critical strike, and it needs an off-hand "
                                     "weapon") {}

        protected:
            static constexpr uint32 kShiv = 5938;
            static constexpr uint32 kStrike = 5940;

            std::vector<uint32> KitSpells() const override { return { kShiv }; }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(0, {
// 2818: 26 fields, fnv e625c1c4
{ 2818, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 8680: 26 fields, fnv 03a8504e
{ 8680, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 5 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5938: 26 fields, fnv a5458ac9
{ 5938, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5940: 72 fields, fnv 38d63e9a
{ 5940, { { "eff0.present", 1 }, { "eff0.Effect", 80 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 121 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 38 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 9 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 14117: 49 fields, fnv 0f8cfef3
{ 14117, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 18 }, { "eff0.EffectSpellClassMask.Flags", 65536 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 26 }, { "eff1.EffectSpellClassMask.Flags", 8192 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 23434: 26 fields, fnv 6bb46cc2
{ 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    });
            }

            std::string Act(uint32 k, Player& p, Creature& camel) override
            {
                ClearCamel(camel);
                NoPoison(p);
                PlaceTarget(p, camel, 3.0f);
                if (k == 5)
                {
                    // the last step: his off hand stays empty
                    EmptySlot(p, EQUIPMENT_SLOT_OFFHAND);
                    ReadyAgain(p, kShiv);
                    SpellCastResult const bare = Strike(p, camel, kShiv);
                    p.Combat().AttackStop();
                    m_rec.Note("Shiv cast: " + RefusalName(int32(bare)));
                    return Part("bare", bare == SPELL_FAILED_EQUIPPED_ITEM_CLASS_OFFHAND ? 1 : 0);
                }
                if (k == 1 || k == 2 || k == 3)
                {
                    PoisonWeapon(p, EQUIPMENT_SLOT_OFFHAND, kDeadly);
                }
                if (k == 1)
                {
                    PoisonWeapon(p, EQUIPMENT_SLOT_MAINHAND, kInstant);
                    Dose(p, camel, kFullStack);
                }
                if (k == 4)
                {
                    PoisonWeapon(p, EQUIPMENT_SLOT_OFFHAND, kInstant);
                    int32 points = kCritAuraPoints;
                    p.CastCustomSpell(&p, kCritAura, &points, NULL, NULL, true);
                }
                ReadyAgain(p, kShiv);
                if (k == 2)
                {
                    ArmStrikes(p, Combat::ForcedOutcome::Hit, Combat::ForcedOutcome::Dodge);
                }
                else
                {
                    ArmStrike(p, k == 3 ? Combat::ForcedOutcome::Dodge : Combat::ForcedOutcome::Hit);
                }
                if (k == 4)
                {
                    // no critical roll armed: the chance decides
                    DropForced();
                    Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::MagicResist, Combat::ForcedOutcome::Hit);
                }
                else
                {
                    ArmPoison(p, Combat::ForcedOutcome::Hit);
                    ArmPoison(p, Combat::ForcedOutcome::Hit);
                }
                size_t const from = LogSize();
                SpellCastResult const result = Strike(p, camel, kShiv);
                uint32 const energy = p.GetPower(POWER_ENERGY);
                uint32 const strikes = HitsSince(m_rec, from, kStrike);
                uint32 const doses = Doses(camel, kDeadlyDose, p.GetObjectGuid());
                p.Combat().AttackStop();
                m_rec.Note("Shiv cast: " + RefusalName(int32(result)));
                switch (k)
                {
                    case 0:
                        return Part("plain", strikes);
                    case 1:
                        return Part("fifth", HitsSince(m_rec, from, kInstantHit));
                    case 2:
                        return Part("second", strikes) + "+" + std::to_string(doses);
                    case 3:
                        return Part("dodged", energy) + "+" + std::to_string(doses) + "+" + std::to_string(strikes);
                    default:
                        p.Auras().RemoveAurasDueToSpell(kCritAura);
                        return Part("crit", Criticals(from));
                }
            }

        private:
            /// The critical strikes among Instant's damage lines since `from`; -1 when there is no line.
            int64 Criticals(size_t from) const
            {
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                int64 found = -1;
                for (size_t i = from; i < packets.size(); ++i)
                {
                    Trace::SpellDamageLog hit;
                    if (packets[i].opcode == SMSG_SPELLNONMELEEDAMAGELOG && !packets[i].payload.empty() &&
                        Trace::ReadSpellDamageLog(&packets[i].payload[0], packets[i].payload.size(), hit) &&
                        hit.spell == kInstantHit)
                    {
                        found = (found < 0 ? 0 : found) + ((hit.hitInfo & 0x2) ? 1 : 0);
                    }
                }
                return found;
            }
        };
    }

    void RegisterRogueShivScenarios(Runner& r)
    {
        r.Register(new RogueShiv());
    }
}
