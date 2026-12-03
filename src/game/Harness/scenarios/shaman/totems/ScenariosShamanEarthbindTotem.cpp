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

#include "scenarios/shaman/ShamanScenarioHelpers.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanEarthbindTotem.cpp
 * @brief Earthen Power's scenario (1618): the spell Earthbind Totem's pulse may cast removes every snare from a friend
 * beside the totem.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Earthbind Totem (2484), its passive (6474) and the Earthbind it triggers (3600), of Earthen
        /// Power (59566), and of the two snares the friend is put under: Hamstring (1715) and Wing Clip (2974), as
        /// prints.py writes them from the client data.
        std::vector<SpellPrint> const& EarthbindPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
// 2484: 26 fields, fnv 0dc5573a
{ 2484, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2630 }, { "eff0.EffectMiscValue_1", 81 }, { "eff0.ImplicitTarget_0", 41 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 6474: 26 fields, fnv cfeeefc2
{ 6474, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 23 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 3600 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 3600: 26 fields, fnv 77354e88
{ 3600, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 59566: 26 fields, fnv 031f89cb
{ 59566, { { "eff0.present", 1 }, { "eff0.Effect", 108 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 30 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1715: 26 fields, fnv 5ca4e43e
{ 1715, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 2974: 26 fields, fnv 5ca4e43e
{ 2974, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1618 `shaman-earthen-power`: a level 85 dwarf shaman at 3000 spell power, a level 85 human mage, the friend, 5 yards
         * from him in his group, and a Camel 25 yards away, out of the totem's reach. The friend is put by call under
         * Hamstring (1715, a snare, mechanic 11; the Camel's) and Wing Clip (2974, a snare; his): two snares of two casters,
         * two different spells whose icons differ, so that they stand together. Earthbind Totem (2484, his triggered cast at
         * himself) is dropped, and the totem casts Earthen Power (59566, triggered, at the friend): a dispel of the snares
         * of the totem's allies within 10 yards of value 1. The talent's proc, which casts it on the totem's pulse, is the
         * Enhancement wave's, so the cast is by call. Steps, each a wait whose act is named:
         *  1. at 0.3 s: the friend put under the two snares, the totem dropped and its 59566 cast at the friend; the
         *     step lasts 1.5 s;
         *  2. at 1.8 s: what the friend holds is read; the totem ended; he and the friend leave the group; the step lasts 1.0 s.
         *
         * `snares`: `snares=<the friend's 1715 and 2974 held before the cast>/<held at the read>`. OK at `snares=2/0`: the
         * spell takes both snares (the client's text: it removes "all snare effects"). The master takes one holder: BUG at
         * `snares=2/1`.
         */
        class ShamanEarthenPower : public ShamanProofScenario
        {
        public:
            ShamanEarthenPower() : ShamanProofScenario("shaman-earthen-power", 1618, "snares") {}

        protected:
            float TargetDistance() const override { return kCamelYards; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kCastMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = PrintsFor({});
                prints.insert(prints.end(), EarthbindPrints().begin(), EarthbindPrints().end());
                return prints;
            }

            void AfterStage(Player& p) override
            {
                ShamanProofScenario::AfterStage(p);
                bool const staged = StageFriend(p, kFriendYards);
                m_rec.Note(std::string("the friend, a level ") + U(kFriendLevel) + " mage, " + (staged ? "spawned" : "was not spawned") +
                           " in his group, " + std::to_string(int(kFriendYards)) + " yards away");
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
                    return;
                }
                reads["ran"] = 1;
                Player* friendPlayer = Friend();
                reads["friend"] = friendPlayer ? 1 : 0;
                if (k == kCastStep)
                {
                    if (friendPlayer)
                    {
                        PutAura(friendPlayer, kHamstring, camel);
                        PutAura(friendPlayer, kWingClip, p);
                    }
                    reads["snares"] = Holds(friendPlayer, kHamstring) + Holds(friendPlayer, kWingClip);
                    m_rec.Note("the friend under " + U(kHamstring) + " " + HolderOf(friendPlayer, kHamstring) + ", " + U(kWingClip) + " " +
                               HolderOf(friendPlayer, kWingClip));
                    DropTotem(*p, kEarthbindTotemSpell);
                    Totem* totem = FirstTotem(*p);
                    reads["totem"] = totem && totem->GetEntry() == kEarthbindTotem ? 1 : 0;
                    m_rec.Note(TotemText(ReadTotem(totem)));
                    if (totem && friendPlayer)
                    {
                        totem->CastSpell(friendPlayer, kEarthenPower, true);
                        m_rec.Note("the totem casts " + U(kEarthenPower) + " at the friend, triggered");
                    }
                    return;
                }
                reads["snares"] = Holds(friendPlayer, kHamstring) + Holds(friendPlayer, kWingClip);
                m_rec.Note("after Earthen Power: " + U(kHamstring) + " " + HolderOf(friendPlayer, kHamstring) + ", " + U(kWingClip) + " " +
                           HolderOf(friendPlayer, kWingClip));
                EndTotems(p);
                LeaveTheGroup(p);
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                bool const staged = Kept(st, kCastStep, "friend") == 1 && Kept(st, kCastStep, "totem") == 1 && Kept(st, kCastStep, "snares") == 2;
                bool const ok = staged && Kept(st, kReadStep, "snares") == 0;
                std::string const value = "snares=" + std::to_string(Kept(st, kCastStep, "snares")) + "/" + std::to_string(Kept(st, kReadStep, "snares"));
                std::string const detail =
                    "Earthen Power (" + U(kEarthenPower) + ": a dispel of snares of value 1) takes every snare the friend holds (the text: it removes "
                    "all snare effects); the master takes one holder, so one of the two snares stays";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kEarthbindTotemSpell = 2484;   ///< the summon; 6474 is its passive
            static constexpr uint32 kEarthenPower = 59566;         ///< dispel mechanic 11 at the allies within 10 yards
            static constexpr uint32 kHamstring = 1715;             ///< a snare (mechanic 11 on its effect), 15 s, icon 23
            static constexpr uint32 kWingClip = 2974;              ///< a snare (mechanic 11 on its effect), 10 s, icon 517
            static constexpr float kFriendYards = 5.0f;
            static constexpr float kCamelYards = 25.0f;
            static constexpr uint32 kCastMs = 1500;
            static constexpr uint32 kEndMs = 1000;
            static constexpr uint32 kCastStep = 0;
            static constexpr uint32 kReadStep = 1;
            static constexpr size_t kSteps = 2;
        };
    }

    void RegisterShamanEarthbindTotemScenarios(Runner& r)
    {
        r.Register(new ShamanEarthenPower());
    }
}
