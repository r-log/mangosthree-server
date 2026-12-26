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

#include "data/dbc/DBCStores.h"
#include "entities/unit/UnitCombat.h"

#include <string>
#include <vector>

/**
 * @file ScenariosDeathKnightMagicDebuffs.cpp
 * @brief The scenario of the debuffs that raise magic damage taken by 8% (2337).
 */

namespace Harness
{
    namespace
    {
        /**
         * S2337 `deathknight-magic-debuffs`: no strike. The engine's two entry points of the target's side are asked
         * for 10000 points at the Camel, SpellDamageBonusTaken with Icy Touch and MeleeDamageBonusTaken with Hand of
         * Light (melee class, Holy), with Curse of the Elements on it; then Master Poisoner added; then Earth and Moon;
         * then Ebon Plague alone; then Ebon Plague and the curse. A friend casts the first three, the knight his own
         * Ebon Plague, all triggered; every debuff is taken off before Ebon Plague. The highest 8% counts.
         *
         * OK at `spell=10800/10800/10800/10800/10800,melee=10800/10800/10800/10800/10800`.
         */
        class DeathKnightMagicDebuffs : public DeathKnightProofScenario
        {
        public:
            DeathKnightMagicDebuffs()
                : DeathKnightProofScenario("deathknight-magic-debuffs", 2337, "deathknightMagicDebuffs") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 1490: 72 fields, fnv 4bc3085d
{ 1490, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 22 }, { "eff0.EffectBasePoints", -45 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 87 }, { "eff1.EffectBasePoints", 8 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 226 }, { "eff2.EffectAuraPeriod", 2000 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 93068: 26 fields, fnv de363160
{ 93068, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.EffectSpellClassMask.Flags", 2251799813685248 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 60433: 26 fields, fnv e613ddc8
{ 60433, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 65142: 49 fields, fnv f1ec3a27
{ 65142, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 271 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 22 }, { "eff0.EffectSpellClassMask.Flags2", 2 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectBasePoints", 8 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 40515 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 40515: not in Spell.dbc
{ 40515, { { "absent", 1 } } },
// 45477: 49 fields, fnv 9456ea33
{ 45477, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 126 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 11 }, { "eff0.EffectSpellClassMask.Flags", 14684919 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 12589815 }, { "eff1.EffectTriggerSpell", 55095 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 55095: 49 fields, fnv 2afaf84b
{ 55095, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1050924810 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 342 }, { "eff1.EffectBasePoints", -20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 8 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 96172: 26 fields, fnv 35fff313
{ 96172, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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
                Player* other = FriendCaster(CLASS_WARLOCK);
                if (!other)
                {
                    return;
                }
                m_held = true;

                Debuff(*other, *camel, kCurseOfTheElements);
                Ask(*p, *camel);
                Debuff(*other, *camel, kMasterPoisoner);
                Ask(*p, *camel);
                Debuff(*other, *camel, kEarthAndMoon);
                Ask(*p, *camel);
                for (uint32 debuff : { kCurseOfTheElements, kMasterPoisoner, kEarthAndMoon })
                {
                    camel->Auras().RemoveAurasDueToSpell(debuff);
                }
                m_put.clear();
                Debuff(*p, *camel, kEbonPlague);
                Ask(*p, *camel);
                Debuff(*other, *camel, kCurseOfTheElements);
                Ask(*p, *camel);

                camel->Auras().RemoveAurasDueToSpell(kCurseOfTheElements);
                camel->Auras().RemoveAurasDueToSpell(kEbonPlague);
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
                if (!m_held)
                {
                    return "INVALID(a debuff did not hold)";
                }
                std::string const value = "spell=" + Slashed(m_spell) + ",melee=" + Slashed(m_melee);
                std::vector<int64> const wanted(kReads, 10800);
                bool const ok = m_spell == wanted && m_melee == wanted;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "the debuffs that raise magic damage taken by 8% do not add up)";
            }

        private:
            static constexpr uint32 kCurseOfTheElements = 1490;
            static constexpr uint32 kMasterPoisoner = 93068;
            static constexpr uint32 kEarthAndMoon = 60433;
            static constexpr uint32 kEbonPlague = 65142;
            static constexpr uint32 kIcyTouch = 45477;
            static constexpr uint32 kHandOfLight = 96172;
            static constexpr uint32 kAsked = 10000;
            static constexpr uint32 kActMs = 1500;
            static constexpr size_t kSteps = 1;
            static constexpr size_t kReads = 5;

            /// `debuff` put on the Camel by a triggered cast that hits, and kept for Ask to look for.
            void Debuff(Player& caster, Creature& camel, uint32 debuff)
            {
                DropForced();
                Force(caster, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                caster.CastSpell(&camel, debuff, true);
                DropForced();
                m_put.push_back(debuff);
                m_rec.Note("debuff " + U(debuff) + (camel.Auras().HasAura(debuff) ? " held" : " not held"));
            }

            /// What the two entry points make of 10000 points from the knight as the Camel stands; m_held falls when a
            /// debuff put on it is not held.
            void Ask(Player& p, Creature& camel)
            {
                for (uint32 debuff : m_put)
                {
                    m_held = m_held && camel.Auras().HasAura(debuff);
                }
                SpellEntry const* icyTouch = sSpellStore.LookupEntry(kIcyTouch);
                SpellEntry const* handOfLight = sSpellStore.LookupEntry(kHandOfLight);
                if (!icyTouch || !handOfLight)
                {
                    m_held = false;
                    return;
                }
                m_spell.push_back(int64(camel.Combat().SpellDamageBonusTaken(&p, icyTouch, kAsked,
                                                                             SPELL_DIRECT_DAMAGE)));
                m_melee.push_back(int64(camel.Combat().MeleeDamageBonusTaken(&p, kAsked, BASE_ATTACK, handOfLight,
                                                                             SPELL_DIRECT_DAMAGE)));
            }

            std::vector<uint32> m_put;                  ///< the debuffs put on the Camel and not taken off
            std::vector<int64> m_spell;
            std::vector<int64> m_melee;
            bool m_held = false;
            bool m_done = false;
        };
    }

    void RegisterDeathKnightMagicDebuffsScenarios(Runner& r)
    {
        r.Register(new DeathKnightMagicDebuffs());
    }
}
