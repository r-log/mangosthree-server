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

#include "Harness/StagedWarlockScenario.h"
#include "combat/SpellBonus.h"
#include "Harness/scenarios/warlock/WarlockScenarioHelpers.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarlockClassSpells.cpp
 * @brief The class-wide warlock passives (SkillLine 802, Warlock - General) the live-check list of #913 left to prove:
 * Nethermancy's intellect (1404) and the critical damage bonus (1413). Orders 1404 and 1413.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1404 `warlock-nethermancy`: Nethermancy (86091: MOD_TOTAL_STAT_PERCENTAGE of 5 with 0 and 8 for its two misc values,
         * "Increases your Intellect by $s1%") on a level 85 Destruction warlock. The passive is read as the stage leaves it
         * (held or not; when the stage did not teach it, it is put on him by call with him as its caster), his Intellect and
         * his Strength read with it and again after it is taken off him by call. Steps, each a wait whose act is named:
         *  1. at 0.3 s: the passive read, his Intellect and Strength read with it, it taken off him, both read again; the
         *     step lasts 0.3 s;
         *  2. at 0.6 s: the step marks the end.
         *
         * `nethermancy`: `nethermancy=taught=<1 when the stage taught it>,int=<with>/<without>,str=<with>/<without>`. OK
         * when the Intellect with the passive is 104 to 106 percent of the Intellect without it and the Strength is the
         * same either way: the passive's 5 percent is of Intellect, though its first misc value is 0 (Strength's index; the
         * second, 8, is Intellect's mask bit). Source: #913's To prove 2 ("the passives Suppression, Nethermancy"). BUG is
         * expected only if the engine takes the first misc value as the stat (the five percent lands on Strength). The
         * master reads the same rows: the line is the same on both trees.
         */
        class WarlockNethermancy : public WarlockProofScenario
        {
        public:
            WarlockNethermancy() : WarlockProofScenario("warlock-nethermancy", 1404, "nethermancy") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kReadMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return PrintsAnd(PrintsWith({}), Extra());
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    reads["read"] = 1;
                    return;
                }
                reads["ran"] = 1;
                if (k != 0)
                {
                    return;
                }
                bool const taught = p->Auras().HasAura(kNethermancy);
                reads["taught"] = taught ? 1 : 0;
                if (!taught)
                {
                    PutAura(p, kNethermancy, p);
                }
                reads["held"] = Holds(p, kNethermancy);
                reads["intWith"] = int64(p->GetStat(STAT_INTELLECT) + 0.5f);
                reads["strWith"] = int64(p->GetStat(STAT_STRENGTH) + 0.5f);
                p->Auras().RemoveAurasDueToSpell(kNethermancy);
                reads["intWithout"] = int64(p->GetStat(STAT_INTELLECT) + 0.5f);
                reads["strWithout"] = int64(p->GetStat(STAT_STRENGTH) + 0.5f);
                m_rec.Note(std::string("his Nethermancy ") + (taught ? "came with the stage" : "put on him by call") + "; Intellect " + std::to_string(reads["intWith"]) + " with it, " +
                           std::to_string(reads["intWithout"]) + " without; Strength " + std::to_string(reads["strWith"]) + " with it, " +
                           std::to_string(reads["strWithout"]) + " without");
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                bool ran = true;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    ran = ran && Kept(st, k, "ran") == 1 && Kept(st, k, "read") == 1;
                }
                ran = ran && Kept(st, 0, "held") == 1;
                int64 const intWith = Kept(st, 0, "intWith");
                int64 const intWithout = Kept(st, 0, "intWithout");
                int64 const strWith = Kept(st, 0, "strWith");
                int64 const strWithout = Kept(st, 0, "strWithout");
                bool const ratio = intWithout > 0 && intWith * 100 / intWithout >= 104 && intWith * 100 / intWithout <= 106;
                bool const ok = ran && ratio && strWith == strWithout;
                std::string const value = "nethermancy=taught=" + std::to_string(Kept(st, 0, "taught")) + ",int=" + Num(intWith) + "/" + Num(intWithout) + ",str=" +
                                          Num(strWith) + "/" + Num(strWithout);
                std::string const detail =
                    "Nethermancy (" + U(kNethermancy) + ") raises his Intellect by 5 percent (104 to 106 of 100) and leaves his Strength as it was";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kNethermancy = 86091;
            static constexpr uint32 kReadMs = 300;
            static constexpr uint32 kEndMs = 300;
            static constexpr size_t kSteps = 2;

            static std::vector<SpellPrint> Extra()
            {
                return {
                    // 86091: 26 fields, fnv 8648717b
                    { 86091, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 137 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_1", 8 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }
        };

        /**
         * S1413 `warlock-crit-damage-bonus`: DPS Caster Crit Damage Bonus (85801: MOD_CRIT_DAMAGE_BONUS of 33 for the school
         * mask 126, SkillLine 802 "Warlock - General", acquired with the class), the passive behind "the critical damage
         * bonus" of #913's To prove 2 (the mage's copy is read in `mage/fire/ScenariosMageOrb.cpp`) on a level 85 Destruction
         * warlock. The passive is read as the stage leaves it (held or not; when the stage did not teach it, it is put on him
         * by call with him as its caster), the crit damage of Shadow Bolt (686, a Shadow spell of the magic damage class) for a
         * base damage of 1,000 on the Camel read with it (UnitCombat::SpellCriticalDamageBonus) and again after it is taken off him
         * by call. Steps, each a wait whose act is named:
         *  1. at 0.3 s: the passive read, the crit damage read with it, it taken off him, read again; the step lasts 0.3 s;
         *  2. at 0.6 s: the step marks the end.
         *
         * `critdamage`: `critdamage=taught=<1 when the stage taught it>,crit=<with>/<without>`, the damage of a crit of a 1,000
         * damage hit. OK when the two are what `Combat::SpellCritDamageBonusBase` makes of them (`combat/SpellBonus.h:53-77`):
         * 1,000 + 500 (a spell's crit is 50 percent more) = 1,500 without, and with the passive the bonus part grows by 33
         * percent of the 1,500: 1,000 + 500 + 495 = 1,995. This is a pin of the server's model: #913 names the passive and no
         * number, no capture of a warlock crit is named for it, and the number is the 33 of 85801's data (the same x1.33
         * the Orb scenario's expected hit takes for the mage's copy). The master reads the same rows: the line is the same on
         * both trees.
         */
        class WarlockCritDamageBonus : public WarlockProofScenario
        {
        public:
            WarlockCritDamageBonus() : WarlockProofScenario("warlock-crit-damage-bonus", 1413, "critdamage") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kReadMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return PrintsAnd(PrintsWith({}), Extra());
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    reads["read"] = 1;
                    return;
                }
                reads["ran"] = 1;
                if (k != 0 || !camel)
                {
                    return;
                }
                SpellEntry const* bolt = sSpellStore.LookupEntry(kShadowBolt);
                if (!bolt)
                {
                    m_rec.Note("Shadow Bolt is not in the spell store");
                    return;
                }
                bool const taught = p->Auras().HasAura(kPassive);
                reads["taught"] = taught ? 1 : 0;
                if (!taught)
                {
                    PutAura(p, kPassive, p);
                }
                reads["held"] = Holds(p, kPassive);
                reads["with"] = int64(p->Combat().SpellCriticalDamageBonus(bolt, kBase, camel));
                p->Auras().RemoveAurasDueToSpell(kPassive);
                reads["without"] = int64(p->Combat().SpellCriticalDamageBonus(bolt, kBase, camel));
                reads["dmgClass"] = int64(bolt->GetDmgClass());
                m_rec.Note(std::string("his critical damage bonus passive ") + (taught ? "came with the stage" : "put on him by call") + "; the damage of a crit of " + U(kBase) +
                           " with it " + std::to_string(reads["with"]) + ", without it " + std::to_string(reads["without"]));
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                bool ran = true;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    ran = ran && Kept(st, k, "ran") == 1 && Kept(st, k, "read") == 1;
                }
                ran = ran && Kept(st, 0, "held") == 1;
                uint32 const dmgClass = uint32(Kept(st, 0, "dmgClass"));
                int64 const with = Kept(st, 0, "with");
                int64 const without = Kept(st, 0, "without");
                int64 const wantWith = int64(kBase) + Combat::SpellCritDamageBonusBase(kBase, dmgClass, kPassivePoints);
                int64 const wantWithout = int64(kBase) + Combat::SpellCritDamageBonusBase(kBase, dmgClass, 0);
                bool const ok = ran && with == wantWith && without == wantWithout;
                std::string const value = "critdamage=taught=" + std::to_string(Kept(st, 0, "taught")) + ",crit=" + Num(with) + "/" + Num(without);
                std::string const detail =
                    "DPS Caster Crit Damage Bonus (" + U(kPassive) + ") adds 33 percent of the crit's 1,500 to the 1,000 hit's crit damage: " + std::to_string(wantWith) + " with it, " +
                    std::to_string(wantWithout) + " without";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kPassive = 85801;
            static constexpr uint32 kShadowBolt = 686;
            static constexpr uint32 kBase = 1000;               ///< the hit the crit damage is asked for
            static constexpr int32 kPassivePoints = 33;         ///< 85801's effect (`spell_info.py 85801`)
            static constexpr uint32 kReadMs = 300;
            static constexpr uint32 kEndMs = 300;
            static constexpr size_t kSteps = 2;

            static std::vector<SpellPrint> Extra()
            {
                return {
                    // 85801: 26 fields, fnv d16e3566
                    { 85801, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 163 }, { "eff0.EffectBasePoints", 33 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 686: 26 fields, fnv 6ec63164
                    { 686, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1061226021 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }
        };
    }

    void RegisterWarlockClassSpellsScenarios(Runner& r)
    {
        r.Register(new WarlockNethermancy());
        r.Register(new WarlockCritDamageBonus());
    }
}
