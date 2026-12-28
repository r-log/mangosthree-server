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
#include "entities/creature/Creature.h"
#include "entities/player/Player.h"
#include "entities/unit/UnitAuras.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPriestGrace.cpp
 * @brief Grace from Heal, order 3007.
 */

namespace Harness
{
    namespace
    {
        /**
         * S3007 `priest-grace-heal`: the priest's Heal (2050) gives his target a stack of his Grace (77613). Retail
         * 4.3.4:
         * Grace's talent (47517) procs off Heal as off Flash Heal, Greater Heal and Penance. Staged: a level 85 human
         * priest with Grace 2, Heal learned, the Camel his friend (his faction by call) at half its health. Steps: a
         * wait at which he casts Heal at the Camel as the client does, and a wait long enough for the cast to land.
         *
         * `graceHeal`: `healed=<1 when the Camel's health rose, else 0>,grace=<his 77613 stacks on the Camel>`. OK when
         * healed=1,grace=1; before the change Heal gave no Grace (grace=0).
         */
        class PriestGraceHeal : public StagedCasterScenario
        {
        public:
            PriestGraceHeal() : StagedCasterScenario("priest-grace-heal", 3007, "graceHeal", CLASS_PRIEST) {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return { { kGraceTalent,
                kGraceRankIndex } }; }
            std::vector<uint32> Spells() const override { return { kHeal }; }
            bool Heals() const override { return true; }
            std::vector<Step> Steps() const override { return { Wait(kCastMs), Wait(kCastMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return {
                    { 2050, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1052334096 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    { 47517, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 281474976716800 }, { "eff0.EffectTriggerSpell", 77613 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    { 47930, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 283 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 281630019427905 }, { "eff0.EffectSpellClassMask.Flags2", 2147533828 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    { 77613, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 283 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 281630019427905 }, { "eff0.EffectSpellClassMask.Flags2", 2147533828 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
            {
                std::map<std::string, int64>& reads = st.seen[0].reads;
                if (k == 0 && !atRead)
                {
                    target->setFaction(p->getFaction());
                    target->SetHealth(target->GetMaxHealth() / 2);
                    reads["before"] = target->GetHealth();
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    CastAsHandler(p, kHeal, target, 1);
                }
                else if (k == 1 && !atRead)
                {
                    reads["healed"] = int64(target->GetHealth()) > reads["before"] ? 1 : 0;
                    SpellAuraHolder* grace = target->Auras().GetSpellAuraHolder(kGrace, p->GetObjectGuid());
                    reads["grace"] = grace ? int64(grace->GetStackAmount()) : 0;
                    m_rec.Note("the Camel after his " + U(kHeal) + ": healed " + std::to_string(reads["healed"]) +
                               ", his " + U(kGrace) + " stacks " + std::to_string(reads["grace"]));
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.seen.empty() || !st.seen[0].reads.count("grace"))
                {
                    return "BUG(steps not run)";
                }
                std::map<std::string, int64> const& reads = st.seen[0].reads;
                std::string const line = "healed=" + std::to_string(reads.at("healed")) +
                                         ",grace=" + std::to_string(reads.at("grace"));
                return line + (line == "healed=1,grace=1" ? "(OK: " : "(BUG: ") +
                       "wanted healed=1,grace=1: his Heal gives the target a stack of his Grace)";
            }

        private:
            static constexpr uint32 kGraceTalent = 8625;
            static constexpr uint32 kGraceRankIndex = 1;
            static constexpr uint32 kHeal = 2050;
            static constexpr uint32 kGrace = 77613;
            static constexpr uint32 kCastMs = 4000;
        };
    }

    void RegisterPriestGraceScenarios(Runner& r)
    {
        r.Register(new PriestGraceHeal());
    }
}
