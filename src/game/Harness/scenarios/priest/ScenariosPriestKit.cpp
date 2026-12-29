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

#include "Harness/Harness.h"
#include "Harness/StagedCasterScenario.h"
#include "entities/creature/Creature.h"
#include "entities/creature/Pet.h"
#include "entities/player/Player.h"
#include "entities/player/PlayerRegistry.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"
#include "combat/ThreatManager.h"
#include "data/dbc/DBCStores.h"
#include "maps/Map.h"
#include "spells/SpellCooldownMgr.h"
#include "spells/SpellModMgr.h"
#include "spells/auras/SpellAuras.h"
#include "spells/data/SpellMgr.h"
#include "spells/pipeline/Spell.h"

#include <cmath>
#include <ctime>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPriestKit.cpp
 * @brief The priest's talents, spells and glyphs held to the numbers of the 4.3.4 client data, orders 3892 to 3896.
 */

namespace Harness
{
    namespace
    {
        /**
         * What the five scenarios share: a level 85 human priest with no talents, on whom a scenario puts the passive or
         * glyph it reads by call; the reads ReadOwn keeps, and a verdict that lists each value against its wanted one.
         */
        class PriestKitScenario : public StagedCasterScenario
        {
        public:
            PriestKitScenario(char const* name, int order, char const* ownCategory)
                : StagedCasterScenario(name, order, ownCategory, CLASS_PRIEST) {}

        protected:
            /// A value of the verdict: the step and name it was kept under, and what the client data says.
            struct Wanted
            {
                uint32 step;
                char const* name;
                int64 value;
                int64 slack = 0;    ///< how far off a ratio or a difference may be; 0 for a count
            };

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return std::vector<std::pair<uint32, uint32> >();
            }
            bool Heals() const override { return true; }

            /// `<name>=<read>` for each of `wanted`, comma-separated: OK when every read is the wanted value, its slack
            /// either side allowed; a step not read gives -2.
            std::string Judge(St const& st, std::vector<Wanted> const& wanted) const
            {
                std::string line;
                std::string off;
                for (Wanted const& w : wanted)
                {
                    int64 read = -2;
                    if (w.step < st.seen.size())
                    {
                        std::map<std::string, int64>::const_iterator i = st.seen[w.step].reads.find(w.name);
                        read = i == st.seen[w.step].reads.end() ? -2 : i->second;
                    }
                    line += (line.empty() ? "" : ",") + std::string(w.name) + "=" + std::to_string(read);
                    if (read < w.value - w.slack || read > w.value + w.slack)
                    {
                        off += (off.empty() ? "" : ",") + std::string(w.name) + " wanted " + std::to_string(w.value);
                    }
                }
                return line + (off.empty() ? std::string("(OK)") : "(BUG: " + off + ")");
            }

            /// `part` in thousandths of `whole`, to the nearest; -1 for no whole.
            static int64 Permille(double part, double whole)
            {
                return whole > 0.0 ? int64(std::lround(part * 1000.0 / whole)) : -1;
            }

            static int64 Held(Unit const* unit, uint32 spell)
            {
                return unit && unit->Auras().HasAura(spell) ? 1 : 0;
            }

            static int64 MaxDurationOf(Unit* unit, uint32 spell)
            {
                SpellAuraHolder* holder = unit ? unit->Auras().GetSpellAuraHolder(spell) : NULL;
                return holder ? int64(holder->GetAuraMaxDuration()) : -1;
            }

            static int64 CostOf(Player* p, uint32 spell)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                return info ? int64(Spell::CalculatePowerCost(info, p)) : -1;
            }

            static int64 CooldownOf(Player* p, uint32 spell)
            {
                return int64(p->Casting().GetSpellCooldownMgr().GetSpellCooldownDelay(spell, time(NULL)));
            }

