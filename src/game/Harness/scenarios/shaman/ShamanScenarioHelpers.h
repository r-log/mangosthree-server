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

#ifndef MANGOS_HARNESS_SCENARIOS_SHAMAN_SHAMANSCENARIOHELPERS_H
#define MANGOS_HARNESS_SCENARIOS_SHAMAN_SHAMANSCENARIOHELPERS_H

#include "StagedShamanScenario.h"
#include "Group.h"

#include <algorithm>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ShamanScenarioHelpers.h
 * @brief What the shaman scenario files share, kept once here (in namespace ShamanScenarios): the base class of the
 * proof scenarios, a level 85 shaman with a known spell power, a friend of his in his group at a distance, the reads of
 * what a step's act kept and the heals a friend took in a step's windows.
 *
 * It names no spells/classes/shaman/ header and calls no Shaman:: leaf (the fixture builds on master as on the head); a
 * value a leaf reckons is typed in the scenario as a local helper quoting its source.
 */

namespace Harness
{
    namespace ShamanScenarios
    {
        /**
         * What the shaman proof scenarios share: a level 85 dwarf shaman with no talents, 3000 spell power (staged as an
         * item's spell power stat adds it: to every school's damage and to his healing), his spell crit taken to none by the
         * crit aura at -100, and a friend, a level 85 human mage, in his group a given distance from him (StageFriend), who
         * leaves it at the end (LeaveTheGroup). The steps are waits whose acts are in ReadOwn, so that a step may last as
         * long as its ticks need; Kept reads what an act kept.
         */
        class ShamanProofScenario : public StagedShamanScenario
        {
        public:
            ShamanProofScenario(char const* name, int order, char const* ownCategory)
                : StagedShamanScenario(name, order, ownCategory) {}

        protected:
            static constexpr int32 kSpellPower = 3000;         ///< the spell power staged on him
            static constexpr uint32 kFriendLevel = 85;
            static constexpr uint32 kSoothingRainsRankTwo = 16205;     ///< +50 percent to Healing Stream Totem's heal
            static constexpr uint32 kHealingStream = 5672;             ///< the totem's aura, which ticks every 2 s
            static constexpr uint32 kHealingStreamHeal = 52042;        ///< the heal each tick casts at each party member

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return std::vector<std::pair<uint32, uint32> >();
            }
            int32 SpellPower() const override { return kSpellPower; }

            /// The crit aura put on him at -100, so that no spell of his crits.
            void AfterStage(Player& p) override
            {
                int32 points = -kCritAuraPoints;
                p.CastCustomSpell(&p, kCritAura, &points, NULL, NULL, true);
                m_rec.Note("his spell crit taken to none by " + U(kCritAura) + " at -100: " + (p.HasAura(kCritAura) ? "held" : "not held"));
                m_rec.Note("his healing power " + std::to_string(p.SpellBaseHealingBonusDone(SPELL_SCHOOL_MASK_NATURE)) + ", spell power staged " +
                           std::to_string(kSpellPower));
            }

            /// The fingerprints of the crit aura and of `ids`, each as the totem table holds it, in the table's order.
            static std::vector<SpellPrint> PrintsFor(std::initializer_list<uint32> ids)
            {
                std::vector<SpellPrint> prints = TotemPrintsOf({ kCritAura });
                std::vector<SpellPrint> const more = TotemPrintsOf(ids);
                prints.insert(prints.end(), more.begin(), more.end());
                return prints;
            }

            /// What ReadOwn kept of step k under `name`; -2 when the step was not read.
            static int64 Kept(St const& st, uint32 k, char const* name)
            {
                if (k >= st.seen.size())
                {
                    return -2;
                }
                std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
                return i == st.seen[k].reads.end() ? -2 : i->second;
            }

            /// Whether every step of `st` ran and was read, and there are `steps` of them.
            static bool AllStepsRan(St const& st, size_t steps)
            {
                if (st.steps.size() != steps)
                {
                    return false;
                }
                bool ran = true;
                for (uint32 k = 0; k < steps; ++k)
                {
                    ran = ran && Kept(st, k, "ran") == 1 && Kept(st, k, "read") == 1;
                }
                return ran;
            }

