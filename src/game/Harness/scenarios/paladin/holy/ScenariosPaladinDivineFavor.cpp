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

#include "Harness/scenarios/paladin/holy/HolyScenarioHelpers.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPaladinDivineFavor.cpp
 * @brief The scenario of Divine Favor and the Holy tier 10 two-piece bonus (2153): the healing buff the bonus gives with
 * the cast.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2153 reaches beyond the Holy path's prints and the base prints: Divine
        /// Favor, the set bonus and the buff it gives, as prints.py writes them from the client data.
        std::vector<SpellPrint> const& DivineFavorPrints()
        {
            static std::vector<SpellPrint> const prints = HolyPrints(
            {
// 31842: 49 fields, fnv 043221e8
{ 31842, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 65 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectMiscValue_1", 1 }, { "eff0.EffectSpellClassMask.Flags", 281478200033280 }, { "eff0.EffectSpellClassMask.Flags2", 17408 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 57 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 70755: 26 fields, fnv 1a32439b
{ 70755, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 1099511627776 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 71166: 26 fields, fnv e89e7423
{ 71166, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 136 }, { "eff0.EffectBasePoints", 35 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S2153 `paladin-divine-favor`: a level 85 human paladin on the Holy path with Divine Favor (31842), the Camel
         * three yards ahead. Two steps of 1.5 s, each acting at its start:
         *  - 0: the Holy tier 10 two-piece bonus (70755) put on him as the GM aura command puts it, Divine Favor cast as
         *    the cast handler makes it, the buff Divine Illumination (71166: healing done +35 percent, 15 s) read;
         *  - 1: the bonus and the buffs taken off him, Divine Favor cast again, the buff read.
         * The bonus's text is the retail one's: with it, Divine Favor also casts Divine Illumination.
         *
         * `divineFavor`: `with=<yes or no>,without=<yes or no>`: the buff on him after the cast with the bonus and after
         * the cast without it. OK, and the same on the record, at `with=yes,without=no`: the buff comes with the bonus and
         * with nothing else. A guard: the cast moves from before the spell to after it, and nothing is healed between.
         * INVALID when Divine Favor was not learned, was not cast, or did not hold after the cast.
         */
        class PaladinDivineFavor : public PaladinHolyScenario
        {
        public:
            PaladinDivineFavor() : PaladinHolyScenario("paladin-divine-favor", 2153, "divineFavor") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return PaladinTalents(HolyPath()); }

            std::vector<Step> Steps() const override
            {
                return { Wait(kStepMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override { return DivineFavorPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    DropForced();
                    return;
                }
                if (!p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                p->Auras().RemoveAurasDueToSpell(kBonus);
                p->Auras().RemoveAurasDueToSpell(kBuff);
                p->Auras().RemoveAurasDueToSpell(kDivineFavor);
                if (k == kWithStep)
                {
                    PutAura(p, kBonus, p);
                }
                ReadyAgain(*p, kDivineFavor);
                SetMana(*p, p->GetMaxPower(POWER_MANA));
                reads["bonus"] = Holds(p, kBonus);
                reads["learned"] = p->HasSpell(kDivineFavor) ? 1 : 0;
                reads["cast"] = int64(CastAsHandler(p, kDivineFavor, p, uint8(k + 1)));
                reads["favor"] = Holds(p, kDivineFavor);
                reads["buff"] = Holds(p, kBuff);
                m_rec.Note("step " + U(k + 1) + ": the bonus " + Word(reads["bonus"] == 1) + ", Divine Favor cast " +
                           U(uint32(reads["cast"])) + ", its aura " + Word(reads["favor"] == 1) + ", the buff " +
                           Word(reads["buff"] == 1));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (Kept(st, kWithStep, "learned") != 1 || Kept(st, kWithStep, "bonus") != 1 ||
                    Kept(st, kWithoutStep, "bonus") != 0)
                {
                    return "INVALID(Divine Favor was not learned or the bonus did not stand as staged)";
                }
                if (Kept(st, kWithStep, "cast") <= 0 || Kept(st, kWithoutStep, "cast") <= 0 ||
                    Kept(st, kWithStep, "favor") != 1 || Kept(st, kWithoutStep, "favor") != 1)
                {
                    return "INVALID(Divine Favor was not cast or did not hold after the cast)";
                }
                int64 const with = Kept(st, kWithStep, "buff");
                int64 const without = Kept(st, kWithoutStep, "buff");
                std::string const value = std::string("with=") + (with == 1 ? "yes" : "no") + ",without=" +
                                          (without == 1 ? "yes" : "no");
                bool const ok = with == 1 && without == 0;
                std::string const detail =
                    "Divine Favor cast with the Holy tier 10 two-piece bonus on him leaves the healing buff 71166 on him "
                    "and without the bonus does not";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// Divine Favor, the Holy tier 10 two-piece bonus and the buff it gives (healing done +35 percent).
            static constexpr uint32 kDivineFavor = 31842;
            static constexpr uint32 kBonus = 70755;
            static constexpr uint32 kBuff = 71166;
            static constexpr uint32 kStepMs = 1500;
            static constexpr uint32 kEndMs = 1000;
            static constexpr uint32 kWithStep = 0;
            static constexpr uint32 kWithoutStep = 1;
            static constexpr size_t kSteps = 2;
        };
    }

    void RegisterPaladinDivineFavorScenarios(Runner& r)
    {
        r.Register(new PaladinDivineFavor());
    }
}
