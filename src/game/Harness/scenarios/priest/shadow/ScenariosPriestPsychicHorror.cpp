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

#include "Harness/StagedCasterScenario.h"
#include "Harness/scenarios/priest/PriestScenarioHelpers.h"
#include "data/dbc/DBCStores.h"
#include "spells/data/SpellMgr.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPriestPsychicHorror.cpp
 * @brief The Shadow priest's Psychic Horror scenario, order 1447: the stun the spell puts on its target and the disarm
 * it triggers.
 */

namespace Harness
{
    using namespace PriestScenarios;

    namespace
    {
        /**
         * S1447 `priest-psychic-horror`: Psychic Horror (64044), which has the client's text "terrify the target,
         * causing them to tremble in horror for 3 sec and drop their main hand and ranged weapons for 10 sec".
         * Claim (#904's close comment): it works as the client data has it, but no scenario proves it. Its effect 0 is
         * a stun aura (12) of the mechanic Horror (24) for 3 s; its effect 1 triggers 64058, a disarm of the main hand
         * (67) and of the ranged weapon (278) for 10 s. Staged: a level 85 human priest, Shadow his primary tree through
         * Darkness 1 (talent 9032), Psychic Horror learned by call (the talent that gives it needs twenty points of the
         * tree; the cast does not read the talent), Precision on him before the cast; the Camel ten yards in front of
         * him. Steps:
         *  1. Psychic Horror at the Camel, read kControlReadMs after it starts;
         *  2. a wait, kLateMs after the cast starts: the stun's 3 s are over, the disarm's 10 s are not.
         *
         * `psychicHorror`: `stun=<64044's full duration in ms on the Camel; -1 for none>/<the Camel stunned at the
         * read, 1 or 0>,disarm=<64058's full duration; -1>/<main hand disarmed 1 or 0>/<a disarm aura of the ranged
         * weapon held 1 or 0>,cooldown=<1 when his 64044 is on cooldown>,late=<stunned>/<disarmed>/<holder of 64058
         * held>`. With S, A the durations of 64044 and 64058 in the client's data (3000 and 10000), OK when the data
         * hold the stun aura (12) of the mechanic Horror (24) in effect 0 and 64058 as effect 1's trigger, the Camel
         * holds both for S and A, is stunned and disarmed at the first read, holds the ranged disarm, his cast is on
         * cooldown, and at the late read the Camel is no longer stunned but is still disarmed. Master reads the same.
         */
        class PriestPsychicHorror : public PriestShadowControlScenario
        {
        public:
            PriestPsychicHorror() : PriestShadowControlScenario("priest-psychic-horror", 1447, "psychicHorror") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return { { kDarkness, 0 } }; }
            std::vector<uint32> Spells() const override { return { kPsychicHorror }; }
            std::vector<Step> Steps() const override
            {
                return { AuraCast(kPsychicHorror, kLateMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = CommonPrints();
                std::vector<SpellPrint> own = {
// 64044: 49 fields, fnv fd3a0bde
{ 64044, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 24 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 64058 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 64058: 49 fields, fnv 3bf8eaa7
{ 64058, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 67 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 3 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 278 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 3 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                };
                prints.insert(prints.end(), own.begin(), own.end());
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (k == kCast && !atRead)
                {
                    SpellEntry const* info = sSpellStore.LookupEntry(kPsychicHorror);
                    SpellEffectEntry const* stun = info ? info->GetSpellEffect(EFFECT_INDEX_0) : NULL;
                    SpellEffectEntry const* trigger = info ? info->GetSpellEffect(EFFECT_INDEX_1) : NULL;
                    reads["dataAura"] = stun ? int64(stun->EffectAura) : -1;
                    reads["dataMechanic"] = stun ? int64(stun->EffectMechanic) : -1;
                    reads["dataTrigger"] = trigger ? int64(trigger->EffectTriggerSpell) : -1;
                    reads["stunData"] = DurationMs(kPsychicHorror);
                    reads["disarmData"] = DurationMs(kDisarm);
                    m_rec.Note("the data: effect 0 aura " + Shown(reads["dataAura"]) + ", mechanic " + Shown(reads["dataMechanic"]) +
                               ", effect 1 triggers " + Shown(reads["dataTrigger"]) + "; durations " +
                               Shown(reads["stunData"]) + "/" + Shown(reads["disarmData"]) + " ms");
                    return;
                }
                if ((k == kCast) != atRead)
                {
                    return;
                }
                SpellAuraHolder* stun = target->Auras().GetSpellAuraHolder(kPsychicHorror, p->GetObjectGuid());
                SpellAuraHolder* disarm = target->Auras().GetSpellAuraHolder(kDisarm, p->GetObjectGuid());
                reads["stunMs"] = stun ? int64(stun->GetAuraMaxDuration()) : -1;
                reads["disarmMs"] = disarm ? int64(disarm->GetAuraMaxDuration()) : -1;
                reads["stunned"] = target->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_STUNNED) ? 1 : 0;
                reads["disarmed"] = target->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_DISARMED) ? 1 : 0;
                reads["ranged"] = target->Auras().HasAuraType(SPELL_AURA_MOD_DISARM_RANGED) ? 1 : 0;
                reads["cooldown"] = p->HasSpellCooldown(kPsychicHorror) ? 1 : 0;
                m_rec.Note("the Camel's " + U(kPsychicHorror) + " " + Shown(reads["stunMs"]) + " ms, " + U(kDisarm) + " " +
                           Shown(reads["disarmMs"]) + " ms; stunned " + Shown(reads["stunned"]) + ", disarmed " +
                           Shown(reads["disarmed"]) + ", ranged disarm " + Shown(reads["ranged"]) + "; his cast on cooldown " +
                           Shown(reads["cooldown"]));
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                const int64 stunData = Kept(st, kCast, "stunData");
                const int64 disarmData = Kept(st, kCast, "disarmData");
                const bool data = Kept(st, kCast, "dataAura") == int64(SPELL_AURA_MOD_STUN) &&
                                  Kept(st, kCast, "dataMechanic") == int64(MECHANIC_HORROR) &&
                                  Kept(st, kCast, "dataTrigger") == int64(kDisarm) && stunData > 0 && disarmData > 0;
                const bool first = Kept(st, kCast, "stunMs") == stunData && Kept(st, kCast, "disarmMs") == disarmData &&
                                   Kept(st, kCast, "stunned") == 1 && Kept(st, kCast, "disarmed") == 1 &&
                                   Kept(st, kCast, "ranged") == 1 && Kept(st, kCast, "cooldown") == 1;
                const bool late = Kept(st, kLate, "stunned") == 0 && Kept(st, kLate, "disarmed") == 1 &&
                                  Kept(st, kLate, "disarmMs") == disarmData;
                const bool ok = data && first && late && !st.seen[kCast].missed;
                const std::string value =
                    "stun=" + Shown(Kept(st, kCast, "stunMs")) + "/" + Shown(Kept(st, kCast, "stunned")) + ",disarm=" +
                    Shown(Kept(st, kCast, "disarmMs")) + "/" + Shown(Kept(st, kCast, "disarmed")) + "/" +
                    Shown(Kept(st, kCast, "ranged")) + ",cooldown=" + Shown(Kept(st, kCast, "cooldown")) + ",late=" +
                    Shown(Kept(st, kLate, "stunned")) + "/" + Shown(Kept(st, kLate, "disarmed")) + "/" +
                    Shown(Kept(st, kLate, "disarmMs"));
                return value + (ok ? "(OK: " : "(BUG: ") + "wanted the stun of the Horror mechanic for " + Shown(stunData) +
                       " ms and the disarm of both weapons for " + Shown(disarmData) + " ms, the Camel stunned and disarmed " +
                       "at the read, then disarmed and no longer stunned; the data " + (data ? "agree" : "differ") + ")";
            }

        private:
            static constexpr uint32 kPsychicHorror = 64044;
            static constexpr uint32 kDisarm = 64058;
            static constexpr uint32 kLateMs = 4200;
            static constexpr uint32 kEndMs = 600;
            static constexpr uint32 kCast = 0;
            static constexpr uint32 kLate = 1;
            static constexpr size_t kSteps = 2;

            /// The duration of `spell` in the client's data in ms; 0 when the store lacks it.
            static int64 DurationMs(uint32 spell)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                return info ? int64(GetSpellDuration(info)) : 0;
            }
        };
    }

    void RegisterPriestPsychicHorrorScenarios(Runner& r)
    {
        r.Register(new PriestPsychicHorror());
    }
}
