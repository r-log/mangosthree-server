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
#include "Harness/scenarios/warlock/WarlockScenarioHelpers.h"
#include "entities/creature/Pet.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarlockSingeMagic.cpp
 * @brief The Imp's Singe Magic: the harmful magic effect it burns off its warlock. Order 1408.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1408 `warlock-imp-singe-magic`: Singe Magic (89808: a DISPEL of one harmful magic effect from a friend, range 30
         * yards, a recovery of 6,000 ms) cast by his Imp (made by Summon Imp) at the warlock, who holds Frostbolt's slow
         * (116, cast by the Camel and put on him by call: a harmful magic aura). Steps, each a wait whose act is named:
         *  1. at 0.3 s: the step marks the setup;
         *  2. at 0.8 s: the Imp summoned; the step lasts 1.5 s;
         *  3. at 2.3 s: the slow put on him by call, the Imp's mana set to its maximum, Singe Magic cast at him through the
         *     pet cast handler's calls (PetCastAsHandler); the step lasts 1.0 s;
         *  4. at 3.3 s: the Imp ended.
         *
         * `singe`: `singe=known=<1 when the Imp knows 89808>,cast=<the handler's answer>,slow=<1 when he held 116 before>/<1
         * when he holds it after>`. OK at `singe=known=1,cast=255,slow=1/0`: the Imp has the spell, the cast is made (255 is
         * SPELL_CAST_OK) and the one harmful magic effect on him is gone ("Burns harmful magic off the target, removing 1
         * harmful spell from a friend", the spell's text). Source: #913's To prove 3. The master reads the same rows: the
         * line is the same on both trees.
         */
        class WarlockImpSingeMagic : public WarlockPetProof
        {
        public:
            WarlockImpSingeMagic() : WarlockPetProof("warlock-imp-singe-magic", 1408, "singe") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kSetupMs), Wait(kSummonMs), Wait(kSingeMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = Merged(PetBasics(), Extra());
                AppendDemonPrints(prints, DEMON_IMP);
                return prints;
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
                    if (k == kSingeStep)
                    {
                        reads["after"] = Holds(p, kSlow);
                    }
                    return;
                }
                reads["ran"] = 1;
                if (k == kSummonStep)
                {
                    Pet* pet = SummonDemon(*p, DEMON_IMP);
                    reads["made"] = pet && pet->GetEntry() == kImpEntry ? 1 : 0;
                    m_rec.Note(std::string("the summon made ") + (reads["made"] ? "the Imp" : "no such demon"));
                }
                else if (k == kSingeStep)
                {
                    Pet* pet = p->GetPet();
                    if (!pet)
                    {
                        m_rec.Note("he has no Imp; nothing is cast");
                        return;
                    }
                    PutAura(p, kSlow, camel);
                    reads["before"] = Holds(p, kSlow);
                    reads["known"] = pet->HasSpell(kSingeMagic) ? 1 : 0;
                    pet->SetPower(POWER_MANA, pet->GetMaxPower(POWER_MANA));
                    reads["cast"] = int64(PetCastAsHandler(p, pet, kSingeMagic, p, uint8(k + 1)));
                    m_rec.Note("his Frostbolt slow (" + U(kSlow) + "): " + (reads["before"] ? "held" : "not held") + "; the Imp knows Singe Magic: " +
                               (reads["known"] ? "yes" : "no") + "; the pet cast handler answers " + std::to_string(reads["cast"]) + " (SPELL_CAST_OK, 255, is a cast made)");
                }
                else if (k == kEndStep)
                {
                    EndSummonedDemon(p);
                }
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
                ran = ran && Kept(st, kSummonStep, "made") == 1 && Kept(st, kSingeStep, "before") == 1;
                int64 const known = Kept(st, kSingeStep, "known");
                int64 const cast = Kept(st, kSingeStep, "cast");
                int64 const after = Kept(st, kSingeStep, "after");
                bool const ok = ran && known == 1 && cast == int64(SPELL_CAST_OK) && after == 0;
                std::string const value = "singe=known=" + std::to_string(known) + ",cast=" + std::to_string(cast) + ",slow=1/" + std::to_string(after);
                std::string const detail =
                    "the Imp knows Singe Magic (" + U(kSingeMagic) + "), casts it at him and burns Frostbolt's slow (" + U(kSlow) + ") off him";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kSingeMagic = 89808;
            static constexpr uint32 kSlow = 116;                ///< Frostbolt: a harmful magic aura that slows
            static constexpr uint32 kSetupMs = 500;
            static constexpr uint32 kSummonMs = 1500;
            static constexpr uint32 kSingeMs = 1000;
            static constexpr uint32 kEndMs = 300;
            static constexpr uint32 kSummonStep = 1;
            static constexpr uint32 kSingeStep = 2;
            static constexpr uint32 kEndStep = 3;
            static constexpr size_t kSteps = 4;

            static std::vector<SpellPrint> Extra()
            {
                return {
                    // 89808: 26 fields, fnv 1f465370
                    { 89808, { { "eff0.present", 1 }, { "eff0.Effect", 38 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 116: 72 fields, fnv e7ba11a7
                    { 116, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 17 }, { "eff1.EffectBonusCoefficient", 1064396915 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 3 }, { "eff1.EffectRealPointsPerLevel", 1056964608 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 118 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                };
            }
        };
    }

    void RegisterWarlockSingeMagicScenarios(Runner& r)
    {
        r.Register(new WarlockImpSingeMagic());
    }
}
