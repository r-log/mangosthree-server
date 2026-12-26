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

#include "Harness/scenarios/druid/DruidScenarioHelpers.h"

#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosDruidPrimalMadness.cpp
 * @brief Primal Madness: the energy Tiger's Fury and Berserk lend a cat (2482), and the rage Berserk gives a bear
 * (2483).
 */

namespace Harness
{
    namespace
    {
        /**
         * What both scenarios share: a level 85 night elf druid with Primal Madness rank 2 (80317) in the Feral tree,
         * who casts Tiger's Fury, Berserk and Barkskin as his own, their cooldowns cleared first. Every act is one
         * step, so that no regeneration runs between a set and its read.
         */
        class DruidMadnessScenario : public DruidProofScenario
        {
        public:
            DruidMadnessScenario(char const* name, int order, char const* ownCategory)
                : DruidProofScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kMadness = 80317;
            static constexpr uint32 kTigersFury = 5217;
            static constexpr uint32 kBerserk = 50334;
            static constexpr uint32 kBarkskin = 22812;
            static constexpr uint32 kActMs = 1500;
            static constexpr size_t kSteps = 1;

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kFeral, { kMadness });
            }

            std::vector<uint32> KitSpells() const override { return { kTigersFury, kBarkskin }; }

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            /// The talent's two ranks, the energy buffs, the rage spell, the three cooldowns with what they trigger
            /// (Barkskin's 50411), the bear's Berserk (58923), the two forms with their passives and the tree's
            /// Vengeance (84840).
            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 80316: 49 fields, fnv b8ddbaa8
{ 80316, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 231 }, { "eff0.EffectBasePoints", 60 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.EffectTriggerSpell", 17080 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 60 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 12 }, { "eff1.EffectSpellClassMask.Flags", 524288 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 80317: 49 fields, fnv 42cb23f2
{ 80317, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 231 }, { "eff0.EffectBasePoints", 120 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.EffectTriggerSpell", 17080 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 120 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 12 }, { "eff1.EffectSpellClassMask.Flags", 524288 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 80879: 26 fields, fnv 7710b8d3
{ 80879, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 35 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 80886: 26 fields, fnv 568dc1a0
{ 80886, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 35 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 17080: 26 fields, fnv 379f5399
{ 17080, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5217: 26 fields, fnv 14a3c88a
{ 5217, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 50334: 49 fields, fnv 1b1c19f1
{ 50334, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 3458769461631488000 }, { "eff0.EffectSpellClassMask.Flags2", 277087264 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", -100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 11 }, { "eff1.EffectSpellClassMask.Flags", 274877906944 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 58923: 26 fields, fnv 4dfffbab
{ 58923, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 17 }, { "eff0.EffectSpellClassMask.Flags", 274877906944 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 22812: 72 fields, fnv 21b270e9
{ 22812, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 149 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectMiscValue_1", 15 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 87 }, { "eff1.EffectBasePoints", -20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 42 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags", 16777829 }, { "eff2.EffectTriggerSpell", 50411 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 50411: 26 fields, fnv 921fc7c0
{ 50411, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 768: 72 fields, fnv 1e7e342b
{ 768, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 23 }, { "eff2.EffectAuraPeriod", 5000 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 3025: 26 fields, fnv 1b2f1172
{ 3025, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5487: 72 fields, fnv 0ad8ba6e
{ 5487, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 142 }, { "eff2.EffectBasePoints", 120 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 1 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 1178: 26 fields, fnv 708e0e18
{ 1178, { { "eff0.present", 0 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 137 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 2 }, { "eff1.EffectMiscValue_1", 4 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 21178: 49 fields, fnv 6307d4e3
{ 21178, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 10 }, { "eff0.EffectBasePoints", 400 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 49 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 84840: 26 fields, fnv 2a1aaa36
{ 84840, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 17184063488 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            /// `spell` cast on himself with its cooldowns cleared; `staged` falls when he does not hold it afterwards.
            static void Cast(Player& p, uint32 spell, bool& staged)
            {
                ReadyAgain(p, spell);
                p.CastSpell(&p, spell, false);
                staged = p.Auras().HasAura(spell) && staged;
            }

            /// `spell` taken off him.
            static void End(Player& p, uint32 spell)
            {
                p.Auras().RemoveAurasDueToSpell(spell);
            }

            std::string Verdict(St const& st, char const* expected, char const* rule) const
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || !m_staged)
                {
                    return "INVALID(the step did not run, he lacks Primal Madness, or a form or a cast was refused)";
                }
                return m_value + (m_value == expected ? "(OK: " : "(BUG: ") + rule + ")";
            }

            std::string m_value;
            bool m_staged = false;
        };

        /**
         * S2482 `druid-primal-madness`: in Cat Form, one step. He casts Tiger's Fury with 50 energy; it ends; he casts
         * it again with Berserk and it ends first; Berserk ends with 10 energy left; he casts Berserk, leaves Cat Form
         * and enters it again; he casts it once more, leaves Cat Form, it ends there, and he enters it again. Then
         * twice he casts Tiger's Fury and cancels the energy buff (80886): with 10 energy, and with his energy full.
         *
         * `fury=<maximum>/<energy>,ended=<maximum>/<energy>,one=<maximum>,low=<maximum>/<energy>,shifted=<maximum>,
         * caster=<maximum>,cancelled=<maximum>/<energy>,full=<maximum>/<energy>`. OK at
         * `fury=120/70,ended=100/50,one=120,low=100/0,shifted=120,caster=100,cancelled=100/0,full=100/100`: 20 more
         * energy while either stands, taken back with what it gave, never below none and never twice. BUG on a tree
         * with no buff: `fury=100/50,ended=100/50,one=100,low=100/10,shifted=100,caster=100,cancelled=100/10,
         * full=100/100`.
         */
        class DruidPrimalMadness : public DruidMadnessScenario
        {
        public:
            DruidPrimalMadness() : DruidMadnessScenario("druid-primal-madness", 2482, "druidPrimalMadness") {}

        protected:
            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p)
                {
                    return;
                }
                bool staged = p->Auras().HasAura(kMadness) && EnterForm(*p, kCat);
                p->setRegenTimer(REGEN_TIME_FULL);
                staged = SetEnergy(*p, 50) == 50 && staged;
                Cast(*p, kTigersFury, staged);
                std::string value = "fury=" + Pool(*p);
                End(*p, kTigersFury);
                value += ",ended=" + Pool(*p);

                Cast(*p, kTigersFury, staged);
                Cast(*p, kBerserk, staged);
                End(*p, kTigersFury);
                value += ",one=" + Maximum(*p);

                staged = SetEnergy(*p, 10) == 10 && staged;
                End(*p, kBerserk);
                value += ",low=" + Pool(*p);

                Cast(*p, kBerserk, staged);
                staged = EnterForm(*p, 0) && SwapForm(*p, kCat) && staged;
                value += ",shifted=" + Maximum(*p);
                End(*p, kBerserk);

                Cast(*p, kBerserk, staged);
                staged = EnterForm(*p, 0) && p->Auras().HasAura(kBerserk) && staged;
                End(*p, kBerserk);
                staged = SwapForm(*p, kCat) && staged;
                value += ",caster=" + Maximum(*p);

                Cast(*p, kTigersFury, staged);
                staged = SetEnergy(*p, 10) == 10 && staged;
                value += ",cancelled=" + CancelBuff(*p, staged);
                End(*p, kTigersFury);

                Cast(*p, kTigersFury, staged);
                SetEnergy(*p, p->GetMaxPower(POWER_ENERGY));
                m_value = value + ",full=" + CancelBuff(*p, staged);
                m_staged = staged;
                m_rec.Note(m_value);
            }

            std::string Own(St const& st) const override
            {
                return Verdict(st,
                               "fury=120/70,ended=100/50,one=120,low=100/0,shifted=120,caster=100,cancelled=100/0,"
                               "full=100/100",
                               "20 more energy while Tiger's Fury or Berserk stands, taken back at the last one's end");
            }

        private:
            static constexpr uint32 kBuff = 80886;

            /// The energy buff cancelled as the client does, then his pool; `staged` falls when he still holds it.
            static std::string CancelBuff(Player& p, bool& staged)
            {
                p.Auras().RemoveAurasDueToSpellByCancel(kBuff);
                staged = !p.Auras().HasAura(kBuff) && staged;
                return Pool(p);
            }

            static std::string Maximum(Player& p) { return std::to_string(p.GetMaxPower(POWER_ENERGY)); }

            static std::string Pool(Player& p) { return Maximum(p) + "/" + std::to_string(p.GetPower(POWER_ENERGY)); }
        };

        /**
         * S2483 `druid-primal-madness-bear`: one step. In Bear Form with no rage he casts Berserk, then with no rage
         * again Barkskin; in Cat Form with no rage, Berserk; in caster form with no rage, Healing Touch on himself.
         *
         * `berserk=<tenths>,barkskin=<tenths>,cat=<tenths>,heal=<tenths>`: the rage each cast gave, in tenths. OK at
         * `berserk=120,barkskin=0,cat=0,heal=0`: Berserk in Bear Form alone gives 12 rage. BUG on a tree where a
         * direct heal gives it and Berserk does not: `berserk=0,barkskin=0,cat=0,heal=120`.
         */
        class DruidPrimalMadnessBear : public DruidMadnessScenario
        {
        public:
            DruidPrimalMadnessBear()
                : DruidMadnessScenario("druid-primal-madness-bear", 2483, "druidPrimalMadnessBear") {}

        protected:
            bool Heals() const override { return true; }            // Healing Touch

            std::vector<uint32> KitSpells() const override { return { kTigersFury, kBarkskin, kHealingTouch }; }

            /// The shared prints and Healing Touch (5185).
            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = DruidMadnessScenario::Prints();
                prints.push_back(
// 5185: 26 fields, fnv 75b6df2a
{ 5185, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 36 }, { "eff0.EffectBonusCoefficient", 1062098436 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 15 }, { "eff0.EffectRealPointsPerLevel", 1061997773 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } });
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p)
                {
                    return;
                }
                bool staged = p->Auras().HasAura(kMadness) && EnterForm(*p, kBear);
                std::string value = "berserk=" + RageFrom(*p, kBerserk, staged);
                End(*p, kBerserk);
                value += ",barkskin=" + RageFrom(*p, kBarkskin, staged);
                End(*p, kBarkskin);
                staged = EnterForm(*p, kCat) && staged;
                value += ",cat=" + RageFrom(*p, kBerserk, staged);
                End(*p, kBerserk);

                staged = EnterForm(*p, 0) && SetRage(*p, 0) == 0 && staged;
                ReadyAgain(*p, kHealingTouch);
                size_t const from = m_rec.Packets().size();
                p->CastSpell(p, kHealingTouch, true);
                staged = HealsSince(m_rec, from, *p, kHealingTouch).size() == 1 && staged;
                m_value = value + ",heal=" + std::to_string(p->GetPower(POWER_RAGE));
                m_staged = staged;
                m_rec.Note(m_value);
            }

            std::string Own(St const& st) const override
            {
                return Verdict(st, "berserk=120,barkskin=0,cat=0,heal=0", "Berserk in Bear Form alone gives 12 rage");
            }

        private:
            static constexpr uint32 kHealingTouch = 5185;

            /// The rage, in tenths, that a cast of `spell` from none gives him.
            static std::string RageFrom(Player& p, uint32 spell, bool& staged)
            {
                staged = SetRage(p, 0) == 0 && staged;
                Cast(p, spell, staged);
                return std::to_string(p.GetPower(POWER_RAGE));
            }
        };
    }

    void RegisterDruidPrimalMadnessScenarios(Runner& r)
    {
        r.Register(new DruidPrimalMadness());
        r.Register(new DruidPrimalMadnessBear());
    }
}
