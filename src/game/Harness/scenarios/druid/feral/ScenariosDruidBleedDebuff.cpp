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
#include "data/dbc/DBCStores.h"

#include <string>
#include <vector>

/**
 * @file ScenariosDruidBleedDebuff.cpp
 * @brief One debuff on a target that raises the bleed damage it takes (2471).
 */

namespace Harness
{
    namespace
    {
        /**
         * S2471 `druid-one-bleed-debuff`: a level 85 druid in Cat Form and a second druid who stands for the other
         * casters. In turn: his Mangle (Cat, 33876); the other's Trauma (46857, 30 percent); his Mangle again; the
         * other's Gore (35290, 30 percent); the other's Trauma of the first rank (46856, 15 percent) as Blood Frenzy
         * rank 1 (29836) triggers it; the other's full Trauma as rank 2 (29859) triggers it. After each the percent of
         * bleed damage the Camel takes, as the product of its auras 255 of the bleed mechanic. The other's auras are
         * put on as holders, the two Traumas of Blood Frenzy with the talent as their trigger: its class masks match
         * Gore's, read without the family.
         *
         * OK at `130/130/130/130/130/130`: one of them stands, and the weaker Trauma is not put on. BUG
         * `130/169/169/219/194/219`.
         */
        class DruidOneBleedDebuff : public DruidProofScenario
        {
        public:
            DruidOneBleedDebuff() : DruidProofScenario("druid-one-bleed-debuff", 2471, "druidOneBleedDebuff") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(1500) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 768: 72 fields, fnv 1e7e342b
{ 768, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 23 }, { "eff2.EffectAuraPeriod", 5000 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 3025: 26 fields, fnv 1b2f1172
{ 3025, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 33876: 72 fields, fnv 1ec77a41
{ 33876, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBasePoints", 99 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 255 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 15 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 285 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1080633065 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 46857: 26 fields, fnv 356a9ab8
{ 46857, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 255 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 15 }, { "eff0.EffectSpellClassMask.Flags", 34359746576 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 46856: 26 fields, fnv 02167225
{ 46856, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 255 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 15 }, { "eff0.EffectSpellClassMask.Flags", 34359746576 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 35290: 26 fields, fnv ab5c850f
{ 35290, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 255 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 15 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 29836: 72 fields, fnv b6973a96
{ 29836, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 109 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 68719476768 }, { "eff0.EffectTriggerSpell", 30069 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 109 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 1152921573326323744 }, { "eff1.EffectTriggerSpell", 46856 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 42 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 92576 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 29859: 72 fields, fnv be0efbdb
{ 29859, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 109 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 1152921573326323744 }, { "eff0.EffectTriggerSpell", 30070 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 109 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 68719476768 }, { "eff1.EffectTriggerSpell", 46857 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 42 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 92576 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 30069: 26 fields, fnv 71e8e8ec
{ 30069, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 30070: 26 fields, fnv 0e05014a
{ 30070, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 92576: 26 fields, fnv f86369fd
{ 92576, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 200 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void AfterStage(Player& p) override
            {
                StagedDruidScenario::AfterStage(p);
                m_cat = EnterForm(p, kCat);
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k != 0 || !Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                camel->SetMaxHealth(kCamelHealth);
                camel->SetHealth(kCamelHealth);
                Player* mate = FriendCaster(CLASS_DRUID);
                if (!mate)
                {
                    return;
                }
                m_landed = Mangle(*p, *camel);
                m_percents.push_back(Bleeds(*camel));
                PutAura(camel, kTrauma, mate);
                m_percents.push_back(Bleeds(*camel));
                m_landed = Mangle(*p, *camel) && m_landed;
                m_percents.push_back(Bleeds(*camel));
                PutAura(camel, kGore, mate);
                m_percents.push_back(Bleeds(*camel));
                PutTriggered(*camel, kWeakTrauma, *mate, kBloodFrenzyFirst);
                m_percents.push_back(Bleeds(*camel));
                PutTriggered(*camel, kTrauma, *mate, kBloodFrenzy);
                m_percents.push_back(Bleeds(*camel));
                GroupBreak(*p);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1) || m_percents.size() != 6)
                {
                    return "BUG(the step did not run, or the second druid did not hold)";
                }
                if (!m_cat || !m_landed)
                {
                    return "INVALID(Cat Form or a Mangle did not hold)";
                }
                std::string const value = Slashed(m_percents);
                bool const ok = value == "130/130/130/130/130/130";
                return value + (ok ? "(OK: " : "(BUG: ") + "one bleed debuff stands on a target, the strongest)";
            }

        private:
            static constexpr uint32 kMangle = 33876;
            static constexpr uint32 kTrauma = 46857;
            static constexpr uint32 kWeakTrauma = 46856;
            static constexpr uint32 kGore = 35290;
            static constexpr uint32 kBloodFrenzyFirst = 29836;  ///< the warrior's talent, rank 1: triggers 46856
            static constexpr uint32 kBloodFrenzy = 29859;       ///< rank 2: triggers 46857
            static constexpr uint32 kCamelHealth = 50000000;

            /// His Mangle at the Camel, a plain hit armed; true when the Camel then holds it.
            static bool Mangle(Player& p, Creature& camel)
            {
                ReadyCast(p, kMangle);
                p.SetInFront(&camel);
                ArmStrike(p, Combat::ForcedOutcome::Hit);
                p.CastSpell(&camel, kMangle, false);
                DropForced();
                p.Combat().AttackStop();
                return camel.Auras().GetSpellAuraHolder(kMangle, p.GetObjectGuid()) != NULL;
            }

            /// The one aura of `spell` (its effect 0) put on the Camel by `caster` as a proc of `talent` puts it: the
            /// holder keeps the talent as its trigger.
            static void PutTriggered(Creature& camel, uint32 spell, Unit& caster, uint32 talent)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                SpellEntry const* trigger = sSpellStore.LookupEntry(talent);
                if (!info || !trigger)
                {
                    return;
                }
                SpellAuraHolder* holder = CreateSpellAuraHolder(info, &camel, &caster, NULL, trigger);
                holder->AddAura(CreateAura(info, EFFECT_INDEX_0, NULL, holder, &camel, &caster), EFFECT_INDEX_0);
                if (camel.Auras().AddSpellAuraHolder(holder))
                {
                    holder->SetState(SPELLAURAHOLDER_STATE_READY);
                }
            }

            /// The bleed damage the Camel takes, in percent of what it takes with no such aura.
            static int64 Bleeds(Creature const& camel)
            {
                float const product = camel.Auras().GetTotalAuraMultiplierByMiscValueForMask(
                    SPELL_AURA_MOD_MECHANIC_DAMAGE_TAKEN_PERCENT, 1u << (MECHANIC_BLEED - 1));
                // cut to a whole percent, the float's own error added back first
                return int64(product * 100.0f + 0.01f);
            }

            std::vector<int64> m_percents;
            bool m_cat = false;
            bool m_landed = false;
        };
    }

    void RegisterDruidBleedDebuffScenarios(Runner& r)
    {
        r.Register(new DruidOneBleedDebuff());
    }
}
