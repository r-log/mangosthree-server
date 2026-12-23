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

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanTremorTotem.cpp
 * @brief Tremor Totem's scenario (1617): a friend under two fears and a sleep loses all three at the totem's first pulse.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Tremor Totem (8143), its passive (8145) and the pulse that triggers (8146), and of the three
        /// auras the friend is put under: Howl of Terror (5484) and Psychic Scream (8122), two fears of different spells,
        /// and Hibernate (2637), a sleep, as prints.py writes them from the client data.
        std::vector<SpellPrint> const& TremorPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
// 8143: 49 fields, fnv 06ac2d87
{ 8143, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5913 }, { "eff0.EffectMiscValue_1", 81 }, { "eff0.ImplicitTarget_0", 41 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 147 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1849 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 8145: 26 fields, fnv 3c2141f8
{ 8145, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 23 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 8146 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 8146: 72 fields, fnv eb56c9e5
{ 8146, { { "eff0.present", 1 }, { "eff0.Effect", 108 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectRadiusIndex_0", 10 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 1 }, { "eff1.Effect", 108 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 5 }, { "eff1.EffectRadiusIndex_0", 10 }, { "eff1.ImplicitTarget_0", 56 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 108 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 10 }, { "eff2.EffectRadiusIndex_0", 10 }, { "eff2.ImplicitTarget_0", 56 }, { "eff2.EffectIndex", 2 } } },
// 5484: 49 fields, fnv a5eb681f
{ 5484, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 7 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 31 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_1", 13 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 8122: 72 fields, fnv 6022a94b
{ 8122, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 7 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 14 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 31 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_1", 14 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 26 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRadiusIndex_1", 14 }, { "eff2.ImplicitTarget_0", 22 }, { "eff2.ImplicitTarget_1", 15 }, { "eff2.EffectIndex", 2 } } },
// 2637: 26 fields, fnv 67da24d9
{ 2637, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1617 `shaman-tremor-totem`: a level 85 dwarf shaman at 3000 spell power, a level 85 human mage, the friend, 12 yards
         * from him in his group, and a Camel. The friend is put by call under Howl of Terror (5484, mechanic 5, fear; the
         * Camel's), Psychic Scream (8122, mechanic 5, fear; his) and Hibernate (2637, mechanic 10, sleep; his): two fears
         * of two casters and one sleep, three different spells whose icons differ, so that they stand together. Tremor Totem
         * (8143, his triggered cast at himself) is dropped; its passive (8145) casts the pulse 8146 every second at the party
         * and raid within 30 yards, three dispel-mechanic effects (charm, fear, sleep) of value 1. Steps, each a wait whose
         * act is named:
         *  1. at 0.3 s: the friend put under the three auras and the totem dropped; the step lasts 1.5 s, so that the next
         *     act falls between the first pulse (1.0 s) and the second (2.0 s);
         *  2. at 1.8 s: what the friend holds is read; the totem ended; he and the friend leave the group; the step lasts 1.0 s.
         *
         * `tremor`: `tremor=fears:<held before the totem>/<held at the read>,sleep:<before>/<at the read>`: the fears are the
         * friend's 5484 and 8122 held, the sleep his 2637. OK at `tremor=fears:2/0,sleep:1/0`: the first pulse takes both
         * fears and the sleep (the client's text: the totem removes "Fear, Charm and Sleep effects"). The master takes one
         * holder of a mechanic with each effect, so one fear is left: BUG at `tremor=fears:2/1,sleep:1/0`.
         */
        class ShamanTremorTotem : public ShamanProofScenario
        {
        public:
            ShamanTremorTotem() : ShamanProofScenario("shaman-tremor-totem", 1617, "tremor") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kPulseMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = PrintsFor({});
                prints.insert(prints.end(), TremorPrints().begin(), TremorPrints().end());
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
                if (k == kDropStep)
                {
                    if (friendPlayer)
                    {
                        PutAura(friendPlayer, kHowlOfTerror, camel);
                        PutAura(friendPlayer, kPsychicScream, p);
                        PutAura(friendPlayer, kHibernate, p);
                    }
                    ReadHolders(reads, friendPlayer);
                    m_rec.Note("the friend under " + U(kHowlOfTerror) + " " + HolderOf(friendPlayer, kHowlOfTerror) + ", " + U(kPsychicScream) + " " +
                               HolderOf(friendPlayer, kPsychicScream) + ", " + U(kHibernate) + " " + HolderOf(friendPlayer, kHibernate));
                    DropTotem(*p, kTremorTotemSpell);
                    Totem* totem = FirstTotem(*p);
                    reads["totem"] = totem && totem->GetEntry() == kTremorTotem ? 1 : 0;
                    m_rec.Note(TotemText(ReadTotem(totem)));
                    return;
                }
                ReadHolders(reads, friendPlayer);
                m_rec.Note("after the totem's first pulse: " + U(kHowlOfTerror) + " " + HolderOf(friendPlayer, kHowlOfTerror) + ", " + U(kPsychicScream) + " " +
                           HolderOf(friendPlayer, kPsychicScream) + ", " + U(kHibernate) + " " + HolderOf(friendPlayer, kHibernate));
                EndTotems(p);
                LeaveTheGroup(p);
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                bool const staged = Kept(st, kDropStep, "friend") == 1 && Kept(st, kDropStep, "totem") == 1 && Kept(st, kDropStep, "fears") == 2 &&
                                    Kept(st, kDropStep, "sleeps") == 1;
                bool const ok = staged && Kept(st, kReadStep, "fears") == 0 && Kept(st, kReadStep, "sleeps") == 0;
                std::string const value = "tremor=fears:" + std::to_string(Kept(st, kDropStep, "fears")) + "/" + std::to_string(Kept(st, kReadStep, "fears")) +
                                          ",sleep:" + std::to_string(Kept(st, kDropStep, "sleeps")) + "/" + std::to_string(Kept(st, kReadStep, "sleeps"));
                std::string const detail =
                    "Tremor Totem's pulse (" + U(kTremorPulse) + ": a dispel of charm, of fear and of sleep, each of value 1) takes every fear and every sleep "
                    "the friend holds (the text: the totem removes Fear, Charm and Sleep effects); the master takes one holder of each mechanic, so "
                    "one of the two fears stays";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// How many of the two fears (`fears`) and of the sleep (`sleeps`) `unit` holds.
            static void ReadHolders(std::map<std::string, int64>& reads, Player* unit)
            {
                reads["fears"] = Holds(unit, kHowlOfTerror) + Holds(unit, kPsychicScream);
                reads["sleeps"] = Holds(unit, kHibernate);
            }

            static constexpr uint32 kTremorTotemSpell = 8143;     ///< the summon; 8145 is its passive
            static constexpr uint32 kTremorPulse = 8146;          ///< the pulse: dispel mechanic 1, 5 and 10
            static constexpr uint32 kHowlOfTerror = 5484;         ///< a fear (mechanic 5), 8 s, icon 134
            static constexpr uint32 kPsychicScream = 8122;        ///< a fear (mechanic 5), 8 s, icon 1488
            static constexpr uint32 kHibernate = 2637;            ///< a sleep (mechanic 10), 40 s, icon 44
            static constexpr float kFriendYards = 12.0f;
            static constexpr uint32 kPulseMs = 1500;
            static constexpr uint32 kEndMs = 1000;
            static constexpr uint32 kDropStep = 0;
            static constexpr uint32 kReadStep = 1;
            static constexpr size_t kSteps = 2;
        };
    }

    void RegisterShamanTremorTotemScenarios(Runner& r)
    {
        r.Register(new ShamanTremorTotem());
    }
}
