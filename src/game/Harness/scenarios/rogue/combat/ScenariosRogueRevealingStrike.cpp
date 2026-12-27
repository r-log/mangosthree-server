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

#include <cmath>
#include <cstdlib>
#include <string>
#include <vector>

/**
 * @file ScenariosRogueRevealingStrike.cpp
 * @brief Revealing Strike (84617): which finisher it raises, by how much, and what takes it off.
 */

namespace Harness
{
    namespace
    {
        /// What both scenarios share: the mark put on the Camel and one finisher of 5 points.
        class RogueRevealScenario : public RogueProofScenario
        {
        public:
            RogueRevealScenario(char const* name, int order, char const* ownCategory)
                : RogueProofScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kEviscerate = 2098;
            static constexpr uint32 kEnvenom = 32645;
            static constexpr uint32 kRupture = 1943;
            static constexpr uint32 kKidneyShot = 408;
            static constexpr uint32 kExposeArmor = 8647;
            static constexpr uint32 kDeadlyThrow = 26679;
            static constexpr uint32 kSliceAndDice = 5171;
            static constexpr uint32 kSinisterStrike = 1752;
            static constexpr uint32 kDeadlyPoisonDose = 2818;
            static constexpr uint32 kInstantPoison = 8680;
            static constexpr uint32 kRevealingStrike = 84617;
            static constexpr uint32 kGlyph = 56814;
            static constexpr uint32 kCamelHealth = 50000000;

