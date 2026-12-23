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

/// Tests of the query the charge check asks for Warbringer (Spells::ClassScriptTakesSpell, SpellScriptQueries.h): a
/// caster that holds a class script (SPELL_AURA_OVERRIDE_CLASS_SCRIPTS) of the id 6953 whose class mask takes the
/// spell is freed of roots and snares at the check, before the rooted refusal (spells/pipeline/SpellChecks.cpp). The
/// rows are the client's shape (Warbringer's third effect: script 6953 on Intervene's mask, the warrior family): a
/// caster with no class script, one with another script of the same mask, one asked about a spell outside the mask
/// (Charge) and one asked about a spell of another family on the same mask are not freed; the caster that holds script
/// 6953 is, for Intervene only. The removal itself and the rooted refusal need a live world: scenario 1965 records a
/// rooted warrior that Intervenes, a snared one that Charges, and the one without the talent.

#include "support/TestHarness.h"
#include "spells/SpellScriptQueries.h"
#include "spells/auras/SpellAuras.h"
#include "entities/creature/Creature.h"
#include "data/dbc/DBCStores.h"
#include "data/stores/ServerSpellStore.h"
#include "entities/unit/UnitAuras.h"

#include <cstddef>
#include <vector>

namespace
{
    // Warbringer's script id, as the client's third effect of 57499 holds it, and another class script's.
    int32 const WARBRINGER_SCRIPT = 6953;
    int32 const OTHER_SCRIPT = 4992;

    // The spells of this file, none of which is in the client's data: two class scripts (Warbringer's row and another
    // script on the same mask), and three spells asked about (Intervene's mask in the warrior family, Charge's mask in
    // the warrior family and Intervene's mask in the mage family); with their class options rows.
    uint32 const kWarbringerRow = 96415;
    uint32 const kOtherScriptRow = 96416;
    uint32 const kInterveneRow = 96417;
    uint32 const kChargeRow = 96418;
    uint32 const kMageRow = 96419;
    uint32 const kOptionsAura = 96411;
    uint32 const kOptionsIntervene = 96412;
    uint32 const kOptionsCharge = 96413;
    uint32 const kOptionsMage = 96414;

    // Intervene's class mask (the client's word 1 bit 16, 0x10000 << 32) and Charge's (word 0 bit 0).
    ClassFamilyMask InterveneMask()
    {
        return ClassFamilyMask(UI64LIT(0x0001000000000000), 0);
    }

    ClassFamilyMask ChargeMask()
    {
        return ClassFamilyMask(UI64LIT(0x0000000000000001), 0);
    }

    // A creature with its update fields allocated and no world, map, template or AI.
    class BareCreature : public Creature
    {
        public:
            BareCreature()
            {
                _InitValues();
            }

            ~BareCreature()
            {
                Auras().GetSpellAuraHolderMap().clear();
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }
    };

    struct SpellRowStorage
    {
        alignas(SpellEntry) unsigned char bytes[sizeof(SpellEntry)];
    };

    // One class script's records, kept alive for the rest of the run.
    struct StoredClassScript
    {
        ServerSpell spell;
    };

    // Puts the class script `spellId` into the spell and effect stores once: its effect `effIndex` an
    // OVERRIDE_CLASS_SCRIPTS aura at the caster with the script id `script` over `mask`, under the class options
    // `options`.
    SpellEntry const* StoreClassScript(StoredClassScript& rows, uint32 spellId, SpellEffectIndex effIndex, int32 script,
                                       ClassFamilyMask const& mask, uint32 options)
    {
        if (rows.spell.Entry().ID == spellId)
        {
            return &rows.spell.Entry();
        }
        rows.spell.Entry().ID = spellId;
        rows.spell.Entry().ClassOptionsID = options;
        rows.spell.effect.SpellID = spellId;
        rows.spell.effect.EffectIndex = effIndex;
        rows.spell.effect.Effect = SPELL_EFFECT_APPLY_AURA;
        rows.spell.effect.EffectAura = SPELL_AURA_OVERRIDE_CLASS_SCRIPTS;
        rows.spell.effect.EffectMiscValue_0 = script;
        rows.spell.effect.EffectSpellClassMask = mask;
        rows.spell.effect.ImplicitTarget_0 = TARGET_SELF;
        sSpellStore.SetEntry(spellId, &rows.spell.Entry());
        AddSpellEffectEntry(&rows.spell.effect);
        return &rows.spell.Entry();
    }