            /// 1 when `unit` holds the aura `spell`, else 0.
            static int64 Holds(Unit const* unit, uint32 spell)
            {
                return unit && unit->HasAura(spell) ? 1 : 0;
            }

            /// The amount of `unit`'s aura of `spell` at effect `eff`; -9999 when it holds none (a holder of any caster).
            static int64 AmountOf(Unit* unit, uint32 spell, SpellEffectIndex eff)
            {
                Aura const* aura = unit ? unit->GetAura(spell, eff) : NULL;
                return aura ? int64(aura->GetModifier()->m_amount) : -9999;
            }

            /// `amounts` joined by `+`; `none` for no amount.
            static std::string Joined(std::vector<uint32> const& amounts)
            {
                std::string out;
                for (size_t i = 0; i < amounts.size(); ++i)
                {
                    out += (i ? "+" : "") + U(amounts[i]);
                }
                return out.empty() ? std::string("none") : out;
            }

            /// A level 85 human mage, `yards` from him on his +y side and in his group (an in-memory Group, linked by
            /// Player::SetGroup), at half health. Answers whether he was spawned.
            bool StageFriend(Player& p, float yards)
            {
                m_friend = ObjectGuid();
                m_group.reset(new Group());
                p.SetGroup(m_group.get(), 0);
                float const y = P0.y + yards;
                Player* friendPlayer = SpawnPlayer(P0.x, y, Ground(P0.x, y, P0.z), PlayerFacing(), CLASS_MAGE);
                if (!friendPlayer)
                {
                    return false;
                }
                m_friend = friendPlayer->GetObjectGuid();
                friendPlayer->SetLevel(kFriendLevel);
                friendPlayer->InitStatsForLevel(true);
                friendPlayer->SetGroup(m_group.get(), 0);
                friendPlayer->SetHealth(friendPlayer->GetMaxHealth() / 2);
                return true;
            }

            /// His friend; NULL when none was spawned.
            Player* Friend() const
            {
                return m_friend ? sPlayerRegistry.Find(m_friend) : NULL;
            }

            /// His friend's health set to half of his maximum again, as a step that follows a heal begins.
            void HalveFriend()
            {
                if (Player* friendPlayer = Friend())
                {
                    friendPlayer->SetHealth(friendPlayer->GetMaxHealth() / 2);
                }
            }

            /// He and the friend leave the group, which is deleted.
            void LeaveTheGroup(Player* p)
            {
                if (!m_group)
                {
                    return;
                }
                Player* friendPlayer = Friend();
                if (p && p->GetGroup() == m_group.get())
                {
                    p->SetGroup(NULL);
                }
                if (friendPlayer && friendPlayer->GetGroup() == m_group.get())
                {
                    friendPlayer->SetGroup(NULL);
                }
                m_group.reset();
                m_rec.Note("he and the friend left the group");
            }

            /// The amounts of the heals of `spell` that landed on `target` in step k's windows, in order (the heal log's
            /// amount: what the heal carried, before the overheal).
            std::vector<uint32> HealsOn(uint32 k, uint32 spell, ObjectGuid const& target) const
            {
                std::vector<uint32> amounts;
                std::vector<std::string> const windows = StepWindows(k);
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    Trace::SpellHealLog log;
                    if (packets[i].opcode == SMSG_SPELLHEALLOG && !packets[i].payload.empty() &&
                        std::find(windows.begin(), windows.end(), packets[i].window) != windows.end() &&
                        Trace::ReadSpellHealLog(&packets[i].payload[0], packets[i].payload.size(), log) &&
                        log.spell == spell && log.target == target.GetRawValue())
                    {
                        amounts.push_back(log.heal);
                    }
                }
                return amounts;
            }

            /// What he heals for with Healing Stream Totem's base `base` (the client text's $5672m1+($SP*0.0827)): the
            /// base plus 0.0827 of his nature healing power (5672 effect 0's coefficient; the client's spell scaling
            /// is 1 at his level 85), with his healing-done percents on the friend on the sum
            /// (Unit::SpellHealingBonusDone for 5672, which reads no coefficient of its own for a periodic trigger).
            static int64 TickWith(Player& p, Unit* friendUnit, int32 base)
            {
                SpellEntry const* stream = sSpellStore.LookupEntry(kHealingStream);
                SpellEffectEntry const* effect = stream ? stream->GetSpellEffect(EFFECT_INDEX_0) : NULL;
                if (!effect || !friendUnit)
                {
                    return -1;
                }
                int32 const share = int32(p.SpellBaseHealingBonusDone(SPELL_SCHOOL_MASK_NATURE) * effect->EffectBonusCoefficient);
                return int64(p.SpellHealingBonusDone(friendUnit, stream, base + share, HEAL));
            }

