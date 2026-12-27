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
#include <utility>
#include <vector>

/**
 * @file ScenariosRogueColdBlood.cpp
 * @brief The scenarios of Mutilate's one roll (2960) and of what uses up Cold Blood and Deadly Momentum (2961).
 */

namespace Harness
{
    namespace
    {
        /**
         * S2960 `rogue-mutilate-roll`: an Assassination rogue, Mutilate (1329) at the Camel with his critical fields
         * at 0. (landed) the cast's hit armed to land and the next two rolls armed to be dodged: the hands that did
         * damage and the combo points. (dodged) the cast armed to be dodged: the same and his energy left of 100.
         */
        class RogueMutilateRoll : public RoguePartsScenario
        {
        public:
            RogueMutilateRoll()
                : RoguePartsScenario("rogue-mutilate-roll", 2960, "rogueMutilateRoll", 2,
                                     "landed=2+2,dodged=0+0+88",
                                     "Mutilate is one roll: a landed one strikes with both hands, an avoided one with "
                                     "neither and gives 80% of its energy back") {}

        protected:
            static constexpr uint32 kMutilate = 1329;
            static constexpr uint32 kMainHand = 5374;
            static constexpr uint32 kOffHand = 27576;

            std::vector<std::pair<uint32, uint32> > Talents() const override { return TreeTalents(kAssassination); }

            std::vector<uint32> KitSpells() const override { return { kMutilate }; }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(182, {
// 14168: 26 fields, fnv c54111a9
{ 14168, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 524288 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1329: 72 fields, fnv 42b3cdd0
{ 1329, { { "eff0.present", 1 }, { "eff0.Effect", 80 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 5374 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 27576 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 5374: 49 fields, fnv 6c957d7e
{ 5374, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 44 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 75 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1068054348 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 27576: 49 fields, fnv 6c957d7e
{ 27576, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 44 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 75 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1068054348 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } }
                    });
            }

            std::string Act(uint32 k, Player& p, Creature& camel) override
            {
                PlaceTarget(p, camel, 3.0f);
                p.SetFloatValue(PLAYER_CRIT_PERCENTAGE, 0.0f);
                p.SetFloatValue(PLAYER_OFFHAND_CRIT_PERCENTAGE, 0.0f);
                SetCombo(p, camel, 0);
                ReadyAgain(p, kMutilate);
                RestartRegen(p);        // a cast first pays the energy of the time since the last tick
                DropForced();
                if (k == 0)
                {
                    Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Dodge);
                    Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Dodge);
                }
                else
                {
                    Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Dodge);
                }
                for (uint32 n = 0; n < 3; ++n)
                {
                    Force(p, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
                }
                size_t const from = LogSize();
                SpellCastResult const result = Strike(p, camel, kMutilate);
                uint32 const energy = p.GetPower(POWER_ENERGY);
                uint32 const points = p.GetComboPoints();
                p.Combat().AttackStop();
                uint32 const hands = Struck(from, p, kMainHand) + Struck(from, p, kOffHand);
                m_rec.Note("Mutilate cast: " + RefusalName(int32(result)));
                std::string const part = std::to_string(hands) + "+" + std::to_string(points);
                return k == 0 ? "landed=" + part : "dodged=" + part + "+" + std::to_string(energy);
            }

        private:
            /// The damage lines of `spell` by him since `from` that did damage.
            uint32 Struck(size_t from, Unit const& caster, uint32 spell) const
            {
                uint32 struck = 0;
                for (int64 amount : DamagesSince(m_rec, from, caster, spell))
                {
                    struck += amount > 0 ? 1u : 0u;
                }
                return struck;
            }
        };

        /**
         * S2961 `rogue-cold-blood`: an Assassination rogue, two Camels, his critical fields at 0, so that a critical
         * strike comes from the buff alone. Each step puts the buff on anew: Cold Blood (14177), or Deadly Momentum
         * (84590) cast with 100 in place of its talent's amount. (hands) Cold Blood, Mutilate: each hand crit or
         * plain, and the buff. (momentum) the same with Deadly Momentum. (dodged) Cold Blood, a dodged Sinister
         * Strike. (fury) Cold Blood, Blood Fury. (swing) Deadly Momentum, one white hit. (evis) Cold Blood,
         * Eviscerate with 1 point. (fan) Cold Blood, Fan of Knives at both Camels: its critical lines. Every step
         * reads after the hits have landed; `gone` or `kept` is the buff.
         */
        class RogueColdBlood : public RogueProofScenario
        {
        public:
            RogueColdBlood() : RogueProofScenario("rogue-cold-blood", 2961, "rogueColdBlood") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return TreeTalents(kAssassination); }

