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

#include "Harness/StagedShamanScenario.h"
#include "Opcodes.h"
#include "data/hooks/GameConfig.h"
#include "entities/player/PlayerRegistry.h"
#include "entities/player/inventory/InventoryMgr.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"
#include "entities/unit/UnitCasting.h"
#include "social/groups/Group.h"
#include "spells/data/SpellMgr.h"
#include "spells/pipeline/Spell.h"

#include <algorithm>
#include <climits>
#include <cmath>
#include <cstdint>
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
         * The arithmetic of a scaled effect, as UnitCombat::CalculateSpellDamage reckons it (Unit.cpp, the scaling branch), kept apart
         * from any unit so that a unit test can work it by hand against the client's numbers: the table's value at the
         * caster's level, cut by the spell's cast-time rule and its nerf rule below their levels (neither reaches level 85);
         * the effect's base the integer of the coefficient times it, and the spread the integer of that times the variance; the
         * engine rolls `irand(-spread, spread) / 2` on the base, so the base runs from `low` to `high`.
         */
        struct ScaledEnds
        {
            int32 points = 0;       ///< the integer base
            int32 spread = 0;       ///< the integer variance term
            int32 low = 0;          ///< the lowest roll: points + (-spread) / 2
            int32 high = 0;         ///< the highest roll: points + spread / 2
        };

        /// The table value `table` of the engine's scaling at `level`, with the spell's cast-time rule and nerf rule applied.
        inline float ScaleAtLevel(float table, int32 castTimeMin, int32 castTimeMax, int32 castTimeMaxLevel, float nerfFactor,
                                  int32 nerfMaxLevel, int32 level)
        {
            float scale = table;
            if (castTimeMax > 0 && castTimeMaxLevel > level)
            {
                scale *= float(castTimeMin + float(level - 1) * (castTimeMax - castTimeMin) / (castTimeMaxLevel - 1)) / float(castTimeMax);
            }
            if (nerfMaxLevel > level)
            {
                scale *= (1.0f - nerfFactor) * (level - 1) / (nerfMaxLevel - 1) + nerfFactor;
            }
            return scale;
        }

        /// The ends of an effect with coefficient `coefficient` and variance `variance` at the scale `scale`.
        inline ScaledEnds ScaledEndsOf(float coefficient, float variance, float scale)
        {
            ScaledEnds ends;
            ends.points = int32(coefficient * scale);
            ends.spread = int32(coefficient * scale * variance);
            ends.low = ends.points + (-ends.spread) / 2;
            ends.high = ends.points + ends.spread / 2;
            return ends;
        }

        /// The ends of an aura effect (a tick of a damage or heal over time) with coefficient `coefficient` and
        /// variance `variance` at the scale `scale`: the base is the nearest whole number of the scaled value, a half
        /// away from zero, where ScaledEndsOf cuts it (CW16: the retail server's rule for an aura's amount, as the
        /// engine's Combat::ScaledAuraPoints gives it, typed here so that the scenarios build on a tree without it);
        /// the spread is the same.
        inline ScaledEnds ScaledAuraEndsOf(float coefficient, float variance, float scale)
        {
            ScaledEnds ends = ScaledEndsOf(coefficient, variance, scale);
            ends.points = int32(std::round(coefficient * scale));
            ends.low = ends.points + (-ends.spread) / 2;
            ends.high = ends.points + ends.spread / 2;
            return ends;
        }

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
                m_rec.Note("his spell crit taken to none by " + U(kCritAura) + " at -100: " + (p.Auras().HasAura(kCritAura) ? "held" : "not held"));
                m_rec.Note("his healing power " + std::to_string(p.Combat().SpellBaseHealingBonusDone(SPELL_SCHOOL_MASK_NATURE)) + ", spell power staged " +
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
                return unit && unit->Auras().HasAura(spell) ? 1 : 0;
            }

            /// The amount of `unit`'s aura of `spell` at effect `eff`; -9999 when it holds none (a holder of any caster).
            static int64 AmountOf(Unit* unit, uint32 spell, SpellEffectIndex eff)
            {
                Aura const* aura = unit ? unit->Auras().GetAura(spell, eff) : NULL;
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
            /// (UnitCombat::SpellHealingBonusDone for 5672, which reads no coefficient of its own for a periodic
            /// trigger).
            static int64 TickWith(Player& p, Unit* friendUnit, int32 base)
            {
                SpellEntry const* stream = sSpellStore.LookupEntry(kHealingStream);
                SpellEffectEntry const* effect = stream ? stream->GetSpellEffect(EFFECT_INDEX_0) : NULL;
                if (!effect || !friendUnit)
                {
                    return -1;
                }
                int32 const share = int32(p.Combat().SpellBaseHealingBonusDone(SPELL_SCHOOL_MASK_NATURE) * effect->EffectBonusCoefficient);
                return int64(p.Combat().SpellHealingBonusDone(friendUnit, stream, base + share, HEAL));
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

            /// One damage log of a spell, whoever dealt it (a totem's bolt is the totem's): the amount, what was absorbed and
            /// resisted, whether it crit, and who dealt it and took it.
            struct DamageLog
            {
                uint32 damage = 0;
                uint32 absorbed = 0;
                uint32 resisted = 0;
                bool crit = false;
                uint64 attacker = 0;
                uint64 target = 0;
            };

            /// The damage logs of `spell`, from anyone, in step k's windows, in order.
            std::vector<DamageLog> DamageLogsOf(uint32 k, uint32 spell) const
            {
                std::vector<DamageLog> logs;
                std::vector<std::string> const windows = StepWindows(k);
                for (size_t w = 0; w < windows.size(); ++w)
                {
                    std::vector<Recorder::Seen const*> seen = m_rec.SeenIn(windows[w], SMSG_SPELLNONMELEEDAMAGELOG);
                    for (size_t i = 0; i < seen.size(); ++i)
                    {
                        Trace::SpellDamageLog log;
                        if (seen[i]->payload.empty() || !Trace::ReadSpellDamageLog(&seen[i]->payload[0], seen[i]->payload.size(), log) || log.spell != spell)
                        {
                            continue;
                        }
                        DamageLog entry;
                        entry.damage = log.damage;
                        entry.absorbed = log.absorb;
                        entry.resisted = log.resist;
                        entry.crit = (log.hitInfo & 0x2) != 0;
                        entry.attacker = log.attacker;
                        entry.target = log.target;
                        logs.push_back(entry);
                    }
                }
                return logs;
            }

            /// The lowest and the highest amount a damage effect of `spell` gives before a crit, as the engine reckons it:
            /// the ends of the scaled effect `eff` (ScaledEndsOf at his level), his spell modifiers of all effects and of that
            /// effect on both, then UnitCombat::SpellDamageBonusDone on `target` (the engine's own spell power term, percents and
            /// truncation) for a direct hit or a tick (`type`); a tick's base is the nearest whole number
            /// (ScaledAuraEndsOf). `known` is false when the effect is not a scaled one. No roll is drawn: the ends are
            /// worked, not sampled, so the seeded stream is left alone.
            struct DamageBand
            {
                bool known = false;
                int64 low = 0;
                int64 high = 0;
                int32 points = 0;       ///< the effect's integer base, before his modifiers
                int32 spread = 0;
            };

            static DamageBand DamageBandOf(Player& p, Unit& target, uint32 spell, SpellEffectIndex eff, DamageEffectType type)
            {
                DamageBand band;
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                SpellScalingEntry const* scaling = info ? info->GetSpellScaling() : NULL;
                if (!scaling || !scaling->IsScalableEffect(eff))
                {
                    return band;
                }
                uint32 const level = p.getLevel();
                uint32 const row = int32(scaling->Class) == -1 ? uint32(MAX_CLASSES - 1) : scaling->Class - 1;
                GtSpellScalingEntry const* gt = sGtSpellScalingStore.LookupEntry(row * GT_MAX_LEVEL + level - 1);
                if (!gt)
                {
                    return band;
                }
                float const scale = ScaleAtLevel(gt->value, int32(scaling->CastTimeMin), int32(scaling->CastTimeMax), int32(scaling->CastTimeMaxLevel),
                                                 scaling->NerfFactor, int32(scaling->NerfMaxLevel), int32(level));
                ScaledEnds const ends = type == DOT ? ScaledAuraEndsOf(scaling->Coefficient[eff], scaling->Variance[eff], scale)
                                                    : ScaledEndsOf(scaling->Coefficient[eff], scaling->Variance[eff], scale);
                int32 low = ends.low;
                int32 high = ends.high;
                if (SpellModMgr* mods = p.GetSpellMods())
                {
                    SpellModOp const effectOp = eff == EFFECT_INDEX_0 ? SPELLMOD_EFFECT1 : (eff == EFFECT_INDEX_1 ? SPELLMOD_EFFECT2 : SPELLMOD_EFFECT3);
                    mods->ApplySpellMod(spell, SPELLMOD_ALL_EFFECTS, low);
                    mods->ApplySpellMod(spell, effectOp, low);
                    mods->ApplySpellMod(spell, SPELLMOD_ALL_EFFECTS, high);
                    mods->ApplySpellMod(spell, effectOp, high);
                }
                band.points = ends.points;
                band.spread = ends.spread;
                band.low = int64(p.Combat().SpellDamageBonusDone(&target, info, uint32(std::max(low, 0)), type));
                band.high = int64(p.Combat().SpellDamageBonusDone(&target, info, uint32(std::max(high, 0)), type));
                band.known = true;
                return band;
            }

            /// Whether `amount` lies in [low, high] with the room a float truncation leaves: 3 points and a third of a percent.
            static bool WithinBand(int64 amount, int64 low, int64 high)
            {
                return low > 0 && high >= low && amount + 3 + low / 300 >= low && amount <= high + 3 + high / 300;
            }

            /// The cost of `spell` by the client's rule: its percent of his base mana, truncated, before any modifier.
            static int64 CostRuleOf(Player& p, uint32 spell)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                return info ? int64(info->GetManaCostPercentage()) * int64(p.GetCreateMana()) / 100 : -1;
            }

            /// The cost of `spell` the engine reckons for him at a cast: Spell::CalculatePowerCost, then his cost modifiers
            /// (SPELLMOD_COST). The engine applies those only when a cast hands itself in (SpellChecks.cpp, "Apply cost mod
            /// by spell"), so a probe without a Spell applies them here, as 1684 and 1738 do. The step the engine takes after
            /// the modifiers (SPELL_ATTR_LEVEL_DAMAGE_CALCULATION) is not repeated: no shaman-family spell of the 4.3.4
            /// client data carries it.
            static int64 CostEngineOf(Player& p, uint32 spell)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                if (!info)
                {
                    return -1;
                }
                int32 cost = int32(Spell::CalculatePowerCost(info, &p));
                if (SpellModMgr* mods = p.GetSpellMods())
                {
                    mods->ApplySpellMod(spell, SPELLMOD_COST, cost);
                }
                return int64(cost);
            }

            /// The casting time of `spell` by the client's rule: the SpellScaling cast time at his level (the data's cast time
            /// below it), through his casting-time modifiers, times his cast speed, as SMSG_SPELL_START tells it.
            static int64 CastTimeOf(Player& p, uint32 spell)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                SpellScalingEntry const* scaling = info ? info->GetSpellScaling() : NULL;
                if (!info)
                {
                    return -1;
                }
                int32 time = scaling && p.getLevel() >= uint32(scaling->CastTimeMaxLevel) ? int32(scaling->CastTimeMax) : int32(GetSpellCastTime(info));
                if (SpellModMgr* mods = p.GetSpellMods())
                {
                    mods->ApplySpellMod(spell, SPELLMOD_CASTING_TIME, time);
                }
                return int64(float(std::max(time, 0)) * p.GetFloatValue(UNIT_MOD_CAST_SPEED));
            }

            /// The mana one call of Player::Regenerate gives him, by his regeneration modifier of his combat state times the
            /// mana rate times 2, truncated; 0 under a natural-regeneration stop (a cast's fall is read past it, as 1738 does).
            static int64 RegenTickOf(Player& p)
            {
                if (p.Auras().HasAuraType(SPELL_AURA_STOP_NATURAL_MANA_REGEN))
                {
                    return 0;
                }
                float const flat = p.GetFloatValue(p.IsInCombat() ? UNIT_FIELD_POWER_REGEN_INTERRUPTED_FLAT_MODIFIER : UNIT_FIELD_POWER_REGEN_FLAT_MODIFIER);
                return int64(uint32(flat * sGameConfig.getConfig(CONFIG_FLOAT_RATE_POWER_MANA) * 2.0f));
            }

            /// The line of a kit: `<name>=<ok|off>,keys=<good>/<all>,off=<the failed keys joined by +, or ->` and the verdict's
            /// text. OK when every key holds.
            static std::string KitLine(char const* name, std::vector<std::pair<std::string, bool> > const& keys, std::string const& detail)
            {
                uint32 good = 0;
                std::string off;
                for (size_t i = 0; i < keys.size(); ++i)
                {
                    if (keys[i].second)
                    {
                        ++good;
                    }
                    else
                    {
                        off += (off.empty() ? "" : "+") + keys[i].first;
                    }
                }
                bool const ok = good == keys.size();
                return std::string(name) + "=" + (ok ? "ok" : "off") + ",keys=" + U(good) + "/" + U(uint32(keys.size())) + ",off=" + (off.empty() ? "-" : off) +
                       (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

            static constexpr uint32 kWornMace = 36;                    ///< the main-hand weapon of a dwarf shaman's start outfit (speed 1.9)

            ObjectGuid m_friend;
            std::unique_ptr<Group> m_group;     ///< the group he and the friend are linked to; never stored
        };

        /**
         * What the Elemental scenarios share: the proof scenario's shaman with one point in the Elemental tree (Acuity, the
         * tree's first talent, which makes it his primary tree and adds 1 percent to his spell crit), Precision (13843,
         * +6 percent spell hit) put on him by call so that no spell of his misses a level 85 Camel, and his spell crit kept
         * at -100 for a cast that must not crit (the crit aura at +100 for one that must: SetCrit). The acts are his
         * triggered casts (a triggered cast with no triggering aura starts procs and has a cast's end, as a cast does), each
         * in the act of a wait step; what an act did is read in the act of the step after it, where the hits have landed.
         * Every spell and aura id the Elemental scenarios name is typed here once, as the client's data gives it.
         */
        class ElementalProofScenario : public ShamanProofScenario
        {
        public:
            ElementalProofScenario(char const* name, int order, char const* ownCategory)
                : ShamanProofScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kAcuityTalent = 11218;             ///< the Elemental tree's first talent (rank spells 17485, 17486)
            static constexpr uint32 kPrecision = 13843;                ///< +6% spell hit
            static constexpr uint32 kLightningShieldAura = 324;        ///< 3 charges; its proc casts 26364
            static constexpr uint32 kLightningBolt = 403;
            static constexpr uint32 kChainLightning = 421;
            static constexpr uint32 kLavaBurstSpell = 51505;
            static constexpr uint32 kEarthquakeSpell = 61882;
            static constexpr uint32 kElementalFocusAura = 16164;       ///< triggers Clearcasting on a crit of its row
            static constexpr uint32 kClearcastingAura = 16246;         ///< 2 charges: -40% mana cost, the Oath's damage
            static constexpr uint32 kOathRankOne = 51466;              ///< effect 1: 5 percent
            static constexpr uint32 kOathRankTwo = 51470;              ///< effect 1: 10 percent
            static constexpr uint32 kRollingThunderRankTwo = 88764;    ///< 60 percent; effect 0 holds the cap, 9
            static constexpr uint32 kRollingThunderMana = 88765;       ///< the 2 percent mana restore a proc casts
            static constexpr uint32 kOverloadMastery = 77222;          ///< the Elemental mastery: effect 0 holds the overload chance
            static constexpr uint32 kMasteryPassiveSpell = 86478;      ///< the shaman's Mastery passive, which the stage does not teach
            static constexpr uint32 kBoltCopy = 45284;
            static constexpr uint32 kChainCopy = 45297;
            static constexpr int32 kMasteryRatingStaged = 8000;        ///< 44 points at 179.28 a point, 2.0 x (8 + 44) = 104 percent

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return { { kAcuityTalent, 0 } };
            }
            int32 NonCritAuraPoints() const override { return -kCritAuraPoints; }

            /// His spell crit set to certain (`crit`) or to none, by taking the crit aura off him and putting it back at the
            /// points the wanted side needs.
            static void SetCrit(Player& p, bool crit)
            {
                p.Auras().RemoveAurasDueToSpell(kCritAura);
                int32 points = crit ? kCritAuraPoints : -kCritAuraPoints;
                p.CastCustomSpell(&p, kCritAura, &points, NULL, NULL, true);
            }

            /// Precision put on him by call when he does not hold it.
            static void PutPrecision(Player& p)
            {
                if (!p.Auras().HasAura(kPrecision))
                {
                    PutAura(&p, kPrecision, &p);
                }
            }

            /// His mana set to half its maximum, so that a restore of it is never held back by a full bar.
            static void HalfMana(Player& p)
            {
                p.SetPower(POWER_MANA, p.GetMaxPower(POWER_MANA) / 2);
            }

            /// The charges of the holder of `spell` on `unit`; 0 for none.
            static int64 ElementalChargesOf(Unit* unit, uint32 spell)
            {
                SpellAuraHolder* holder = unit ? unit->Auras().GetSpellAuraHolder(spell) : NULL;
                return holder ? int64(holder->GetAuraCharges()) : 0;
            }

            /// How many SMSG_SPELLENERGIZELOG packets of `spell` landed in the windows of steps `from` to `to`, both 0-based
            /// and inclusive.
            uint32 EnergizesIn(uint32 from, uint32 to, uint32 spell) const
            {
                uint32 count = 0;
                for (uint32 k = from; k <= to; ++k)
                {
                    std::string const amounts = EnergizeAmounts(k, spell);
                    if (!amounts.empty())
                    {
                        count += 1 + uint32(std::count(amounts.begin(), amounts.end(), '+'));
                    }
                }
                return count;
            }

            /// How many damage logs of `spell` he dealt in the windows of steps `from` to `to`, both 0-based and inclusive.
            uint32 HitsIn(uint32 from, uint32 to, uint32 spell) const
            {
                uint32 count = 0;
                for (uint32 k = from; k <= to; ++k)
                {
                    count += uint32(HitLogsOf(k, spell).size());
                }
                return count;
            }

            /// His Elemental mastery put on by call: the Elemental overload (77222) and the Mastery passive (86478) learned,
            /// then `rating` mastery rating added, which reckons his mastery and the overload's chance again.
            static void StageElementalMastery(Player& p, int32 rating)
            {
                p.learnSpell(kOverloadMastery, false);
                p.learnSpell(kMasteryPassiveSpell, false);
                p.ApplyRatingMod(CR_MASTERY, rating, true);
            }
        };

        /**
         * What the Enhancement scenarios share: the proof scenario's shaman with one point in the Enhancement tree (Focused
         * Strikes rank 1, 77536, the tree's first talent: it makes Enhancement his primary tree, and LearnTalent then teaches
         * the mastery 77223 and the primary spells 60103, 30814, 86629 and 51522), Stormstrike and Primal Strike learnt by
         * call, and a hit and an expertise rating that keep his melee from missing, being dodged or parried to a few
         * percent. A melee ability still rolls, under the seeded RNG: a scenario judges the hits that landed (the damage
         * log) and counts procs, never one roll. Every scenario on this stage prints the holders the stage puts on him
         * (StageHolderPrints: 77223, 51522 with 63375, 30814, 86629, 77536) beside the crit aura and what it stages. His
         * acts are his triggered casts, each in the act of a wait step; what an act did is read in the windows of its step.
         * Under Mental Quickness (30814) his spell power follows his attack power, so a judge reads his spell power, his
         * attack power and his weapons' damage from him by call and never from the stage's constants.
         */
        class EnhancementProofScenario : public ShamanProofScenario
        {
        public:
            EnhancementProofScenario(char const* name, int order, char const* ownCategory)
                : ShamanProofScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kFocusedStrikesTalent = 5560;      ///< the Enhancement tree's first talent (rank spells 77536, 77537, 77538)
            static constexpr uint32 kStormstrike = 17364;              ///< the talent spell: its effects trigger the two weapon hits
            static constexpr uint32 kStormstrikeMainHit = 32175;
            static constexpr uint32 kStormstrikeOffHit = 32176;
            static constexpr uint32 kPrimalStrike = 73899;
            static constexpr uint32 kLavaLash = 60103;
            static constexpr uint32 kLightningShield = 324;            ///< 3 charges; its proc casts 26364
            static constexpr uint32 kLightningShieldOrb = 26364;
            static constexpr uint32 kStaticShockRankThree = 51527;     ///< 45 percent
            static constexpr uint32 kPrecisionAura = 13843;            ///< +6 percent spell hit
            static constexpr int32 kMeleeHitRating = 3000;             ///< staged melee hit rating
            static constexpr int32 kExpertiseRating = 6000;            ///< staged expertise rating
            static constexpr uint32 kOffHandMace = 852;                ///< a one-handed mace, delay 1900 ms: INVTYPE_WEAPON, so it fits the off hand

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return { { kFocusedStrikesTalent, 0 } };
            }
            std::vector<uint32> Spells() const override { return { kStormstrike, kPrimalStrike }; }

            /// The crit aura of the proof scenario, and the melee hit and expertise ratings added by call.
            void AfterStage(Player& p) override
            {
                ShamanProofScenario::AfterStage(p);
                p.ApplyRatingMod(CR_HIT_MELEE, kMeleeHitRating, true);
                p.ApplyRatingMod(CR_EXPERTISE, kExpertiseRating, true);
                m_rec.Note("his melee hit rating " + U(kMeleeHitRating) + " and expertise rating " + U(kExpertiseRating) + " added by call");
            }

            /// The fingerprints of what the stage puts on him: the mastery (77223), Primal Wisdom's passive (51522) and its
            /// energize (63375), Mental Quickness (30814), Dual Wield (86629) and Focused Strikes (77536), as prints.py
            /// writes them from the client data. A scenario on this stage appends them to its Prints().
            static std::vector<SpellPrint> const& StageHolderPrints()
            {
                static std::vector<SpellPrint> const prints =
                {
                    // 77223: 49 fields, fnv 82c5248e
                    { 77223, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBonusCoefficient", 1075838976 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10652 }, { "eff0.EffectSpellClassMask.Flags", 1125918966286 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 250 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 51522: 49 fields, fnv af37ad53
                    { 51522, { { "eff0.present", 1 }, { "eff0.Effect", 22 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 6 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 42 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 11 }, { "eff1.EffectSpellClassMask.Flags", 68719476736 }, { "eff1.EffectTriggerSpell", 63375 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 63375: 26 fields, fnv a564a475
                    { 63375, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 30814: 49 fields, fnv f26ec279
                    { 30814, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 366 }, { "eff0.EffectBasePoints", 55 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.EffectMiscValue_1", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", -75 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 14 }, { "eff2.EffectSpellClassMask.Flags", 290583400158232 }, { "eff2.EffectSpellClassMask.Flags2", 536871936 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                    // 86629: 72 fields, fnv f3622fae
                    { 86629, { { "eff0.present", 1 }, { "eff0.Effect", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 54 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 22 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectDieSides", 6 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                    // 77536: 26 fields, fnv fb8cacc2
                    { 77536, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags2", 135168 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
                return prints;
            }

            /// The fingerprints of the proof scenario's crit aura and of `ids` (PrintsFor), then the stage's holders.
            static std::vector<SpellPrint> EnhancementPrintsFor(std::initializer_list<uint32> ids)
            {
                std::vector<SpellPrint> prints = PrintsFor(ids);
                prints.insert(prints.end(), StageHolderPrints().begin(), StageHolderPrints().end());
                return prints;
            }

            /// His off hand taken as the stage wants it: Dual Wield (86629) lets him dual wield (by call when the learnt
            /// passive did not), what the start outfit holds in the off hand (the dwarf's shield) is destroyed and a mace
            /// takes the slot. Answers the off-hand weapon; NULL when none holds. `shieldEntry` is the entry of what was
            /// there (0 for nothing), so that a scenario can put it back.
            Item* OffHandWeapon(Player& p, uint32& shieldEntry)
            {
                shieldEntry = 0;
                if (!p.CanDualWield())
                {
                    p.SetCanDualWield(true);
                }
                if (Item* held = p.GetInventoryMgr().GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_OFFHAND))
                {
                    shieldEntry = held->GetEntry();
                    m_rec.Note("his off hand holds " + U(held->GetEntry()) + ": it goes, so that the mace takes the slot");
                    p.DestroyItem(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_OFFHAND, true);
                }
                GiveItem(&p, kOffHandMace);
                return p.GetWeaponForAttack(OFF_ATTACK, true, true);
            }

            /// The off-hand item taken off him, destroyed.
            static void TakeOffHandOff(Player& p)
            {
                if (p.GetInventoryMgr().GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_OFFHAND))
                {
                    p.DestroyItem(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_OFFHAND, true);
                }
            }

            /// The cooldowns of his three strikes taken off him by call (Stormstrike and Primal Strike share a category).
            static void ClearStrikeCooldowns(Player& p)
            {
                p.Casting().RemoveSpellCooldown(kStormstrike, true);
                p.Casting().RemoveSpellCooldown(kPrimalStrike, true);
                p.Casting().RemoveSpellCooldown(kLavaLash, true);
            }

            /// Precision put on him by call when he does not hold it, so that no spell of his misses a level 85 Camel.
            static void PutPrecision(Player& p)
            {
                if (!p.Auras().HasAura(kPrecisionAura))
                {
                    PutAura(&p, kPrecisionAura, &p);
                }
            }

            /// The charges of the holder of `spell` on `unit`; 0 for none.
            static int64 ChargesOf(Unit* unit, uint32 spell)
            {
                SpellAuraHolder* holder = unit ? unit->Auras().GetSpellAuraHolder(spell) : NULL;
                return holder ? int64(holder->GetAuraCharges()) : 0;
            }

            /// His spell crit set to certain (`crit`) or to none, by taking the crit aura off him and putting it back at the points the
            /// wanted side needs (the Elemental stage's helper, for the crit-fed keys of the Enhancement kits: a Lightning Bolt crit).
            static void SetCrit(Player& p, bool crit)
            {
                p.Auras().RemoveAurasDueToSpell(kCritAura);
                int32 points = crit ? kCritAuraPoints : -kCritAuraPoints;
                p.CastCustomSpell(&p, kCritAura, &points, NULL, NULL, true);
            }
        };

        /**
         * What the Restoration scenarios share: the proof scenario's shaman with one point in the Restoration tree (Tidal
         * Focus rank 1, 16179, the tree's first talent: it makes Restoration his primary tree, and LearnTalent then teaches
         * the mastery 77226 and the primary spells 974, 16213 and 95862), the Mastery passive (86478) learnt by call and a
         * mastery rating added, so that Deep Healing has points to read. A scenario here judges a heal by the heal log (the
         * amount before the overheal, with its caster and its crit flag), never by a unit's health, and reads his Nature
         * healing power, his mastery points and a unit's health and maximum in the act that heals, never a stage constant.
         * Every scenario on this stage prints the holders the stage puts on him (StageHolderPrints: 16213, 77226, 95862,
         * 16179) beside the crit aura and what it stages. His heals are triggered casts, each in the act of a wait step;
         * what an act did is read in the windows of its step. A cooldown the harness's stepped clock never runs out is
         * taken off by call, with a note.
         */
        class RestorationProofScenario : public ShamanProofScenario
        {
        public:
            RestorationProofScenario(char const* name, int order, char const* ownCategory)
                : ShamanProofScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kTidalFocusTalent = 593;           ///< the Restoration tree's first talent (rank spells 16179, 16214, 16215)
            static constexpr uint32 kMasteryPassiveSpell = 86478;      ///< the shaman's Mastery passive, which the stage does not teach
            static constexpr int32 kMasteryRatingStaged = 1000;        ///< mastery rating added by call
            static constexpr uint32 kEarthShield = 974;                ///< 9 charges; its proc casts 379 at the holder
            static constexpr uint32 kEarthShieldHeal = 379;
            static constexpr uint32 kGlyphOfEarthShield = 63279;       ///< effect 0: 20 percent
            static constexpr uint32 kNaturesBlessingRankThree = 30869; ///< effect 0: 18 percent
            static constexpr uint32 kHealingWave = 331;
            static constexpr uint32 kHealingSurge = 8004;
            static constexpr uint32 kChainHealSpell = 1064;
            static constexpr uint32 kRiptide = 61295;
            static constexpr uint32 kGreaterHealingWave = 77472;
            static constexpr uint32 kUnleashElementsSpell = 73680;
            static constexpr uint32 kUnleashLifeSpell = 73685;
            static constexpr uint32 kEarthlivingWeaponSpell = 51730;
            static constexpr uint32 kNatureSchool = 8;                 ///< the heals' school mask

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return { { kTidalFocusTalent, 0 } };
            }
            int32 MasteryRating() const override { return kMasteryRatingStaged; }
            bool Heals() const override { return true; }

            /// The crit aura of the proof scenario, and the Mastery passive learnt by call.
            void AfterStage(Player& p) override
            {
                ShamanProofScenario::AfterStage(p);
                p.learnSpell(kMasteryPassiveSpell, false);
                m_rec.Note("his Mastery passive " + U(kMasteryPassiveSpell) + " learnt by call; mastery rating " + U(kMasteryRatingStaged) +
                           " staged, his mastery " + std::to_string(p.GetFloatValue(PLAYER_MASTERY)));
            }

            /// The fingerprints of what the stage puts on him: Purification (16213), Deep Healing (77226), Meditation
            /// (95862) and Tidal Focus (16179), as prints.py writes them from the client data. A scenario on this stage
            /// appends them to its Prints().
            static std::vector<SpellPrint> const& StageHolderPrints()
            {
                static std::vector<SpellPrint> const prints =
                {
                    // 16213: 72 fields, fnv 9f786ec5
                    { 16213, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 448 }, { "eff0.EffectSpellClassMask.Flags2", 8716304 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 22 }, { "eff1.EffectSpellClassMask.Flags", 2251799813685248 }, { "eff1.EffectSpellClassMask.Flags2", 16 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 107 }, { "eff2.EffectBasePoints", -500 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 10 }, { "eff2.EffectSpellClassMask.Flags", 64 }, { "eff2.EffectSpellClassMask.Flags2", 65536 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                    // 77226: 49 fields, fnv 31d354c9
                    { 77226, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 354 }, { "eff0.EffectBonusCoefficient", 1077936128 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectSpellClassMask.Flags", 2251799813824960 }, { "eff0.EffectSpellClassMask.Flags2", 2156200016 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 300 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 95862: 26 fields, fnv 09f03e36
                    { 95862, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 134 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 16179: 26 fields, fnv 3ee8bded
                    { 16179, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -2 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 4398046511552 }, { "eff0.EffectSpellClassMask.Flags2", 1114128 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
                return prints;
            }

            /// The fingerprints of the proof scenario's crit aura and of `ids` (PrintsFor), then the stage's holders.
            static std::vector<SpellPrint> RestorationPrintsFor(std::initializer_list<uint32> ids)
            {
                std::vector<SpellPrint> prints = PrintsFor(ids);
                prints.insert(prints.end(), StageHolderPrints().begin(), StageHolderPrints().end());
                return prints;
            }

            /// One heal log: what the heal carried before the overheal, the overheal, whether it crit, and its caster.
            struct HealLog
            {
                uint32 heal = 0;
                uint32 overheal = 0;
                bool crit = false;
                uint64 caster = 0;
            };

            /// The heal logs of `spell` that landed on `target` in step k's windows, in order.
            std::vector<HealLog> HealLogsOf(uint32 k, uint32 spell, ObjectGuid const& target) const
            {
                std::vector<HealLog> logs;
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
                        HealLog entry;
                        entry.heal = log.heal;
                        entry.overheal = log.overheal;
                        entry.crit = log.critical != 0;
                        entry.caster = log.caster;
                        logs.push_back(entry);
                    }
                }
                return logs;
            }

            /// The charges of the holder of `spell` on `unit`; 0 for none.
            static int64 ChargesOfHolder(Unit* unit, uint32 spell)
            {
                SpellAuraHolder* holder = unit ? unit->Auras().GetSpellAuraHolder(spell) : NULL;
                return holder ? int64(holder->GetAuraCharges()) : 0;
            }

            /// A level 85 human mage, `yards` from him on his +y side and in his group (the one StageFriend made, an
            /// in-memory Group linked by Player::SetGroup), at half health. Answers the spawned player; NULL when none was
            /// spawned.
            Player* StageSecondFriend(float yards)
            {
                float const y = P0.y + yards;
                float const x = P0.x;
                Player* second = SpawnPlayer(x, y, Ground(x, y, P0.z), PlayerFacing(), CLASS_MAGE);
                if (!second)
                {
                    return NULL;
                }
                second->SetLevel(kFriendLevel);
                second->InitStatsForLevel(true);
                second->SetGroup(m_group.get(), 0);
                second->SetHealth(second->GetMaxHealth() / 2);
                return second;
            }

            /// `unit`'s health set to half of its maximum.
            static void HalveHealth(Unit* unit)
            {
                if (unit)
                {
                    unit->SetHealth(unit->GetMaxHealth() / 2);
                }
            }

            /// His spell crit set to certain (`crit`) or to none, by taking the crit aura off him and putting it back at the
            /// points the wanted side needs (as the Elemental stage's SetCrit does).
            static void SetCrit(Player& p, bool crit)
            {
                p.Auras().RemoveAurasDueToSpell(kCritAura);
                int32 points = crit ? kCritAuraPoints : -kCritAuraPoints;
                p.CastCustomSpell(&p, kCritAura, &points, NULL, NULL, true);
            }

            /// A level 85 human mage, `yards` from him on his +x side (the way he faces, so that his own casts at him are in
            /// front) and in his group (the one StageFriend makes), at half health. Answers whether he was spawned.
            bool StageFriendInFront(Player& p, float yards)
            {
                m_friend = ObjectGuid();
                m_group.reset(new Group());
                p.SetGroup(m_group.get(), 0);
                float const x = P0.x + yards;
                Player* friendPlayer = SpawnPlayer(x, P0.y, Ground(x, P0.y, P0.z), PlayerFacing(), CLASS_MAGE);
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

            /// What his spell modifiers of `op` make of 100 for `spell` (SpellModMgr::ApplySpellMod, the call the engine's
            /// own heal and cost steps make): 100 and the sum of the percents the mods that name the spell hold, rounded.
            static int64 ModifiedPercent(Player& p, uint32 spell, SpellModOp op)
            {
                float value = 100.0f;
                if (SpellModMgr* mods = p.GetSpellMods())
                {
                    mods->ApplySpellMod(spell, op, value);
                }
                return int64(std::lround(value));
            }

            /// The value of effect 0 of `spell` by the client's rule at his level, for a spell whose effect 0 is scaled
            /// (SpellScaling coefficient times the gtSpellScaling value, its integer); -1 when the spell has no such row or
            /// the level is below the row's levels.
            static int64 ScaledValue(Player& p, uint32 spell)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                SpellScalingEntry const* scaling = info ? info->GetSpellScaling() : NULL;
                if (!scaling || !scaling->Coefficient[0])
                {
                    return -1;
                }
                uint32 const level = p.getLevel();
                if (level < scaling->CastTimeMaxLevel || level < scaling->NerfMaxLevel)
                {
                    return -1;
                }
                uint32 const row = int32(scaling->Class) == -1 ? uint32(MAX_CLASSES - 1) : scaling->Class - 1;
                GtSpellScalingEntry const* gt = sGtSpellScalingStore.LookupEntry(row * GT_MAX_LEVEL + level - 1);
                return gt ? int64(int32(scaling->Coefficient[0] * gt->value)) : -1;
            }

            /// The lowest and the highest heal an unshielded `target` takes from `spell`'s effect 0 as the engine reckons it
            /// before a crit, through his done modifiers as they stand: `kBandSamples` samples of the effect's value as a cast
            /// takes it (its own base points passed), each through UnitCombat::SpellHealingBonusDone. `known` is false when the
            /// spell has no effect 0.
            struct HealBand
            {
                bool known = false;
                int64 low = 0;
                int64 high = 0;
            };

            static HealBand BandOf(Player& p, Unit& target, uint32 spell)
            {
                HealBand band;
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                SpellEffectEntry const* effect = info ? info->GetSpellEffect(EFFECT_INDEX_0) : NULL;
                if (!effect)
                {
                    return band;
                }
                band.low = INT64_MAX;
                for (uint32 i = 0; i < kBandSamples; ++i)
                {
                    int32 points = effect->EffectBasePoints;
                    int32 const base = p.Combat().CalculateSpellDamage(&target, info, EFFECT_INDEX_0, &points);
                    int64 const healed = int64(p.Combat().SpellHealingBonusDone(&target, info, base, HEAL));
                    band.low = std::min(band.low, healed);
                    band.high = std::max(band.high, healed);
                }
                band.known = true;
                return band;
            }

            static constexpr uint32 kBandSamples = 400;        ///< base samples taken for a heal's range
        };
    }
}

#endif