    // Puts the four class options rows into their store once: the aura's spell and Intervene's and Charge's in the
    // warrior family, and a mage spell on Intervene's mask.
    void StoreClassOptions()
    {
        static SpellClassOptionsEntry options[4];
        static bool stored = false;
        if (stored)
        {
            return;
        }
        stored = true;
        options[0].SpellClassSet = SPELLFAMILY_WARRIOR;
        options[1].SpellClassSet = SPELLFAMILY_WARRIOR;
        options[1].SpellClassMask = InterveneMask();
        options[2].SpellClassSet = SPELLFAMILY_WARRIOR;
        options[2].SpellClassMask = ChargeMask();
        options[3].SpellClassSet = SPELLFAMILY_MAGE;
        options[3].SpellClassMask = InterveneMask();
        uint32 const ids[] = { kOptionsAura, kOptionsIntervene, kOptionsCharge, kOptionsMage };
        for (std::size_t i = 0; i < 4; ++i)
        {
            sSpellClassOptionsStore.SetEntry(ids[i], &options[i]);
        }
    }

    // A Spell.dbc row asked about: its id and its class options; it is not in the spell store.
    SpellEntry const& AskedRow(SpellRowStorage& storage, uint32 spellId, uint32 options)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        SpellEntry* row = reinterpret_cast<SpellEntry*>(storage.bytes);
        row->ID = spellId;
        row->ClassOptionsID = options;
        return *row;
    }

    // A bare creature whose class-script auras sit in its per-type list, as UnitAuras::AddSpellAuraHolder files them, from
    // holders made through their constructors; it deletes them when it goes.
    class ClassScriptCaster : public BareCreature
    {
        public:
            ~ClassScriptCaster()
            {
                Drop();
            }

            // Holds the class script `spell` through its effect `effIndex`.
            void Hold(SpellEntry const* spell, SpellEffectIndex effIndex)
            {
                SpellAuraHolder* holder = new SpellAuraHolder(spell, this, NULL, NULL, NULL);
                holder->AddAura(CreateAura(spell, effIndex, NULL, holder, this), effIndex);
                Auras().AddAuraToModList(holder->GetAuraByEffectIndex(effIndex));
                m_held.push_back(holder);
            }

            // Takes every class script off the list and deletes its holder.
            void Drop()
            {
                Auras().ByType(SPELL_AURA_OVERRIDE_CLASS_SCRIPTS).clear();
                for (SpellAuraHolder* holder : m_held)
                {
                    delete holder;
                }
                m_held.clear();
            }

        private:
            std::vector<SpellAuraHolder*> m_held;
    };
}

TEST(WarriorWarbringer_TheQueryFindsTheScriptOfTheIdOnTheMaskThatTakesTheSpellAndNoOther)
{
    StoreClassOptions();
    static StoredClassScript warbringerRows;
    static StoredClassScript otherScriptRows;
    // Warbringer's third effect (57499): script 6953 on Intervene's mask, at the warrior family
    SpellEntry const* warbringer = StoreClassScript(warbringerRows, kWarbringerRow, EFFECT_INDEX_2, WARBRINGER_SCRIPT,
                                                    InterveneMask(), kOptionsAura);
    // another class script of the same mask, as a talent's other script would hold it
    SpellEntry const* otherScript = StoreClassScript(otherScriptRows, kOtherScriptRow, EFFECT_INDEX_2, OTHER_SCRIPT,
                                                     InterveneMask(), kOptionsAura);

    SpellRowStorage interveneStorage, chargeStorage, mageStorage;
    SpellEntry const& intervene = AskedRow(interveneStorage, kInterveneRow, kOptionsIntervene);
    SpellEntry const& charge = AskedRow(chargeStorage, kChargeRow, kOptionsCharge);
    SpellEntry const& mageSpell = AskedRow(mageStorage, kMageRow, kOptionsMage);

    ClassScriptCaster caster;

    // no class script: no spell is taken
    CHECK(!Spells::ClassScriptTakesSpell(caster, WARBRINGER_SCRIPT, intervene));
    CHECK(!Spells::ClassScriptTakesSpell(caster, WARBRINGER_SCRIPT, charge));

    // another script on the same mask: not script 6953, for any spell
    caster.Hold(otherScript, EFFECT_INDEX_2);
    CHECK(!Spells::ClassScriptTakesSpell(caster, WARBRINGER_SCRIPT, intervene));
    CHECK(Spells::ClassScriptTakesSpell(caster, OTHER_SCRIPT, intervene));

    // Warbringer's script: Intervene only (Charge's mask is another bit, and the mage's spell is another family)
    caster.Hold(warbringer, EFFECT_INDEX_2);
    CHECK(Spells::ClassScriptTakesSpell(caster, WARBRINGER_SCRIPT, intervene));
    CHECK(!Spells::ClassScriptTakesSpell(caster, WARBRINGER_SCRIPT, charge));
    CHECK(!Spells::ClassScriptTakesSpell(caster, WARBRINGER_SCRIPT, mageSpell));

    // the script of another id is not asked for
    CHECK(!Spells::ClassScriptTakesSpell(caster, 6954, intervene));

    // taken off, nothing is taken again
    caster.Drop();
    CHECK(!Spells::ClassScriptTakesSpell(caster, WARBRINGER_SCRIPT, intervene));
}
