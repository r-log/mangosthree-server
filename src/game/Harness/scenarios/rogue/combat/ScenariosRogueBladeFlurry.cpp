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
#include <utility>
#include <vector>

/**
 * @file ScenariosRogueBladeFlurry.cpp
 * @brief Blade Flurry: what its second strike copies (2990) and whom it picks, with what it costs (2991).
 */

namespace Harness
{
    namespace
    {
        constexpr uint32 kBladeFlurry = 13877;
        constexpr uint32 kCopy = 22482;
        constexpr uint32 kStrike = 1752;            ///< Sinister Strike
        constexpr uint32 kEviscerate = 2098;
        constexpr uint32 kRupture = 1943;
        constexpr uint32 kSpreeAssault = 57841;     ///< Killing Spree's main hand, which triggers its off hand
        constexpr uint32 kInstantHit = 8680;
        constexpr uint32 kGouge = 1776;
        constexpr uint32 kGlyph = 56818;            ///< Glyph of Blade Flurry
        constexpr float kSecondAside = 2.5f;        ///< yards to his other side, away from where a friend stands

        /// What the two Blade Flurry scenarios share: a Combat rogue, his Blade Flurry and the further Camels.
        class BladeFlurryScenario : public RogueProofScenario
        {
        public:
            BladeFlurryScenario(char const* name, int order, char const* ownCategory)
                : RogueProofScenario(name, order, ownCategory) {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return TreeTalents(kCombat); }

            size_t LogSize() const { return m_rec.Packets().size(); }

            /// A Camel of his level at (x, y), facing `o`.
            Creature* Another(float x, float y, float o)
            {
                return SpawnTarget(kCamel, 85, x, y, Ground(x, y, P0.z), o);
            }

            /// The Camel kSecondAside yards to his side, with the engine's own armor.
            Creature* Beside(Player& p)
            {
                return Another(p.Where().X(), p.Where().Y() - kSecondAside, PlayerFacing());
            }

            /// Blade Flurry cast on him, its category cooldown cleared first; whether he holds it.
            static bool Flurry(Player& p)
            {
                ReadyAgain(p, kBladeFlurry);
                p.CastSpell(&p, kBladeFlurry, true);
                return p.Auras().HasAura(kBladeFlurry);
            }

            /// One forced white swing of `hand` at `target`, its damage as the target's health shows it.
            static int64 Hit(Player& p, Unit& target, WeaponAttackType hand)
            {
                ArmSwing(p, hand, Combat::ForcedOutcome::Hit);
                return StrikeRead(p, &target, hand).damage;
            }

            /// The copies he dealt since `from`.
            int64 Copies(size_t from) const { return int64(HitsSince(m_rec, from, kCopy)); }

            /// The copies he dealt to `target` since `from`.
            int64 CopiesOn(size_t from, Unit const& target) const
            {
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                int64 found = 0;
                for (size_t i = from; i < packets.size(); ++i)
                {
                    Trace::SpellDamageLog hit;
                    if (packets[i].opcode == SMSG_SPELLNONMELEEDAMAGELOG && !packets[i].payload.empty() &&
                        Trace::ReadSpellDamageLog(&packets[i].payload[0], packets[i].payload.size(), hit) &&
                        hit.spell == kCopy && hit.target == target.GetObjectGuid().GetRawValue())
                    {
                        ++found;
                    }
                }
                return found;
            }
        };

        /**
         * S2990 `rogue-blade-flurry`: a Camel without armor ahead of him, a second with its own armor to his side,
         * Blade Flurry on. The copies (22482) after each of: a white swing of each hand, Sinister Strike, Eviscerate
         * with 5 points, Killing Spree's assault (57841, which triggers 57842), a dodged Sinister Strike, a cast of
         * Instant Poison's hit (8680), and Rupture with a tick of it. `amount` is the first copy against the main
         * swing's damage times what the second Camel's armor leaves, within 2.
         */
        class RogueBladeFlurry : public BladeFlurryScenario
        {
        public:
            RogueBladeFlurry() : BladeFlurryScenario("rogue-blade-flurry", 2990, "rogueBladeFlurry") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kStrike, kEviscerate, kRupture }; }