            std::vector<uint32> KitSpells() const override
            {
                return { kMutilate, kSinisterStrike, kEviscerate, kFanOfKnives };
            }

            uint32 TargetCount() const override { return 2; }

            std::vector<Step> Steps() const override
            {
                return std::vector<Step>(kSteps, WaitRead(kEveryMs, kReadMs));
            }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(182, {
// 14168: 26 fields, fnv c54111a9
{ 14168, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 524288 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 14177: 49 fields, fnv a8cec49d
{ 14177, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 1127063876665870 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 30 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 3 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 84590: 26 fields, fnv 42627fda
{ 84590, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 1154047469509804814 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1329: 72 fields, fnv 42b3cdd0
{ 1329, { { "eff0.present", 1 }, { "eff0.Effect", 80 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 5374 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 27576 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 5374: 49 fields, fnv 6c957d7e
{ 5374, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 44 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 75 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1068054348 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 27576: 49 fields, fnv 6c957d7e
{ 27576, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 44 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 75 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1068054348 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 1752: 72 fields, fnv b838c5ed
{ 1752, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 80 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 42 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1060907254 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 2098: 26 fields, fnv 5d7c86de
{ 2098, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 5 }, { "eff0.EffectPointsPerResource", 1084227584 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 51723: 26 fields, fnv 3eabfb83
{ 51723, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 80 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 14 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 20572: 49 fields, fnv c4c4a362
{ 20572, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 99 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1082130432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 124 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1082130432 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } }
                    });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps || st.targets.size() < TargetCount())
                {
                    return;
                }
                Mark(st, k, atRead);
                Creature* first = Get(st.targets[0]);
                Creature* second = Get(st.targets[1]);
                if (!p || !first || !second)
                {
                    return;
                }
                if (!atRead)
                {
                    DropForced();
                    m_from = m_rec.Packets().size();
                    Act(k, *p, *first, *second);
                    p->Combat().AttackStop();
                    return;
                }
                DropForced();
                std::string const part = Part(k, *p);
                m_value += (m_value.empty() ? "" : ",") + part;
                m_rec.Note(part);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                bool const ok = m_value == "hands=crit+crit+gone,momentum=crit+crit+gone,dodged=kept,fury=kept,"
                                           "swing=kept,evis=crit+gone,fan=2crit+gone";
                std::string const detail = "Cold Blood and Deadly Momentum go with an ability that lands, make both "
                                           "hands of Mutilate critical, and stay through a dodge, Blood Fury and a "
                                           "white swing";
                return m_value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kMutilate = 1329;
            static constexpr uint32 kMainHand = 5374;
            static constexpr uint32 kOffHand = 27576;
            static constexpr uint32 kColdBlood = 14177;
            static constexpr uint32 kMomentum = 84590;
            static constexpr uint32 kSinisterStrike = 1752;
            static constexpr uint32 kEviscerate = 2098;
            static constexpr uint32 kFanOfKnives = 51723;
            static constexpr uint32 kBloodFury = 20572;
            static constexpr uint32 kEveryMs = 2500;
            static constexpr uint32 kReadMs = 1500;
            static constexpr size_t kSteps = 7;

            /// The buff step k puts on.
            static uint32 BuffOf(uint32 k) { return k == 1 || k == 4 ? kMomentum : kColdBlood; }

            /// `rolls` hit and block rolls armed to land; no critical roll, the chance decides it.
            static void ArmHits(Player& p, uint32 rolls)
            {
                for (uint32 n = 0; n < rolls; ++n)
                {
                    Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
                }
            }

            void Act(uint32 k, Player& p, Creature& first, Creature& second)
            {
                PlaceTarget(p, first, 3.0f);
                p.Auras().RemoveAurasDueToSpell(kColdBlood);
                p.Auras().RemoveAurasDueToSpell(kMomentum);
                ReadyAgain(p, kColdBlood);
                if (BuffOf(k) == kMomentum)
                {
                    int32 amount = 100;
                    p.CastCustomSpell(&p, kMomentum, &amount, NULL, NULL, true);
                }
                else
                {
                    p.CastSpell(&p, kColdBlood, true);
                }
                m_rec.Note("step " + U(k + 1) + ": the buff is on: " + Word(p.Auras().HasAura(BuffOf(k))));
                p.SetFloatValue(PLAYER_CRIT_PERCENTAGE, 0.0f);
                p.SetFloatValue(PLAYER_OFFHAND_CRIT_PERCENTAGE, 0.0f);
                p.SetFloatValue(PLAYER_RANGED_CRIT_PERCENTAGE, 0.0f);
                SetCombo(p, first, k == 5 ? 1 : 0);
                SpellCastResult result = SPELL_CAST_OK;
                switch (k)
                {
                    case 0:
                    case 1:
                        ReadyAgain(p, kMutilate);
                        ArmHits(p, 3);
                        result = Strike(p, first, kMutilate);
                        break;
                    case 2:
                        ReadyAgain(p, kSinisterStrike);
                        Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Dodge);
                        result = Strike(p, first, kSinisterStrike);
                        break;
                    case 3:
                        ReadyAgain(p, kBloodFury);
                        p.CastSpell(&p, kBloodFury, false);
                        break;
                    case 4:
                        Swing(p, first, BASE_ATTACK, Combat::ForcedOutcome::Hit);
                        break;
                    case 5:
                        ReadyAgain(p, kEviscerate);
                        ArmHits(p, 1);
                        result = Strike(p, first, kEviscerate);
                        break;
                    default:
                        PlaceTarget(p, second, 4.0f);
                        ReadyAgain(p, kFanOfKnives);
                        ArmHits(p, 2);
                        result = Strike(p, first, kFanOfKnives);
                        break;
                }
                m_rec.Note("step " + U(k + 1) + ": cast " + RefusalName(int32(result)));
            }

            std::string Part(uint32 k, Player& p) const
            {
                std::string const buff = p.Auras().HasAura(BuffOf(k)) ? "kept" : "gone";
                switch (k)
                {
                    case 0:
                        return "hands=" + Hand(p, kMainHand) + "+" + Hand(p, kOffHand) + "+" + buff;
                    case 1:
                        return "momentum=" + Hand(p, kMainHand) + "+" + Hand(p, kOffHand) + "+" + buff;
                    case 2:
                        return "dodged=" + buff;
                    case 3:
                        return "fury=" + buff;
                    case 4:
                        return "swing=" + buff;
                    case 5:
                        return "evis=" + Hand(p, kEviscerate) + "+" + buff;
                    default:
                        return "fan=" + std::to_string(Lines(p, kFanOfKnives, true)) + "crit+" + buff;
                }
            }

            /// The damage lines of `spell` by `p` since the step's act that did damage: the critical ones, or all.
            uint32 Lines(Unit const& p, uint32 spell, bool criticalOnly) const
            {
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                uint32 found = 0;
                for (size_t i = m_from; i < packets.size(); ++i)
                {
                    Trace::SpellDamageLog hit;
                    if (packets[i].opcode == SMSG_SPELLNONMELEEDAMAGELOG && !packets[i].payload.empty() &&
                        Trace::ReadSpellDamageLog(&packets[i].payload[0], packets[i].payload.size(), hit) &&
                        hit.attacker == p.GetObjectGuid().GetRawValue() && hit.spell == spell && hit.damage > 0 &&
                        (!criticalOnly || (hit.hitInfo & SPELL_HIT_TYPE_CRIT) != 0))
                    {
                        ++found;
                    }
                }
                return found;
            }

            /// `crit`, `plain` or `none`: what the strike `spell` did in this step.
            std::string Hand(Unit const& p, uint32 spell) const
            {
                if (!Lines(p, spell, false))
                {
                    return "none";
                }
                return Lines(p, spell, true) ? "crit" : "plain";
            }

            size_t m_from = 0;
            std::string m_value;
        };
    }

    void RegisterRogueColdBloodScenarios(Runner& r)
    {
        r.Register(new RogueMutilateRoll());
        r.Register(new RogueColdBlood());
    }
}
