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

#include "Harness/scenarios/deathknight/DeathKnightScenarioHelpers.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosDeathKnightResilientInfection.cpp
 * @brief The scenario of Resilient Infection: a hostile dispel of a disease readies a rune (2354).
 */

namespace Harness
{
    namespace
    {
        /// The fingerprints beyond the base prints, as prints.py writes them from the client data.
        std::vector<SpellPrint> const& ResilientInfectionPrints()
        {
            static std::vector<SpellPrint> const prints = DeathKnightPrints(
            {
// 81338: 26 fields, fnv 9b50fda6
{ 81338, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 81339: 26 fields, fnv c34c7034
{ 81339, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 55078: 49 fields, fnv 4d09f4ba
{ 55078, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1053407838 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 55095: 49 fields, fnv 2afaf84b
{ 55095, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1050924810 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 342 }, { "eff1.EffectBasePoints", -20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 8 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 528: 26 fields, fnv a72aa106
{ 528, { { "eff0.present", 1 }, { "eff0.Effect", 38 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 90721: 49 fields, fnv 7147d98c
{ 90721, { { "eff0.present", 1 }, { "eff0.Effect", 146 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 146 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S2354 `deathknight-resilient-infection`: a level 85 human death knight with no talents, a priest of his
         * group, a Camel and Resilient Infection's second rank (81339) put on him. Before each step all six runes are
         * spent for long and one disease of his is put on the Camel:
         *  - `fever`: the Camel's own Cure Disease (528) takes Frost Fever (55095);
         *  - `plague`: the same takes Blood Plague (55078);
         *  - `friend`: the priest takes Frost Fever with it (the Camel on the priest's side for the cast);
         *  - `ended`: Frost Fever runs out.
         *
         * Each field names the rune that became ready. OK at `fever=frost,plague=unholy,friend=none,ended=none`; at
         * the base (BUG) `fever=none,plague=none,friend=none,ended=none`.
         */
        class DeathKnightResilientInfection : public DeathKnightProofScenario
        {
        public:
            DeathKnightResilientInfection()
                : DeathKnightProofScenario("deathknight-resilient-infection", 2354,
                                           "deathknightResilientInfection") {}

        protected:
            std::vector<SpellPrint> Prints() const override { return ResilientInfectionPrints(); }

            std::vector<Step> Steps() const override
            {
                return std::vector<Step>(kSteps, WaitRead(kEveryMs, kReadMs));
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (!p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                uint32 const disease = k == kPlague ? kBloodPlague : kFrostFever;
                if (atRead)
                {
                    reads["left"] = camel->Auras().GetSpellAuraHolder(disease, p->GetObjectGuid()) ? 1 : 0;
                    reads["ready"] = ReadRunes(*p).ready;
                    m_rec.Note("step " + U(k) + ": runes " + RuneText(ReadRunes(*p)) + ", disease " +
                               (reads["left"] ? "kept" : "gone"));
                    if (k == kFriend)
                    {
                        GroupBreak(*p);
                    }
                    return;
                }
                if (k == 0)
                {
                    PutAura(p, kTalent);
                }
                camel->Auras().RemoveAurasDueToSpell(kFrostFever);
                camel->Auras().RemoveAurasDueToSpell(kBloodPlague);
                SpendRunes(*p, kLongMs);
                DropForced();
                Force(*p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                p->CastSpell(camel, disease, true);
                DropForced();
                SpellAuraHolder* holder = camel->Auras().GetSpellAuraHolder(disease, p->GetObjectGuid());
                reads["put"] = holder ? 1 : 0;
                if (!holder)
                {
                    return;
                }
                if (k == kFever || k == kPlague)
                {
                    EnemyCastsAt(*camel, *camel, kCureDisease);
                }
                else if (k == kFriend)
                {
                    Player* priest = FriendCaster(CLASS_PRIEST);
                    if (!priest)
                    {
                        m_rec.Note("the priest was not spawned");
                        return;
                    }
                    uint32 const native = camel->getFaction();
                    camel->setFaction(priest->getFaction());
                    priest->CastSpell(camel, kCureDisease, true);
                    camel->setFaction(native);
                }
                else
                {
                    holder->SetAuraDuration(kShortMs);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run)";
                }
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    if (Kept(st, k, "put") != 1 || Kept(st, k, "left") != 0)
                    {
                        return "INVALID(the disease of step " + U(k) + " was not put on or not taken off)";
                    }
                }
                std::string const value = std::string("fever=") + Rune(st, kFever) + ",plague=" + Rune(st, kPlague) +
                                          ",friend=" + Rune(st, kFriend) + ",ended=" + Rune(st, kEnded);
                bool const ok = value == "fever=frost,plague=unholy,friend=none,ended=none";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "a hostile dispel readies a Frost rune for Frost Fever, an Unholy one for Blood Plague)";
            }

        private:
            /// The ready mask by rune places: slots 2 and 3 are unholy, 4 and 5 frost.
            static char const* Rune(St const& st, uint32 k)
            {
                int64 const ready = Kept(st, k, "ready");
                if (!ready)
                {
                    return "none";
                }
                return ready == 0x04 || ready == 0x08 ? "unholy" : ready == 0x10 || ready == 0x20 ? "frost" : "other";
            }

            static constexpr uint32 kTalent = 81339;
            static constexpr uint32 kFrostFever = 55095;
            static constexpr uint32 kBloodPlague = 55078;
            static constexpr uint32 kCureDisease = 528;
            static constexpr uint32 kLongMs = 60000;
            static constexpr uint32 kShortMs = 100;
            static constexpr uint32 kEveryMs = 2500;
            static constexpr uint32 kReadMs = 1500;
            static constexpr size_t kSteps = 4;
            static constexpr uint32 kFever = 0;
            static constexpr uint32 kPlague = 1;
            static constexpr uint32 kFriend = 2;
            static constexpr uint32 kEnded = 3;
        };
    }

    void RegisterDeathKnightResilientInfectionScenarios(Runner& r)
    {
        r.Register(new DeathKnightResilientInfection());
    }
}
