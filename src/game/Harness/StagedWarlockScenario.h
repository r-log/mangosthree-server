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

#ifndef MANGOS_HARNESS_STAGEDWARLOCKSCENARIO_H
#define MANGOS_HARNESS_STAGEDWARLOCKSCENARIO_H

#include "StagedCasterScenario.h"
#include "entities/creature/Pet.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"

#include <algorithm>
#include <cstdio>
#include <iterator>
#include <string>
#include <vector>

/**
 * @file StagedWarlockScenario.h
 * @brief StagedWarlockScenario, the base of every warlock scenario: a StagedCasterScenario that stages a human warlock
 * (CLASS_WARLOCK), with his Soul Shards, the demons' creature entries, the fingerprints of what a demon casts or
 * carries and the reads of what a demon takes of its warlock. Every ScenariosWarlock<Topic>.cpp under
 * Harness/scenarios/warlock/ derives from it; the demon waves extend it.
 */

namespace Harness
{
    /**
     * What every warlock scenario shares: a level 85 human warlock staged as StagedCasterScenario stages him, with
     *  - his Soul Shards (UNIT_FIELD_POWER2 on the client; Powers POWER_SOUL_SHARDS): staged by call (StageShards) and
     *    read (Shards), the server's create value being 0 and the cap 3;
     *  - the demons' creature entries (the five Pet entries a scenario returns from PetEntry(), which
     *    Scenario::BuildOwnedPet builds as the owner's pet) and, for each, the fingerprints of the spells it casts or
     *    carries (DemonPrints, AppendDemonPrints): a scenario that builds or summons a demon appends them to its
     *    Prints(), since RunStep refuses every step while a holder that can proc on the warlock, his demon or the
     *    Camel is not fingerprinted. The warlock's own spells are the scenario's to print;
     *  - the numbers of the warlock a demon follows (OwnerRead, ReadOwner) and the demon's own (DemonRead, ReadDemon),
     *    and EndDemon, which ends the demon he has as a scenario ends a pet;
     *  - a demon made by its summon spell (SummonSpellOf, SummonDemon: the spell's own effect, Spell::EffectSummonPet) and
     *    its end (EndSummonedDemon), which deletes the row the summon saved, so that the run leaves no `character_pet`
     *    row.
     */
    class StagedWarlockScenario : public StagedCasterScenario
    {
    public:
        StagedWarlockScenario(char const* name, int order, char const* ownCategory)
            : StagedCasterScenario(name, order, ownCategory, CLASS_WARLOCK) {}

    protected:
        /// The warlock's demons.
        enum Demon
        {
            DEMON_IMP,
            DEMON_VOIDWALKER,
            DEMON_SUCCUBUS,
            DEMON_FELHUNTER,
            DEMON_FELGUARD
        };

        /// The creature entries of the demons, as PetEntry() returns them.
        static constexpr uint32 kImpEntry = 416;
        static constexpr uint32 kVoidwalkerEntry = 1860;
        static constexpr uint32 kSuccubusEntry = 1863;
        static constexpr uint32 kFelhunterEntry = 417;
        static constexpr uint32 kFelguardEntry = 17252;

        /// The creature entry of `demon`.
        static uint32 DemonEntry(Demon demon)
        {
            switch (demon)
            {
                case DEMON_IMP:         return kImpEntry;
                case DEMON_VOIDWALKER:  return kVoidwalkerEntry;
                case DEMON_SUCCUBUS:    return kSuccubusEntry;
                case DEMON_FELHUNTER:   return kFelhunterEntry;
                case DEMON_FELGUARD:    return kFelguardEntry;
            }
            return 0;
        }

        /// His Soul Shards set to `shards` by call (Unit::SetPower holds them to the cap).
        static void StageShards(Player& p, uint32 shards)
        {
            p.SetPower(POWER_SOUL_SHARDS, int32(shards));
        }

        /// His Soul Shards, as his client's UNIT_FIELD_POWER2 holds them.
        static uint32 Shards(Player const& p)
        {
            return p.GetPower(POWER_SOUL_SHARDS);
        }

        /// The six scaling passives every demon learns (Warlock Pet Scaling 01 to 06 in the client's data,
        /// Spells::PetScalingPassive).
        static constexpr uint32 kScalingPassives[6] = { 34947, 34956, 34957, 34958, 61013, 89953 };

        /// Glyph of Voidwalker, which a warlock holds as a dummy aura of its effect 0 (20 percent of a Voidwalker's total
        /// health).
        static constexpr uint32 kGlyphOfVoidwalker = 56247;

