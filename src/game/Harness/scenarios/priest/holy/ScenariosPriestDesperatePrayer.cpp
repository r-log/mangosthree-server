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
#include "entities/player/Player.h"
#include "entities/unit/UnitAuras.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPriestDesperatePrayer.cpp
 * @brief Echo of Light from a percent heal, order 3009.
 */

namespace Harness
{
    namespace
    {
        /**
         * S3009 `priest-desperate-prayer-echo`: a Holy priest's Desperate Prayer (19236, a percent heal) leaves his
         * Echo of Light (77489) on him, as every other heal of his does. Staged: a level 85 human priest with Divine
         * Fury 1
         * (which names the Holy tree) and the mastery spell (86475), at a quarter of his health. One wait, at which he
         * casts Desperate Prayer at himself as the client does; read a wait later.
         *
         * `desperateEcho`: `healed=<1 when his health rose, else 0>,echo=<1 when he holds his 77489, else 0>`. OK when
         * healed=1,echo=1; before the change the heal left no Echo (echo=0).
         */
        class PriestDesperatePrayerEcho : public StagedCasterScenario
        {
        public:
            PriestDesperatePrayerEcho() : StagedCasterScenario("priest-desperate-prayer-echo", 3009, "desperateEcho",
                CLASS_PRIEST) {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return { { kDivineFury, 0 } }; }
            std::vector<uint32> Spells() const override { return { kMasterySpell, kDesperatePrayer }; }
            bool Heals() const override { return true; }
            std::vector<Step> Steps() const override { return { Wait(kStepMs), Wait(kStepMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return {
                    { 18530, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -150 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 1053824 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    { 77485, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1067450368 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectSpellClassMask.Flags", 33554432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 125 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    { 86475, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 318 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    { 87336, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 576742382312103424 }, { "eff0.EffectSpellClassMask.Flags2", 2129924 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 22 }, { "eff1.EffectSpellClassMask.Flags", 10485824 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    { 19236, { { "eff0.present", 1 }, { "eff0.Effect", 136 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    { 77489, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 8 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 217 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.EffectSpellClassMask.Flags", 17592186044416 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*target*/) override
            {
                if (atRead)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[0].reads;
                if (k == 0)
                {
                    p->SetHealth(p->GetMaxHealth() / 4);
                    reads["before"] = p->GetHealth();
                    CastAsHandler(p, kDesperatePrayer, p, 1);
                }
                else
                {
                    reads["healed"] = int64(p->GetHealth()) > reads["before"] ? 1 : 0;
                    reads["echo"] = p->Auras().GetSpellAuraHolder(kEcho, p->GetObjectGuid()) ? 1 : 0;
                    m_rec.Note("after his " + U(kDesperatePrayer) + ": healed " + std::to_string(reads["healed"]) +
                               ", his " + U(kEcho) + " " + (reads["echo"] ? "held" : "not held"));
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.seen.empty() || !st.seen[0].reads.count("echo"))
                {
                    return "BUG(steps not run)";
                }
                std::map<std::string, int64> const& reads = st.seen[0].reads;
                std::string const line = "healed=" + std::to_string(reads.at("healed")) +
                                         ",echo=" + std::to_string(reads.at("echo"));
                return line + (line == "healed=1,echo=1" ? "(OK: " : "(BUG: ") +
                       "wanted healed=1,echo=1: Desperate Prayer's heal leaves his Echo of Light)";
            }

        private:
            static constexpr uint32 kDivineFury = 9549;
            static constexpr uint32 kMasterySpell = 86475;
            static constexpr uint32 kDesperatePrayer = 19236;
            static constexpr uint32 kEcho = 77489;
            static constexpr uint32 kStepMs = 2000;
        };
    }

    void RegisterPriestDesperatePrayerScenarios(Runner& r)
    {
        r.Register(new PriestDesperatePrayerEcho());
    }
}
