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
 * @file ScenariosDeathKnightBrittleBones.cpp
 * @brief Brittle Bones (2301): the debuff ends with its knight's Frost Fever and passes to another talented knight.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2301 `deathknight-brittle-bones-end`: a level 85 human death knight with Brittle Bones rank 2 (81328, put as
         * the GM aura command puts it) and a Camel ahead. Icy Touch 45477, each roll forced to hit, infects it; the
         * amount of the debuff 81326 is read after: the first Frost Fever on (`on`); that fever removed as expired
         * (`expired`); a new one dispelled (`dispelled`); a new one renewed by a second Icy Touch (`renewed`). Then a
         * second death knight of his group, with the talent too, infects the Camel, he infects it after, so the debuff
         * is his, and his fever ends (`handover`: whose debuff is left, `other`, `his` or `none`). Last, that second
         * knight is given rank 1 (81327) in place of rank 2 and infects the Camel first, he after him, and a third
         * knight without the talent last, whose fever is then removed (`kept`: the two debuffs' amounts added,
         * his 4 alone).
         *
         * OK at `on=4,expired=0,dispelled=0,renewed=4,handover=other,kept=4`. A missing debuff reads 0.
         */
        class DeathKnightBrittleBonesEnd : public DeathKnightProofScenario
        {
        public:
            DeathKnightBrittleBonesEnd()
                : DeathKnightProofScenario("deathknight-brittle-bones-end", 2301, "brittleBones") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kIcyTouch }; }

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 45477: 49 fields, fnv 9456ea33
{ 45477, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 126 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 11 }, { "eff0.EffectSpellClassMask.Flags", 14684919 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 12589815 }, { "eff1.EffectTriggerSpell", 55095 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 55095: 49 fields, fnv 2afaf84b
{ 55095, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1050924810 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 342 }, { "eff1.EffectBasePoints", -20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 8 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 81325: 26 fields, fnv 71e8e8ec
{ 81325, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 81326: 26 fields, fnv 0e05014a
{ 81326, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 81327: 49 fields, fnv 11b85c6f
{ 81327, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 109 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 288230376151711744 }, { "eff0.EffectTriggerSpell", 81325 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 137 }, { "eff1.EffectBasePoints", 2 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_1", 1 }, { "eff1.EffectSpellClassMask.Flags", 1048576 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 81328: 49 fields, fnv 4dca7f3a
{ 81328, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 109 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 288230376151711744 }, { "eff0.EffectTriggerSpell", 81326 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 137 }, { "eff1.EffectBasePoints", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_1", 1 }, { "eff1.EffectSpellClassMask.Flags", 1048576 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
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
                Player* other = FriendCaster(CLASS_DEATH_KNIGHT);
                if (!other)
                {
                    return;
                }
                camel->SetMaxHealth(kCamelHealth);
                camel->SetHealth(kCamelHealth);
                PutAura(p, kTalent, p);
                PutAura(other, kTalent, other);

                Touch(*p, *camel);
                m_on = Debuff(*camel);
                camel->Auras().RemoveAurasDueToSpell(kFrostFever, NULL, AURA_REMOVE_BY_EXPIRE);
                m_expired = Debuff(*camel);
                Touch(*p, *camel);
                m_again = Debuff(*camel);
                camel->Auras().RemoveAuraHolderDueToSpellByDispel(kFrostFever, 1, p->GetObjectGuid(), p);
                m_dispelled = Debuff(*camel);
                Touch(*p, *camel);
                Touch(*p, *camel);
                m_renewed = Debuff(*camel);

                camel->Auras().RemoveAurasDueToSpell(kFrostFever);
                camel->Auras().RemoveAurasDueToSpell(kDebuff);
                Fever(*other, *camel);
                Fever(*p, *camel);
                m_both = camel->Auras().GetSpellAuraHolder(kFrostFever, other->GetObjectGuid()) != NULL &&
                         camel->Auras().GetSpellAuraHolder(kFrostFever, p->GetObjectGuid()) != NULL;
                camel->Auras().RemoveAurasByCasterSpell(kFrostFever, p->GetObjectGuid());
                if (camel->Auras().GetSpellAuraHolder(kDebuff, other->GetObjectGuid()))
                {
                    m_handover = "other";
                }
                else
                {
                    m_handover = camel->Auras().GetSpellAuraHolder(kDebuff, p->GetObjectGuid()) ? "his" : "none";
                }
                camel->Auras().RemoveAurasDueToSpell(kFrostFever);
                camel->Auras().RemoveAurasDueToSpell(kDebuff);

                Player* third = FriendCaster(CLASS_DEATH_KNIGHT);
                if (!third)
                {
                    GroupBreak(*p);
                    return;
                }
                other->Auras().RemoveAurasDueToSpell(kTalent);
                PutAura(other, kTalentRank1, other);
                Fever(*other, *camel);
                Fever(*p, *camel);
                Fever(*third, *camel);
                m_three = camel->Auras().GetSpellAuraHolder(kFrostFever, third->GetObjectGuid()) != NULL;
                camel->Auras().RemoveAurasByCasterSpell(kFrostFever, third->GetObjectGuid());
                int32 const rank1 = AmountOf(*camel, kDebuffRank1, EFFECT_INDEX_0);
                m_kept = Debuff(*camel) + (rank1 < 0 ? 0 : rank1);
                camel->Auras().RemoveAurasDueToSpell(kFrostFever);
                camel->Auras().RemoveAurasDueToSpell(kDebuffRank1);
                camel->Auras().RemoveAurasDueToSpell(kDebuff);
                GroupBreak(*p);
                m_done = true;
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || !m_done)
                {
                    return "BUG(the step did not run)";
                }
                if (!m_both || !m_three || m_again != m_on)
                {
                    return "INVALID(a Frost Fever did not stand)";
                }
                std::string const value = "on=" + std::to_string(m_on) + ",expired=" + std::to_string(m_expired) +
                                          ",dispelled=" + std::to_string(m_dispelled) +
                                          ",renewed=" + std::to_string(m_renewed) + ",handover=" + m_handover +
                                          ",kept=" + std::to_string(m_kept);
                bool const ok = m_on == 4 && m_expired == 0 && m_dispelled == 0 && m_renewed == 4 &&
                                m_handover == "other" && m_kept == 4;
                std::string const detail = "Brittle Bones ends with its knight's Frost Fever, and another knight's "
                                           "Frost Fever keeps that knight's debuff on";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kIcyTouch = 45477;
            static constexpr uint32 kFrostFever = 55095;
            static constexpr uint32 kTalent = 81328;
            static constexpr uint32 kDebuff = 81326;
            static constexpr uint32 kTalentRank1 = 81327;
            static constexpr uint32 kDebuffRank1 = 81325;
            static constexpr uint32 kActMs = 1500;
            static constexpr uint32 kCamelHealth = 1000000;
            static constexpr uint32 kRolls = 6;
            static constexpr size_t kSteps = 1;

            static void ArmMagic(Player const& caster)
            {
                DropForced();
                for (uint32 n = 0; n < kRolls; ++n)
                {
                    Force(caster, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                    Force(caster, Combat::ForcedRoll::MagicResist, Combat::ForcedOutcome::Hit);
                    Force(caster, Combat::ForcedRoll::PartialResist, Combat::ForcedOutcome::Hit);
                    Force(caster, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                }
            }

            static void Touch(Player& p, Creature& camel)
            {
                ReadyCast(p, kIcyTouch);
                ArmMagic(p);
                p.CastSpell(&camel, kIcyTouch, true);
            }

            static void Fever(Player& caster, Creature& camel)
            {
                ArmMagic(caster);
                caster.CastSpell(&camel, kFrostFever, true);
            }

            /// The amount of the debuff on `camel`, whoever's it is; 0 when there is none.
            static int64 Debuff(Creature const& camel)
            {
                int32 const amount = AmountOf(camel, kDebuff, EFFECT_INDEX_0);
                return amount < 0 ? 0 : amount;
            }

            int64 m_on = 0;
            int64 m_again = 0;
            int64 m_expired = 0;
            int64 m_dispelled = 0;
            int64 m_renewed = 0;
            int64 m_kept = 0;
            bool m_three = false;
            std::string m_handover;
            bool m_both = false;
            bool m_done = false;
        };
    }

    void RegisterDeathKnightBrittleBonesScenarios(Runner& r)
    {
        r.Register(new DeathKnightBrittleBonesEnd());
    }
}
