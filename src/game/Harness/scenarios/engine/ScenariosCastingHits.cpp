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

#include "Harness/StagedCasterScenario.h"
#include "Harness/scenarios/paladin/PaladinScenarioHelpers.h"
#include "Time/GameTime.h"
#include "entities/player/PlayerRegistry.h"
#include "entities/creature/Creature.h"
#include "entities/creature/Vehicle.h"
#include "entities/motion/MotionMaster.h"
#include "entities/player/Player.h"
#include "entities/unit/UnitAuras.h"
#include "data/dbc/DBCStores.h"
#include "spells/pipeline/Spell.h"
#include "spells/auras/SpellAuras.h"

#include <cmath>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosCastingHits.cpp
 * @brief Scenarios of how a cast lands: a reflected spell (3410) an interrupted recast of an area spell (3411) and a school lock
 * against a creature's direct cast (3412) a triggered channel's slot (3413)
 * a caller's own points on a scaled effect (3414)
 * a bolt whose target becomes immune while it flies (3415)
 * a bolt whose target is friendly again while it flies (3681)
 * diminishing returns of a stun a unit is made to cast on itself (3416)
 * and a passenger's cast while his vehicle drives (3417).
 */

namespace Harness
{
    namespace
    {
        /**
         * S3410 `engine-reflected-after-hit`: 1012's Frost mage (Piercing Chill 2) with a second Camel between him and
         * the first. Spell Reflection (23920) is put on the first Camel, then he casts a Frostbolt at it that must crit
         * and comes back to him. A reflected bolt has no after-hit, so Piercing Chill chills nothing.
         *
         * `reflected`: `missed=<whether the cast listed the Camel as missed>,chilled=<the Camels holding his 83154 at
         * the read>`. OK at `missed=1,chilled=none`. A server that runs the after-hit of the reflected bolt, whose
         * target is then the mage himself, chills the Camels around him (BUG).
         */
        class EngineReflectedAfterHit : public MageProcScenario
        {
        public:
            EngineReflectedAfterHit() : EngineReflectedAfterHit("engine-reflected-after-hit", 3410, "reflected") {}
            EngineReflectedAfterHit(char const* name, int order, char const* ownCategory)
                : MageProcScenario(name, order, ownCategory) {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return { { 11157, 2 }, { 11158, 1 }, { 11156, 1 }, { 9846, 2 }, { 9876, 2 }, { 9860, 1 }, { 9890, 2 } };
            }
            std::vector<uint32> Spells() const override { return { kFrostbolt }; }
            std::vector<std::pair<float, float> > ExtraTargets() const override { return { { -7.0f, 3.0f } }; }
            uint32 CasterAura() const override { return kPrecision; }
            bool TakesDamage() const override { return true; }