            std::vector<uint32> KitSpells() const override
            {
                return { kRevealingStrike, kEviscerate, kEnvenom, kRupture, kKidneyShot, kExposeArmor, kDeadlyThrow,
                         kSliceAndDice, kSinisterStrike };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(0, {
// 84617: 72 fields, fnv 8de6eb02
{ 84617, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 81 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1063054737 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 80 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 4 }, { "eff2.EffectBasePoints", 35 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 56814: 26 fields, fnv 4dca8f1d
{ 56814, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 23 }, { "eff0.EffectSpellClassMask.Flags", 1152921504606846976 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 2098: 26 fields, fnv 5d7c86de
{ 2098, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 5 }, { "eff0.EffectPointsPerResource", 1084227584 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 32645: 72 fields, fnv 95374dcf
{ 32645, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 118 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 75 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 26 }, { "eff1.EffectSpellClassMask.Flags", 8192 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 107 }, { "eff2.EffectBasePoints", 15 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 18 }, { "eff2.EffectSpellClassMask.Flags", 65536 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 1943: 26 fields, fnv 512a350a
{ 1943, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.EffectPointsPerResource", 1073741824 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 408: 49 fields, fnv e61c2a97
{ 408, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 87 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 8647: 26 fields, fnv 5c2a0581
{ 8647, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 101 }, { "eff0.EffectBasePoints", -12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5171: 26 fields, fnv 59188506
{ 5171, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 319 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 26679: 49 fields, fnv a732d7f4
{ 26679, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBasePoints", 58 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 17 }, { "eff0.EffectPointsPerResource", 1121058816 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 33 }, { "eff1.EffectBasePoints", -50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 11 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 2818: 26 fields, fnv e625c1c4
{ 2818, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 8680: 26 fields, fnv 03a8504e
{ 8680, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 5 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1752: 72 fields, fnv b838c5ed
{ 1752, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 80 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 42 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1060907254 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                    });
            }

            static void Ready(Player& p, Creature& camel)
            {
                camel.SetMaxHealth(kCamelHealth);
                camel.SetHealth(kCamelHealth);
                NoArmor(camel);
                SetAttackPower(p, 100000);
            }

            /// `spell` cast as his own at `at` with 5 points on the Camel, a plain hit armed unless `hit` says other.
            void Finish(Player& p, Creature& camel, Unit& at, uint32 spell,
                        Combat::ForcedOutcome hit = Combat::ForcedOutcome::Hit)
            {
                ReadyAgain(p, spell);
                SetCombo(p, camel, 5);
                ArmStrike(p, hit);
                Force(p, Combat::ForcedRoll::PartialResist, Combat::ForcedOutcome::Hit);
                SpellCastResult const result = Strike(p, at, spell);
                DropForced();
                p.Combat().AttackStop();
                if (result != SPELL_CAST_OK)
                {
                    m_refused = true;
                    m_rec.Note("cast of " + U(spell) + " refused: " + RefusalName(int32(result)));
                }
            }

            /// A new Revealing Strike of his on the Camel.
            void Reveal(Player& p, Creature& camel)
            {
                camel.Auras().RemoveAurasDueToSpell(kRevealingStrike);
                Finish(p, camel, camel, kRevealingStrike);
                m_marked = m_marked && Marked(p, camel);
            }

            static bool Marked(Player const& p, Creature const& camel)
            {
                return camel.Auras().GetSpellAuraHolder(kRevealingStrike, p.GetObjectGuid()) != NULL;
            }

            /// The damage of one finisher of his that hit; -1 when it dealt no one damage line.
            int64 Hit(Player& p, Creature& camel, uint32 spell)
            {
                size_t const from = m_rec.Packets().size();
                Finish(p, camel, camel, spell);
                std::vector<int64> const hits = DamagesSince(m_rec, from, p, spell);
                return hits.size() == 1 ? hits.front() : -1;
            }

            /// `value` as `first` or `second` when it lies within `slack` of it, else itself.
            static std::string Snapped(int64 value, int64 first, int64 second, int64 slack)
            {
                if (std::llabs(value - first) <= slack)
                {
                    return std::to_string(first);
                }
                return std::to_string(std::llabs(value - second) <= slack ? second : value);
            }

            bool m_refused = false;
            bool m_marked = true;
        };

        /**
         * S3000 `rogue-revealing-strike`: 100000 attack power, 5 points, a new Revealing Strike before each finisher.
         * Eviscerate, Envenom on five doses of his own, the first and last tick of Rupture, Deadly Throw (the thrown
         * weapon held at 100000, as thousandths of one without the mark), the time of Kidney Shot and Expose Armor, and
         * of Slice and Dice against one cast without the mark.
         *
         * OK at `evis=raised,env=62370,rupture=5389/5389,throw=1350,kidney=8100,expose=67500,slice=same`; BUG at
         * `evis=plain,env=46200,rupture=3992/3992,throw=1000,kidney=6000,expose=50000,slice=same`.
         */
        class RogueRevealingStrike : public RogueRevealScenario
        {
        public:
            RogueRevealingStrike()
                : RogueRevealScenario("rogue-revealing-strike", 3000, "rogueRevealingStrike") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kBleedMs), Wait(kFlightMs), Wait(kFlightMs), Wait(kFlightMs) };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                if (k == 0)
                {
                    Instants(*p, *camel);
                }
                else if (k == 1)
                {
                    std::vector<int64> const ticks = TicksSince(m_rec, m_from, *p, kRupture);
                    m_ticks = uint32(ticks.size());
                    m_first = ticks.empty() ? -1 : ticks.front();
                    m_last = ticks.empty() ? -1 : ticks.back();
                    camel->Auras().RemoveAurasDueToSpell(kRevealingStrike);
                    Throw(*p, *camel);
                }
                else if (k == 2)
                {
                    m_plain = Thrown(*p);
                    PlaceTarget(*p, *camel, 3.0f);
                    Reveal(*p, *camel);
                    Throw(*p, *camel);
                }
                else
                {
                    m_raised = Thrown(*p);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                if (m_refused || !m_marked || !m_doses || m_evis < 0 || m_env < 0 || m_ticks != 8 || m_plain <= 0 ||
                    m_raised <= 0)
                {
                    return "INVALID(a cast, the mark, the doses, a hit or a Rupture tick did not hold)";
                }
                int64 const share = std::llround(double(m_raised) * 1000.0 / double(m_plain));
                std::string const evis = m_evis >= 65282 && m_evis <= 65778 ? "raised"
                                         : m_evis >= 48357 && m_evis <= 48725 ? "plain" : std::to_string(m_evis);
                std::string const value = "evis=" + evis + ",env=" + Snapped(m_env, 62370, 46200, 1) +
                                          ",rupture=" + Snapped(m_first, 5389, 3992, 1) + "/" +
                                          Snapped(m_last, 5389, 3992, 1) + ",throw=" + Snapped(share, 1350, 1000, 2) +
                                          ",kidney=" + Snapped(m_kidney, 8100, 6000, 1) +
                                          ",expose=" + Snapped(m_expose, 67500, 50000, 1) +
                                          ",slice=" + (m_sliceRevealed == m_slicePlain ? "same" : "changed");
                bool const ok = value == "evis=raised,env=62370,rupture=5389/5389,throw=1350,kidney=8100,"
                                         "expose=67500,slice=same";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Revealing Strike adds 35% to the damage of a damaging finisher and to the time of Kidney Shot "
                       "and Expose Armor, not to Slice and Dice)";
            }

        private:
            static constexpr uint32 kSteps = 4;
            static constexpr uint32 kBleedMs = 17000;
            static constexpr uint32 kFlightMs = 1500;
            static constexpr uint32 kHeldThrown = 100000;   ///< so that the throw's die is under a thousandth

            static int64 MaxDurationOf(Unit const& unit, uint32 spell)
            {
                SpellAuraHolder const* holder = unit.Auras().GetSpellAuraHolder(spell);
                return holder ? holder->GetAuraMaxDuration() : -1;
            }

            /// The finishers that are read at once, and last the Rupture whose ticks the next step reads.
            void Instants(Player& p, Creature& camel)
            {
                Ready(p, camel);
                Reveal(p, camel);
                m_evis = Hit(p, camel, kEviscerate);
                m_rec.Note("eviscerate " + std::to_string(m_evis));

                for (uint32 n = 0; n < 5; ++n)
                {
                    ArmPoison(p, Combat::ForcedOutcome::Hit);
                    p.CastSpell(&camel, kDeadlyPoisonDose, true);
                    DropForced();
                }
                p.Combat().AttackStop();
                m_doses = Doses(camel, kDeadlyPoisonDose, p.GetObjectGuid()) == 5;
                Reveal(p, camel);
                m_env = Hit(p, camel, kEnvenom);
                m_rec.Note("envenom " + std::to_string(m_env));

                Reveal(p, camel);
                Finish(p, camel, camel, kKidneyShot);
                m_kidney = MaxDurationOf(camel, kKidneyShot);
                Reveal(p, camel);
                Finish(p, camel, camel, kExposeArmor);
                m_expose = MaxDurationOf(camel, kExposeArmor);

                camel.Auras().RemoveAurasDueToSpell(kRevealingStrike);
                Finish(p, camel, p, kSliceAndDice);
                m_slicePlain = MaxDurationOf(p, kSliceAndDice);
                p.Auras().RemoveAurasDueToSpell(kSliceAndDice);
                Reveal(p, camel);
                Finish(p, camel, p, kSliceAndDice);
                m_sliceRevealed = MaxDurationOf(p, kSliceAndDice);

                Reveal(p, camel);
                m_from = m_rec.Packets().size();
                Finish(p, camel, camel, kRupture);
                for (uint32 n = 0; n < 8; ++n)
                {
                    Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                }
            }

            void Throw(Player& p, Creature& camel)
            {
                p.SetBaseWeaponDamage(RANGED_ATTACK, MINDAMAGE, float(kHeldThrown));
                p.SetBaseWeaponDamage(RANGED_ATTACK, MAXDAMAGE, float(kHeldThrown));
                p.UpdateDamagePhysical(RANGED_ATTACK);
                PlaceTarget(p, camel, 15.0f);
                m_from = m_rec.Packets().size();
                Finish(p, camel, camel, kDeadlyThrow);
            }

            int64 Thrown(Player& p)
            {
                std::vector<int64> const hits = DamagesSince(m_rec, m_from, p, kDeadlyThrow);
                int64 const damage = hits.size() == 1 ? hits.front() : -1;
                m_rec.Note("deadly throw " + std::to_string(damage));
                return damage;
            }

            size_t m_from = 0;
            bool m_doses = false;
            int64 m_evis = -1;
            int64 m_env = -1;
            int64 m_first = -1;
            int64 m_last = -1;
            int64 m_plain = -1;
            int64 m_raised = -1;
            int64 m_kidney = -1;
            int64 m_expose = -1;
            int64 m_slicePlain = -1;
            int64 m_sliceRevealed = -2;
            uint32 m_ticks = 0;
        };

        /**
         * S3001 `rogue-revealed-once`: whether a new Revealing Strike is still on the Camel after his Sinister Strike,
         * another rogue's Eviscerate, his Instant Poison, his dodged Eviscerate, his Slice and Dice, his Kidney Shot
         * and his Eviscerate; last, with the glyph, an Eviscerate as thousandths of 48541, the middle of its unraised
         * range.
         *
         * OK at `strike=yes,other=yes,poison=yes,dodged=yes,slice=yes,kidney=no,evis=no,glyph=1450`; BUG at
         * `strike=no,other=no,poison=no,dodged=yes,slice=yes,kidney=yes,evis=no,glyph=1000`.
         */
        class RogueRevealedOnce : public RogueRevealScenario
        {
        public:
            RogueRevealedOnce() : RogueRevealScenario("rogue-revealed-once", 3001, "rogueRevealedOnce") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k != 0 || !Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                Ready(*p, *camel);
                Player* mate = FriendCaster(CLASS_ROGUE);
                if (!mate)
                {
                    return;
                }
                GiveDaggers(*mate);

                Reveal(*p, *camel);
                m_cast = Hit(*p, *camel, kSinisterStrike) >= 0;
                m_strike = Marked(*p, *camel);

                Reveal(*p, *camel);
                size_t from = m_rec.Packets().size();
                SetCombo(*mate, *camel, 5);
                ArmStrike(*mate, Combat::ForcedOutcome::Hit);
                mate->CastSpell(camel, kEviscerate, true);
                DropForced();
                mate->Combat().AttackStop();
                m_cast = DamagesSince(m_rec, from, *mate, kEviscerate).size() == 1 && m_cast;
                m_other = Marked(*p, *camel);

                Reveal(*p, *camel);
                from = m_rec.Packets().size();
                ArmPoison(*p, Combat::ForcedOutcome::Hit);
                p->CastSpell(camel, kInstantPoison, true);
                DropForced();
                p->Combat().AttackStop();
                m_cast = DamagesSince(m_rec, from, *p, kInstantPoison).size() == 1 && m_cast;
                m_poison = Marked(*p, *camel);

                Reveal(*p, *camel);
                from = m_rec.Packets().size();
                Finish(*p, *camel, *camel, kEviscerate, Combat::ForcedOutcome::Dodge);
                m_cast = DamagesSince(m_rec, from, *p, kEviscerate).empty() && p->GetComboPoints() == 5 && m_cast;
                m_dodged = Marked(*p, *camel);

                Reveal(*p, *camel);
                Finish(*p, *camel, *p, kSliceAndDice);
                m_cast = p->Auras().HasAura(kSliceAndDice) && m_cast;
                m_slice = Marked(*p, *camel);

                Reveal(*p, *camel);
                Finish(*p, *camel, *camel, kKidneyShot);
                m_cast = camel->Auras().HasAura(kKidneyShot) && m_cast;
                m_kidney = Marked(*p, *camel);

                Reveal(*p, *camel);
                m_cast = Hit(*p, *camel, kEviscerate) >= 0 && m_cast;
                m_evis = Marked(*p, *camel);

                p->CastSpell(p, kGlyph, true);
                m_cast = p->Auras().HasAura(kGlyph) && m_cast;
                Reveal(*p, *camel);
                m_glyph = Hit(*p, *camel, kEviscerate);
                p->Auras().RemoveAurasDueToSpell(kGlyph);
                m_rec.Note("eviscerate with the glyph " + std::to_string(m_glyph));
                GroupBreak(*p);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1))
                {
                    return "BUG(the step did not run)";
                }
                if (m_refused || !m_marked || !m_cast || m_glyph < 0)
                {
                    return "INVALID(a cast, the mark or a hit did not hold)";
                }
                int64 const share = std::llround(double(m_glyph) * 1000.0 / 48541.0);
                std::string const value = std::string("strike=") + Word(m_strike) + ",other=" + Word(m_other) +
                                          ",poison=" + Word(m_poison) + ",dodged=" + Word(m_dodged) +
                                          ",slice=" + Word(m_slice) + ",kidney=" + Word(m_kidney) +
                                          ",evis=" + Word(m_evis) + ",glyph=" + Snapped(share, 1450, 1000, 6);
                bool const ok = value == "strike=yes,other=yes,poison=yes,dodged=yes,slice=yes,kidney=no,evis=no,"
                                         "glyph=1450";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "only the rogue's own finisher that lands uses Revealing Strike up; the glyph makes it 45%)";
            }

        private:
            static constexpr uint32 kActMs = 1500;

            bool m_cast = false;
            bool m_strike = false;
            bool m_other = false;
            bool m_poison = false;
            bool m_dodged = false;
            bool m_slice = false;
            bool m_kidney = false;
            bool m_evis = false;
            int64 m_glyph = -1;
        };
    }

    void RegisterRogueRevealingStrikeScenarios(Runner& r)
    {
        r.Register(new RogueRevealingStrike());
        r.Register(new RogueRevealedOnce());
    }
}
