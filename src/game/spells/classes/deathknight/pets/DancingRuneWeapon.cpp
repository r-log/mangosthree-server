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

#include "spells/classes/deathknight/pets/DancingRuneWeapon.h"
#include "spells/classes/deathknight/unholy/DeathCoil.h"
#include "combat/HostileRefManager.h"
#include "combat/SpellBonus.h"
#include "data/dbc/DBCStores.h"
#include "data/records/CreatureRecords.h"
#include "entities/creature/Creature.h"
#include "entities/creature/Pet.h"
#include "entities/item/Item.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const BLOOD_BOIL = 48721;
    uint32 const RUNE_STRIKE = 56815;

    /// The ten spells of the knight's that the rune weapon repeats.
    uint32 const COPIED_SPELLS[] =
    {
        45462,  // Plague Strike
        45477,  // Icy Touch
        45902,  // Blood Strike
        DeathKnight::DEATH_COIL,
        BLOOD_BOIL,
        49998,  // Death Strike
        50842,  // Pestilence
        55050,  // Heart Strike
        RUNE_STRIKE,
        77575,  // Outbreak
    };

    /// The rune weapon's AI: the shared guardian AI, which takes the knight's victim; it casts nothing by itself. It is
    /// chosen for a Pet of creature 27893.
    class RuneWeaponAI : public Shared::AssistGuardianAI
    {
        public:
            explicit RuneWeaponAI(Creature* weapon) : Shared::AssistGuardianAI(weapon) {}

            /// One above PetAI's answer for any Pet, so this AI wins the guardian.
            static int Permissible(Creature const* creature)
            {
                bool const weapon = creature->IsPet() && creature->GetEntry() == DeathKnight::RUNE_WEAPON_ENTRY;
                return weapon ? PERMIT_BASE_SPECIAL + 1 : PERMIT_BASE_NO;
            }

        protected:
            bool OwnerFits(Unit const& owner) const override { return owner.getClass() == CLASS_DEATH_KNIGHT; }

            /// The weapon keeps what its owner had at its summon.
            void TakeSnapshot(Unit& owner, Pet& weapon) override
            {
                weapon.CastSpell(&weapon, DeathKnight::RUNE_WEAPON_DAMAGE_SCALING, true);
                weapon.CastSpell(&weapon, DeathKnight::RUNE_WEAPON_CRIT_SCALING, true);

                Shared::GuardianNumbers const numbers = DeathKnight::RuneWeaponNumbers(
                    weapon.GetMaxHealth(), owner.GetWeaponDamageRange(BASE_ATTACK, MINDAMAGE),
                    owner.GetWeaponDamageRange(BASE_ATTACK, MAXDAMAGE),
                    int32(owner.GetTotalAttackPowerValue(BASE_ATTACK)), weapon.GetCreatureInfo()->MeleeBaseAttackTime);
                Apply(weapon, numbers);

                // Its own 51906 is on it before the numbers are written, so its halving is written into the damage
                // fields here (a later aura change reckons it from the aura): they carry the weapon part of its strikes and its white swings. The other parts
                // of its damage read the aura itself.
                if (SpellAuraHolder* scaling =
                        weapon.Auras().GetSpellAuraHolder(DeathKnight::RUNE_WEAPON_DAMAGE_SCALING))
                {
                    float const share = float(100 + AuraHandle(*scaling).Amount(EFFECT_INDEX_2)) / 100.0f;
                    weapon.SetStatFloatValue(UNIT_FIELD_MINDAMAGE, share * Shared::SwingDamage(
                        numbers.weaponMin, numbers.attackPower, numbers.PowerSwingMs()));
                    weapon.SetStatFloatValue(UNIT_FIELD_MAXDAMAGE, share * Shared::SwingDamage(
                        numbers.weaponMax, numbers.attackPower, numbers.PowerSwingMs()));
                }

                // it shows the knight's main-hand weapon
                if (Item const* held = owner.GetWeaponForAttack(BASE_ATTACK, false, false))
                {
                    weapon.SetVirtualItem(VIRTUAL_ITEM_SLOT_0, held->GetEntry());
                }

                // its threat is reckoned with its own modifiers and added to the knight, without his presence
                weapon.Combat().GetHostileRefManager().SetThreatRedirection(owner.GetObjectGuid(), 100);
            }
    };

    /// Rune Strike's attack power share (Spell.dbc's coefficient) is paid to a player alone, so the weapon's repeat
    /// takes it here: added to the fixed part (effect 0), which the strike's weapon percent and the weapon's total
    /// damage percent (its halving) then multiply. The knight's own cast is left alone.
    SpellHandlerOutcome<void> RuneStrikeAttackPower(EffectValueContext& ctx)
    {
        bool const weapon =
            ctx.caster.GetObjectGuid().IsPet() && ctx.caster.GetEntry() == DeathKnight::RUNE_WEAPON_ENTRY;
        if (ctx.effIndex == EFFECT_INDEX_0 && weapon)
        {
            float const attackPower = ctx.caster.GetTotalAttackPowerValue(BASE_ATTACK);
            ctx.value += Combat::AttackPowerBonus(ctx.spell.Coefficient, attackPower);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 49028 cast: its buff on the knight, which his glyph's modifier reaches.
    SpellHandlerOutcome<void> RuneWeaponBuff(AfterCastContext& ctx)
    {
        ctx.CastTriggered(ctx.caster, DeathKnight::DANCING_RUNE_WEAPON_BUFF);
        return SpellHandlerOutcome<void>::Continue();
    }

    /// The weapon casts `spellId` at `target`, triggered. A spell that asks for a state of its caster (Rune Strike's,
    /// which his Blood Presence, a dodge or a parry gives the knight) is cast with the weapon holding that state for
    /// the cast.
    void Repeat(Unit& weapon, Unit& target, uint32 spellId)
    {
        SpellEntry const* spell = sSpellStore.LookupEntry(spellId);
        if (spell && spellId == DeathKnight::DEATH_COIL)
        {
            // Death Coil's own cast may be aimed at a friend or an enemy, so the engine reads it as helpful and refuses
            // it to a pet at an enemy: the weapon casts the damage it leads to, with its value
            int32 const points = weapon.Combat().CalculateSpellDamage(&target, spell, EFFECT_INDEX_0);
            weapon.CastCustomSpell(&target, DeathKnight::DEATH_COIL_DAMAGE, &points, NULL, NULL, true);
            return;
        }
        SpellAuraRestrictionsEntry const* restrictions = spell ? spell->GetSpellAuraRestrictions() : NULL;
        AuraState const state = AuraState(restrictions ? restrictions->CasterAuraState : 0);
        bool const lent = state && !weapon.Auras().HasAuraState(state);
        if (lent)
        {
            weapon.Auras().ModifyAuraState(state, true);
        }
        weapon.CastSpell(&target, spellId, true);
        if (lent)
        {
            weapon.Auras().ModifyAuraState(state, false);
        }
    }

    /// 49028's proc, at the end of each cast of the unit that holds it. The same aura stands on the enemy the talent is
    /// cast at, whose own casts start it too: only the holder's own cast counts. The weapon repeats the spell before
    /// the knight's hit lands. It is the weapon's cast and not the knight's, so its diseases and damage are its own.
    SpellHandlerOutcome<SpellAuraProcResult> RuneWeaponRepeats(OnProcContext& ctx)
    {
        typedef SpellHandlerOutcome<SpellAuraProcResult> Outcome;
        if (ctx.effIndex != EFFECT_INDEX_1 || ctx.aura.CasterGuid() != ctx.caster.GetObjectGuid() || !ctx.procSpell ||
            !DeathKnight::RuneWeaponCopies(ctx.procSpell->ID))
        {
            return Outcome::Return(SPELL_AURA_PROC_FAILED);
        }
        Pet* weapon = ctx.caster.FindGuardianWithEntry(DeathKnight::RUNE_WEAPON_ENTRY);
        if (!weapon || !weapon->IsAlive())                  // a damage shield or a reflected spell can kill it
        {
            return Outcome::Return(SPELL_AURA_PROC_FAILED);
        }
        // Blood Boil takes no target (its cast names the knight himself): the weapon casts it around itself. Any other
        // spell with no victim but him (Death Coil at himself) is not repeated
        bool const around = ctx.procSpell->ID == BLOOD_BOIL;
        Unit* target = around ? weapon : ctx.victim;
        if (!target || target == &ctx.caster || (!around && weapon->IsFriendlyTo(target)))
        {
            return Outcome::Return(SPELL_AURA_PROC_FAILED);
        }
        Repeat(*weapon, *target, ctx.procSpell->ID);
        return Outcome::Return(SPELL_AURA_PROC_OK);
    }
}

bool DeathKnight::RuneWeaponCopies(uint32 spellId)
{
    for (uint32 copied : COPIED_SPELLS)
    {
        if (copied == spellId)
        {
            return true;
        }
    }
    return false;
}

Shared::GuardianNumbers DeathKnight::RuneWeaponNumbers(uint32 health, float weaponMin, float weaponMax,
                                                       int32 attackPower, uint32 swingMs)
{
    Shared::GuardianNumbers numbers;
    numbers.health = health;
    numbers.mana = 0;
    numbers.weaponMin = weaponMin;
    numbers.weaponMax = weaponMax;
    numbers.swingMs = swingMs;
    numbers.bonusDamage = 0;
    numbers.attackPower = attackPower;
    return numbers;
}

uint32 DeathKnight::RegisterDancingRuneWeapon(SpellHandlerRegistry& registry)
{
    CreatureAIRegistry& ais = CreatureAIRepository::Instance();
    if (!ais.HasItem(RUNE_WEAPON_AI))
    {
        (new CreatureAIFactory<RuneWeaponAI>(RUNE_WEAPON_AI))->RegisterSelf();
    }
    uint32 rows = 0;
    rows += RegisterScript<AfterCastHook>(registry, DANCING_RUNE_WEAPON, &RuneWeaponBuff) ? 1 : 0;
    rows += RegisterScript<OnProcHook>(registry, DANCING_RUNE_WEAPON, &RuneWeaponRepeats) ? 1 : 0;
    rows += RegisterScript<EffectValueHook>(registry, RUNE_STRIKE, &RuneStrikeAttackPower) ? 1 : 0;
    return rows;
}