            std::vector<Step> Steps() const override { return { Wait(300), Cast(kFrostbolt, true), Wait(300) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return {
                // 116: 72 fields, fnv e7ba11a7
                { 116, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 17 }, { "eff1.EffectBonusCoefficient", 1064396915 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 3 }, { "eff1.EffectRealPointsPerLevel", 1056964608 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 118 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                // 83154: 49 fields, fnv 8662bd20
                { 83154, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.ImplicitTarget_0", 53 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 118 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.EffectRadiusIndex_1", 13 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.ImplicitTarget_1", 16 }, { "eff2.EffectIndex", 2 } } },
                // 83157: 26 fields, fnv 70304e41
                { 83157, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 15 }, { "eff0.EffectSpellClassMask.Flags", 4521191813546720 }, { "eff0.EffectSpellClassMask.Flags2", 96 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 23434: 26 fields, fnv 6bb46cc2
                { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 83074: 26 fields, fnv ab3597ca
                { 83074, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 44544 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 44544: 26 fields, fnv 65bc81c5
                { 44544, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 262 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.EffectSpellClassMask.Flags", 4503599627370496 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 44549: 26 fields, fnv 1f60c47d
                { 44549, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 23 }, { "eff0.EffectSpellClassMask.Flags", 2199023255616 }, { "eff0.EffectTriggerSpell", 57761 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 57761: 49 fields, fnv 704e7b99
                { 57761, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -1000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 17592186044417 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", -100000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 10 }, { "eff1.EffectSpellClassMask.Flags", 17592186044417 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 12487: 49 fields, fnv 1f5c0d29
                { 12487, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 112 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 988 }, { "eff0.EffectSpellClassMask.Flags", 128 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 5 }, { "eff1.EffectSpellClassMask.Flags", 131072 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 12953: 26 fields, fnv 5ddaf0d2
                { 12953, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 17592186175520 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 12982: 49 fields, fnv 78c33ea5
                { 12982, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 112 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 911 }, { "eff0.EffectSpellClassMask.Flags", 5506664021758583 }, { "eff0.EffectSpellClassMask.Flags2", 160 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 55094: 26 fields, fnv 74d9d345
                { 55094, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -20 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 70939974828608 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 76613: 49 fields, fnv a5f94991
                { 76613, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1075838976 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 911 }, { "eff0.EffectSpellClassMask.Flags", 4943714068337271 }, { "eff0.EffectSpellClassMask.Flags2", 32 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 250 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 79684: 26 fields, fnv 8068d7f8
                { 79684, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 79683 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 79683: 26 fields, fnv 0d0f7f9c
                { 79683, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 71761: 26 fields, fnv 6b2bec1a
                { 71761, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 71757 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 71757: 26 fields, fnv 73f2d232
                { 71757, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1468 }, { "eff0.EffectBonusCoefficient", 1073985094 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 273 }, { "eff0.EffectRealPointsPerLevel", 1110704128 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 13843: 49 fields, fnv c66a1548
                { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 23920: 26 fields, fnv 77d199e0
                { 23920, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectAura", 28 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* /*p*/, Creature* camel) override
            {
                if (k == 0 && !atRead && camel)
                {
                    PutReadyAura(camel, kSpellReflection, kReflectMs);
                }
                else if (k == kCastStep && atRead)
                {
                    std::string chilled;
                    for (uint32 i = 0; i < st.targets.size(); ++i)
                    {
                        Creature* unit = Get(st.targets[i]);
                        if (unit && unit->Auras().GetSpellAuraHolder(kChill, st.player))
                        {
                            chilled += (chilled.empty() ? "" : "+") + U(i + 1);
                        }
                    }
                    m_chilled = chilled.empty() ? std::string("none") : chilled;
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.seen.size() != 3 || m_chilled.empty())
                {
                    return "BUG(the steps did not run)";
                }
                Seen const& cast = st.seen[kCastStep];
                std::string const value = std::string("missed=") + (cast.missed ? "1" : "0") + ",chilled=" + m_chilled;
                bool const ok = cast.missed && m_chilled == "none";
                return value + (ok ? "(OK: " : "(BUG: ") + "a reflected Frostbolt has no after-hit)";
            }

        private:
            static constexpr uint32 kFrostbolt = 116;
            static constexpr uint32 kChill = 83154;
            static constexpr uint32 kPrecision = 13843;
            static constexpr uint32 kSpellReflection = 23920;
            static constexpr int32 kReflectMs = 30000;
            static constexpr uint32 kCastStep = 1;

            std::string m_chilled;
        };

        /**
         * S3411 `engine-interrupted-recast`: 3410's mage casts Flamestrike (2120) on a point twenty yards to his side,
         * triggered; three seconds later, with that area standing, he begins a Flamestrike of his own at the same point
         * and it is interrupted while it prepares.
         *
         * `area`: `before=<whether he holds the area before the recast>,after=<after the interrupt>`. OK at
         * `before=1,after=1`. A server whose interrupted cast removes the areas of its spell answers `after=0` (BUG).
         */
        class EngineInterruptedRecast : public EngineReflectedAfterHit
        {
        public:
            EngineInterruptedRecast() : EngineReflectedAfterHit("engine-interrupted-recast", 3411, "area") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(3000), Wait(300) }; }
            std::vector<uint32> Spells() const override { return { kFlamestrike }; }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = EngineReflectedAfterHit::Prints();
                // 2120: 49 fields, fnv 410d23b3
                prints.push_back({ 2120, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 51 }, { "eff0.EffectBonusCoefficient", 1041596678 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 17 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.EffectRealPointsPerLevel", 1058642330 }, { "eff0.ImplicitTarget_0", 16 }, { "eff1.present", 1 }, { "eff1.Effect", 27 }, { "eff1.EffectAura", 3 }, { "eff1.EffectAuraPeriod", 2000 }, { "eff1.EffectBasePoints", 12 }, { "eff1.EffectBonusCoefficient", 1031396131 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 14 }, { "eff1.EffectRadiusIndex_1", 14 }, { "eff1.ImplicitTarget_0", 28 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } });
                return prints;
            }

            void ReadOwn(St& /*st*/, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (atRead || !p)
                {
                    return;
                }
                float const x = p->Where().X();
                float const y = p->Where().Y() + 20.0f;
                float const z = p->Where().Z();
                if (k == 0)
                {
                    p->CastSpell(x, y, z, kFlamestrike, true);
                    return;
                }
                SpellEntry const* flamestrike = sSpellStore.LookupEntry(kFlamestrike);
                if (!flamestrike)
                {
                    return;
                }
                m_before = p->Casting().GetDynObject(kFlamestrike) != NULL;
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                SpellCastTargets targets;
                targets.setDestination(x, y, z);
                Spell* recast = new Spell(p, flamestrike, false);
                recast->SpellStart(&targets);
                m_preparing = p->Casting().GetCurrentSpell(CURRENT_GENERIC_SPELL) == recast;
                p->Casting().InterruptSpell(CURRENT_GENERIC_SPELL);
                m_after = p->Casting().GetDynObject(kFlamestrike) != NULL;
            }

            std::string Own(St const& st) const override
            {
                if (st.seen.size() != 2 || !m_preparing || !m_before)
                {
                    return "BUG(the area did not stand or the recast did not prepare)";
                }
                std::string const value = std::string("before=1,after=") + (m_after ? "1" : "0");
                return value + (m_after ? "(OK: " : "(BUG: ") + "an interrupted recast leaves the standing area)";
            }

        private:
            static constexpr uint32 kFlamestrike = 2120;

            bool m_before = false;
            bool m_preparing = false;
            bool m_after = false;
        };

        /**
         * S3412 `engine-creature-school-lock`: 3410's Camel casts Lizard Bolt (5401, nature) at the mage with the
         * direct CastSpell a script makes, is interrupted, then has its nature school locked and casts again.
         *
         * `lock`: `free=<whether the first cast began>,locked=<the second>`. OK at `free=1,locked=0`. A server that asks
         * the lock only of a creature's AI and its pet casts begins the second too (BUG).
         */
        class EngineCreatureSchoolLock : public EngineReflectedAfterHit
        {
        public:
            EngineCreatureSchoolLock() : EngineReflectedAfterHit("engine-creature-school-lock", 3412, "lock") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(300) }; }
            std::vector<uint32> Spells() const override { return std::vector<uint32>(); }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = EngineReflectedAfterHit::Prints();
                // 5401: 26 fields, fnv c00b735e
                prints.push_back({ 5401, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 7 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 5 }, { "eff0.EffectRealPointsPerLevel", 1068708659 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } });
                return prints;
            }

            void ReadOwn(St& /*st*/, uint32 /*k*/, bool atRead, Player* p, Creature* camel) override
            {
                if (atRead || !p || !camel)
                {
                    return;
                }
                m_free = Begins(*camel, *p);
                camel->ProhibitSpellSchool(SPELL_SCHOOL_MASK_NATURE, kLockMs);
                m_locked = Begins(*camel, *p);
            }

            std::string Own(St const& st) const override
            {
                if (st.seen.size() != 1 || m_free != 1)
                {
                    return "BUG(the Camel's cast did not begin unlocked)";
                }
                std::string const value = std::string("free=1,locked=") + (m_locked ? "1" : "0");
                return value + (m_locked == 0 ? "(OK: " : "(BUG: ") + "a locked school casts nothing)";
            }

        private:
            /// 1 when a direct cast of the bolt at `p` begins, which is then interrupted; 0 when it does not.
            static int32 Begins(Creature& camel, Player& p)
            {
                camel.CastSpell(&p, kLizardBolt, false);
                int32 const begun = camel.Casting().GetCurrentSpell(CURRENT_GENERIC_SPELL) ? 1 : 0;
                camel.Casting().InterruptSpell(CURRENT_GENERIC_SPELL);
                return begun;
            }

            static constexpr uint32 kLizardBolt = 5401;
            static constexpr uint32 kLockMs = 10000;

            int32 m_free = -1;
            int32 m_locked = -1;
        };

        /**
         * S3413 `engine-triggered-channel`: 3410's mage casts Ritual of Refreshment (43987) triggered, whose rank for
         * his level (92827) is a channel a spell triggers.
         *
         * `slot`: `slot=<the spell in his channel slot after the cast, 0 for none>`. OK at `slot=92827`. A server that
         * leaves a triggered channel out of the slot answers 0, and the portal refuses every helper (BUG).
         */
        class EngineTriggeredChannel : public EngineReflectedAfterHit
        {
        public:
            EngineTriggeredChannel() : EngineReflectedAfterHit("engine-triggered-channel", 3413, "slot") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(1000) }; }
            std::vector<uint32> Spells() const override { return std::vector<uint32>(); }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = EngineReflectedAfterHit::Prints();
                prints.push_back({ 43987, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } });
                prints.push_back({ 92827, { { "eff0.present", 1 }, { "eff0.Effect", 50 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 207388 }, { "eff0.EffectRadiusIndex_0", 8 }, { "eff0.ImplicitTarget_0", 47 }, { "eff1.present", 0 }, { "eff2.present", 0 } } });
                return prints;
            }

            void ReadOwn(St& /*st*/, uint32 /*k*/, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (!p)
                {
                    return;
                }
                if (!atRead)
                {
                    p->CastSpell(p, kRitual, true);
                    return;
                }
                Spell const* channel = p->Casting().GetCurrentSpell(CURRENT_CHANNELED_SPELL);
                m_slot = channel ? int64(channel->m_spellInfo->ID) : 0;
                p->Casting().InterruptSpell(CURRENT_CHANNELED_SPELL);
            }

            std::string Own(St const& st) const override
            {
                if (st.seen.size() != 1 || m_slot < 0)
                {
                    return "BUG(the step did not run)";
                }
                std::string const value = "slot=" + std::to_string(m_slot);
                return value + (m_slot == kCakeRank ? "(OK: " : "(BUG: ") + "a triggered channel holds the slot)";
            }

        private:
            static constexpr uint32 kRitual = 43987;
            static constexpr int64 kCakeRank = 92827;

            int64 m_slot = -1;
        };

        /// 3414: the mage casts Commanding Shout on himself with 1234 points of his own for its scaled Stamina effect.
        class EngineOwnPoints : public EngineReflectedAfterHit
        {
        public:
            EngineOwnPoints() : EngineReflectedAfterHit("engine-own-points", 3414, "points") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(1000) }; }
            std::vector<uint32> Spells() const override { return std::vector<uint32>(); }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = EngineReflectedAfterHit::Prints();
                prints.push_back({ 92049, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 200 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 94 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } });
                prints.push_back({ 469, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 29 }, { "eff0.EffectBasePoints", 1080 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectRadiusIndex_0", 10 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 92049 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } });
                return prints;
            }

            void ReadOwn(St& /*st*/, uint32 /*k*/, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (!p)
                {
                    return;
                }
                if (!atRead)
                {
                    int32 const points = kPoints;
                    p->CastCustomSpell(p, kShout, &points, NULL, NULL, true);
                    return;
                }
                Aura const* stamina = p->Auras().GetAura(kShout, EFFECT_INDEX_0);
                m_amount = stamina ? int64(stamina->GetModifier()->m_amount) : 0;
                p->Auras().RemoveAurasDueToSpell(kShout);
            }

            std::string Own(St const& st) const override
            {
                if (st.seen.size() != 1 || m_amount < 0)
                {
                    return "BUG(the step did not run)";
                }
                std::string const value = "stamina=" + std::to_string(m_amount);
                return value + (m_amount == kPoints ? "(OK: " : "(BUG: ") + "the caster's own points are the amount)";
            }

        private:
            static constexpr uint32 kShout = 469;
            static constexpr int32 kPoints = 1234;

            int64 m_amount = -1;
        };

        /**
         * 3415: the mage holds Impact (11103, 5% on a damaging hit) and sends a volley of triggered Fireballs at the
         * Camel, which takes Ice Block while they fly: none of them hits, so none starts Impact (64343).
         */
        class EngineImmuneInFlight : public EngineReflectedAfterHit
        {
        public:
            EngineImmuneInFlight() : EngineReflectedAfterHit("engine-immune-in-flight", 3415, "immune") {}

        protected:
            std::vector<Step> Steps() const override { return { WaitRead(5000, 4500) }; }
            std::vector<uint32> Spells() const override { return std::vector<uint32>(); }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = EngineReflectedAfterHit::Prints();
                prints.push_back({ 133, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 13 }, { "eff0.EffectBonusCoefficient", 1067332927 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 9 }, { "eff0.EffectRealPointsPerLevel", 1058642330 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } });
                prints.push_back({ 11103, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 64343 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } });
                prints.push_back({ 12355, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 12 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 32 }, { "eff1.ImplicitTarget_0", 53 }, { "eff1.ImplicitTarget_1", 16 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } });
                prints.push_back({ 64343, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 12355 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } });
                prints.push_back({ 45438, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 39 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 39 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 126 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } });
                return prints;
            }

            void ReadOwn(St& /*st*/, uint32 /*k*/, bool atRead, Player* p, Creature* camel) override
            {
                if (!p || !camel)
                {
                    return;
                }
                if (!atRead)
                {
                    PutReadyAura(p, kImpact, kHoldMs);
                    for (uint32 i = 0; i < kBolts; ++i)
                    {
                        p->CastSpell(camel, kFireball, true);
                    }
                    PutReadyAura(camel, kIceBlock, kHoldMs);
                    return;
                }
                m_impact = p->Auras().HasAura(kImpactBuff) ? 1 : 0;
                m_hit = camel->GetHealth() < camel->GetMaxHealth() ? 1 : 0;
            }

            std::string Own(St const& st) const override
            {
                if (st.seen.size() != 1 || m_impact < 0)
                {
                    return "BUG(the step did not run)";
                }
                std::string const value = "impact=" + std::to_string(m_impact) + ",hit=" + std::to_string(m_hit);
                return value + (m_impact == 0 && m_hit == 0 ? "(OK: " : "(BUG: ") + "a bolt on an immune unit is no hit)";
            }

        private:
            static constexpr uint32 kImpact = 11103;
            static constexpr uint32 kImpactBuff = 64343;
            static constexpr uint32 kFireball = 133;
            static constexpr uint32 kIceBlock = 45438;
            static constexpr uint32 kBolts = 200;
            static constexpr int32 kHoldMs = 30000;

            int m_impact = -1;
            int m_hit = -1;
        };

        /**
         * 3416: the Camel casts Hammer of Justice (853) on himself twice, triggered, in the mage's name: the second
         * stun is half as long as the first, as the mage's own would be.
         */
        class EngineSelfCastForAnother : public EngineReflectedAfterHit
        {
        public:
            EngineSelfCastForAnother() : EngineReflectedAfterHit("engine-self-cast-for-another", 3416, "diminish") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(1000) }; }
            std::vector<uint32> Spells() const override { return std::vector<uint32>(); }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = EngineReflectedAfterHit::Prints();
                prints.push_back({ 853, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } });
                return prints;
            }

            void ReadOwn(St& /*st*/, uint32 /*k*/, bool atRead, Player* p, Creature* camel) override
            {
                if (!p || !camel)
                {
                    return;
                }
                if (!atRead)
                {
                    for (uint32 i = 0; i < 2; ++i)
                    {
                        camel->CastSpell(camel, kHammer, true, NULL, NULL, p->GetObjectGuid());
                    }
                    SpellAuraHolder* stun = camel->Auras().GetSpellAuraHolder(kHammer);
                    m_stun = stun ? stun->GetAuraMaxDuration() : 0;
                    camel->Auras().RemoveAurasDueToSpell(kHammer);
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.seen.size() != 1 || m_stun < 0)
                {
                    return "BUG(the step did not run)";
                }
                std::string const value = "stun=" + std::to_string(m_stun);
                return value + (m_stun == kHalf ? "(OK: " : "(BUG: ") + "the second stun is half as long)";
            }

        private:
            static constexpr uint32 kHammer = 853;
            static constexpr int32 kHalf = 3000;

            int32 m_stun = -1;
        };