            /// The weapon he swings with in his main hand (the one a start outfit puts there, or the one GiveItem puts there
            /// when the outfit gave none); NULL for none.
            Item* MainHandWeapon(Player& p)
            {
                Item* weapon = p.GetWeaponForAttack(BASE_ATTACK, true, true);
                return weapon ? weapon : GiveItem(&p, kWornMace);
            }

            /// `item` enchanted by the weapon imbue `imbue` (Flametongue Weapon, Windfury Weapon, Rockbiter Weapon,
            /// Earthliving Weapon: an ENCHANT_ITEM_TEMPORARY spell): a triggered cast of the spell with the item as its
            /// target, through the cast pipeline as the client's cast at the weapon goes, without the spellbook's checks.
            /// Answers whether the cast was started.
            bool Imbue(Player& p, Item* item, uint32 imbue)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(imbue);
                if (!info || !item)
                {
                    return false;
                }
                SpellCastTargets targets;
                targets.setItemTarget(item);
                Spell* spell = new Spell(&p, info, true, p.GetObjectGuid(), NULL);
                spell->SpellStart(&targets, NULL);
                return true;
            }

            /// The temporary enchantment of `item`; 0 for none.
            static int64 TemporaryEnchantOf(Item const* item)
            {
                return item ? int64(item->GetEnchantmentId(TEMP_ENCHANTMENT_SLOT)) : 0;
            }

            /// How many of `spells` are `spell`.
            static uint32 CountOf(std::vector<uint32> const& spells, uint32 spell)
            {
                return uint32(std::count(spells.begin(), spells.end(), spell));
            }

            /// One damage log of his, as the log reader gives it: the damage, whether it crit, what was absorbed and resisted.
            struct HitLog
            {
                uint32 damage = 0;
                bool crit = false;
                uint32 absorbed = 0;
                uint32 resisted = 0;
            };

            /// The damage logs of `spell` he dealt in step k's windows, in order.
            std::vector<HitLog> HitLogsOf(uint32 k, uint32 spell) const
            {
                std::vector<HitLog> hits;
                std::string const head = "hit self.hit." + U(spell) + "=";
                std::vector<std::string> const windows = StepWindows(k);
                for (size_t w = 0; w < windows.size(); ++w)
                {
                    std::vector<Recorder::Seen const*> logs = m_rec.SeenIn(windows[w], SMSG_SPELLNONMELEEDAMAGELOG);
                    for (size_t i = 0; i < logs.size(); ++i)
                    {
                        if (logs[i]->payload.empty())
                        {
                            continue;
                        }
                        std::vector<std::string> const fields = Trace::CombatLogFields(SMSG_SPELLNONMELEEDAMAGELOG, &logs[i]->payload[0],
                                                                                       logs[i]->payload.size(), m_rec.Roles());
                        unsigned damage = 0, crit = 0, absorbed = 0, resisted = 0;
                        if (fields.size() == 1 && fields[0].compare(0, head.size(), head) == 0 &&
                            sscanf(fields[0].c_str() + head.size(), "%u/%u/%u/%u", &damage, &crit, &absorbed, &resisted) == 4)
                        {
                            HitLog hit;
                            hit.damage = damage;
                            hit.crit = crit != 0;
                            hit.absorbed = absorbed;
                            hit.resisted = resisted;
                            hits.push_back(hit);
                        }
                    }
                }
                return hits;
            }

            static constexpr uint32 kWornMace = 36;                    ///< the main-hand weapon of a dwarf shaman's start outfit (speed 1.9)

            ObjectGuid m_friend;
            std::unique_ptr<Group> m_group;     ///< the group he and the friend are linked to; never stored
        };
    }
}

#endif
