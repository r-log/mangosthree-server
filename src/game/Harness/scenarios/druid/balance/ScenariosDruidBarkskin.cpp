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

#include "Harness/scenarios/druid/DruidScenarioHelpers.h"
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosDruidBarkskin.cpp
 * @brief Barkskin's glyph and Enrage's damage buff (2426): each ends with its spell.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2426 `druid-barkskin`: with Glyph of Barkskin (63057) a druid casts Barkskin (22812, triggered) and takes it
         * off; without the glyph he casts it again; then he takes Enrage (5229) with King of the Jungle's damage buff
         * (51185) put on him, and takes Enrage off.
         *
         * `glyph=on/off` (63058 with Barkskin, and after it), `plain` (63058 without the glyph), `enrage` (51185 after
         * Enrage). OK at `glyph=on/off,plain=none,enrage=off` (the client's text of 63057 and 51185): the rule held
         * before these casts moved to their own scripts, and holds after.
         */
        class DruidBarkskin : public DruidProofScenario
        {
        public:
            DruidBarkskin() : DruidProofScenario("druid-barkskin", 2426, "barkskin") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kBarkskin, kEnrage }; }

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 22812: 72 fields, fnv 21b270e9
{ 22812, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 149 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectMiscValue_1", 15 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 87 }, { "eff1.EffectBasePoints", -20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 42 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags", 16777829 }, { "eff2.EffectTriggerSpell", 50411 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 50411: 26 fields, fnv 921fc7c0
{ 50411, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 63057: 26 fields, fnv d3b4e93e
{ 63057, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectSpellClassMask.Flags", 1152921504606846976 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 63058: 26 fields, fnv cd145c26
{ 63058, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 197 }, { "eff0.EffectBasePoints", -25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5229: 72 fields, fnv 918b6699
{ 5229, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 24 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 30 }, { "eff1.EffectBasePoints", 200 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 94 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 51185: 26 fields, fnv 80dfdaad
{ 51185, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (!Mark(st, k, atRead) || atRead || !p)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                p->CastSpell(p, kGlyph, true);
                reads["glyphed"] = Barkskin(*p);
                reads["under"] = Holds(p, kProtection);
                p->Auras().RemoveAurasDueToSpell(kBarkskin);
                reads["after"] = Holds(p, kProtection);
                p->Auras().RemoveAurasDueToSpell(kGlyph);

                reads["plainHeld"] = Barkskin(*p);
                reads["plain"] = Holds(p, kProtection);
                p->Auras().RemoveAurasDueToSpell(kBarkskin);

                ReadyAgain(*p, kEnrage);
                p->CastSpell(p, kEnrage, true);
                PutReadyAura(p, kJungle, kHeldMs);
                reads["enraged"] = Holds(p, kEnrage) && Holds(p, kJungle) ? 1 : 0;
                p->Auras().RemoveAurasDueToSpell(kEnrage);
                reads["enrage"] = Holds(p, kJungle);
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, 1))
                {
                    return "BUG(the step did not run)";
                }
                if (Kept(st, 0, "glyphed") != 1 || Kept(st, 0, "plainHeld") != 1 || Kept(st, 0, "enraged") != 1)
                {
                    return "INVALID(Barkskin, Enrage or the damage buff did not hold)";
                }
                std::string const value = std::string("glyph=") + (Kept(st, 0, "under") == 1 ? "on" : "none") + "/" +
                                          (Kept(st, 0, "after") == 1 ? "on" : "off") + ",plain=" +
                                          (Kept(st, 0, "plain") == 1 ? "on" : "none") + ",enrage=" +
                                          (Kept(st, 0, "enrage") == 1 ? "on" : "off");
                return value + (value == "glyph=on/off,plain=none,enrage=off" ? "(OK: " : "(BUG: ") +
                       "the glyph's protection and Enrage's damage buff end with their spells)";
            }

        private:
            static constexpr uint32 kBarkskin = 22812;
            static constexpr uint32 kGlyph = 63057;
            static constexpr uint32 kProtection = 63058;
            static constexpr uint32 kEnrage = 5229;
            static constexpr uint32 kJungle = 51185;
            static constexpr uint32 kActMs = 2000;
            static constexpr int32 kHeldMs = 10000;

            /// Barkskin cast on him; 1 when he holds it.
            static int64 Barkskin(Player& p)
            {
                ReadyAgain(p, kBarkskin);
                p.CastSpell(&p, kBarkskin, true);
                return Holds(&p, kBarkskin);
            }
        };
    }

    void RegisterDruidBarkskinScenarios(Runner& r)
    {
        r.Register(new DruidBarkskin());
    }
}