        /**
         * 3417: the Camel boards a Wintergrasp Demolisher, begins a Healing Wave (331) on himself, and the demolisher
         * drives off: a passenger's cast goes on, as he is carried and does not move.
         */
        class EnginePassengerCast : public EngineReflectedAfterHit
        {
        public:
            EnginePassengerCast() : EngineReflectedAfterHit("engine-passenger-cast", 3417, "vehicle") {}

        protected:
            std::vector<Step> Steps() const override { return { WaitRead(1800, 1200) }; }
            std::vector<uint32> Spells() const override { return std::vector<uint32>(); }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = EngineReflectedAfterHit::Prints();
                prints.push_back({ 331, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 33 }, { "eff0.EffectBonusCoefficient", 1050320830 }, { "eff0.EffectChainAmplitude", 1045220557 }, { "eff0.EffectDieSides", 11 }, { "eff0.EffectRealPointsPerLevel", 1060320051 }, { "eff0.ImplicitTarget_0", 45 }, { "eff1.present", 0 }, { "eff2.present", 0 } } });
                return prints;
            }

            void ReadOwn(St& /*st*/, uint32 /*k*/, bool atRead, Player* /*p*/, Creature* camel) override
            {
                if (!camel)
                {
                    return;
                }
                if (!atRead)
                {
                    float const x = camel->Where().X() + 4.0f;
                    float const y = camel->Where().Y();
                    Creature* vehicle = Spawn(kDemolisher, x, y, Ground(x, y, camel->Where().Z()), 0.0f);
                    VehicleInfo* seats = vehicle ? vehicle->GetVehicleInfo() : NULL;
                    for (uint8 seat = 0; seats && seat < 8; ++seat)
                    {
                        VehicleSeatEntry const* entry = seats->IsSeatAvailableFor(camel, seat)
                                                            ? seats->GetSeatEntry(seat) : NULL;
                        if (entry && !(entry->Flags & SEAT_FLAG_CAN_CONTROL))
                        {
                            seats->Board(camel, seat);
                            m_vehicle = vehicle->GetObjectGuid();
                            m_fromX = x;
                            camel->CastSpell(camel, kWave, false);
                            vehicle->GetMotionMaster()->MovePoint(0, x + 30.0f, y, Ground(x + 30.0f, y, camel->Where().Z()));
                            break;
                        }
                    }
                    return;
                }
                Spell const* cast = camel->Casting().GetCurrentSpell(CURRENT_GENERIC_SPELL);
                Creature* const vehicle = Get(m_vehicle);
                bool const carried = vehicle && camel->IsBoarded() && std::fabs(vehicle->Where().X() - m_fromX) > 1.0f;
                m_read = std::string("carried=") + (carried ? "1" : "0") + ",casting=" +
                         (cast && cast->m_spellInfo->ID == kWave ? "1" : "0");
                // boarded by call, so no control aura lets him off as he is removed: a passenger's place is his seat's
                // offset, and he would be looked for in another cell and stay on the map's lists after he is gone
                if (vehicle && camel->IsBoarded())
                {
                    vehicle->GetVehicleInfo()->UnBoard(camel, false);
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.seen.size() != 1 || m_read.empty())
                {
                    return "BUG(the step did not run)";
                }
                bool const ok = m_read == "carried=1,casting=1";
                return m_read + (ok ? "(OK: " : "(BUG: ") + "a passenger's cast goes on as his vehicle drives)";
            }

