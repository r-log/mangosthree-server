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

#include "Harness/scenarios/hunter/HunterScenarioHelpers.h"
#include "entities/creature/Pet.h"

#include <string>
#include <vector>

/**
 * @file ScenariosHunterSnakeTrap.cpp
 * @brief What Snake Trap's snakes hold and do, and the Glyph of Snake Trap (3052).
 */

namespace Harness
{
    namespace
    {
        /**
         * S3052 `hunter-snake-trap-snakes`: a level 85 orc hunter casts the summon of Snake Trap (57879) and attacks
         * the Camel. The held passives (34657, 61017, 89446) of one Viper and one Venomous Snake, what an area spell of
         * 1000 (Arcane Explosion 1449) does to the Viper. One Venomous Snake's next eight poison checks are forced
         * to cast: whether a poison of 25809 or 25810 (not the passive's 34655) is on the Camel 6 s later, how many of
         * them it cast. Then the snakes are ended, the Glyph of Snake Trap (56849) put on him and the trap's
         * snakes summoned again.
         *
         * `passives=<viper>/<venomous>,area=<damage>,poisoned=<yes|no>,casts=<count>,glyphed=<damage>`. BUG on master
         * `passives=0/0,area=1000,poisoned=no,casts=0,glyphed=1000`; OK
         * `passives=3/3,area=1000,poisoned=yes,casts=<1 or more>,glyphed=100`.
         */
        class HunterSnakeTrapSnakes : public HunterProofScenario
        {
        public:
            HunterSnakeTrapSnakes()
                : HunterProofScenario("hunter-snake-trap-snakes", 3052, "hunterSnakeTrapSnakes") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kActMs), Wait(kActMs), WaitRead(kPoisonMs, kPoisonMs - 500), Wait(kActMs),
                         Wait(kActMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return HunterPrints({
// 57879: 49 fields, fnv 1aba4bfe
{ 57879, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 19921 }, { "eff0.EffectMiscValue_1", 2301 }, { "eff0.EffectRadiusIndex_0", 8 }, { "eff0.ImplicitTarget_0", 32 }, { "eff1.present", 1 }, { "eff1.Effect", 28 }, { "eff1.EffectBasePoints", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 19833 }, { "eff1.EffectMiscValue_1", 2301 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 34657: 26 fields, fnv cd0edac7
{ 34657, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 34655 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 34655: 49 fields, fnv 32d98a7d
{ 34655, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 3 }, { "eff1.EffectAuraPeriod", 2000 }, { "eff1.EffectBasePoints", 15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 25809: 26 fields, fnv 921fc7c0
{ 25809, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 25810: 26 fields, fnv 0299830b
{ 25810, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 216 }, { "eff0.EffectBasePoints", -30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 61017: 72 fields, fnv 1f7e5d18
{ 61017, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 240 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 89446: 72 fields, fnv 6cbf1986
{ 89446, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 290 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 193 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 123 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 126 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 65220: 26 fields, fnv c98cbb9b
{ 65220, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 310 }, { "eff0.EffectBasePoints", -90 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 56849: 26 fields, fnv f805bf54
{ 56849, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 90 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectSpellClassMask.Flags", 35184372088832 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (k == 2 && atRead)
                {
                    bool const poisoned = camel->Auras().HasAura(kCrippling) || camel->Auras().HasAura(kMindNumbing);
                    m_poisoned = poisoned ? "yes" : "no";
                    if (Pet* venomous = p->FindGuardianWithEntry(kVenomous))
                    {
                        size_t const from = size_t(Kept(st, 1, "from"));
                        m_casts = CastsSince(m_rec, from, *venomous, kCrippling) +
                                  CastsSince(m_rec, from, *venomous, kMindNumbing);
                    }
                    m_rec.Note("poisons cast by the Venomous Snake: " + std::to_string(m_casts));
                    DropForcedProcs();
                }
                if (atRead)
                {
                    return;
                }
                if (k == 0)
                {
                    camel->SetMaxHealth(kCamelHealth);
                    camel->SetHealth(kCamelHealth);
                    p->CastSpell(p, kTrapSummon, true);
                }
                else if (k == 1)
                {
                    Pet* viper = p->FindGuardianWithEntry(kViper);
                    Pet* venomous = p->FindGuardianWithEntry(kVenomous);
                    if (viper && venomous)
                    {
                        m_passives = std::to_string(Passives(*viper)) + "/" + std::to_string(Passives(*venomous));
                        m_area = Area(*camel, *viper);
                        st.seen[k].reads["from"] = int64(m_rec.Packets().size());
                        for (uint32 check = 0; check < kForcedChecks; ++check)
                        {
                            ForceProc(*venomous, kCrippling, true);
                        }
                    }
                    HoldInCombat(*p, *camel);
                    p->Combat().Attack(camel, false);
                }
                else if (k == 3)
                {
                    p->Combat().AttackStop();
                    EndSnakes(*p);
                    camel->Auras().RemoveAllAuras();
                    p->CastSpell(p, kGlyph, true);
                    p->CastSpell(p, kTrapSummon, true);
                }
                else if (k == 4)
                {
                    if (Pet* viper = p->FindGuardianWithEntry(kViper))
                    {
                        m_glyphed = Area(*camel, *viper);
                    }
                    EndSnakes(*p);
                    p->Auras().RemoveAurasDueToSpell(kGlyph);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                std::string const value = "passives=" + m_passives + ",area=" + std::to_string(m_area) +
                                          ",poisoned=" + m_poisoned + ",casts=" + std::to_string(m_casts) +
                                          ",glyphed=" + std::to_string(m_glyphed);
                if (st.steps.size() != kSteps || m_area < 0 || m_glyphed < 0)
                {
                    return value + "(BUG: the snakes were not summoned and read)";
                }
                bool const ok = m_passives == "3/3" && m_area == 1000 && m_poisoned == "yes" && m_casts > 0 &&
                                m_glyphed == 100;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "the snakes hold their passives, the Venomous Snake poisons, the glyph guards them)";
            }

        private:
            static constexpr uint32 kSteps = 5;
            static constexpr uint32 kActMs = 1500;
            static constexpr uint32 kPoisonMs = 7000;
            static constexpr uint32 kCamelHealth = 10000000;
            static constexpr uint32 kTrapSummon = 57879;
            static constexpr uint32 kViper = 19921;
            static constexpr uint32 kVenomous = 19833;
            static constexpr uint32 kGlyph = 56849;
            static constexpr uint32 kCrippling = 25809;
            static constexpr uint32 kMindNumbing = 25810;
            static constexpr uint32 kArcaneExplosion = 1449;
            static constexpr uint32 kForcedChecks = 8;

            static uint32 Passives(Pet const& snake)
            {
                uint32 held = 0;
                for (uint32 spell : { 34657u, 61017u, 89446u })
                {
                    held += snake.Auras().GetSpellAuraHolder(spell) ? 1u : 0u;
                }
                return held;
            }

            /// What an area spell of 1000 from the Camel leaves of itself at `snake`; -1 without the spell.
            static int32 Area(Creature& camel, Pet& snake)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(kArcaneExplosion);
                return info ? int32(snake.Combat().SpellDamageBonusTaken(&camel, info, 1000, SPELL_DIRECT_DAMAGE)) : -1;
            }

            static void EndSnakes(Player& p)
            {
                for (uint32 entry : { kViper, kVenomous })
                {
                    while (Pet* snake = p.FindGuardianWithEntry(entry))
                    {
                        snake->Unsummon(PET_SAVE_AS_DELETED, &p);
                    }
                }
            }

            std::string m_passives = "none";
            std::string m_poisoned = "no";
            uint32 m_casts = 0;
            int32 m_area = -1;
            int32 m_glyphed = -1;
        };
    }

    void RegisterHunterSnakeTrapScenarios(Runner& r)
    {
        r.Register(new HunterSnakeTrapSnakes());
    }
}
