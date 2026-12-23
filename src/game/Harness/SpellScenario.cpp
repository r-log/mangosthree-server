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

#include "SpellScenario.h"

#include "data/world/ObjectMgr.h"
#include "spells/pipeline/Spell.h"
#include "spells/pipeline/SpellRules.h"
#include "spells/data/SpellMgr.h"
#include "data/dbc/DBCStores.h"
#include "Opcodes.h"
#include "session/WorldSession.h"
#include "WorldPacket.h"
#include "maps/grid/CellImpl.h"
#include "maps/grid/GridNotifiersImpl.h"
#include "session/handlers/spells/SpellHandlers.h"
#include "session/packets/spells/CastTargetsPacket.h"
#include "entities/player/inventory/InventoryMgr.h"
#include "spells/SpellCooldownMgr.h"
#include "entities/unit/CharmInfo.h"

#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace Harness
{
    namespace SpellScenarioTools
    {
        std::string U(uint64 v)
        {
            char buf[32];
            snprintf(buf, sizeof(buf), "%llu", (unsigned long long)v);
            return buf;
        }

        int64 Bits(float f)
        {
            uint32 u = 0;
            memcpy(&u, &f, sizeof(u));
            return int64(u);
        }

        SpellFields ReadSpellEffectFields(SpellEntry const* spell)
        {
            SpellFields f;
            for (uint32 i = 0; i < MAX_EFFECT_INDEX; ++i)
            {
                const std::string k = "eff" + U(i) + ".";
                SpellEffectEntry const* e = spell->GetSpellEffect(SpellEffectIndex(i));
                f.push_back(std::make_pair(k + "present", int64(e ? 1 : 0)));
                if (!e)
                {
                    continue;
                }
                f.push_back(std::make_pair(k + "Effect", int64(e->Effect)));
                f.push_back(std::make_pair(k + "EffectAmplitude", Bits(e->EffectAmplitude)));
                f.push_back(std::make_pair(k + "EffectAura", int64(e->EffectAura)));
                f.push_back(std::make_pair(k + "EffectAuraPeriod", int64(e->EffectAuraPeriod)));
                f.push_back(std::make_pair(k + "EffectBasePoints", int64(e->EffectBasePoints)));
                f.push_back(std::make_pair(k + "EffectBonusCoefficient", Bits(e->EffectBonusCoefficient)));
                f.push_back(std::make_pair(k + "EffectChainAmplitude", Bits(e->EffectChainAmplitude)));
                f.push_back(std::make_pair(k + "EffectChainTargets", int64(e->EffectChainTargets)));
                f.push_back(std::make_pair(k + "EffectDieSides", int64(e->EffectDieSides)));
                f.push_back(std::make_pair(k + "EffectItemType", int64(e->EffectItemType)));
                f.push_back(std::make_pair(k + "EffectMechanic", int64(e->EffectMechanic)));
                f.push_back(std::make_pair(k + "EffectMiscValue_0", int64(e->EffectMiscValue_0)));
                f.push_back(std::make_pair(k + "EffectMiscValue_1", int64(e->EffectMiscValue_1)));
                f.push_back(std::make_pair(k + "EffectPointsPerResource", Bits(e->EffectPointsPerResource)));
                f.push_back(std::make_pair(k + "EffectRadiusIndex_0", int64(e->EffectRadiusIndex_0)));
                f.push_back(std::make_pair(k + "EffectRadiusIndex_1", int64(e->EffectRadiusIndex_1)));
                f.push_back(std::make_pair(k + "EffectRealPointsPerLevel", Bits(e->EffectRealPointsPerLevel)));
                f.push_back(std::make_pair(k + "EffectSpellClassMask.Flags", int64(e->EffectSpellClassMask.Flags)));
                f.push_back(std::make_pair(k + "EffectSpellClassMask.Flags2", int64(e->EffectSpellClassMask.Flags2)));
                f.push_back(std::make_pair(k + "EffectTriggerSpell", int64(e->EffectTriggerSpell)));
                f.push_back(std::make_pair(k + "ImplicitTarget_0", int64(e->ImplicitTarget_0)));
                f.push_back(std::make_pair(k + "ImplicitTarget_1", int64(e->ImplicitTarget_1)));
                f.push_back(std::make_pair(k + "EffectIndex", int64(e->EffectIndex)));
            }
            return f;
        }

        std::string CompareSpellFields(uint32 spellId, SpellFields const& actual,
                                       std::map<std::string, int64> const& expected)
        {
            std::set<std::string> seen;
            char buf[256];
            for (size_t i = 0; i < actual.size(); ++i)
            {
                seen.insert(actual[i].first);
                std::map<std::string, int64>::const_iterator e = expected.find(actual[i].first);
                const int64 want = e == expected.end() ? 0 : e->second;
                if (actual[i].second != want)
                {
                    snprintf(buf, sizeof(buf), "spell %u: %s %lld, expected %lld", spellId, actual[i].first.c_str(),
                             (long long)actual[i].second, (long long)want);
                    return buf;
                }
            }
            for (std::map<std::string, int64>::const_iterator e = expected.begin(); e != expected.end(); ++e)
            {
                if (!seen.count(e->first))
                {
                    snprintf(buf, sizeof(buf), "spell %u: %s missing, expected %lld", spellId, e->first.c_str(), (long long)e->second);
                    return buf;
                }
            }
            return "";
        }

        uint32 FieldsFnv(SpellFields const& fields)
        {
            uint32 h = Trace::kFnvOffset;
            char buf[160];
            for (size_t i = 0; i < fields.size(); ++i)
            {
                snprintf(buf, sizeof(buf), "%s=%lld\n", fields[i].first.c_str(), (long long)fields[i].second);
                h = Trace::Fnv1a(buf, strlen(buf), h);
            }
            return h;
        }

        SpellPreCheck CheckSpellPlan(uint32 spellId, uint32 creatureEntry,
                                     std::map<std::string, int64> const& expected)
        {
            SpellPreCheck r;
            char buf[256];
            SpellEntry const* spell = sSpellStore.LookupEntry(spellId);
            if (!spell)
            {
                r.refusal = "spell " + U(spellId) + ": not in the spell store";
                return r;
            }
            const SpellFields fields = ReadSpellEffectFields(spell);
            r.fields = uint32(fields.size());
            r.fnv = FieldsFnv(fields);
            r.refusal = CompareSpellFields(spellId, fields, expected);
            if (!r.refusal.empty())
            {
                return r;
            }
            for (uint32 i = 0; i < MAX_EFFECT_INDEX; ++i)
            {
                SpellEffectEntry const* e = spell->GetSpellEffect(SpellEffectIndex(i));
                if (e && (e->Effect != SPELL_EFFECT_SCHOOL_DAMAGE || e->ImplicitTarget_0 != TARGET_CHAIN_DAMAGE || e->ImplicitTarget_1 != 0))
                {
                    snprintf(buf, sizeof(buf), "spell %u effect %u: effect %u, targets %u/%u -- the family's first scenario takes a plain SCHOOL_DAMAGE at A=6, B=0",
                             spellId, i, e->Effect, e->ImplicitTarget_0, e->ImplicitTarget_1);
                    r.refusal = buf;
                    return r;
                }
            }
            if (spell->GetSpellFamilyName() == SPELLFAMILY_GENERIC)
            {
                r.refusal = "spell " + U(spellId) + ": SPELLFAMILY_GENERIC, where GetSpellRangeAndRadius keeps its dynamic labels";
                return r;
            }
            if (const uint32 script = sScriptNameStore.GetBoundScriptId(SCRIPTED_SPELL, int32(spellId)))
            {
                r.refusal = "spell " + U(spellId) + " binds SD3 spell script " + U(script);
                return r;
            }
            if (const uint32 script = sScriptNameStore.GetBoundScriptId(SCRIPTED_AURASPELL, int32(spellId)))
            {
                r.refusal = "spell " + U(spellId) + " binds SD3 aura script " + U(script);
                return r;
            }
            if (ScriptChainMap const* chains = sDbScriptStore.GetScriptChainMap(DBS_ON_SPELL))
            {
                if (chains->find(spellId) != chains->end())
                {
                    r.refusal = "spell " + U(spellId) + " has a db_scripts chain (DBS_ON_SPELL)";
                    return r;
                }
            }
            SpellScriptTargetStore::Bounds targets = sSpellMgr.GetSpellScriptTargets(spellId);
            if (targets.first != targets.second)
            {
                r.refusal = "spell " + U(spellId) + " has spell_script_target rows";
                return r;
            }
            CreatureInfo const* cinfo = ObjectMgr::GetCreatureTemplate(creatureEntry);
            if (!cinfo)
            {
                r.refusal = "creature " + U(creatureEntry) + ": no template";
                return r;
            }
            if (cinfo->AIName && cinfo->AIName[0])
            {
                r.refusal = "creature " + U(creatureEntry) + " runs AI '" + cinfo->AIName + "'";
                return r;
            }
            if (const uint32 script = sScriptNameStore.GetBoundScriptId(SCRIPTED_UNIT, int32(creatureEntry)))
            {
                r.refusal = "creature " + U(creatureEntry) + " binds script " + U(script);
                return r;
            }
            snprintf(buf, sizeof(buf), "family %u, school mask %u, cast time %u ms, speed %.1f, range index %u, power type %u",
                     uint32(spell->GetSpellFamilyName()), spell->SchoolMask, GetSpellCastTime(spell), spell->Speed, spell->RangeIndex,
                     spell->PowerType);
            r.facts = buf;
            return r;
        }

        std::string ProcHolders(Unit* unit, std::set<uint32> const& except)
        {
            std::string out;
            UnitAuras::SpellAuraHolderMap const& holders = unit->Auras().GetSpellAuraHolderMap();
            for (UnitAuras::SpellAuraHolderMap::const_iterator i = holders.begin(); i != holders.end(); ++i)
            {
                SpellEntry const* proto = i->second->GetSpellProto();
                SpellProcEventEntry const* event = sSpellMgr.GetSpellProcEvent(proto->ID);
                const uint32 flags = (event && event->procFlags) ? event->procFlags : proto->GetProcFlags();
                if (flags && !except.count(proto->ID))
                {
                    out += (out.empty() ? "" : ",") + U(proto->ID);
                }
            }
            return out;
        }

        bool RandomChain(uint32 target)
        {
            return target == TARGET_RANDOM_ENEMY_CHAIN_IN_AREA || target == TARGET_RANDOM_FRIEND_CHAIN_IN_AREA ||
                   target == TARGET_RANDOM_UNIT_CHAIN_IN_AREA;
        }

        std::string CheckReachedSpell(SpellPrint const& print, std::set<uint32> const& reach, uint32& fields,
                                      uint32& fnv)
        {
            const uint32 id = print.spell;
            SpellEntry const* spell = sSpellStore.LookupEntry(id);
            std::map<std::string, int64>::const_iterator absent = print.fields.find("absent");
            if (absent != print.fields.end() && absent->second)
            {
                fields = 0;
                fnv = 0;
                return spell ? "spell " + U(id) + ": in the spell store, fingerprinted as absent" : "";
            }
            if (!spell)
            {
                return "spell " + U(id) + ": not in the spell store";
            }
            const SpellFields f = ReadSpellEffectFields(spell);
            fields = uint32(f.size());
            fnv = FieldsFnv(f);
            const std::string differs = CompareSpellFields(id, f, print.fields);
            if (!differs.empty())
            {
                return differs;
            }
            for (size_t i = 0; i < sizeof(kDynamicRadiusLabels) / sizeof(kDynamicRadiusLabels[0]); ++i)
            {
                if (kDynamicRadiusLabels[i] == id)
                {
                    return "spell " + U(id) + " is a dynamic label of Spell::GetSpellRangeAndRadius";
                }
            }
            for (size_t i = 0; i < sizeof(kRawRandLabels) / sizeof(kRawRandLabels[0]); ++i)
            {
                if (kRawRandLabels[i] == id)
                {
                    return "spell " + U(id) + " is a label whose body draws from the raw rand()";
                }
            }
            for (uint32 i = 0; i < MAX_EFFECT_INDEX; ++i)
            {
                SpellEffectEntry const* e = spell->GetSpellEffect(SpellEffectIndex(i));
                if (!e)
                {
                    continue;
                }
                if (RandomChain(e->ImplicitTarget_0) || RandomChain(e->ImplicitTarget_1))
                {
                    return "spell " + U(id) + " effect " + U(i) + " fills a random chain (SpellTargeting.cpp:378 draws from the raw rand())";
                }
                if (e->EffectTriggerSpell && !reach.count(e->EffectTriggerSpell))
                {
                    return "spell " + U(id) + " effect " + U(i) + " triggers " + U(e->EffectTriggerSpell) + ", which the scenario does not fingerprint";
                }
            }
            if (const uint32 script = sScriptNameStore.GetBoundScriptId(SCRIPTED_SPELL, int32(id)))
            {
                return "spell " + U(id) + " binds SD3 spell script " + U(script);
            }
            if (const uint32 script = sScriptNameStore.GetBoundScriptId(SCRIPTED_AURASPELL, int32(id)))
            {
                return "spell " + U(id) + " binds SD3 aura script " + U(script);
            }
            if (ScriptChainMap const* chains = sDbScriptStore.GetScriptChainMap(DBS_ON_SPELL))
            {
                if (chains->find(id) != chains->end())
                {
                    return "spell " + U(id) + " has a db_scripts chain (DBS_ON_SPELL)";
                }
            }
            SpellScriptTargetStore::Bounds targets = sSpellMgr.GetSpellScriptTargets(id);
            if (targets.first != targets.second)
            {
                return "spell " + U(id) + " has spell_script_target rows";
            }
            return "";
        }

        std::string CheckActor(uint32 entry)
        {
            CreatureInfo const* cinfo = ObjectMgr::GetCreatureTemplate(entry);
            if (!cinfo)
            {
                return "creature " + U(entry) + ": no template";
            }
            if (cinfo->AIName && cinfo->AIName[0])
            {
                return "creature " + U(entry) + " runs AI '" + cinfo->AIName + "'";
            }
            if (const uint32 script = sScriptNameStore.GetBoundScriptId(SCRIPTED_UNIT, int32(entry)))
            {
                return "creature " + U(entry) + " binds script " + U(script);
            }
            return "";
        }

        void Park(Creature* c)
        {
            c->SetDefaultMovementType(CREATURE_MOVEMENT_IDLE);
            c->GetMotionMaster()->Initialize();
        }

        void StartTimeSync(Player* p)
        {
            p->ResetTimeSync();
            p->SendTimeSync();
        }

        std::string CooldownKeys(Player* p)
        {
            std::string out;
            auto const& cooldowns = p->Casting().GetSpellCooldownMgr().GetSpellCooldownMap();
            for (auto c = cooldowns.begin(); c != cooldowns.end(); ++c)
            {
                out += (out.empty() ? "" : ",") + U(c->first);
            }
            return out;
        }

        std::string HolderOf(Unit* unit, uint32 spell)
        {
            SpellAuraHolder* holder = unit ? unit->Auras().GetSpellAuraHolder(spell) : NULL;
            if (!holder)
            {
                return "none";
            }
            uint32 mask = 0;
            for (uint32 e = 0; e < MAX_EFFECT_INDEX; ++e)
            {
                if (holder->GetAuraByEffectIndex(SpellEffectIndex(e)))
                {
                    mask |= 1u << e;
                }
            }
            char buf[96];
            snprintf(buf, sizeof(buf), "eff 0x%x charges %u stack %u", mask, uint32(holder->GetAuraCharges()), uint32(holder->GetStackAmount()));
            return buf;
        }

        bool PeriodicOf(Unit* unit, uint32 spell, int32& period, int32& timer, int32& duration,
                        int32& maxDuration)
        {
            SpellAuraHolder* holder = unit ? unit->Auras().GetSpellAuraHolder(spell) : NULL;
            if (!holder)
            {
                return false;
            }
            for (uint32 e = 0; e < MAX_EFFECT_INDEX; ++e)
            {
                Aura* aura = holder->GetAuraByEffectIndex(SpellEffectIndex(e));
                if (aura && aura->IsPeriodic() && aura->GetModifier()->periodictime)
                {
                    period = int32(aura->GetModifier()->periodictime);
                    timer = aura->GetPeriodicTimer();
                    duration = holder->GetAuraDuration();
                    maxDuration = holder->GetAuraMaxDuration();
                    return true;
                }
            }
            return false;
        }

        std::string ProcHoldersByChance(Unit* unit, bool live)
        {
            std::string out;
            UnitAuras::SpellAuraHolderMap const& holders = unit->Auras().GetSpellAuraHolderMap();
            for (UnitAuras::SpellAuraHolderMap::const_iterator i = holders.begin(); i != holders.end(); ++i)
            {
                SpellEntry const* proto = i->second->GetSpellProto();
                SpellProcEventEntry const* event = sSpellMgr.GetSpellProcEvent(proto->ID);
                const uint32 flags = (event && event->procFlags) ? event->procFlags : proto->GetProcFlags();
                if (!flags)
                {
                    continue;
                }
                const float chance = (event && event->customChance) ? event->customChance : float(proto->GetProcChance());
                const bool hasChance = chance > 0.0f || (event && event->ppmRate != 0);
                if (hasChance == live)
                {
                    out += (out.empty() ? "" : ",") + U(proto->ID);
                }
            }
            return out;
        }
    }

    uint32 SpellScenario::CastAsHandler(Player* p, uint32 spellId, Unit* target, uint8 castCount)
    {
        SpellEntry const* info = sSpellStore.LookupEntry(spellId);
        if (!info)
        {
            m_rec.Note("no spell " + U(spellId));
            return 0;
        }
        const bool known = p->HasActiveSpell(spellId) && !IsPassiveSpell(info);
        m_rec.Note(std::string("spellbook ") + (known ? "has it" : "refuses it"));
        if (!known)
        {
            return 0;
        }
        SpellCastTargets targets;
        targets.setUnitTarget(target);
        if (SpellEntry const* ranked = sSpellMgr.SelectAuraRankForLevel(info, target->getLevel()))
        {
            info = ranked;
        }
        Spell* spell = new Spell(p, info, false, p->GetObjectGuid(), NULL);
        spell->m_cast_count = castCount;
        spell->m_glyphIndex = 0;
        spell->SpellStart(&targets, NULL);
        return info->ID;
    }

    uint32 SpellScenario::CastAsClient(Player* p, uint32 spellId, Unit* target, uint8 castCount)
    {
        SpellCastTargets targets;
        targets.setUnitTarget(target);
        WorldPacket packet(CMSG_CAST_SPELL, 1 + 4 + 4 + 1 + 4 + 9);
        packet << uint8(castCount);
        packet << uint32(spellId);
        packet << uint32(0);
        packet << uint8(0);
        WriteCastTargets(packet, targets);
        m_rec.Note("the client's cast packet: cast count " + U(castCount) + ", spell " + U(spellId) +
                   ", glyph index 0, cast flags 0, a unit target; handed to the cast handler");
        SpellHandlers::HandleCastSpell(*SessionOf(*p), packet);
        return spellId;
    }

    Item* SpellScenario::GiveItem(Player* p, uint32 itemEntry)
    {
        ItemPrototype const* proto = ObjectMgr::GetItemPrototype(itemEntry);
        if (!proto)
        {
            m_rec.Note("no item " + U(itemEntry));
            return NULL;
        }
        Item* item = NULL;
        InventoryResult result = EQUIP_ERR_OK;
        if (proto->InventoryType != INVTYPE_NON_EQUIP)
        {
            uint16 dest = 0;
            result = p->CanEquipNewItem(NULL_SLOT, dest, itemEntry, false);
            item = result == EQUIP_ERR_OK ? p->EquipNewItem(dest, itemEntry, true) : NULL;
        }
        else
        {
            ItemPosCountVec dest;
            result = p->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, itemEntry, 1);
            item = result == EQUIP_ERR_OK ? p->StoreNewItem(dest, itemEntry, true) : NULL;
        }
        m_rec.Note(item ? "he is given his " + U(itemEntry) + (item->IsEquipped() ? ", equipped" : ", in his bags") + " at bag " +
                              U(item->GetBagSlot()) + " slot " + U(item->GetSlot())
                        : "no room takes his " + U(itemEntry) + ": inventory result " + U(uint32(result)));
        return item;
    }

    uint32 SpellScenario::UseItemAsClient(Player* p, uint32 itemEntry, uint32 spellId, uint8 castCount)
    {
        Item* item = p->GetInventoryMgr().GetItemByEntry(itemEntry);
        if (!item)
        {
            m_rec.Note("he holds no " + U(itemEntry));
            return 0;
        }
        SpellCastTargets targets;
        WorldPacket packet(CMSG_USE_ITEM, 1 + 1 + 1 + 4 + 8 + 4 + 1 + 4);
        packet << uint8(item->GetBagSlot());
        packet << uint8(item->GetSlot());
        packet << uint8(castCount);
        packet << uint32(spellId);
        packet << item->GetObjectGuid();
        packet << uint32(0);
        packet << uint8(0);
        WriteCastTargets(packet, targets);
        m_rec.Note("the client's use-item packet: bag " + U(item->GetBagSlot()) + ", slot " + U(item->GetSlot()) + ", cast count " +
                   U(castCount) + ", spell " + U(spellId) + ", his " + U(itemEntry) + ", glyph index 0, cast flags 0, no target; " +
                   "handed to the use-item handler");
        SpellHandlers::HandleUseItem(*SessionOf(*p), packet);
        return spellId;
    }

    bool SpellScenario::Qualify(std::vector<SpellPrint> const& prints, std::vector<uint32> const& actors, QuestPlan const& plan, std::string& templateOk,
                 QuestPreCheck* preOut)
    {
        std::set<uint32> reach;
        for (size_t i = 0; i < prints.size(); ++i)
        {
            reach.insert(prints[i].spell);
        }
        std::string facts;
        for (size_t i = 0; i < prints.size(); ++i)
        {
            uint32 n = 0, fnv = 0;
            const std::string why = CheckReachedSpell(prints[i], reach, n, fnv);
            if (!why.empty())
            {
                Log("template refused: %s", why.c_str());
                Verdict(Invalid(why));
                return false;
            }
            const bool absent = prints[i].fields.count("absent") && prints[i].fields.at("absent");
            facts += (facts.empty() ? "" : ", ") + U(prints[i].spell) +
                     (absent ? std::string(" (absent from the spell store)") : " (" + U(n) + " fields, fnv " + Trace::Hex32(fnv) + ")");
        }
        std::string actorList;
        for (size_t i = 0; i < actors.size(); ++i)
        {
            const std::string why = CheckActor(actors[i]);
            if (!why.empty())
            {
                Log("template refused: %s", why.c_str());
                Verdict(Invalid(why));
                return false;
            }
            actorList += (actorList.empty() ? "" : ", ") + U(actors[i]);
        }
        const QuestPreCheck pre = CheckQuestPlan(plan, std::map<std::string, int64>());
        if (!pre.refusal.empty())
        {
            Log("template refused: %s", pre.refusal.c_str());
            Verdict(Invalid(pre.refusal));
            return false;
        }
        if (preOut)
        {
            *preOut = pre;
        }
        templateOk = "OK(" + U(prints.size()) + " spells, every SpellEffect field compared: " + facts +
                     "; none a dynamic label of GetSpellRangeAndRadius or a raw rand() label, none fills a random chain, every triggered spell fingerprinted; no SD3 binding, no DB spell script, no spell_script_target; actors " +
                     (actorList.empty() ? std::string("none") : actorList) + " run no AI and bind no script; levels " + U(pre.startLevel) + ".." +
                     U(pre.levelBound) + " cross no mail level; " + U(pre.mailTrees) + " mail-rewarded achievements unreachable)";
        Log("template: %s", templateOk.c_str());
        return true;
    }

    std::vector<std::string> SpellScenario::Records(std::string const& window, uint16 opcode) const
    {
        std::vector<std::string> out;
        std::vector<Recorder::Seen const*> seen = m_rec.SeenIn(window, opcode);
        for (size_t i = 0; i < seen.size(); ++i)
        {
            const std::string r = Trace::PacketRecord(opcode, "", seen[i]->payload.empty() ? NULL : &seen[i]->payload[0],
                                                      seen[i]->payload.size(), false, m_rec.Roles());
            out.push_back(r.size() > 1 ? r.substr(1) : r);
        }
        return out;
    }

    std::string SpellScenario::Joined(std::vector<std::string> const& v)
    {
        std::string out = "[";
        for (size_t i = 0; i < v.size(); ++i)
        {
            out += (i ? "; " : "") + v[i];
        }
        return out + "]";
    }

    int SpellScenario::PetCastAsHandler(Player* owner, Creature* pet, uint32 spellId, Unit* target, uint8 castCount)
    {
        SpellEntry const* spellInfo = sSpellStore.LookupEntry(spellId);
        if (!spellInfo)
        {
            m_rec.Note("no spell " + U(spellId));
            return -1;
        }
        if (pet->GetCharmInfo() && pet->GetCharmInfo()->GetGlobalCooldownMgr().HasGlobalCooldown(spellInfo))
        {
            m_rec.Note("the pet's global cooldown refuses it (silent)");
            return -1;
        }
        if (!pet->HasSpell(spellId) || IsPassiveSpell(spellInfo))
        {
            m_rec.Note("the pet's spellbook refuses it (silent)");
            return -1;
        }
        SpellCastTargets targets;
        targets.setUnitTarget(target);
        pet->GetMotionMaster()->ClearMovingLatches();
        Spell* spell = new Spell(pet, spellInfo, false, pet->GetObjectGuid(), NULL);
        spell->m_cast_count = castCount;
        spell->m_targets = targets;
        const SpellCastResult result = spell->CheckPetCast(NULL);
        m_rec.Note("CheckPetCast answers " + U(uint32(result)));
        if (result == SPELL_CAST_OK)
        {
            pet->AddCreatureSpellCooldown(spellId);
            spell->SpellStart(&(spell->m_targets), NULL);
        }
        else
        {
            Unit* charmer = pet->GetCharmerOrOwner();
            if (Player* charmerPlayer = charmer ? charmer->ToPlayer() : NULL)
            {
                Spell::SendCastResult(charmerPlayer, spellInfo, 0, result, true);
            }
            if (!pet->HasSpellCooldown(spellId))
            {
                owner->SendClearCooldown(spellId, pet);
            }
            spell->finish(false);
            delete spell;
        }
        return int(result);
    }
}