        private:
            static constexpr uint32 kDemolisher = 28094;
            static constexpr uint32 kWave = 331;

            ObjectGuid m_vehicle;
            float m_fromX = 0.0f;
            std::string m_read;
        };

        /**
         * S3681 `engine-duel-end-in-flight`: a level 85 human paladin with no talents and a friend of his group (a
         * paladin, level 85). Step 0: a duel between the two as the duel effect makes it, he casts a volley of
         * triggered Fireballs (damage alone, a flying bolt) at the friend and the duel ends (DUEL_FLED) before any
         * lands. Step 1: the friend's health read against its maximum.
         *
         * `duelEnd`: `duel=<whether it started and ended>,hurt=<whether the friend lost health>`. OK at
         * `duel=1,hurt=0`. A server that lets a bolt of damage alone land after the duel reads `hurt=1` (BUG).
         */
        class EngineDuelEndInFlight : public PaladinScenarios::PaladinProofScenario
        {
        public:
            EngineDuelEndInFlight()
                : PaladinScenarios::PaladinProofScenario("engine-duel-end-in-flight", 3681, "duelEnd") {}

        protected:
            void AfterStage(Player& /*p*/) override
            {
                m_friend = ObjectGuid();
                m_duel = m_hurt = -1;
                if (Player* mate = FriendCaster(CLASS_PALADIN, kLevel))
                {
                    m_friend = mate->GetObjectGuid();
                }
            }

            std::vector<Step> Steps() const override { return { Wait(kFlightMs), Wait(kEndMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return PaladinScenarios::PaladinPrints(
                {
                { 133, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 13 }, { "eff0.EffectBonusCoefficient", 1067332927 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 9 }, { "eff0.EffectRealPointsPerLevel", 1058642330 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                Player* mate = m_friend ? sPlayerRegistry.Find(m_friend) : NULL;
                if (!p || !mate)
                {
                    return;
                }
                if (k == 0 && !atRead)
                {
                    mate->SetHealth(mate->GetMaxHealth());
                    if (!StartDuel(*p, *mate))
                    {
                        return;
                    }
                    p->SetInFront(mate);
                    for (uint32 i = 0; i < kBolts; ++i)
                    {
                        p->CastSpell(mate, kFireball, true);
                    }
                    p->DuelComplete(DUEL_FLED);
                    m_duel = !p->duel && !mate->duel ? 1 : 0;
                }
                else if (k == 1 && !atRead)
                {
                    m_hurt = mate->GetHealth() < mate->GetMaxHealth() ? 1 : 0;
                    GroupBreak(*p);
                }
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps) || m_duel < 0 || m_hurt < 0)
                {
                    return "BUG(the steps did not all run)";
                }
                std::string const value = "duel=" + std::to_string(m_duel) + ",hurt=" + std::to_string(m_hurt);
                return value + (m_duel == 1 && m_hurt == 0 ? "(OK: " : "(BUG: ") +
                       "a bolt in flight when a duel ends does not land)";
            }

        private:
            static constexpr uint32 kFireball = 133;
            static constexpr uint32 kBolts = 100;
            static constexpr uint32 kLevel = 85;
            static constexpr size_t kSteps = 2;
            static constexpr uint32 kFlightMs = 2000;
            static constexpr uint32 kEndMs = 500;

            /// A duel between the two as Spells' duel effect makes it, already counted down; whether they are in it.
            static bool StartDuel(Player& p, Player& foe)
            {
                if (p.duel || foe.duel)
                {
                    return false;
                }
                time_t const now = GameTime::GetGameTime();
                for (Player* each : { &p, &foe })
                {
                    each->duel = new DuelInfo;
                    each->duel->initiator = &p;
                    each->duel->opponent = each == &p ? &foe : &p;
                    each->duel->startTime = now;
                    each->duel->startTimer = now;
                }
                return p.IsInDuelWith(&foe) && foe.IsInDuelWith(&p);
            }

            ObjectGuid m_friend;
            int m_duel = -1;
            int m_hurt = -1;
        };
    }

    void RegisterCastingHitsScenarios(Runner& r)
    {
        r.Register(new EngineReflectedAfterHit());
        r.Register(new EngineInterruptedRecast());
        r.Register(new EngineCreatureSchoolLock());
        r.Register(new EngineTriggeredChannel());
        r.Register(new EngineOwnPoints());
        r.Register(new EngineImmuneInFlight());
        r.Register(new EngineSelfCastForAnother());
        r.Register(new EnginePassengerCast());
        r.Register(new EngineDuelEndInFlight());
    }
}