        /// The spells `demon` casts or carries, as the retail 4.3.4 client data holds them: its three family spells, the
        /// two it shares with every demon (35695, 35697), the aura of 91702 and the spell it triggers (91706), for the
        /// Imp 54278 and the spell it triggers (47283), the Felhunter also 19007, and the six scaling passives.
        static std::vector<uint32> DemonSpellIds(Demon demon)
        {
            std::vector<uint32> ids;
            switch (demon)
            {
                case DEMON_IMP:         ids = { 18728, 18737, 18740, 35695, 35697, 54278, 47283, 91702, 91706 }; break;
                case DEMON_VOIDWALKER:  ids = { 18727, 18735, 18742, 35695, 35697, 91702, 91706 }; break;
                case DEMON_SUCCUBUS:    ids = { 18729, 18736, 18741, 35695, 35697, 91702, 91706 }; break;
                case DEMON_FELHUNTER:   ids = { 18730, 18738, 18739, 19007, 35695, 35697, 91702, 91706 }; break;
                case DEMON_FELGUARD:    ids = { 30147, 30148, 30149, 35695, 35697, 91702, 91706 }; break;
            }
            ids.insert(ids.end(), std::begin(kScalingPassives), std::end(kScalingPassives));
            return ids;
        }

        /// The fingerprints of DemonSpellIds(demon), each as prints.py writes it from the client data.
        static std::vector<SpellPrint> DemonPrints(Demon demon)
        {
            std::vector<uint32> const ids = DemonSpellIds(demon);
            std::vector<SpellPrint> prints;
            for (SpellPrint const& print : AllDemonPrints())
            {
                if (std::find(ids.begin(), ids.end(), print.spell) != ids.end())
                {
                    prints.push_back(print);
                }
            }
            return prints;
        }

        /// DemonPrints(demon) appended to `prints`, the spells `prints` already holds left out.
        static void AppendDemonPrints(std::vector<SpellPrint>& prints, Demon demon)
        {
            for (SpellPrint const& print : DemonPrints(demon))
            {
                bool held = false;
                for (SpellPrint const& have : prints)
                {
                    held = held || have.spell == print.spell;
                }
                if (!held)
                {
                    prints.push_back(print);
                }
            }
        }

        /// The numbers of a warlock that his demon follows through its scaling passives, as the passives' rows read them
        /// (PetScaling.cpp): his maximum health and mana, his spell power (the higher of his fire and shadow spell power,
        /// UnitCombat::SpellBaseDamageBonusDone), his cast haste (UNIT_MOD_CAST_HASTE, below 1 for haste), his spell
        /// crit as a whole percent (the higher of his fire and shadow) and his spell penetration
        /// (PLAYER_FIELD_MOD_TARGET_RESISTANCE, negative for penetration).
        struct OwnerRead
        {
            uint32 maxHealth = 0;
            uint32 maxMana = 0;
            int32 spellPower = 0;
            float castHaste = 1.0f;
            int32 crit = 0;
            int32 penetration = 0;
        };

