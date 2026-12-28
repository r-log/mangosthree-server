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
#include "data/dbc/DBCStores.h"
#include "entities/unit/UnitAuras.h"
#include "spells/pipeline/Spell.h"

#include <cstdio>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPriestMassDispel.cpp
 * @brief The priest's Mass Dispel scenario, order 3670: one cast at twelve enemies that carry two Magic buffs each.
 */

namespace Harness
{
    namespace
    {
        /**
         * S3670 `priest-mass-dispel`: Mass Dispel (32375) takes at most 10 enemies, the nearest to its point, and one
         * Magic effect off each. Staged: a level 85 human priest; twelve Camels, ten within 3 yards of the first one,
         * two 8 yards from it, each with Renew (139) and Power Word: Shield (17) put on it by call. He casts Mass
         * Dispel at the first Camel's feet; 3 s later the auras left on each are read.
         *
         * `massDispel`: `removed=<the auras gone from the twelve>,near=<those left on the ten near>,far=<those left on
         * the two far>`. OK at removed=10, near=10, far=4.
         */
        class PriestMassDispel : public StagedCasterScenario
        {
        public:
            PriestMassDispel() : StagedCasterScenario("priest-mass-dispel", 3670, "massDispel", CLASS_PRIEST) {}

        protected:
            PriestMassDispel(char const* name, int order, char const* verdict)
                : StagedCasterScenario(name, order, verdict, CLASS_PRIEST) {}

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return std::vector<std::pair<uint32, uint32> >();
            }
            std::vector<uint32> Spells() const override { return { kMassDispel }; }

            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { 1.0f, 0.0f }, { -1.0f, 0.0f }, { 0.0f, 1.0f }, { 0.0f, -1.0f }, { 2.0f, 2.0f },
                         { -2.0f, 2.0f }, { 2.0f, -2.0f }, { -2.0f, -2.0f }, { 3.0f, 0.0f },
                         { 8.0f, 0.0f }, { 0.0f, 8.0f } };
            }

            std::vector<Step> Steps() const override { return { Wait(kCastMs), Wait(kStepMs) }; }

            std::vector<SpellPrint> Prints() const override { return std::vector<SpellPrint>(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
            {
                if (atRead || k >= kSteps || !target)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (k == 0)
                {
                    for (ObjectGuid const& guid : st.targets)
                    {
                        if (Creature* camel = Get(guid))
                        {
                            PutReadyAura(camel, kRenew, kBuffMs);
                            PutReadyAura(camel, kShield, kBuffMs);
                        }
                    }
                    Force(p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);     // no enemy is missed
                    CastAtPoint(p, target);
                    return;
                }
                DropForced();
                int64 nearLeft = 0;
                int64 farLeft = 0;
                for (size_t i = 0; i < st.targets.size(); ++i)
                {
                    Creature* camel = Get(st.targets[i]);
                    if (!camel)
                    {
                        continue;
                    }
                    int64 const held = (camel->Auras().HasAura(kRenew) ? 1 : 0) +
                                       (camel->Auras().HasAura(kShield) ? 1 : 0);
                    (i < kNear ? nearLeft : farLeft) += held;
                }
                reads["near"] = nearLeft;
                reads["far"] = farLeft;
                m_rec.Note("after Mass Dispel: auras left on the ten near Camels " + std::to_string(nearLeft) +
                           ", on the two far " + std::to_string(farLeft) + " (of " + U(uint32(st.targets.size())) +
                           " Camels)");
            }

            std::string Own(St const& st) const override
            {
                if (st.seen.size() != kSteps || st.targets.size() != kCamels)
                {
                    return "BUG(steps or Camels missing)";
                }
                std::map<std::string, int64> const& reads = st.seen[1].reads;
                int64 const nearLeft = reads.count("near") ? reads.at("near") : -1;
                int64 const farLeft = reads.count("far") ? reads.at("far") : -1;
                int64 const removed = nearLeft >= 0 && farLeft >= 0 ? int64(2 * kCamels) - nearLeft - farLeft : -1;
                bool const ok = removed == 10 && nearLeft == 10 && farLeft == 4;
                std::string const value = "removed=" + std::to_string(removed) + ",near=" + std::to_string(nearLeft) +
                                          ",far=" + std::to_string(farLeft);
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "wanted one buff off each of the ten nearest Camels and both left on the two farthest)";
            }

            static constexpr uint32 kMassDispel = 32375;
            static constexpr uint32 kRenew = 139;
            static constexpr uint32 kShield = 17;
            static constexpr int32 kBuffMs = 30000;
            static constexpr uint32 kCastMs = 3000;
            static constexpr uint32 kStepMs = 1000;
            static constexpr size_t kSteps = 2;
            static constexpr size_t kNear = 10;
            static constexpr size_t kCamels = 12;

            /// His cast of Mass Dispel at the Camel's feet, as the cast handler starts a ground cast.
            void CastAtPoint(Player* p, Creature* camel)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(kMassDispel);
                if (!info || !p->HasActiveSpell(kMassDispel))
                {
                    m_rec.Note("his spellbook refuses " + U(kMassDispel));
                    return;
                }
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                SpellCastTargets targets;
                targets.setDestination(camel->Where().X(), camel->Where().Y(), camel->Where().Z());
                Spell* spell = new Spell(p, info, false, p->GetObjectGuid(), NULL);
                spell->m_cast_count = 1;
                spell->m_glyphIndex = 0;
                spell->SpellStart(&targets, NULL);
                m_rec.Note("he casts " + U(kMassDispel) + " at the first Camel's feet");
            }
        };

        /**
         * S3675 `priest-mass-dispel-shield`: Mass Dispel takes Divine Shield (642) off an enemy who stands alone. Staged:
         * the priest and one Camel, on which the shield is put by call. He casts at its feet; 3 s later it is read.
         *
         * `massDispelShield`: `before=<the shield at the cast>,after=<the shield at the read>`. OK at 1 and 0.
         */
        class PriestMassDispelShield : public PriestMassDispel
        {
        public:
            PriestMassDispelShield() : PriestMassDispel("priest-mass-dispel-shield", 3675, "massDispelShield") {}

        protected:
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return std::vector<std::pair<float, float> >();
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
            {
                if (atRead || k >= kSteps || !target)
                {
                    return;
                }
                if (k == 0)
                {
                    PutReadyAura(target, kDivineShield, kBuffMs);
                    CastAtPoint(p, target);
                }
                st.seen[k].reads["shield"] = target->Auras().HasAura(kDivineShield) ? 1 : 0;
            }

            std::string Own(St const& st) const override
            {
                int64 held[kSteps] = { -1, -1 };
                for (size_t k = 0; k < kSteps && k < st.seen.size(); ++k)
                {
                    std::map<std::string, int64> const& reads = st.seen[k].reads;
                    held[k] = reads.count("shield") ? reads.at("shield") : -1;
                }
                std::string const value = "before=" + std::to_string(held[0]) + ",after=" + std::to_string(held[1]);
                return value + (held[0] == 1 && held[1] == 0 ? "(OK: " : "(BUG: ") +
                       "Mass Dispel takes Divine Shield off a lone enemy)";
            }

        private:
            static constexpr uint32 kDivineShield = 642;
        };
    }

    void RegisterPriestMassDispelScenarios(Runner& r)
    {
        r.Register(new PriestMassDispel());
        r.Register(new PriestMassDispelShield());
    }
}
