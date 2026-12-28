/**
 * MaNGOS is a full featured server for World of Warcraft, supporting
 * the following clients: 1.12.x, 2.4.3, 3.3.5a, 4.3.4a and 5.4.8
 *
 * Copyright (C) 2005-2026 MaNGOS <https://getmangos.eu>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 *
 * World of Warcraft, and all World of Warcraft or Warcraft art, images,
 * and lore are copyrighted by Blizzard Entertainment, Inc.
 */

/// UnitAuras::IsTriggeredAtSpellProcEvent draws an aura's chance only for a spell the mask of one of its effects takes.

#include "support/TestHarness.h"

#include "combat/ForcedProcRoll.h"
#include "data/dbc/DBCStores.h"
#include "data/stores/ServerSpellStore.h"
#include "entities/creature/Creature.h"
#include "entities/unit/UnitAuras.h"
#include "spells/auras/SpellAuras.h"
#include "spells/data/SpellMgr.h"

namespace
{
    /// A creature with its update fields and no world, map or template; the lists let go of the auras before it goes.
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
                for (int type = 0; type < TOTAL_AURAS; ++type)
                {
                    Auras().ByType(AuraType(type)).clear();
                }
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }
    };

    uint32 s_asked = 0;

    bool CountAsk(ObjectGuid, std::uint32_t, bool& lands)
    {
        ++s_asked;
        lands = true;
        return true;
    }

    uint32 const kAura = 990401;
    uint32 const kInMask = 990402;
    uint32 const kOutOfMask = 990403;

    ServerSpell s_aura;
    ServerSpell s_inMask;
    ServerSpell s_outOfMask;
    SpellAuraOptionsEntry s_options;
    SpellClassOptionsEntry s_classes[3];

    void Store(ServerSpell& spell, uint32 id, SpellClassOptionsEntry& classes, uint64 bit)
    {
        classes.SpellClassSet = SPELLFAMILY_MAGE;
        classes.SpellClassMask = ClassFamilyMask(bit);
        sSpellClassOptionsStore.SetEntry(id, &classes);
        spell.Entry().ID = id;
        spell.Entry().ClassOptionsID = id;
        sSpellStore.SetEntry(id, &spell.Entry());
    }

    void StoreRows()
    {
        static bool stored = false;
        if (stored)
        {
            return;
        }
        stored = true;
        Store(s_aura, kAura, s_classes[0], 0x4);
        Store(s_inMask, kInMask, s_classes[1], 0x1);
        Store(s_outOfMask, kOutOfMask, s_classes[2], 0x2);
        s_options.ProcChance = 50;
        s_options.ProcTypeMask = PROC_FLAG_TAKEN_NEGATIVE_SPELL_HIT;
        sSpellAuraOptionsStore.SetEntry(kAura, &s_options);
        s_aura.Entry().AuraOptionsID = kAura;
        s_aura.effect.SpellID = kAura;
        s_aura.effect.EffectIndex = EFFECT_INDEX_0;
        s_aura.effect.Effect = SPELL_EFFECT_APPLY_AURA;
        s_aura.effect.EffectAura = SPELL_AURA_DUMMY;
        s_aura.effect.EffectSpellClassMask = ClassFamilyMask(uint64(0x1));
        AddSpellEffectEntry(&s_aura.effect);
    }
}

TEST(ProcChanceMask_ASpellNoEffectTakesDrawsNoChance)
{
    StoreRows();
    BareCreature knight;
    BareCreature attacker;
    SpellAuraHolder* holder = new SpellAuraHolder(&s_aura.Entry(), &knight, NULL, NULL, NULL);
    int32 amount = 0;
    holder->AddAura(CreateAura(&s_aura.Entry(), EFFECT_INDEX_0, &amount, holder, &knight), EFFECT_INDEX_0);

    s_asked = 0;
    Combat::SetForcedProcSource(&CountAsk);
    SpellProcEventEntry const* row = NULL;
    bool const other = knight.Auras().IsTriggeredAtSpellProcEvent(&attacker, holder, &s_outOfMask.Entry(),
                                                                  PROC_FLAG_TAKEN_NEGATIVE_SPELL_HIT,
                                                                  PROC_EX_NORMAL_HIT, BASE_ATTACK, true, row);
    uint32 const askedForOther = s_asked;
    bool const own = knight.Auras().IsTriggeredAtSpellProcEvent(&attacker, holder, &s_inMask.Entry(),
                                                                PROC_FLAG_TAKEN_NEGATIVE_SPELL_HIT,
                                                                PROC_EX_NORMAL_HIT, BASE_ATTACK, true, row);
    Combat::SetForcedProcSource(NULL);

    CHECK(!other);
    CHECK_EQ(askedForOther, uint32(0));
    CHECK(own);
    CHECK_EQ(s_asked, uint32(1));
}
