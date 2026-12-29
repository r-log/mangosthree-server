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

#ifndef MANGOSSERVER_HARNESS_SCENARIOS_ENGINE_PROCSTACKSCENARIO_H
#define MANGOSSERVER_HARNESS_SCENARIOS_ENGINE_PROCSTACKSCENARIO_H

#include "Harness/scenarios/priest/PriestScenarioHelpers.h"
#include "data/dbc/DBCStores.h"
#include "entities/creature/Creature.h"
#include "entities/player/Player.h"
#include "entities/unit/UnitAuras.h"
#include "spells/auras/SpellAuras.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ProcStackScenario.h
 * @brief The base of the engine scenarios that put auras on by call and read what counts, procs and stands together.
 */

namespace Harness
{
    namespace ProcStacking
    {
        using namespace PriestScenarios;

        typedef std::map<std::string, int64> Reads;

        /// The base of these scenarios: a step per entry of Waits(), each doing its work at its act (Act) by call, and
        /// the verdict read from what the steps kept (Judge).
        class ProcStackScenario : public PriestAbsorbScenario
        {
        public:
            ProcStackScenario(char const* name, int order, char const* ownCategory)
                : PriestAbsorbScenario(name, order, ownCategory) {}

        protected:
            bool Heals() const override { return true; }
            bool TakesDamage() const override { return true; }
            std::vector<SpellPrint> Prints() const override { return std::vector<SpellPrint>(); }

            /// The time each step stands before the next; one entry a step.
            virtual std::vector<uint32> Waits() const { return { 1000 }; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 everyMs : Waits())
                {
                    steps.push_back(Wait(everyMs));
                }
                return steps;
            }

            virtual void Act(uint32 k, Player& p, Creature& camel, Reads& reads) = 0;

            /// The measured values as text, and in `ok` whether they are the wanted ones.
            virtual std::string Judge(Reads const& reads, bool& ok) const = 0;

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!atRead && p && camel)
                {
                    Act(k, *p, *camel, st.seen[0].reads);
                    ++st.seen[0].reads["acted"];
                }
            }

            std::string Own(St const& st) const override
            {
                if (Kept(st, 0, "acted") != int64(Waits().size()))
                {
                    return "INVALID(a step did not run)";
                }
                bool ok = false;
                std::string const value = Judge(st.seen[0].reads, ok);
                return value + (ok ? "(OK)" : "(BUG)");
            }

            static int64 Read(Reads const& reads, char const* name)
            {
                Reads::const_iterator i = reads.find(name);
                return i == reads.end() ? -2 : i->second;
            }

            static std::string Field(Reads const& reads, char const* name)
            {
                return std::string(name) + "=" + Shown(Read(reads, name));
            }

            static std::string Fields(Reads const& reads, std::vector<char const*> const& names)
            {
                std::string out;
                for (char const* name : names)
                {
                    out += (out.empty() ? "" : ",") + Field(reads, name);
                }
                return out;
            }

            /// The aura of `spell` put on `unit` from `caster` as PutReadyAura puts it, every effect's amount divided by
            /// `divide` before the unit takes the holder.
            static void PutDivided(Unit& unit, uint32 spell, Unit& caster, int32 divide)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                if (!info)
                {
                    return;
                }
                SpellAuraHolder* holder = CreateSpellAuraHolder(info, &unit, &caster);
                for (uint32 i = 0; i < MAX_EFFECT_INDEX; ++i)
                {
                    SpellEffectEntry const* effect = info->GetSpellEffect(SpellEffectIndex(i));
                    if (effect && effect->Effect < TOTAL_SPELL_EFFECTS &&
                        (IsAreaAuraEffect(effect->Effect) || effect->Effect == SPELL_EFFECT_APPLY_AURA ||
                         effect->Effect == SPELL_EFFECT_PERSISTENT_AREA_AURA))
                    {
                        Aura* aura = CreateAura(info, SpellEffectIndex(i), NULL, holder, &unit, &caster);
                        aura->GetModifier()->m_amount /= divide;
                        holder->AddAura(aura, SpellEffectIndex(i));
                    }
                }
                if (unit.Auras().AddSpellAuraHolder(holder))
                {
                    holder->SetState(SPELLAURAHOLDER_STATE_READY);
                }
            }

            static int64 Held(Unit& unit, uint32 spell)
            {
                return unit.Auras().GetSpellAuraHolder(spell) ? 1 : 0;
            }

            /// The holders of `spell` on `unit` that `caster` put there.
            static int64 HeldOf(Unit& unit, uint32 spell, Unit& caster)
            {
                int64 held = 0;
                UnitAuras::SpellAuraHolderBounds const bounds = unit.Auras().GetSpellAuraHolderBounds(spell);
                for (UnitAuras::SpellAuraHolderMap::const_iterator i = bounds.first; i != bounds.second; ++i)
                {
                    held += i->second->GetCasterGuid() == caster.GetObjectGuid() ? 1 : 0;
                }
                return held;
            }

            /// Whether `payload` names `spell` after `guids` packed guids and `skip` further bytes.
            static bool NamesSpell(std::vector<uint8> const& payload, uint32 guids, uint32 skip, uint32 spell)
            {
                size_t pos = 0;
                for (uint32 guid = 0; guid < guids; ++guid)
                {
                    if (pos >= payload.size())
                    {
                        return false;
                    }
                    uint8 bits = payload[pos++];
                    for (; bits; bits >>= 1)
                    {
                        pos += bits & 1;
                    }
                }
                pos += skip;
                if (pos + 4 > payload.size())
                {
                    return false;
                }
                uint32 const named = uint32(payload[pos]) | uint32(payload[pos + 1]) << 8 |
                                     uint32(payload[pos + 2]) << 16 | uint32(payload[pos + 3]) << 24;
                return named == spell;
            }

            /// The packets of `opcode` recorded from index `from` on that name `spell` (NamesSpell).
            int64 CountNaming(size_t from, uint16 opcode, uint32 guids, uint32 skip, uint32 spell) const
            {
                int64 count = 0;
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = from; i < packets.size(); ++i)
                {
                    if (packets[i].opcode == opcode && NamesSpell(packets[i].payload, guids, skip, spell))
                    {
                        ++count;
                    }
                }
                return count;
            }

            static void ReadyToCast(Player& p)
            {
                p.SetPower(POWER_MANA, p.GetMaxPower(POWER_MANA));
            }
        };
    }
}

#endif
