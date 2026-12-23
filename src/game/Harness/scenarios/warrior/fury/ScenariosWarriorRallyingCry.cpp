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

#include "Harness/scenarios/warrior/WarriorScenarioHelpers.h"
#include "data/dbc/DBCStores.h"
#include "entities/player/PlayerRegistry.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarriorRallyingCry.cpp
 * @brief The scenario of Rallying Cry (1859): 20 percent of each group member's own maximum health for 10 s.
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of Rallying Cry (97462) and its buff (97463), as prints.py writes them from the client data; the base
        /// prints (the stances, Defensive State, Victorious State and Victorious) come from WarriorPrints.
        std::vector<SpellPrint> const& RallyingCryPrints()
        {
            static std::vector<SpellPrint> const prints = WarriorPrints(
            {
// 97462: 26 fields, fnv dca06fae
{ 97462, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 10 }, { "eff0.EffectRadiusIndex_1", 10 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 97463: 26 fields, fnv b7d35e84
{ 97463, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 34 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1859 `warrior-rallying-cry`: a level 85 human warrior in Battle Stance, taught Rallying Cry (97462), in a group with
         * two friends of other maximum healths (priests of level 85 and of level 60), each four yards to his side. Steps:
         *  1. his group and the three maximum healths read;
         *  2. Rallying Cry cast at himself (the cooldown taken off him by call), the three maximum healths read at once;
         *  3. 10.5 s later (the buff's 10 s run out), the three maximum healths read again; the friends leave the group.
         * The client's text of 97462 is "Temporarily grants you and all party or raid members within 30 yards 20% of maximum
         * health for 10 sec. After the effect expires, the health is lost." (an effect of 20 on the group, and a maximum health
         * aura, 97463, of 10 s); the retail 4.3.4 sniff (build 15595, 2012-05-28) has 97463 on 12 units after 4 casts (packet
         * 61626), and a pet hit by it went 114510 / 114510 -> 137412 / 137412: the current health rises with the maximum.
         *
         * `rallyingCry`: `value=<the effect's value>,gain=<him>/<first friend>/<second friend>,life=<the same three>,
         * after=<his maximum health after the 10 s>/<the friends'>` with each gain the rise of the unit's maximum health at
         * step 2 and `ok` or `off` after it for the own 20 percent of the unit's maximum (truncated), each `life` the same for
         * the unit's current health (all three stand at full health before the cast), and `after` the maximum and the current
         * health of each back to what it was. OK at `value=20,gain=ok/ok/ok,life=ok/ok/ok,after=ok/ok/ok`. The value is UnitCombat::CalculateSpellDamage's read of the effect
         * without base points, judged against the client's 20: the cast always gave 20 (it passes the effect's base points), and
         * the read gave 21 until the legacy value rule (#941), which reads a die-0 effect as its base points. The gains are judged
         * against the client's 20 percent of each unit's own maximum (truncated), and against the amount of the buff's applied aura (97463's
         * health points, which the cast sets from that 20) that must be the same, the box trace showing the maximum health rising by
         * exactly 20 percent (45447 to 54536). The master has no
         * Rallying Cry rule: `gain=off/off/off,life=off/off/off` (BUG).
         */
        class WarriorRallyingCry : public WarriorPartyScenario
        {
        public:
            WarriorRallyingCry() : WarriorPartyScenario("warrior-rallying-cry", 1859, "rallyingCry") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kRallyingCry }; }

            /// A heal of the maximum health aura is the one thing the cast gives (noPersistence reads it).
            bool Heals() const override { return true; }

            void AfterStage(Player& p) override
            {
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
                m_first = ObjectGuid();
                m_second = ObjectGuid();
                if (Player* mate = JoinParty(p, kFirstSide, kFirstLevel))
                {
                    m_first = mate->GetObjectGuid();
                }
                if (Player* mate = JoinParty(p, kSecondSide, kSecondLevel))
                {
                    m_second = mate->GetObjectGuid();
                }
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps(kSteps);
                steps[kPrep] = Wait(kShortMs);
                steps[kCry] = Wait(kShortMs);
                steps[kEnd] = Wait(kShortMs);
                steps[kCry].everyMs = kRunOutMs;
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return RallyingCryPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                Player* first = sPlayerRegistry.Find(m_first);
                Player* second = sPlayerRegistry.Find(m_second);
                if (k == kPrep)
                {
                    reads["party"] = PartyMembers(*p);
                    reads["mates"] = (first ? 1 : 0) + (second ? 1 : 0);
                    // the buff's own value: the effect of the cast, as the engine reads it at his level
                    SpellEntry const* info = sSpellStore.LookupEntry(kRallyingCry);
                    reads["value"] = info ? int64(p->Combat().CalculateSpellDamage(p, info, EFFECT_INDEX_0)) : -1;
                    reads["stance"] = p->GetShapeshiftForm() == FORM_BATTLESTANCE ? 1 : 0;
                }
                else if (k == kCry)
                {
                    reads["held"] = Holds(p, kBuff);
                    p->Casting().RemoveSpellCooldown(kRallyingCry, true);
                    p->Casting().RemoveSpellCategoryCooldown(kCategory, true);
                    reads["cast"] = int64(CastAsHandler(p, kRallyingCry, p, uint8(k + 1)));
                }
                else
                {
                    GroupBreak(p, { first, second });
                }
                if (k == kPrep || k == kCry || k == kEnd)
                {
                    reads["maxHim"] = int64(p->GetMaxHealth());
                    reads["maxFirst"] = first ? int64(first->GetMaxHealth()) : -1;
                    reads["maxSecond"] = second ? int64(second->GetMaxHealth()) : -1;
                    // the buff's own amount as the cast applied it: the health points it gives (97462's dummy effect passes the
                    // percent to the buff as base points, so the buff's amount is that share of the unit's maximum health)
                    Aura const* buffHim = p->Auras().GetAura(kBuff, EFFECT_INDEX_0);
                    Aura const* buffFirst = first ? first->Auras().GetAura(kBuff, EFFECT_INDEX_0) : NULL;
                    Aura const* buffSecond = second ? second->Auras().GetAura(kBuff, EFFECT_INDEX_0) : NULL;
                    reads["buffHim"] = buffHim ? int64(buffHim->GetModifier()->m_amount) : -1;
                    reads["buffFirst"] = buffFirst ? int64(buffFirst->GetModifier()->m_amount) : -1;
                    reads["buffSecond"] = buffSecond ? int64(buffSecond->GetModifier()->m_amount) : -1;
                    reads["curHim"] = int64(p->GetHealth());
                    reads["curFirst"] = first ? int64(first->GetHealth()) : -1;
                    reads["curSecond"] = second ? int64(second->GetHealth()) : -1;
                    reads["holdFirst"] = Holds(first, kBuff);
                    reads["holdSecond"] = Holds(second, kBuff);
                    m_rec.Note("step " + U(k) + ": maximum health " + std::to_string(reads["maxHim"]) + " / " + std::to_string(reads["maxFirst"]) +
                               " / " + std::to_string(reads["maxSecond"]) + " (him, the friends), the buff held " + std::to_string(Holds(p, kBuff)) +
                               "/" + std::to_string(reads["holdFirst"]) + "/" + std::to_string(reads["holdSecond"]) + "; health " +
                               std::to_string(reads["curHim"]) + " / " + std::to_string(reads["curFirst"]) + " / " + std::to_string(reads["curSecond"]) + "; cast " +
                               std::to_string(reads["cast"]));
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(kSteps) + ")";
                }
                int64 const value = Kept(st, kPrep, "value");
                int64 const buff[3] = { Kept(st, kCry, "buffHim"), Kept(st, kCry, "buffFirst"), Kept(st, kCry, "buffSecond") };
                int64 const before[3] = { Kept(st, kPrep, "maxHim"), Kept(st, kPrep, "maxFirst"), Kept(st, kPrep, "maxSecond") };
                int64 const during[3] = { Kept(st, kCry, "maxHim"), Kept(st, kCry, "maxFirst"), Kept(st, kCry, "maxSecond") };
                int64 const after[3] = { Kept(st, kEnd, "maxHim"), Kept(st, kEnd, "maxFirst"), Kept(st, kEnd, "maxSecond") };
                int64 const curBefore[3] = { Kept(st, kPrep, "curHim"), Kept(st, kPrep, "curFirst"), Kept(st, kPrep, "curSecond") };
                int64 const curDuring[3] = { Kept(st, kCry, "curHim"), Kept(st, kCry, "curFirst"), Kept(st, kCry, "curSecond") };
                int64 const curAfter[3] = { Kept(st, kEnd, "curHim"), Kept(st, kEnd, "curFirst"), Kept(st, kEnd, "curSecond") };
                bool const staged = Kept(st, kPrep, "stance") == 1 && Kept(st, kPrep, "party") == 3 && Kept(st, kPrep, "mates") == 2 &&
                                    Kept(st, kCry, "cast") == int64(kRallyingCry) && before[0] > 0 && before[1] > 0 && before[2] > 0 &&
                                    before[1] != before[2] && before[0] != before[1] && before[0] != before[2] &&
                                    curBefore[0] == before[0] && curBefore[1] == before[1] && curBefore[2] == before[2];
                std::string gain;
                std::string life;
                std::string back;
                for (uint32 unit = 0; unit < 3; ++unit)
                {
                    // the client's 20 percent of the unit's own maximum, which the buff's applied amount must equal as well
                    int64 const wanted = before[unit] * kClientPercent / 100;
                    gain += std::string(unit ? "/" : "") +
                            (wanted > 0 && during[unit] - before[unit] == wanted && buff[unit] == wanted ? "ok" : "off");
                    life += std::string(unit ? "/" : "") + (wanted > 0 && curDuring[unit] - curBefore[unit] == wanted ? "ok" : "off");
                    back += std::string(unit ? "/" : "") +
                            (after[unit] == before[unit] && curAfter[unit] == curBefore[unit] ? "ok" : "off");
                }
                std::string const line = "value=" + std::to_string(value) + ",gain=" + gain + ",life=" + life + ",after=" + back;
                if (!staged)
                {
                    return "INVALID(his group, the friends' maximum healths or the cast were not staged as the scenario needs them: " + line + ")";
                }
                bool const ok = value == kClientPercent && gain == "ok/ok/ok" && life == "ok/ok/ok" && back == "ok/ok/ok";
                std::string const detail =
                    "Rallying Cry (97462) gives each member of his group 20 percent of his own maximum health, the maximum and the "
                    "current health together (97463, a maximum health aura) for 10 s, the three of different maxima " + std::to_string(before[0]) + "/" + std::to_string(before[1]) + "/" +
                    std::to_string(before[2]) + ", and takes it back when the aura ends; the master has no such rule";
                return line + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The steps, in order.
            enum : uint32
            {
                kPrep, kCry, kEnd,
                kSteps
            };

            static constexpr int64 kClientPercent = 20;     ///< the client's amount of 97462's effect
            static constexpr uint32 kRallyingCry = 97462;
            static constexpr uint32 kBuff = 97463;
            static constexpr uint32 kCategory = 1251;       ///< Rallying Cry's category (180 s)
            static constexpr uint32 kFirstLevel = 85;
            static constexpr uint32 kSecondLevel = 60;
            static constexpr float kFirstSide = 4.0f;
            static constexpr float kSecondSide = -4.0f;
            static constexpr uint32 kShortMs = 500;
            static constexpr uint32 kRunOutMs = 10500;      ///< the buff's 10 s, and a half second

            ObjectGuid m_first;     ///< the level 85 friend
            ObjectGuid m_second;    ///< the level 60 friend
        };
    }

    void RegisterWarriorRallyingCryScenarios(Runner& r)
    {
        r.Register(new WarriorRallyingCry());
    }
}