            std::vector<Step> Steps() const override { return { Wait(1500), WaitRead(kTickEveryMs, kTickReadMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(181, {
// 13741: 49 fields, fnv c1240e95
{ 13741, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 1000 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 8 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 14 }, { "eff1.EffectSpellClassMask.Flags", 8 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 13877: 26 fields, fnv c857b018
{ 13877, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 110 }, { "eff0.EffectBasePoints", -30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 22482: 26 fields, fnv 74e2d012
{ 22482, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1752: 72 fields, fnv b838c5ed
{ 1752, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 80 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 42 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1060907254 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 2098: 26 fields, fnv 5d7c86de
{ 2098, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 5 }, { "eff0.EffectPointsPerResource", 1084227584 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1943: 26 fields, fnv 512a350a
{ 1943, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.EffectPointsPerResource", 1073741824 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 57841: 49 fields, fnv 21f44a43
{ 57841, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 57842 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 57842: 26 fields, fnv 29a32518
{ 57842, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 8680: 26 fields, fnv 03a8504e
{ 8680, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 5 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || !p || !camel)
                {
                    return;
                }
                if (k == 0 && !atRead)
                {
                    Instants(st, *p, *camel);
                }
                else if (k == 1 && !atRead)
                {
                    ReadyAgain(*p, kRupture);
                    SetCombo(*p, *camel, 5);
                    ArmStrike(*p, Combat::ForcedOutcome::Hit);
                    m_from = LogSize();
                    Cast(*p, *camel, kRupture);
                }
                else if (k == 1)
                {
                    st.seen[k].reads["ticks"] = int64(TicksSince(m_rec, m_from, *p, kRupture).size());
                    st.seen[k].reads["tick"] = Copies(m_from);
                    m_rec.Note("Rupture ticks: " + std::to_string(Kept(st, 1, "ticks")));
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || m_refused || Kept(st, 1, "ticks") < 1)
                {
                    return "INVALID(a step did not run, a cast was refused, or Rupture did not tick)";
                }
                std::string value;
                for (char const* name : { "main", "off", "strike", "finisher", "spree", "dodged", "poison" })
                {
                    value += std::string(name) + "=" + std::to_string(Kept(st, 0, name)) + ",";
                }
                value += "tick=" + std::to_string(Kept(st, 1, "tick")) + ",amount=" + m_amount;
                bool const ok = value == "main=1,off=1,strike=1,finisher=1,spree=2,dodged=0,poison=0,tick=0,amount=ok";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "each white swing and melee ability that lands strikes a second enemy for its damage)";
            }

        private:
            static constexpr uint32 kTickEveryMs = 5000;
            static constexpr uint32 kTickReadMs = 4500;
            static constexpr size_t kSteps = 2;

            uint32 m_refused = 0;
            size_t m_from = 0;
            std::string m_amount = "none";

            /// An untriggered cast, a refusal counted; his attack stopped after it.
            void Cast(Player& p, Creature& camel, uint32 spell)
            {
                SpellCastResult const result = Strike(p, camel, spell);
                p.Combat().AttackStop();
                m_refused += result == SPELL_CAST_OK ? 0 : 1;
                m_rec.Note(U(spell) + " cast: " + RefusalName(int32(result)));
            }

            void Instants(St& st, Player& p, Creature& camel)
            {
                Creature* second = Beside(p);
                NoPoison(p);
                HoldWeaponDamage(p, BASE_ATTACK);
                HoldWeaponDamage(p, OFF_ATTACK);
                if (!second || !NoArmor(camel) || !Flurry(p))
                {
                    ++m_refused;
                    return;
                }
                size_t from = LogSize();
                int64 const swung = Hit(p, camel, BASE_ATTACK);
                st.seen[0].reads["main"] = Copies(from);
                Amount(p, *second, swung, DamagesSince(m_rec, from, p, kCopy));

                from = LogSize();
                Hit(p, camel, OFF_ATTACK);
                st.seen[0].reads["off"] = Copies(from);

                ReadyAgain(p, kStrike);
                ArmStrike(p, Combat::ForcedOutcome::Hit);
                from = LogSize();
                Cast(p, camel, kStrike);
                st.seen[0].reads["strike"] = Copies(from);

                ReadyAgain(p, kEviscerate);
                SetCombo(p, camel, 5);
                ArmStrike(p, Combat::ForcedOutcome::Hit);
                from = LogSize();
                Cast(p, camel, kEviscerate);
                st.seen[0].reads["finisher"] = Copies(from);

                // triggered by no aura, as Killing Spree's tick casts it
                ArmStrikes(p, Combat::ForcedOutcome::Hit, Combat::ForcedOutcome::Hit);
                from = LogSize();
                p.CastSpell(&camel, kSpreeAssault, true);
                p.Combat().AttackStop();
                st.seen[0].reads["spree"] = Copies(from);

                ReadyAgain(p, kStrike);
                ArmStrike(p, Combat::ForcedOutcome::Dodge);
                from = LogSize();
                Cast(p, camel, kStrike);
                st.seen[0].reads["dodged"] = Copies(from);

                DropForced();
                ArmPoison(p, Combat::ForcedOutcome::Hit);
                from = LogSize();
                p.CastSpell(&camel, kInstantHit, true);
                p.Combat().AttackStop();
                st.seen[0].reads["poison"] = Copies(from);
                m_refused += HitsSince(m_rec, from, kInstantHit) ? 0 : 1;
                m_rec.Note("Instant Poison lines: " + std::to_string(HitsSince(m_rec, from, kInstantHit)));
            }

            /// `amount`: the first copy of the main swing against `swung` times the share the second Camel's armor
            /// keeps.
            void Amount(Player& p, Creature& second, int64 swung, std::vector<int64> const& copies)
            {
                int64 const share = int64(p.Combat().CalcArmorReducedDamage(&second, 1000000));
                int64 const expected = swung * share / 1000000;
                m_rec.Note("main swing " + std::to_string(swung) + ", armor share " + std::to_string(share) +
                           ", copy " + (copies.empty() ? std::string("none") : std::to_string(copies.front())));
                if (!copies.empty())
                {
                    m_amount = std::llabs(copies.front() - expected) <= 2
                                   ? std::string("ok")
                                   : std::to_string(copies.front()) + "/" + std::to_string(expected);
                }
            }
        };

        /**
         * S2991 `rogue-blade-flurry-targets`: a Combat rogue with Blade Flurry on. (alone) one Camel, one swing:
         * copies. (held) a second Camel held by another rogue's Gouge (1776), four swings. (free) a third, free one,
         * four swings: copies on the third and on the held one. (off) Blade Flurry off, one swing. Then his energy
         * modifier (times 100) with Blade Flurry on, without and with Glyph of Blade Flurry (56818).
         */
        class RogueBladeFlurryTargets : public BladeFlurryScenario
        {
        public:
            RogueBladeFlurryTargets()
                : BladeFlurryScenario("rogue-blade-flurry-targets", 2991, "rogueBladeFlurryTargets") {}

        protected:
            std::vector<Step> Steps() const override { return std::vector<Step>(kSteps, Wait(1500)); }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(181, {
// 13741: 49 fields, fnv c1240e95
{ 13741, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 1000 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 8 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 14 }, { "eff1.EffectSpellClassMask.Flags", 8 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 13877: 26 fields, fnv c857b018
{ 13877, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 110 }, { "eff0.EffectBasePoints", -30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 22482: 26 fields, fnv 74e2d012
{ 22482, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1776: 72 fields, fnv 08798496
{ 1776, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 80 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 12 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMechanic", 14 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 56818: 26 fields, fnv f379b929
{ 56818, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.EffectSpellClassMask.Flags", 8796093022208 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || !p || !camel)
                {
                    return;
                }
                if (k == 0)
                {
                    if (!atRead)
                    {
                        Picks(st, *p, *camel);
                    }
                    return;
                }
                if (!atRead)
                {
                    if (k == 2)
                    {
                        p->CastSpell(p, kGlyph, true);
                        m_missing += p->Auras().HasAura(kGlyph) ? 0 : 1;
                    }
                    m_missing += Flurry(*p) ? 0 : 1;
                    return;
                }
                st.seen[k].reads["field"] = EnergyField(*p);
                p->Auras().RemoveAurasDueToSpell(kBladeFlurry);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || m_missing)
                {
                    return "INVALID(a step did not run, or an aura or a Camel was not there)";
                }
                std::string const value =
                    "alone=" + std::to_string(Kept(st, 0, "alone")) + ",held=" + std::to_string(Kept(st, 0, "held")) +
                    ",free=" + Slashed({ Kept(st, 0, "third"), Kept(st, 0, "second") }) +
                    ",off=" + std::to_string(Kept(st, 0, "off")) +
                    ",energy=" + Slashed({ Kept(st, 1, "field"), Kept(st, 2, "field") });
                bool const ok = value == "alone=0,held=0,free=4/0,off=0,energy=-50/100";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "the second strike takes one other enemy that no control which damage breaks holds)";
            }

        private:
            static constexpr uint32 kSwings = 4;
            static constexpr size_t kSteps = 3;

            uint32 m_missing = 0;

            void Picks(St& st, Player& p, Creature& camel)
            {
                NoPoison(p);
                HoldWeaponDamage(p, BASE_ATTACK);
                if (!NoArmor(camel) || !Flurry(p))
                {
                    ++m_missing;
                    return;
                }
                size_t from = LogSize();
                Hit(p, camel, BASE_ATTACK);
                st.seen[0].reads["alone"] = Copies(from);

                Player* friendly = FriendCaster(CLASS_ROGUE);
                // a yard and a half before the friend, within his reach, and facing him: Gouge asks for both
                Creature* held = friendly ? Another(friendly->Where().X() + 1.5f * std::cos(friendly->Where().Facing()),
                                                    friendly->Where().Y() - 1.0f,
                                                    friendly->Where().Facing() + 3.14159265f) : NULL;
                if (!held)
                {
                    ++m_missing;
                    return;
                }
                ArmStrike(*friendly, Combat::ForcedOutcome::Hit);
                friendly->CastSpell(held, kGouge, true);
                friendly->Combat().AttackStop();
                DropForced();
                m_missing += held->Auras().HasAura(kGouge) ? 0 : 1;

                from = LogSize();
                for (uint32 n = 0; n < kSwings; ++n)
                {
                    Hit(p, camel, BASE_ATTACK);
                }
                st.seen[0].reads["held"] = Copies(from);

                Creature* loose = Beside(p);
                if (!loose)
                {
                    ++m_missing;
                    return;
                }
                from = LogSize();
                for (uint32 n = 0; n < kSwings; ++n)
                {
                    Hit(p, camel, BASE_ATTACK);
                }
                st.seen[0].reads["third"] = CopiesOn(from, *loose);
                st.seen[0].reads["second"] = CopiesOn(from, *held);
                m_missing += held->Auras().HasAura(kGouge) ? 0 : 1;

                p.Auras().RemoveAurasDueToSpell(kBladeFlurry);
                from = LogSize();
                Hit(p, camel, BASE_ATTACK);
                st.seen[0].reads["off"] = Copies(from);
                GroupBreak(p);
            }
        };
    }

    void RegisterRogueBladeFlurryScenarios(Runner& r)
    {
        r.Register(new RogueBladeFlurry());
        r.Register(new RogueBladeFlurryTargets());
    }
}
