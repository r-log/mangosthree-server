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

#include "Harness/scenarios/rogue/RogueScenarioHelpers.h"

#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosRogueExtraPoints.cpp
 * @brief The combo points a talent gives back or keeps: Seal Fate (2964), Ruthlessness (2965) and Improved Expose
 * Armor (2966).
 */

namespace Harness
{
    namespace
    {
        /// What the three scenarios share: the Camel made ready and one ability at chosen combo points.
        class RogueExtraPointScenario : public RogueProofScenario
        {
        public:
            RogueExtraPointScenario(char const* name, int order, char const* ownCategory)
                : RogueProofScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kSinisterStrike = 1752;
            static constexpr uint32 kEviscerate = 2098;
            static constexpr uint32 kMutilate = 1329;
            static constexpr uint32 kRupture = 1943;
            static constexpr uint32 kExposeArmor = 8647;
            static constexpr uint32 kCamelHealth = 50000000;

            static void Ready(Player& p, Creature& camel)
            {
                camel.SetMaxHealth(kCamelHealth);
                camel.SetHealth(kCamelHealth);
                NoArmor(camel);
                NoPoison(p);
            }

            /// His three critical chances: 100 is always critical, 0 never.
            static void Crits(Player& p, float mainHand, float offHand)
            {
                p.SetFloatValue(PLAYER_CRIT_PERCENTAGE, mainHand);
                p.SetFloatValue(PLAYER_OFFHAND_CRIT_PERCENTAGE, offHand);
                p.SetFloatValue(PLAYER_RANGED_CRIT_PERCENTAGE, 0.0f);
            }

            /// `spell` cast at `target` as his own; a refusal is noted and kept for Own.
            void Use(Player& p, Unit& target, uint32 spell)
            {
                SpellCastResult const result = Strike(p, target, spell);
                DropForced();
                p.Combat().AttackStop();
                if (result != SPELL_CAST_OK)
                {
                    m_refused = true;
                    m_rec.Note("cast of " + U(spell) + " refused: " + RefusalName(int32(result)));
                }
            }

            bool m_refused = false;
        };

        /**
         * S2964 `rogue-seal-fate`: a level 85 Assassination rogue with Seal Fate rank 2 (14190). No combo points before
         * each: Mutilate with the main hand critical, the off hand, both and neither; a critical Sinister Strike; a
         * critical Eviscerate with 2 points. The points after each.
         *
         * OK at `main=3,off=3,both=3,plain=2,strike=2,evis=0`: either critical hand gives one point, both together
         * still one, and a finisher none. BUG at `off=2` (the off hand gives none) and `evis=1`.
         */
        class RogueSealFate : public RogueExtraPointScenario
        {
        public:
            RogueSealFate() : RogueExtraPointScenario("rogue-seal-fate", 2964, "rogueSealFate") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kAssassination, { kSealFate });
            }

