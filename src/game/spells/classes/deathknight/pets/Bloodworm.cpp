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

#include "spells/classes/deathknight/pets/Bloodworm.h"
#include "combat/ForcedProcRoll.h"
#include "data/dbc/DBCStructure.h"
#include "data/records/CreatureRecords.h"
#include "entities/creature/Creature.h"
#include "entities/creature/Pet.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "maps/grid/CellImpl.h"
#include "maps/grid/GridNotifiers.h"
#include "maps/grid/GridNotifiersImpl.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/Register.h"
#include "spells/hooks/SelectTargetsHook.h"
#include "Utilities/Timer.h"

#include <algorithm>
#include <list>

namespace
{
    /// Blood Parasite's two ranks.
    uint32 const BLOOD_PARASITE_RANKS[] = { 49027, 49542 };

    /// The summon of the worm.
    uint32 const BLOOD_PARASITE_SUMMON = 50452;

    /// The worm's own aura that gives it a stack at each landed swing (50453, its trigger 81277), and the burst.
    uint32 const BLOOD_GORGED_AURA = 50453;
    uint32 const BLOOD_GORGED_STACK = 81277;
    uint32 const BLOOD_BURST = 81280;

    /// The time between two worms.
    uint32 const BLOOD_PARASITE_GAP_MS = 5000;

    /// The reach of the burst (81280's radius).
    float const BLOOD_BURST_RADIUS = 15.0f;

    /// A bloodworm's AI: the shared guardian AI. It is chosen for a Pet of creature 28017 made by 50452.
    class BloodwormAI : public Shared::AssistGuardianAI
    {
        public:
            explicit BloodwormAI(Creature* worm) : Shared::AssistGuardianAI(worm), m_stacks(0) {}

            static int Permissible(Creature const* creature)
            {
                bool const worm = creature->IsPet() && creature->GetEntry() == DeathKnight::BLOODWORM_ENTRY &&
                                  creature->GetUInt32Value(UNIT_CREATED_BY_SPELL) == BLOOD_PARASITE_SUMMON;
                return worm ? PERMIT_BASE_SPECIAL + 1 : PERMIT_BASE_NO;
            }

        protected:
            bool OwnerFits(Unit const& owner) const override { return owner.getClass() == CLASS_DEATH_KNIGHT; }

            void TakeSnapshot(Unit& owner, Pet& guardian) override
            {
                Apply(guardian, DeathKnight::BloodwormNumbers(owner.GetMaxHealth(),
                                                              owner.GetTotalAttackPowerValue(BASE_ATTACK),
                                                              guardian.GetCreatureInfo()->MeleeBaseAttackTime));
                // its creature_template_addon row gives it the aura already; a second one would add a second stack a swing
                if (!guardian.Auras().HasAura(BLOOD_GORGED_AURA))
                {
                    guardian.CastSpell(&guardian, BLOOD_GORGED_AURA, true);
                }
            }

            /// Rolls the burst once when it has gained stacks since the last look. Not in the proc of its swing: the
            /// burst kills the worm, which must not happen inside the worm's own proc loop.
            void Act(Unit* /*victim*/, uint32 /*diff*/) override
            {
                SpellAuraHolder* gorged = m_creature->Auras().GetSpellAuraHolder(BLOOD_GORGED_STACK);
                uint32 const stacks = gorged ? AuraHandle(*gorged).Stacks() : 0;
                if (stacks <= m_stacks)
                {
                    return;
                }
                m_stacks = stacks;
                float const chance = DeathKnight::BloodwormBurstChance(stacks, MostMissingHealth());
                if (chance <= 0.0f || !Combat::ProcChanceLands(m_creature->GetObjectGuid(), BLOOD_BURST, chance))
                {
                    return;
                }
                int32 heal = DeathKnight::BloodwormBurstHeal(m_creature->GetMaxHealth(), stacks);
                // the burst kills the worm: nothing may follow that needs it alive
                m_creature->CastCustomSpell(m_creature, BLOOD_BURST, &heal, NULL, NULL, true);
            }