            static constexpr uint32 kFlashHeal = 2061;
            static constexpr uint32 kShield = 17;
            static constexpr uint32 kSmite = 585;
            static constexpr uint32 kStepMs = 2000;
        };

        /**
         * S3892 `priest-kit-passives`: the passives read on him. One wait, whose act puts each passive on him by call,
         * reads it and takes it off again:
         *  - Twin Disciplines, ranks 1 to 3 (47586, 47587, 47588): a Smite's damage and a Flash Heal's healing in
         *    thousandths of what they are without it, 1020, 1040 and 1060;
         *  - Mental Agility, ranks 1 to 3 (14520, 14780, 14781): Power Word: Shield's cost in thousandths of its cost
         *    without, 960, 930 and 900;
         *  - Focused Will's two buffs (45241, 45242), one stack: a Smite's damage taken, 950 and 900 thousandths;
         *  - Meditation (95861): the share of the spirit part of his mana regeneration that goes on in combat, 500;
         *  - Enlightenment (84732): his intellect less 115 percent of what it is without, 0;
         *  - Glyph of Divine Accuracy (63246): what his modifiers of the chance to miss make of 100 for Smite and Holy
         *    Fire (14914), 118, and for Mind Blast (8092), 100.
         */
        class PriestKitPassives : public PriestKitScenario
        {
        public:
            PriestKitPassives() : PriestKitScenario("priest-kit-passives", 3892, "kitPassives") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(kStepMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return {
                    // 585: 26 fields, fnv 47a76d3f
                    { 585, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectBonusCoefficient", 1062937297 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 5 }, { "eff0.EffectRealPointsPerLevel", 1056964608 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 14914: 49 fields, fnv 46e27420
                    { 14914, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1066275963 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 3 }, { "eff1.EffectAuraPeriod", 1000 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1023383332 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 8092: 26 fields, fnv cbaf368b
                    { 8092, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1066225631 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 17: 26 fields, fnv bff13de9
                    { 17, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 2061: 26 fields, fnv b42e3764
                    { 2061, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectBonusCoefficient", 1060739482 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.EffectRealPointsPerLevel", 1072902963 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 47586: 49 fields, fnv f5ba3c3a
                    { 47586, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 34 }, { "eff0.EffectSpellClassMask.Flags", 35684416 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 136 }, { "eff1.EffectBasePoints", 2 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 47587: 49 fields, fnv 98824959
                    { 47587, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 34 }, { "eff0.EffectSpellClassMask.Flags", 2674092169756672 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 136 }, { "eff1.EffectBasePoints", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 47588: 49 fields, fnv bb9ce67a
                    { 47588, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 34 }, { "eff0.EffectSpellClassMask.Flags", 2674092169756672 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 136 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 14520: 26 fields, fnv 6b16ba6f
                    { 14520, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 3611888531424788847 }, { "eff0.EffectSpellClassMask.Flags2", 17573921 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 14780: 26 fields, fnv 6157b5ec
                    { 14780, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -7 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 3611888531424788847 }, { "eff0.EffectSpellClassMask.Flags2", 17573921 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 14781: 26 fields, fnv c865ca78
                    { 14781, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 3611888531424788847 }, { "eff0.EffectSpellClassMask.Flags2", 17573921 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 45241: 26 fields, fnv 88285b89
                    { 45241, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectSpellClassMask.Flags", 4966134988432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 45242: 26 fields, fnv a3145923
                    { 45242, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectSpellClassMask.Flags", 4966134988432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 95861: 26 fields, fnv 09f03e36
                    { 95861, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 134 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 84732: 26 fields, fnv 6ddaf719
                    { 84732, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 137 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.EffectMiscValue_1", 8 }, { "eff0.EffectSpellClassMask.Flags", 342274138616897152 }, { "eff0.EffectSpellClassMask.Flags2", 144 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 63246: 26 fields, fnv bc8450d7
                    { 63246, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 18 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 16 }, { "eff0.EffectSpellClassMask.Flags", 1048704 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
            {
                if (atRead || k != 0)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                SpellEntry const* smite = sSpellStore.LookupEntry(kSmite);
                SpellEntry const* heal = sSpellStore.LookupEntry(kFlashHeal);
                if (!smite || !heal)
                {
                    return;
                }
                auto damage = [&]() { return double(p->Combat().SpellDamageBonusDone(target, smite, kAmount, SPELL_DIRECT_DAMAGE)); };
                auto healing = [&]() { return double(p->Combat().SpellHealingBonusDone(p, heal, int32(kAmount), HEAL)); };
                auto taken = [&]() { return double(p->Combat().SpellDamageBonusTaken(target, smite, kAmount, SPELL_DIRECT_DAMAGE)); };

                static char const* const twin[] = { "twin1", "twin2", "twin3" };
                static char const* const twinHeal[] = { "twinHeal1", "twinHeal2", "twinHeal3" };
                static char const* const agility[] = { "agility1", "agility2", "agility3" };
                static uint32 const twinRanks[] = { 47586, 47587, 47588 };
                static uint32 const agilityRanks[] = { 14520, 14780, 14781 };
                double const bareDamage = damage();
                double const bareHeal = healing();
                double const bareCost = double(CostOf(p, kShield));
                // a cost asked for with no cast takes no cost modifier, so they are applied here as a cast applies them
                auto shieldCost = [&]()
                {
                    int32 cost = int32(CostOf(p, kShield));
                    if (SpellModMgr* mods = p->GetSpellMods())
                    {
                        mods->ApplySpellMod(kShield, SPELLMOD_COST, cost);
                    }
                    return double(cost);
                };
                for (uint32 i = 0; i < 3; ++i)
                {
                    PutAura(p, twinRanks[i]);
                    reads[twin[i]] = Permille(damage(), bareDamage);
                    reads[twinHeal[i]] = Permille(healing(), bareHeal);
                    p->Auras().RemoveAurasDueToSpell(twinRanks[i]);
                    PutAura(p, agilityRanks[i]);
                    reads[agility[i]] = Permille(shieldCost(), bareCost);
                    p->Auras().RemoveAurasDueToSpell(agilityRanks[i]);
                }

                double const bareTaken = taken();
                PutAura(p, 45241);
                reads["focused1"] = Permille(taken(), bareTaken);
                p->Auras().RemoveAurasDueToSpell(45241);
                PutAura(p, 45242);
                reads["focused2"] = Permille(taken(), bareTaken);
                p->Auras().RemoveAurasDueToSpell(45242);

                double const inCombat = p->GetFloatValue(UNIT_FIELD_POWER_REGEN_INTERRUPTED_FLAT_MODIFIER);
                PutAura(p, 95861);
                double const full = p->GetFloatValue(UNIT_FIELD_POWER_REGEN_FLAT_MODIFIER);
                double const inCombatWith = p->GetFloatValue(UNIT_FIELD_POWER_REGEN_INTERRUPTED_FLAT_MODIFIER);
                reads["meditation"] = Permille(inCombatWith - inCombat, full - inCombat);
                p->Auras().RemoveAurasDueToSpell(95861);

                double const intellect = p->GetStat(STAT_INTELLECT);
                PutAura(p, 84732);
                reads["enlightenment"] = int64(p->GetStat(STAT_INTELLECT)) - int64(intellect * 1.15);
                p->Auras().RemoveAurasDueToSpell(84732);

                PutAura(p, 63246);
                auto missOf = [&](uint32 spell)
                {
                    float value = 100.0f;
                    if (SpellModMgr* mods = p->GetSpellMods())
                    {
                        mods->ApplySpellMod(spell, SPELLMOD_RESIST_MISS_CHANCE, value);
                    }
                    return int64(std::lround(value));
                };
                reads["accuracySmite"] = missOf(kSmite);
                reads["accuracyHolyFire"] = missOf(14914);
                reads["accuracyMindBlast"] = missOf(8092);
                p->Auras().RemoveAurasDueToSpell(63246);
            }

            std::string Own(St const& st) const override
            {
                return Judge(st, { { 0, "twin1", 1020, 1 }, { 0, "twin2", 1040, 1 }, { 0, "twin3", 1060, 1 }, { 0, "twinHeal1", 1020, 1 },
                                   { 0, "twinHeal2", 1040, 1 }, { 0, "twinHeal3", 1060, 1 }, { 0, "agility1", 960, 1 },
                                   { 0, "agility2", 930, 1 }, { 0, "agility3", 900, 1 }, { 0, "focused1", 950, 1 },
                                   { 0, "focused2", 900, 1 }, { 0, "meditation", 500, 1 }, { 0, "enlightenment", 0, 1 },
                                   { 0, "accuracySmite", 118 }, { 0, "accuracyHolyFire", 118 },
                                   { 0, "accuracyMindBlast", 100 } });
            }

        private:
            static constexpr uint32 kAmount = 100000;
        };

        /**
         * S3893 `priest-kit-casts`: his own spells cast on himself through the cast handler's calls, the cooldowns in
         * seconds read right after the cast. Steps:
         *  0. Power Word: Shield: cooldown 3 s, Weakened Soul for 15000 ms;
         *  1. with Soul Warding rank 1 (63574), Weakened Soul and the cooldown taken off: cooldown 2 s;
         *  2. with rank 2 (78500) instead: 1 s;
         *  3. Penance: cooldown 12 s (read in whole seconds after the update that casts it, so one either side);
         *  4. with Glyph of Penance (63235): 10 s;
         *  5. with kHasteRating of haste, Penance: the channel's period and whole duration are 1000 and 2000 ms times
         *     his cast speed (the cast-haste field), three bolts with the first at once;
         *  6. Power Infusion (10060): 15000 ms, Power Word: Shield's cost 800 thousandths;
         *  7. Pain Suppression (33206) with the Camel's threat on him set to 1000: 8000 ms, the threat 950;
         *  8. Inner Fire (588): its armor percent 60; 9. with Glyph of Inner Fire (55686), cast again: 90;
         * 10 to 13. with Grace rank 2 (47517), Flash Heal four times: the Grace (77613) on himself stacks to 1, 2, 3
         *     and 3 and lasts 15000 ms.
         */
        class PriestKitCasts : public PriestKitScenario
        {
        public:
            PriestKitCasts() : PriestKitScenario("priest-kit-casts", 3893, "kitCasts") {}

        protected:
            std::vector<uint32> Spells() const override
            {
                return { kShield, kPenance, kPowerInfusion, kPainSuppression, kInnerFire, kFlashHeal };
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps(kGraceStep, Wait(kStepMs));
                for (uint32 i = 0; i < 4; ++i)
                {
                    steps.push_back(WaitRead(kGraceEveryMs, kGraceReadMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                return {
                    // 17: 26 fields, fnv bff13de9
                    { 17, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 6788: 26 fields, fnv 1bb0030d
                    { 6788, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 19 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 63574: 26 fields, fnv 3f6acd54
                    { 63574, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -1000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 78500: 26 fields, fnv fa6e773f
                    { 78500, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -2000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 47540: 26 fields, fnv ece5df3e
                    { 47540, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 47757: 49 fields, fnv 629961b6
                    { 47757, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 23 }, { "eff1.EffectAuraPeriod", 1000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 47750 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 47750: 26 fields, fnv 8591b102
                    { 47750, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1050958365 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 77 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 63235: 26 fields, fnv ef02ea34
                    { 63235, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -2000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 36028797018963968 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 10060: 49 fields, fnv 4b272597
                    { 10060, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 65 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 72 }, { "eff1.EffectBasePoints", -20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.EffectMiscValue_1", 1 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 33206: 49 fields, fnv 5f4b6a7c
                    { 33206, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectSpellClassMask.Flags", 1 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 235 }, { "eff1.EffectBasePoints", 65 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 24502834282863 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 44416: 26 fields, fnv a8a43294
                    { 44416, { { "eff0.present", 1 }, { "eff0.Effect", 125 }, { "eff0.EffectBasePoints", -5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 588: 72 fields, fnv bd5fab5e
                    { 588, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 101 }, { "eff0.EffectBasePoints", 60 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 135 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 13 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 126 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                    // 55686: 26 fields, fnv 653346a0
                    { 55686, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.EffectSpellClassMask.Flags", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 2061: 26 fields, fnv b42e3764
                    { 2061, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectBonusCoefficient", 1060739482 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.EffectRealPointsPerLevel", 1072902963 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 47517: 26 fields, fnv f697947d
                    { 47517, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 281474976716800 }, { "eff0.EffectTriggerSpell", 77613 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 77613: 26 fields, fnv 48586316
                    { 77613, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 283 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 281630019427905 }, { "eff0.EffectSpellClassMask.Flags2", 2147533828 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
            {
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    if (k >= kGraceStep)
                    {
                        SpellAuraHolder* grace = p->Auras().GetSpellAuraHolder(kGrace);
                        reads[kStacks[k - kGraceStep]] = grace ? int64(grace->GetStackAmount()) : 0;
                        reads["graceMs"] = MaxDurationOf(p, kGrace);
                    }
                    return;
                }
                if (atRead && (k == 3 || k == 4))
                {
                    reads[k == 3 ? "penance" : "penanceGlyph"] = CooldownOf(p, kPenance);
                }
                if (atRead && k == 5)
                {
                    double const speed = p->GetFloatValue(UNIT_MOD_CAST_HASTE);
                    Aura* bolts = p->Auras().GetAura(kPenanceChannel, EFFECT_INDEX_1);
                    reads["hasted"] = speed < 0.95 ? 1 : 0;
                    reads["periodOff"] = bolts ? int64(bolts->GetModifier()->periodictime) - int64(1000.0 * speed) : -1000;
                    reads["channelOff"] = bolts ? MaxDurationOf(p, kPenanceChannel) - int64(2000.0 * speed) : -1000;
                    m_rec.Note("Penance under a cast speed of " + std::to_string(speed) + ": period " +
                               std::to_string(bolts ? bolts->GetModifier()->periodictime : 0) + " ms, channel " +
                               std::to_string(MaxDurationOf(p, kPenanceChannel)) + " ms");
                }
                if (atRead)
                {
                    return;
                }
                uint8 const count = uint8(k + 1);
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                if (k >= kGraceStep)
                {
                    if (k == kGraceStep)
                    {
                        PutAura(p, 47517);
                    }
                    p->SetHealth(p->GetMaxHealth() / 2);
                    CastAsHandler(p, kFlashHeal, p, count);
                    return;
                }
                switch (k)
                {
                    case 0:
                    case 1:
                    case 2:
                    {
                        static uint32 const warding[] = { 0, 63574, 78500 };
                        static char const* const cooldown[] = { "shield", "warding1", "warding2" };
                        p->Auras().RemoveAurasDueToSpell(63574);
                        p->Auras().RemoveAurasDueToSpell(kWeakenedSoul);
                        p->Auras().RemoveAurasDueToSpell(kShield);
                        p->Casting().RemoveSpellCooldown(kShield, true);
                        if (warding[k])
                        {
                            PutAura(p, warding[k]);
                        }
                        CastAsHandler(p, kShield, p, count);
                        reads[cooldown[k]] = CooldownOf(p, kShield);
                        if (k == 0)
                        {
                            reads["weakenedMs"] = MaxDurationOf(p, kWeakenedSoul);
                        }
                        break;
                    }
                    case 3:
                    case 4:
                    case 5:
                    {
                        p->Auras().RemoveAurasDueToSpell(78500);
                        p->Casting().InterruptNonMeleeSpells(false);
                        p->Casting().RemoveSpellCooldown(kPenance, true);
                        if (k == 4)
                        {
                            PutAura(p, 63235);
                        }
                        if (k == 5)
                        {
                            p->ApplyRatingMod(CR_HASTE_SPELL, kHasteRating, true);
                        }
                        CastAsHandler(p, kPenance, p, count);
                        break;
                    }
                    case 6:
                    {
                        p->Casting().InterruptNonMeleeSpells(false);
                        p->ApplyRatingMod(CR_HASTE_SPELL, kHasteRating, false);
                        double const bare = double(CostOf(p, kShield));
                        CastAsHandler(p, kPowerInfusion, p, count);
                        reads["infusionMs"] = MaxDurationOf(p, kPowerInfusion);
                        reads["infusionCost"] = Permille(double(CostOf(p, kShield)), bare);
                        p->Auras().RemoveAurasDueToSpell(kPowerInfusion);
                        break;
                    }
                    case 7:
                    {
                        target->Combat().GetThreatManager().addThreat(p, 1000.0f);
                        float const before = target->Combat().GetThreatManager().getThreat(p);
                        CastAsHandler(p, kPainSuppression, p, count);
                        reads["suppressionMs"] = MaxDurationOf(p, kPainSuppression);
                        reads["threat"] = Permille(target->Combat().GetThreatManager().getThreat(p), before);
                        break;
                    }
                    case 8:
                    case 9:
                    {
                        p->Auras().RemoveAurasDueToSpell(kInnerFire);
                        if (k == 9)
                        {
                            PutAura(p, 55686);
                        }
                        CastAsHandler(p, kInnerFire, p, count);
                        Aura const* armor = p->Auras().GetAura(kInnerFire, EFFECT_INDEX_0);
                        reads[k == 8 ? "innerFire" : "innerFireGlyph"] = armor ? int64(armor->GetModifier()->m_amount) : -1;
                        break;
                    }
                    default:
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                return Judge(st, { { 0, "shield", 3 }, { 0, "weakenedMs", 15000 }, { 1, "warding1", 2 }, { 2, "warding2", 1 },
                                   { 3, "penance", 12, 1 }, { 4, "penanceGlyph", 10, 1 }, { 5, "hasted", 1 }, { 5, "periodOff", 0, 1 },
                                   { 5, "channelOff", 0, 1 }, { 6, "infusionMs", 15000 }, { 6, "infusionCost", 800, 1 },
                                   { 7, "suppressionMs", 8000 }, { 7, "threat", 950, 1 }, { 8, "innerFire", 60 },
                                   { 9, "innerFireGlyph", 90 }, { 10, "grace1", 1 }, { 11, "grace2", 2 },
                                   { 12, "grace3", 3 }, { 13, "grace4", 3 }, { 13, "graceMs", 15000 } });
            }

        private:
            static constexpr uint32 kPenance = 47540;
            static constexpr uint32 kPenanceChannel = 47757;
            static constexpr uint32 kPowerInfusion = 10060;
            static constexpr uint32 kPainSuppression = 33206;
            static constexpr uint32 kInnerFire = 588;
            static constexpr uint32 kWeakenedSoul = 6788;
            static constexpr uint32 kGrace = 77613;
            static constexpr int32 kHasteRating = 2945;        ///< about 23% of haste at level 85
            static constexpr uint32 kGraceStep = 10;
            static constexpr uint32 kGraceEveryMs = 2500;
            static constexpr uint32 kGraceReadMs = 2000;
            static constexpr char const* kStacks[4] = { "grace1", "grace2", "grace3", "grace4" };
        };

        /**
         * S3894 `priest-kit-control`: a humanoid and two undead beside the Camel; he casts by call, triggered.
         * Steps:
         *  0. Mana Burn (8129) at the Camel given 10000 mana: it burns 10 percent, 1000;
         *  1. Mana Burn at the Camel given kBigMana: it burns at most 20 percent of his own maximum mana;
         *  2. Fear Ward (6346) on himself, 180000 ms; the Camel's Fear (5782) at him: warded, the ward used up;
         *  3. the Camel's Fear again: it holds; then taken off him;
         *  4. Levitate (1706) on himself, 600000 ms;
         *  5. the Camel's Smite (585) hits him: Levitate is gone;
         *  6. Mind Soothe (453) at the humanoid: its distance of attack against him is 10 yards less;
         *  7. Shackle Undead (9484) at the first undead: held, stunned, 50000 ms;
         *  8. at the second: the first is free, the second held;
         *  9. Mind Control (605) at the humanoid: charmed for 30000 ms, its attacks 1250 thousandths as far apart.
         */
        class PriestKitControl : public PriestKitScenario
        {
        public:
            PriestKitControl() : PriestKitScenario("priest-kit-control", 3894, "kitControl") {}

        protected:
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { 0.0f, 8.0f }, { 0.0f, -8.0f }, { 6.0f, -12.0f } };
            }
            std::pair<uint32, uint32> ExtraTarget(size_t camel) const override
            {
                return std::make_pair(camel == 0 ? kHumanoidEntry : kUndeadEntry, uint32(85));
            }
            bool TakesDamage() const override { return true; }

            std::vector<Step> Steps() const override
            {
                return std::vector<Step>(10, Wait(kStepMs));
            }

            std::vector<SpellPrint> Prints() const override
            {
                return {
                    // 585: 26 fields, fnv 47a76d3f
                    { 585, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectBonusCoefficient", 1062937297 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 5 }, { "eff0.EffectRealPointsPerLevel", 1056964608 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 8129: 26 fields, fnv 9aa37646
                    { 8129, { { "eff0.present", 1 }, { "eff0.Effect", 62 }, { "eff0.EffectAmplitude", 1056964608 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 6346: 26 fields, fnv 0b9cd96e
                    { 6346, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 5782: 72 fields, fnv 0a17642c
                    { 5782, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 7 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 31 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 26 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                    // 1706: 72 fields, fnv 812cbef6
                    { 1706, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 105 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 57 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 106 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 57 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 104 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 57 }, { "eff2.EffectIndex", 2 } } },
                    // 453: 26 fields, fnv a9fa1fb4
                    { 453, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 91 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 9484: 26 fields, fnv 67da24d9
                    { 9484, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 605: 72 fields, fnv 62a93e39
                    { 605, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 2 }, { "eff0.EffectBasePoints", 41 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.EffectRealPointsPerLevel", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 138 }, { "eff2.EffectBasePoints", -25 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMechanic", 8 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                    // 13843: 49 fields, fnv c66a1548
                    { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    if (k == 5)
                    {
                        reads["levitateAfterBlow"] = Held(p, kLevitate);
                    }
                    return;
                }
                if (st.targets.size() < 4)
                {
                    return;
                }
                Creature* humanoid = p->GetMap()->GetCreature(st.targets[1]);
                Creature* undead = p->GetMap()->GetCreature(st.targets[2]);
                Creature* other = p->GetMap()->GetCreature(st.targets[3]);
                if (!humanoid || !undead || !other)
                {
                    return;
                }
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                switch (k)
                {
                    case 0:
                    case 1:
                    {
                        if (k == 0)
                        {
                            PutAura(p, 13843);   // his casts at the hostile targets never miss
                        }
                        uint32 const mana = k == 0 ? 10000 : kBigMana;
                        camel->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_MAGE);   // a class that holds mana
                        camel->SetPowerType(POWER_MANA);
                        camel->SetMaxPower(POWER_MANA, int32(mana));
                        camel->SetPower(POWER_MANA, int32(mana));
                        p->CastSpell(camel, kManaBurn, true);
                        int64 const burnt = int64(mana) - int64(camel->GetPower(POWER_MANA));
                        if (k == 0)
                        {
                            reads["burn"] = burnt;
                        }
                        else
                        {
                            reads["burnCapOff"] = burnt - int64(p->GetMaxPower(POWER_MANA) * 20 / 100);
                        }
                        break;
                    }
                    case 2:
                        PutAura(camel, 13843);
                        p->CastSpell(p, kFearWard, true);
                        reads["wardMs"] = MaxDurationOf(p, kFearWard);
                        camel->CastSpell(p, kFear, true);
                        reads["feared"] = Held(p, kFear);
                        reads["wardLeft"] = Held(p, kFearWard);
                        break;
                    case 3:
                        camel->CastSpell(p, kFear, true);
                        reads["fearedAgain"] = Held(p, kFear);
                        p->Auras().RemoveAurasDueToSpell(kFear);
                        break;
                    case 4:
                        p->CastSpell(p, kLevitate, true);
                        reads["levitate"] = Held(p, kLevitate);
                        reads["levitateMs"] = MaxDurationOf(p, kLevitate);
                        break;
                    case 5:
                        camel->CastSpell(p, kSmite, true);
                        break;
                    case 6:
                    {
                        float const before = humanoid->GetAttackDistance(p);
                        p->CastSpell(humanoid, kMindSoothe, true);
                        reads["soothed"] = int64(std::lround(before - humanoid->GetAttackDistance(p)));
                        break;
                    }
                    case 7:
                        p->CastSpell(undead, kShackle, true);
                        reads["shackle"] = Held(undead, kShackle);
                        reads["shackleMs"] = MaxDurationOf(undead, kShackle);
                        reads["stunned"] = undead->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_STUNNED) ? 1 : 0;
                        break;
                    case 8:
                        p->CastSpell(other, kShackle, true);
                        reads["firstLeft"] = Held(undead, kShackle);
                        reads["second"] = Held(other, kShackle);
                        break;
                    case 9:
                    {
                        float const attackTime = humanoid->GetFloatValue(UNIT_FIELD_BASEATTACKTIME);
                        p->CastSpell(humanoid, kMindControl, true);
                        reads["charmed"] = p->GetCharmGuid() == humanoid->GetObjectGuid() ? 1 : 0;
                        reads["charmMs"] = MaxDurationOf(humanoid, kMindControl);
                        reads["slowed"] = Permille(humanoid->GetFloatValue(UNIT_FIELD_BASEATTACKTIME), attackTime);
                        humanoid->Auras().RemoveAurasDueToSpell(kMindControl);
                        break;
                    }
                    default:
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                return Judge(st, { { 0, "burn", 1000 }, { 1, "burnCapOff", 0, 1 }, { 2, "wardMs", 180000 }, { 2, "feared", 0 },
                                   { 2, "wardLeft", 0 }, { 3, "fearedAgain", 1 }, { 4, "levitate", 1 },
                                   { 4, "levitateMs", 600000 }, { 5, "levitateAfterBlow", 0 }, { 6, "soothed", 10 },
                                   { 7, "shackle", 1 }, { 7, "shackleMs", 50000 }, { 7, "stunned", 1 }, { 8, "firstLeft", 0 },
                                   { 8, "second", 1 }, { 9, "charmed", 1 }, { 9, "charmMs", 30000 }, { 9, "slowed", 1250, 1 } });
            }

        private:
            static constexpr uint32 kHumanoidEntry = 45190;    ///< Sand Pygmy: a humanoid with no script
            static constexpr uint32 kUndeadEntry = 46823;      ///< Restless Infantry: an undead with no AI, no script
            static constexpr uint32 kBigMana = 1000000;
            static constexpr uint32 kManaBurn = 8129;
            static constexpr uint32 kFearWard = 6346;
            static constexpr uint32 kFear = 5782;
            static constexpr uint32 kLevitate = 1706;
            static constexpr uint32 kMindSoothe = 453;
            static constexpr uint32 kShackle = 9484;
            static constexpr uint32 kMindControl = 605;
        };

        /**
         * S3895 `priest-kit-shadowfiend-glyph`: Glyph of Shadowfiend (58228), put on him by call. Steps:
         *  0. Shadowfiend (34433) at the Camel: the fiend holds 57989, which the glyph gives it;
         *  1. his mana set to half, the Camel deals the fiend its health as damage: he gets 5 percent of his maximum
         *     mana (58227); then the pet is ended and its row deleted, as 1244 ends it.
         */
        class PriestKitShadowfiendGlyph : public PriestKitScenario
        {
        public:
            PriestKitShadowfiendGlyph() : PriestKitScenario("priest-kit-shadowfiend-glyph", 3895, "kitFiendGlyph") {}

        protected:
            std::vector<uint32> Spells() const override { return { kShadowfiend }; }
            std::vector<Step> Steps() const override { return { Wait(kStepMs), Wait(kStepMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return {
                    // 34433: 72 fields, fnv b79610a9
                    { 34433, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 19668 }, { "eff0.EffectMiscValue_1", 3160 }, { "eff0.ImplicitTarget_0", 53 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 41967 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                    // 34650: 26 fields, fnv 78125aa3
                    { 34650, { { "eff0.present", 1 }, { "eff0.Effect", 137 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 28305: 72 fields, fnv 8e6bb600
                    { 28305, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 240 }, { "eff1.EffectBasePoints", 56 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 54 }, { "eff2.EffectBasePoints", 9 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                    // 57989: 26 fields, fnv ba87eed9
                    { 57989, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 58227: 26 fields, fnv 641f357f
                    { 58227, { { "eff0.present", 1 }, { "eff0.Effect", 137 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 58228: 26 fields, fnv 6e83a78f
                    { 58228, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.EffectSpellClassMask.Flags", 288230376151711744 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 41967: the spell the client's data lacks, which the effect-trigger site answers for the pet's own
                    { 41967, { { "absent", 1 } } },
                };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (atRead)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (k == 0)
                {
                    PutAura(p, 58228);
                    CastAsHandler(p, kShadowfiend, camel, uint8(k + 1));
                    reads["fiendHolds"] = Held(p->GetPet(), 57989);
                    return;
                }
                Pet* pet = p->GetPet();
                if (!pet)
                {
                    return;
                }
                int32 const maxMana = int32(p->GetMaxPower(POWER_MANA));
                p->SetPower(POWER_MANA, maxMana / 2);
                camel->Combat().DealDamage(pet, pet->GetHealth(), NULL, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, NULL, false);
                reads["manaOff"] = int64(p->GetPower(POWER_MANA)) - maxMana / 2 - int64(maxMana) * 5 / 100;
                if (Pet* left = p->GetPet())
                {
                    left->Unsummon(PET_SAVE_AS_DELETED, p);
                }
            }

            std::string Own(St const& st) const override
            {
                return Judge(st, { { 0, "fiendHolds", 1 }, { 1, "manaOff", 0, 1 } });
            }

        private:
            static constexpr uint32 kShadowfiend = 34433;
        };

        /**
         * S3896 `priest-kit-resurrection`: a second priest of level 85 beside him. Steps:
         *  0. the Camel deals the friend his health as damage;
         *  1. Resurrection (2006) at him, a cast of 10 s;
         *  2. the friend takes the request: alive with 35 percent of his health and of his mana.
         */
        class PriestKitResurrection : public PriestKitScenario
        {
        public:
            PriestKitResurrection() : PriestKitScenario("priest-kit-resurrection", 3896, "kitResurrection") {}

            void Prepare() override
            {
                m_friend = ObjectGuid();
                PriestKitScenario::Prepare();
            }

        protected:
            std::vector<uint32> Spells() const override { return { kResurrection }; }
            std::vector<Step> Steps() const override
            {
                return { Wait(kStepMs), WaitRead(kCastStepMs, kCastReadMs), Wait(kStepMs) };
            }

            void AfterStage(Player& /*p*/) override
            {
                float const y = P0.y + 3.0f;
                Player* mate = SpawnPlayer(P0.x, y, Ground(P0.x, y, P0.z), PlayerFacing(), CLASS_PRIEST);
                if (!mate)
                {
                    m_rec.Note("the friend did not spawn");
                    return;
                }
                mate->SetLevel(85);
                mate->InitStatsForLevel(true);
                m_friend = mate->GetObjectGuid();
            }

            std::vector<SpellPrint> Prints() const override
            {
                return {
                    // 2006: 26 fields, fnv 1528c8db
                    { 2006, { { "eff0.present", 1 }, { "eff0.Effect", 18 }, { "eff0.EffectBasePoints", 35 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                Player* mate = m_friend ? sPlayerRegistry.Find(m_friend) : NULL;
                if (atRead || !mate)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (k == 0)
                {
                    camel->Combat().DealDamage(mate, mate->GetHealth(), NULL, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, NULL, false);
                    reads["dead"] = mate->IsAlive() ? 0 : 1;
                }
                else if (k == 1)
                {
                    CastAsHandler(p, kResurrection, mate, uint8(k + 1));
                }
                else
                {
                    reads["requested"] = mate->isRessurectRequested() ? 1 : 0;
                    if (reads["requested"])
                    {
                        mate->ResurectUsingRequestData();
                    }
                    reads["alive"] = mate->IsAlive() ? 1 : 0;
                    reads["health"] = Permille(mate->GetHealth(), mate->GetMaxHealth());
                    reads["mana"] = Permille(mate->GetPower(POWER_MANA), mate->GetMaxPower(POWER_MANA));
                }
            }

            std::string Own(St const& st) const override
            {
                return Judge(st, { { 0, "dead", 1 }, { 2, "requested", 1 }, { 2, "alive", 1 }, { 2, "health", 350, 1 },
                                   { 2, "mana", 350, 1 } });
            }

        private:
            static constexpr uint32 kResurrection = 2006;
            static constexpr uint32 kCastStepMs = 12000;
            static constexpr uint32 kCastReadMs = 11000;

            ObjectGuid m_friend;
        };
    }

    void RegisterPriestKitScenarios(Runner& r)
    {
        r.Register(new PriestKitPassives());
        r.Register(new PriestKitCasts());
        r.Register(new PriestKitControl());
        r.Register(new PriestKitShadowfiendGlyph());
        r.Register(new PriestKitResurrection());
    }
}