        /// `p`'s OwnerRead.
        static OwnerRead ReadOwner(Player& p)
        {
            OwnerRead read;
            read.maxHealth = p.GetMaxHealth();
            read.maxMana = p.GetMaxPower(POWER_MANA);
            int32 const fire = p.Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_FIRE);
            int32 const shadow = p.Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_SHADOW);
            read.spellPower = fire > shadow ? fire : shadow;
            read.castHaste = p.GetFloatValue(UNIT_MOD_CAST_HASTE);
            float const fireCrit = p.GetFloatValue(PLAYER_SPELL_CRIT_PERCENTAGE1 + SPELL_SCHOOL_FIRE);
            float const shadowCrit = p.GetFloatValue(PLAYER_SPELL_CRIT_PERCENTAGE1 + SPELL_SCHOOL_SHADOW);
            read.crit = int32(fireCrit > shadowCrit ? fireCrit : shadowCrit);
            read.penetration = p.GetInt32Value(PLAYER_FIELD_MOD_TARGET_RESISTANCE);
            return read;
        }

        /// What a demon holds of what it takes of its warlock: its base health and mana (the create values), its maximum
        /// health and mana, its strength, its attack power (its attack power field and its mods, before the multiplier),
        /// its spell damage (the shadow spell damage its auras give, UnitCombat::SpellBaseDamageBonusDone), its cast haste, its
        /// main-hand swing time in milliseconds, its crit (the sum of its all-crit auras), its spell penetration (the sum
        /// of its target resistance auras of the magic schools) and how many of the six scaling passives it holds.
        struct DemonRead
        {
            bool present = false;
            uint32 createHealth = 0;
            uint32 createMana = 0;
            uint32 maxHealth = 0;
            uint32 maxMana = 0;
            int32 strength = 0;
            int32 attackPower = 0;
            int32 spellDamage = 0;
            float castHaste = 1.0f;
            uint32 swing = 0;
            uint32 swingNow = 0;        ///< the swing time with its own haste auras in it, as the client is told it
            int32 crit = 0;
            int32 penetration = 0;
            uint32 holders = 0;
        };

        /// `demon`'s DemonRead; none (present false) for a null pointer.
        static DemonRead ReadDemon(Pet* demon)
        {
            DemonRead read;
            if (!demon)
            {
                return read;
            }
            read.present = true;
            read.createHealth = demon->GetCreateHealth();
            read.createMana = demon->GetCreateMana();
            read.maxHealth = demon->GetMaxHealth();
            read.maxMana = demon->GetMaxPower(POWER_MANA);
            read.strength = int32(demon->GetStat(STAT_STRENGTH));
            read.attackPower = demon->GetInt32Value(UNIT_FIELD_ATTACK_POWER) + demon->GetInt32Value(UNIT_FIELD_ATTACK_POWER_MOD_POS);
            read.spellDamage = demon->Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_SHADOW);
            read.castHaste = demon->GetFloatValue(UNIT_MOD_CAST_HASTE);
            read.swing = demon->GetAttackTime(BASE_ATTACK);
            read.swingNow = uint32(demon->GetFloatValue(UNIT_FIELD_BASEATTACKTIME) + 0.5f);
            read.crit = demon->Auras().GetTotalAuraModifier(SPELL_AURA_MOD_ALL_CRIT_CHANCE);
            read.penetration = demon->Auras().GetTotalAuraModifierByMiscMask(SPELL_AURA_MOD_TARGET_RESISTANCE, SPELL_SCHOOL_MASK_MAGIC);
            for (uint32 spell : kScalingPassives)
            {
                read.holders += demon->Auras().GetSpellAuraHolder(spell) ? 1 : 0;
            }
            return read;
        }

        /// `owner`'s numbers as a trace prints them.
        static std::string OwnerText(OwnerRead const& owner)
        {
            char buf[224];
            snprintf(buf, sizeof(buf),
                     "his maximum health %u, maximum mana %u, spell power %d, cast haste %.5f, spell crit %d%%, spell penetration %d",
                     owner.maxHealth, owner.maxMana, owner.spellPower, owner.castHaste, owner.crit, owner.penetration);
            return buf;
        }

        /// `demon`'s numbers as a trace prints them.
        static std::string DemonText(DemonRead const& demon)
        {
            if (!demon.present)
            {
                return "he has no demon";
            }
            char buf[320];
            snprintf(buf, sizeof(buf),
                     "his demon: maximum health %u over a base of %u, maximum mana %u over %u, strength %d, attack power %d, spell damage %d, "
                     "cast haste %.5f, swing %u ms, crit %d, spell penetration %d, %u of the 6 scaling passives",
                     demon.maxHealth, demon.createHealth, demon.maxMana, demon.createMana, demon.strength, demon.attackPower,
                     demon.spellDamage, demon.castHaste, demon.swing, demon.crit, demon.penetration, demon.holders);
            return buf;
        }

        /// `haste` in millionths, rounded: the whole number a trace prints a cast haste as.
        static int64 Millionths(float haste)
        {
            return int64(double(haste) * 1000000.0 + 0.5);
        }

        /// `p`'s demon ended as a scenario ends a pet (ScenariosControl.cpp's EndPet): its owner guid cleared first, then
        /// his pet guid, then the removal; nothing when he has none.
        static void EndDemon(Player* p)
        {
            Pet* demon = p ? p->GetPet() : NULL;
            if (!demon)
            {
                return;
            }
            demon->SetOwnerGuid(ObjectGuid());
            p->SetPet(NULL);
            demon->Unsummon(PET_SAVE_NOT_IN_SLOT);
        }

        /// The spell that summons `demon`: Summon Imp, Voidwalker, Succubus, Felhunter or Felguard.
        static uint32 SummonSpellOf(Demon demon)
        {
            switch (demon)
            {
                case DEMON_IMP:         return 688;
                case DEMON_VOIDWALKER:  return 697;
                case DEMON_SUCCUBUS:    return 712;
                case DEMON_FELHUNTER:   return 691;
                case DEMON_FELGUARD:    return 30146;
            }
            return 0;
        }

        /// `p`'s demon ended as a demon made by a summon spell is ended: Pet::Unsummon in its delete mode with the owner
        /// linked, so that the row the summon saved (Spell::EffectSummonPet ends in SavePetToDB(PET_SAVE_AS_CURRENT),
        /// which a player's summon cannot skip: its owner, entry and pet type pass every gate) and the owner's cached
        /// copy of it go again, and the run leaves no `character_pet` row (the noPersistence rule). Nothing when he has
        /// none. EndDemon is the end of a demon BuildOwnedPet made, which saved none.
        static void EndSummonedDemon(Player* p)
        {
            Pet* demon = p ? p->GetPet() : NULL;
            if (demon)
            {
                demon->Unsummon(PET_SAVE_AS_DELETED);
            }
        }

        /// `demon` made by its summon spell, through the spell's own effect (Spell::EffectSummonPet): he casts it at
        /// himself, triggered (a triggered summon has no cast time and costs nothing, as a triggered spell that names a
        /// mana cost has none), after the demon he has is ended by EndSummonedDemon (a summon over a demon would save
        /// that one as a row of its own). Answers the demon he has afterwards; none when the summon made none. The
        /// scenario ends it by EndSummonedDemon. A scenario that wants the cast itself (its cast time, its costs, the
        /// Soulburn it uses up) casts the spell as the client does and ends the demon the same way.
        static Pet* SummonDemon(Player& p, Demon demon)
        {
            EndSummonedDemon(&p);
            p.CastSpell(&p, SummonSpellOf(demon), true);
            return p.GetPet();
        }

    private:
        /// Every demon spell, once: the Felhunter's, Imp's, Voidwalker's, Succubus' and Felguard's family spells, the
        /// spells they share, what 91702 and 54278 trigger, and the six scaling passives.
        static std::vector<SpellPrint> const& AllDemonPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 18730: 49 fields, fnv 26ba47f1
                { 18730, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 79 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 18738: 26 fields, fnv aeac15f4
                { 18738, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 137 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectMiscValue_1", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 18739: 26 fields, fnv 303c2981
                { 18739, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 137 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.EffectMiscValue_1", 8 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 19007: 26 fields, fnv b2375fb9
                { 19007, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 22 }, { "eff0.EffectBasePoints", 60 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.EffectRealPointsPerLevel", 1073741824 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 35695: 49 fields, fnv 5b847ed4
                { 35695, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 52 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 35697: 26 fields, fnv 62f97c9c
                { 35697, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 91702: 26 fields, fnv 04f68726
                { 91702, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 91706 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 91706: 26 fields, fnv a55f391b
                { 91706, { { "eff0.present", 1 }, { "eff0.Effect", 137 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 27 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 18728: 49 fields, fnv 26ba47f1
                { 18728, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 79 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 18737: 26 fields, fnv aeac15f4
                { 18737, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 137 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectMiscValue_1", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 18740: 26 fields, fnv 303c2981
                { 18740, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 137 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.EffectMiscValue_1", 8 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 54278: 26 fields, fnv 023ee9a0
                { 54278, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectSpellClassMask.Flags", 67108864 }, { "eff0.EffectTriggerSpell", 47283 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 47283: 26 fields, fnv 227578b4
                { 47283, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 549755813888 }, { "eff0.ImplicitTarget_0", 27 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 18727: 49 fields, fnv 26ba47f1
                { 18727, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 79 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 18735: 26 fields, fnv aeac15f4
                { 18735, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 137 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectMiscValue_1", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 18742: 26 fields, fnv 303c2981
                { 18742, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 137 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.EffectMiscValue_1", 8 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 18729: 49 fields, fnv 26ba47f1
                { 18729, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 79 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 18736: 26 fields, fnv aeac15f4
                { 18736, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 137 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectMiscValue_1", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 18741: 26 fields, fnv 303c2981
                { 18741, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 137 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.EffectMiscValue_1", 8 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 30147: 49 fields, fnv 26ba47f1
                { 30147, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 79 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 30148: 26 fields, fnv 351fe0bb
                { 30148, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectMiscValue_1", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 30149: 26 fields, fnv 303c2981
                { 30149, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 137 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.EffectMiscValue_1", 8 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 34947: 72 fields, fnv 3f9b767d
                { 34947, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 230 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 99 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 13 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 126 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 34956: 72 fields, fnv 87716fa8
                { 34956, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 35 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 22 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 22 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 4 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 34957: 72 fields, fnv 03a44492
                { 34957, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 22 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 16 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 22 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 64 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 22 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 8 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 34958: 72 fields, fnv 1528e707
                { 34958, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 22 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 32 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 85 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 55 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 61013: 72 fields, fnv 1f7e5d18
                { 61013, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 240 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 89953: 72 fields, fnv 06de156f
                { 89953, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 290 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 193 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 123 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 126 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
            };
            return prints;
        }
    };
}

#endif
