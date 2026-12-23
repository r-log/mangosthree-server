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

#include "Harness/scenarios/shaman/ShamanScenarioHelpers.h"
#include "data/world/ObjectMgr.h"
#include "entities/player/talents/TalentMgr.h"

#include <cmath>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanTotemPlacement.cpp
 * @brief Totem placement's scenario (1753): where Call of the Elements puts the four totems.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Call of the Elements (66842), of the four totem spells (Searing Totem 3599,
        /// Stoneskin Totem 8071, Healing Stream Totem 5394 in the totem table, Windfury Totem 8512) and of what the
        /// totems cast or carry (Stoneskin 8072, Searing Bolt 3606, Windfury 8515; Healing Stream's 5672 is in the
        /// table), as prints.py writes
        /// them from the client data.
        std::vector<SpellPrint> const& TotemPlacementPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 66842: 26 fields, fnv 367b9c66
                { 66842, { { "eff0.present", 1 }, { "eff0.Effect", 97 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_1", 4 }, { "eff0.EffectSpellClassMask.Flags", 2 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 3599: 26 fields, fnv 16f6ada6
                { 3599, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2523 }, { "eff0.EffectMiscValue_1", 63 }, { "eff0.ImplicitTarget_0", 44 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 8071: 26 fields, fnv 6bbf0c66
                { 8071, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5873 }, { "eff0.EffectMiscValue_1", 81 }, { "eff0.ImplicitTarget_0", 41 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 8512: 26 fields, fnv 176a4c9d
                { 8512, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 6112 }, { "eff0.EffectMiscValue_1", 83 }, { "eff0.ImplicitTarget_0", 43 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 8072: 26 fields, fnv a88460d3
                { 8072, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 22 }, { "eff0.EffectBasePoints", 95 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectRadiusIndex_0", 23 }, { "eff0.EffectRadiusIndex_1", 23 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 3606: 26 fields, fnv 12de2463
                { 3606, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectBonusCoefficient", 1043005964 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 8515: 49 fields, fnv d2f26f2b
                { 8515, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 319 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 23 }, { "eff0.EffectRadiusIndex_1", 23 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 65 }, { "eff1.EffectAura", 320 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 23 }, { "eff1.EffectRadiusIndex_1", 23 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1753 `shaman-totem-placement`: the Restoration stage (a level 85 dwarf shaman on flat ground), the four
         * totem spells learnt (Searing Totem 3599, Stoneskin Totem 8071, Healing Stream Totem 5394, Windfury Totem
         * 8512) on his first totem bar and Call of the Elements (66842) cast as his client casts it. One step, a wait
         * whose act is that cast; each totem's distance from him in the plane (hundredths of a yard) and its bearing
         * from his facing (hundredths of a degree, positive to his left) are read in the step's read, 300 ms later.
         *
         * `place`: `fire=<d>/<a>,earth=<d>/<a>,water=<d>/<a>,air=<d>/<a>`. The retail 4.3.4 sniff (build 15595) shows
         * 19 of 21 totems at 3.000 yards, at +45 (fire), -45 (earth), -135 (water) and +135 degrees (air). OK when
         * each is within a hundredth of a yard and half a degree of `300/4500, 300/-4500, 300/-13500, 300/13500`. The
         * master puts them at 2 yards (`200/4500, 200/-4500, 200/-13500, 200/13500`): BUG. The four spells have no
         * radius, so they take the 3 yards (the elemental totems keep their own 5).
         */
        class ShamanTotemPlacement : public RestorationProofScenario
        {
        public:
            ShamanTotemPlacement() : RestorationProofScenario("shaman-totem-placement", 1753, "place") {}

        protected:
            float TargetDistance() const override { return kCamelYards; }

            std::vector<uint32> Spells() const override
            {
                return { kCall, kTotemSpells[0], kTotemSpells[1], kTotemSpells[2], kTotemSpells[3] };
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kEveryMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = RestorationPrintsFor({ kTotemSpells[2], kHealingStreamAura, kHealingStreamTick, kHealingStreamHeal });
                prints.insert(prints.end(), TotemPlacementPrints().begin(), TotemPlacementPrints().end());
                return prints;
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
                    float const px = p->Where().X();
                    float const py = p->Where().Y();
                    float const facing = p->Where().Facing();
                    int64 standing = 0;
                    for (uint32 slot = 0; slot < 4; ++slot)
                    {
                        Totem* totem = TotemIn(*p, slot);
                        if (!totem || totem->GetEntry() != kTotemEntries[slot])
                        {
                            continue;
                        }
                        ++standing;
                        double const dx = double(totem->Where().X()) - px;
                        double const dy = double(totem->Where().Y()) - py;
                        double bearing = std::atan2(dy, dx) - double(facing);
                        while (bearing > M_PI)
                        {
                            bearing -= 2.0 * M_PI;
                        }
                        while (bearing <= -M_PI)
                        {
                            bearing += 2.0 * M_PI;
                        }
                        reads["d" + U(slot)] = int64(std::llround(std::sqrt(dx * dx + dy * dy) * 100.0));
                        reads["a" + U(slot)] = int64(std::llround(bearing * 180.0 / M_PI * 100.0));
                    }
                    reads["standing"] = standing;
                    EndTotems(p);
                    return;
                }
                reads["ran"] = 1;
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                int64 placed = 0;
                for (uint32 i = 0; i < 4; ++i)
                {
                    placed += p->addActionButton(p->GetTalentMgr().ActiveSpec(), uint8(ACTION_BUTTON_SHAMAN_TOTEMS_BAR + i), kTotemSpells[i], ACTION_BUTTON_SPELL) ? 1 : 0;
                }
                reads["buttons"] = placed;
                p->Casting().RemoveSpellCooldown(kCall, true);
                reads["cast"] = int64(CastAsHandler(p, kCall, p, 1));
                m_rec.Note("Call of the Elements cast: cast " + U(uint32(reads["cast"])) + "; " + std::to_string(placed) + " buttons placed");
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps) || Kept(st, 0, "buttons") != 4 || Kept(st, 0, "cast") != int64(kCall))
                {
                    return "BUG(staging: the step did not run, the four buttons were not placed or the cast did not start)";
                }
                static char const* const names[4] = { "fire", "earth", "water", "air" };
                static int64 const wantAngle[4] = { 4500, -4500, -13500, 13500 };
                std::string value;
                bool ok = Kept(st, 0, "standing") == 4;
                for (uint32 slot = 0; slot < 4; ++slot)
                {
                    int64 const d = Kept(st, 0, ("d" + U(slot)).c_str());
                    int64 const a = Kept(st, 0, ("a" + U(slot)).c_str());
                    value += std::string(slot ? "," : "") + names[slot] + "=" + std::to_string(d) + "/" + std::to_string(a);
                    ok = ok && std::llabs(d - kWantDistance) <= 1 && std::llabs(a - wantAngle[slot]) <= 50;
                }
                std::string const detail =
                    "Call of the Elements puts each totem exactly 3 yards from him, at 45 degrees front-left (fire), front-right (earth), back-right (water) and "
                    "back-left (air) of his facing; the master puts them 2 yards away";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kCall = 66842;
            static constexpr uint32 kHealingStreamAura = 5672;
            static constexpr uint32 kHealingStreamTick = 52041;      ///< what 5672 triggers; its heal is 52042
            static constexpr int64 kWantDistance = 300;              ///< hundredths of a yard
            /// The four totem spells in the order of his slots (fire, earth, water, air), and the creature each sets down.
            static constexpr uint32 kTotemSpells[4] = { 3599, 8071, 5394, 8512 };
            static constexpr uint32 kTotemEntries[4] = { kSearingTotem, kStoneskinTotem, kHealingStreamTotem,
                                                         kWindfuryTotem };
            static constexpr float kCamelYards = 40.0f;
            static constexpr uint32 kEveryMs = 2000;
            static constexpr size_t kSteps = 1;
        };
    }

    void RegisterShamanTotemPlacementScenarios(Runner& r)
    {
        r.Register(new ShamanTotemPlacement());
    }
}