        private:
            /// The percent of health the most wounded living player within reach of the burst misses; 0 for none.
            /// Players alone, so that a hurt worm does not count (assumed). Line of sight is not asked here, though the
            /// heal asks it: a worm may burst for a player it cannot see.
            float MostMissingHealth() const
            {
                std::list<Unit*> friends;
                MaNGOS::AnyFriendlyUnitInObjectRangeCheck check(m_creature, BLOOD_BURST_RADIUS);
                MaNGOS::UnitListSearcher<MaNGOS::AnyFriendlyUnitInObjectRangeCheck> searcher(friends, check);
                Cell::VisitAllObjects(m_creature, searcher, BLOOD_BURST_RADIUS);

                float most = 0.0f;
                for (Unit const* unit : friends)
                {
                    if (unit->GetTypeId() == TYPEID_PLAYER && unit->GetMaxHealth() > unit->GetHealth())
                    {
                        float const missing = 100.0f * float(unit->GetMaxHealth() - unit->GetHealth()) /
                                              float(unit->GetMaxHealth());
                        most = std::max(most, missing);
                    }
                }
                return most;
            }

            uint32 m_stacks;                                ///< the stacks it has rolled for
    };

    /// 81280's heal is for the worm's allies, not the worm: at the worm's own entry the kill effect comes first and the
    /// heal would then give the corpse health back. The kill effect still takes the worm.
    SpellHandlerOutcome<void> BloodBurstTargets(SelectTargetsContext& ctx)
    {
        if (ctx.effIndex == EFFECT_INDEX_0)
        {
            ctx.targets.remove(&ctx.caster);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 49027, 49542: a landed melee attack, at most one every 5 s. The answer true also lets the strikes pass, which
    /// the class mask of the client's data would drop.
    SpellHandlerOutcome<bool> BloodParasiteCheckProc(CheckProcContext& ctx)
    {
        return SpellHandlerOutcome<bool>::Return(
            DeathKnight::LandedMeleeAttack(ctx.procFlag, ctx.procEx, ctx.procSpell != NULL, ctx.damage,
                                           ctx.absorbed) &&
            DeathKnight::OpensGate(ctx.aura.ScriptWord(EFFECT_INDEX_0), getMSTime(), BLOOD_PARASITE_GAP_MS));
    }
}

uint32 DeathKnight::RegisterBloodworm(SpellHandlerRegistry& registry)
{
    CreatureAIRegistry& ais = CreatureAIRepository::Instance();
    if (!ais.HasItem(BLOODWORM_AI))
    {
        (new CreatureAIFactory<BloodwormAI>(BLOODWORM_AI))->RegisterSelf();
    }
    uint32 rows = RegisterRanks<CheckProcHook>(registry, BLOOD_PARASITE_RANKS, &BloodParasiteCheckProc);
    rows += RegisterScript<SelectTargetsHook>(registry, BLOOD_BURST, &BloodBurstTargets) ? 1 : 0;
    return rows;
}

Shared::GuardianNumbers DeathKnight::BloodwormNumbers(uint32 ownerMaxHealth, float ownerAttackPower, uint32 swingMs)
{
    Shared::GuardianNumbers numbers = {};
    numbers.health = uint32(uint64(ownerMaxHealth) * 245 / 1000);
    float const power = ownerAttackPower > 0.0f ? ownerAttackPower : 0.0f;
    numbers.weaponMin = power * 0.05f;
    numbers.weaponMax = numbers.weaponMin;
    numbers.swingMs = swingMs;
    return numbers;
}

float DeathKnight::BloodwormBurstChance(uint32 stacks, float missing)
{
    return std::min(float(stacks) * missing / 4.0f, 100.0f);
}

int32 DeathKnight::BloodwormBurstHeal(uint32 maxHealth, uint32 stacks)
{
    return int32(uint64(maxHealth) * 5 * stacks / 100);
}