            std::vector<uint32> KitSpells() const override { return { kSinisterStrike, kEviscerate }; }

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(182, {
// 14168: 26 fields, fnv c54111a9
{ 14168, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 524288 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 14190: 26 fields, fnv dba66fe8
{ 14190, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 14189 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 14189: 26 fields, fnv fde0756d
{ 14189, { { "eff0.present", 1 }, { "eff0.Effect", 80 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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
                    });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k != 0 || !Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                Ready(*p, *camel);
                std::string const main = Cut(*p, *camel, 100.0f, 0.0f);
                std::string const off = Cut(*p, *camel, 0.0f, 100.0f);
                std::string const both = Cut(*p, *camel, 100.0f, 100.0f);
                std::string const plain = Cut(*p, *camel, 0.0f, 0.0f);
                std::string const strike = Points(*p, *camel, kSinisterStrike, 0);
                std::string const evis = Points(*p, *camel, kEviscerate, 2);
                m_value = "main=" + main + ",off=" + off + ",both=" + both + ",plain=" + plain + ",strike=" + strike +
                          ",evis=" + evis;
                m_rec.Note(m_value);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1))
                {
                    return "BUG(the step did not run)";
                }
                if (m_refused)
                {
                    return "INVALID(" + m_value + ": a cast was refused)";
                }
                bool const ok = m_value == "main=3,off=3,both=3,plain=2,strike=2,evis=0";
                return m_value + (ok ? "(OK: " : "(BUG: ") +
                       "a critical strike of either hand or of a builder gives one more point, a finisher none)";
            }

        private:
            static constexpr uint32 kSealFate = 14190;
            static constexpr uint32 kActMs = 1500;
            static constexpr uint32 kMutilateRolls = 3;     ///< at most the cast and each hand

            /// Mutilate with no points before it, every roll it takes a hit; the points after it.
            std::string Cut(Player& p, Creature& camel, float mainHand, float offHand)
            {
                ReadyAgain(p, kMutilate);
                SetCombo(p, camel, 0);
                Crits(p, mainHand, offHand);
                DropForced();
                for (uint32 roll = 0; roll < kMutilateRolls; ++roll)
                {
                    Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
                }
                Use(p, camel, kMutilate);
                return std::to_string(uint32(p.GetComboPoints()));
            }

            /// `spell`, critical, with `before` points; the points after it.
            std::string Points(Player& p, Creature& camel, uint32 spell, uint8 before)
            {
                ReadyAgain(p, spell);
                SetCombo(p, camel, before);
                Crits(p, 100.0f, 0.0f);
                DropForced();
                Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                Force(p, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
                Use(p, camel, spell);
                return std::to_string(uint32(p.GetComboPoints()));
            }

            std::string m_value;
        };

        /**
         * S2965 `rogue-ruthlessness`: a level 85 Assassination rogue with Ruthlessness rank 3 (14161), its roll forced
         * to land, without the stage's Improved Expose Armor. 2 points before each: Eviscerate, Envenom on a Camel
         * with his Deadly Poison, Rupture, Kidney Shot, Expose Armor, Slice and Dice, Recuperate, a dodged Eviscerate;
         * then an Eviscerate that kills the Camel. The points after each.
         *
         * OK at `evis=1,envenom=1,rupture=1,kidney=1,expose=1,slice=0,recup=0,dodged=2,kill=1`: the melee finishing
         * moves give a point, Envenom one of them. BUG at `envenom=0`.
         */
        class RogueRuthlessness : public RogueExtraPointScenario
        {
        public:
            RogueRuthlessness() : RogueExtraPointScenario("rogue-ruthlessness", 2965, "rogueRuthlessness") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kAssassination, { kRuthlessness });
            }

            std::vector<uint32> KitSpells() const override
            {
                return { kEviscerate, kEnvenom, kRupture, kKidneyShot, kExposeArmor, kSliceAndDice, kRecuperate };
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kActMs), KillingCast(kEviscerate, false) };
            }

            bool Heals() const override { return true; }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(182, {
// 14168: 26 fields, fnv c54111a9
{ 14168, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 524288 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 14161: 26 fields, fnv b0fab01b
{ 14161, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 14157 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 14157: 26 fields, fnv fde0756d
{ 14157, { { "eff0.present", 1 }, { "eff0.Effect", 80 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 2098: 26 fields, fnv 5d7c86de
{ 2098, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 5 }, { "eff0.EffectPointsPerResource", 1084227584 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 32645: 72 fields, fnv 95374dcf
{ 32645, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 118 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 75 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 26 }, { "eff1.EffectSpellClassMask.Flags", 8192 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 107 }, { "eff2.EffectBasePoints", 15 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 18 }, { "eff2.EffectSpellClassMask.Flags", 65536 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 2818: 26 fields, fnv e625c1c4
{ 2818, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1943: 26 fields, fnv 512a350a
{ 1943, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.EffectPointsPerResource", 1073741824 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 408: 49 fields, fnv e61c2a97
{ 408, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 87 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 8647: 26 fields, fnv 5c2a0581
{ 8647, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 101 }, { "eff0.EffectBasePoints", -12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5171: 26 fields, fnv 59188506
{ 5171, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 319 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 73651: 72 fields, fnv 393ac22a
{ 73651, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 8 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 24 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 3 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 87 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                    });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || !p || !camel)
                {
                    return;
                }
                if (k == 1)
                {
                    if (atRead)
                    {
                        m_kill = std::to_string(uint32(p->GetComboPoints()));
                        m_dead = !camel->IsAlive();
                        DropForced();
                        DropForcedProcs();
                        m_rec.Note("after the killing Eviscerate " + m_kill + " points");
                    }
                    return;
                }
                if (atRead)
                {
                    return;
                }
                Ready(*p, *camel);
                Crits(*p, 0.0f, 0.0f);
                p->removeSpell(kImprovedExposeArmor, false, false);
                std::string const evis = Finish(*p, *camel, *camel, kEviscerate, Combat::ForcedOutcome::Hit);
                ArmPoison(*p, Combat::ForcedOutcome::Hit);
                p->CastSpell(camel, kDeadlyPoison, true);
                DropForced();
                m_dosed = camel->Auras().HasAura(kDeadlyPoison);
                std::string const envenom = Finish(*p, *camel, *camel, kEnvenom, Combat::ForcedOutcome::Hit);
                std::string const rupture = Finish(*p, *camel, *camel, kRupture, Combat::ForcedOutcome::Hit);
                std::string const kidney = Finish(*p, *camel, *camel, kKidneyShot, Combat::ForcedOutcome::Hit);
                std::string const expose = Finish(*p, *camel, *camel, kExposeArmor, Combat::ForcedOutcome::Hit);
                std::string const slice = Finish(*p, *camel, *p, kSliceAndDice, Combat::ForcedOutcome::Hit);
                std::string const recup = Finish(*p, *camel, *p, kRecuperate, Combat::ForcedOutcome::Hit);
                std::string const dodged = Finish(*p, *camel, *camel, kEviscerate, Combat::ForcedOutcome::Dodge);
                m_value = "evis=" + evis + ",envenom=" + envenom + ",rupture=" + rupture + ",kidney=" + kidney +
                          ",expose=" + expose + ",slice=" + slice + ",recup=" + recup + ",dodged=" + dodged;
                m_rec.Note(m_value);

                // the next step's Eviscerate kills: no bleed or poison first, and a health no regeneration saves
                for (uint32 spell : { kDeadlyPoison, kRupture, kKidneyShot, kExposeArmor })
                {
                    camel->Auras().RemoveAurasDueToSpell(spell);
                }
                camel->SetMaxHealth(kDyingHealth);
                camel->SetHealth(1);
                ReadyAgain(*p, kEviscerate);
                SetCombo(*p, *camel, 2);
                ArmStrike(*p, Combat::ForcedOutcome::Hit);
                DropForcedProcs();
                ForceProcs(*p, kRuthlessness, true);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                if (m_refused || !m_dosed || !m_dead)
                {
                    return "INVALID(" + m_value + ": a cast was refused, no dose, or the Camel lives)";
                }
                std::string const value = m_value + ",kill=" + m_kill;
                bool const ok =
                    value == "evis=1,envenom=1,rupture=1,kidney=1,expose=1,slice=0,recup=0,dodged=2,kill=1";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "a melee finishing move that lands gives a point, Envenom one of them)";
            }

        private:
            static constexpr uint32 kRuthlessness = 14161;
            static constexpr uint32 kImprovedExposeArmor = 14168;
            static constexpr uint32 kEnvenom = 32645;
            static constexpr uint32 kKidneyShot = 408;
            static constexpr uint32 kSliceAndDice = 5171;
            static constexpr uint32 kRecuperate = 73651;
            static constexpr uint32 kDeadlyPoison = 2818;
            static constexpr uint32 kDyingHealth = 100;
            static constexpr uint32 kActMs = 1500;
            static constexpr uint32 kSteps = 2;

            /// `spell` at `target` with 2 points on the Camel and `hit` armed; the points after it.
            std::string Finish(Player& p, Creature& camel, Unit& target, uint32 spell, Combat::ForcedOutcome hit)
            {
                ReadyAgain(p, spell);
                SetCombo(p, camel, 2);
                DropForcedProcs();
                ForceProcs(p, kRuthlessness, true);
                ArmStrike(p, hit);
                Use(p, target, spell);
                DropForcedProcs();
                return std::to_string(uint32(p.GetComboPoints()));
            }

            std::string m_value;
            std::string m_kill = "none";
            bool m_dosed = false;
            bool m_dead = false;
        };

        /**
         * S2966 `rogue-improved-expose`: a level 85 Assassination rogue with Improved Expose Armor rank 2 (14169). 4
         * points before each: Expose Armor, a dodged one, Rupture. The points after each.
         *
         * OK at `expose=4,dodged=4,rupture=0`: Expose Armor keeps its points, a dodged one as every finisher does, and
         * another finisher spends them. BUG at `expose=0`.
         */
        class RogueImprovedExpose : public RogueExtraPointScenario
        {
        public:
            RogueImprovedExpose() : RogueExtraPointScenario("rogue-improved-expose", 2966, "rogueImprovedExpose") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return RogueTalents({ kImprovedExposeArmor });
            }

            std::vector<uint32> KitSpells() const override { return { kExposeArmor, kRupture }; }

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(182, {
// 14169: 26 fields, fnv c54111a9
{ 14169, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 524288 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 8647: 26 fields, fnv 5c2a0581
{ 8647, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 101 }, { "eff0.EffectBasePoints", -12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1943: 26 fields, fnv 512a350a
{ 1943, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.EffectPointsPerResource", 1073741824 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k != 0 || !Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                Ready(*p, *camel);
                Crits(*p, 0.0f, 0.0f);
                std::string const expose = Spend(*p, *camel, kExposeArmor, Combat::ForcedOutcome::Hit);
                std::string const dodged = Spend(*p, *camel, kExposeArmor, Combat::ForcedOutcome::Dodge);
                std::string const rupture = Spend(*p, *camel, kRupture, Combat::ForcedOutcome::Hit);
                m_value = "expose=" + expose + ",dodged=" + dodged + ",rupture=" + rupture;
                m_rec.Note(m_value);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1))
                {
                    return "BUG(the step did not run)";
                }
                if (m_refused)
                {
                    return "INVALID(" + m_value + ": a cast was refused)";
                }
                bool const ok = m_value == "expose=4,dodged=4,rupture=0";
                return m_value + (ok ? "(OK: " : "(BUG: ") + "Expose Armor gives back all the points it used)";
            }

        private:
            static constexpr uint32 kImprovedExposeArmor = 14169;
            static constexpr uint32 kActMs = 1500;

            /// `spell` with 4 points and `hit` armed; the points after it.
            std::string Spend(Player& p, Creature& camel, uint32 spell, Combat::ForcedOutcome hit)
            {
                ReadyAgain(p, spell);
                SetCombo(p, camel, 4);
                ArmStrike(p, hit);
                Use(p, camel, spell);
                return std::to_string(uint32(p.GetComboPoints()));
            }

            std::string m_value;
        };
    }

    void RegisterRogueExtraPointsScenarios(Runner& r)
    {
        r.Register(new RogueSealFate());
        r.Register(new RogueRuthlessness());
        r.Register(new RogueImprovedExpose());
    }
}
