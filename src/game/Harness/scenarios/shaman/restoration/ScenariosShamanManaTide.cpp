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
 * @file ScenariosShamanManaTide.cpp
 * @brief Mana Tide Totem's scenario (1604): the health of its totem.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /**
         * S1604 `shaman-mana-tide-health`: a level 85 dwarf shaman at 3000 spell power, Mana Tide Totem (16190, a talent's
         * active spell: cast at himself by call, triggered) dropped; the totem's maximum health read at once, before the
         * totem has ticked, then the totem ended. The client's text: "Summons a Mana Tide Totem with $16190s2% of the
         * caster's health", effect 1's value being 10. One step, a wait whose act is named:
         *  1. at 0.3 s: the totem dropped; his maximum health and the totem's maximum health and level read; the totem ended;
         *     the step lasts 1.5 s.
         *
         * `health`: `health=<the totem's maximum health>/<his maximum health>,want=<his maximum health x 10 / 100>`. OK at
         * the totem's maximum health equal to `want`, his maximum health x 10 / 100 rounded down as the engine's integer
         * arithmetic does; every number names his own maximum health (a level 85 shaman with no gear). The master takes the
         * summon effect's value, 5, for the totem's health: BUG at `health=5/<his>`.
         */
        class ShamanManaTideHealth : public ShamanProofScenario
        {
        public:
            ShamanManaTideHealth() : ShamanProofScenario("shaman-mana-tide-health", 1604, "health") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kTotemMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return PrintsFor({ kManaTideTotemSpell, kManaTide, kManaTideTick });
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
                    return;
                }
                reads["ran"] = 1;
                DropTotem(*p, kManaTideTotemSpell);
                Totem* totem = FirstTotem(*p);
                TotemRead const read = ReadTotem(totem);
                reads["totem"] = read.present && read.entry == kManaTideTotem ? 1 : 0;
                reads["totemHealth"] = int64(read.maxHealth);
                reads["totemLevel"] = int64(read.level);
                reads["his"] = int64(p->GetMaxHealth());
                m_rec.Note(TotemText(read) + "; his maximum health " + std::to_string(reads["his"]));
                EndTotems(p);
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                int64 const his = Kept(st, 0, "his");
                int64 const want = his * kPercent / 100;
                bool const ok = Kept(st, 0, "totem") == 1 && his > 0 && Kept(st, 0, "totemHealth") == want;
                std::string const value = "health=" + std::to_string(Kept(st, 0, "totemHealth")) + "/" + std::to_string(his) + ",want=" + std::to_string(want);
                std::string const detail =
                    "Mana Tide Totem has 10 percent of the shaman's maximum health (the text of 16190: \"with $16190s2% of the caster's health\", effect 1's 10), "
                    "not the summon's own value of 5";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kManaTide = 16191;
            static constexpr uint32 kManaTideTick = 39610;  ///< the dummy spell the totem's aura triggers every 2 s
            static constexpr int64 kPercent = 10;           ///< 16190's effect 1: the percent of the caster's health the totem has
            static constexpr uint32 kTotemMs = 1500;
            static constexpr size_t kSteps = 1;
        };

        /// The fingerprint of Heartsong (74224), the timed Spirit buff the scenario puts on him, as prints.py writes it from the
        /// client data.
        std::vector<SpellPrint> const& HeartsongPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 74224: 26 fields, fnv cfed59dc
                { 74224, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 29 }, { "eff0.EffectBasePoints", 200 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1730 `shaman-mana-tide-spirit`: the Restoration stage, his friend 10 yards from him in his group, Mana Tide Totem (16190)
         * learnt. Two steps, each a wait whose act is named:
         *  0. (2.5 s) Heartsong (74224: Spirit +200, 15 s, put on him by call: a timed Spirit buff) is put on him, his Spirit read
         *     before it and after it (the rise is the buff's amount), and the totem dropped (DropTotem);
         *  1. at 0.3 s: the totem's aura 16191 (effect 0: a raid area aura, Spirit, 200 percent) is read on the friend and on him:
         *     the amount of its effect 0; the totem is ended. The totem's aura reaches each of them in the wait of step 0.
         *
         * The client text (the 4.0.6 and 4.2.0 notes): the totem gives 200 percent of the shaman's Spirit, "exclusive of
         * short-term Spirit buffs". `want` is 200 percent (read from 16191's effect 0) of his Spirit before the buff, which is his
         * Spirit after it less the buff's rise.
         *
         * `spirit`: `spirit=<the friend's 16191 amount>,own=<his own>`. OK when both equal `want` (and `want` is not the flat 200,
         * which his Spirit at level 85 is not). The master gives each the effect's own 200 whatever his Spirit: BUG at
         * `spirit=200,own=200`.
         */
        class ShamanManaTideSpirit : public RestorationProofScenario
        {
        public:
            ShamanManaTideSpirit() : RestorationProofScenario("shaman-mana-tide-spirit", 1730, "spirit") {}

        protected:
            ShamanManaTideSpirit(char const* name, int order, char const* category)
                : RestorationProofScenario(name, order, category) {}

            /// The timed Spirit buff put on him, and whether the totem counts it.
            virtual uint32 Buff() const { return kHeartsong; }
            virtual bool BuffCounts() const { return false; }
            std::vector<uint32> Spells() const override
            {
                return { kManaTideTotemSpell };
            }

            /// The friend, 10 yards from him in his group.
            void AfterStage(Player& p) override
            {
                RestorationProofScenario::AfterStage(p);
                m_staged = StageFriend(p, kFriendYards);
                m_rec.Note(std::string("the friend ") + (m_staged ? "spawned" : "not spawned") + ", 10 yards from him, in his group");
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kDropMs), Wait(kReadMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = RestorationPrintsFor({ kManaTideTotemSpell, kManaTide, kManaTideTick });
                if (Buff() == kHeartsong)
                {
                    prints.insert(prints.end(), HeartsongPrints().begin(), HeartsongPrints().end());
                }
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
                    if (k == kSteps - 1)
                    {
                        EndTotems(p);
                        LeaveTheGroup(p);
                    }
                    return;
                }
                reads["ran"] = 1;
                Player* friendPlayer = Friend();
                bool const here = m_staged && friendPlayer && friendPlayer->GetGroup() == m_group.get();
                reads["staged"] = here ? 1 : 0;
                if (!here)
                {
                    m_rec.Note("the friend was not staged as wanted");
                    return;
                }
                if (k == 0)
                {
                    // the Spirit he holds with nothing timed on him, then the timed buff, then the totem
                    int64 const before = int64(p->GetStat(STAT_SPIRIT));
                    PutAura(p, Buff(), p);
                    int64 const after = int64(p->GetStat(STAT_SPIRIT));
                    reads["spiritBefore"] = before;
                    reads["spiritAfter"] = after;
                    reads["buff"] = AmountOf(p, Buff(), EFFECT_INDEX_0);
                    SpellEntry const* aura = sSpellStore.LookupEntry(kManaTide);
                    reads["percent"] = aura ? int64(aura->CalculateSimpleValue(EFFECT_INDEX_0)) : -1;
                    m_rec.Note("his Spirit " + std::to_string(before) + " before the timed buff " + U(Buff()) + " and " + std::to_string(after) +
                               " after it; the buff holds " + std::to_string(reads["buff"]) + "; Mana Tide gives " + std::to_string(reads["percent"]) +
                               " percent");
                    DropTotem(*p, kManaTideTotemSpell);
                    reads["totem"] = FirstTotem(*p) ? 1 : 0;
                    return;
                }
                reads["friend"] = AmountOf(friendPlayer, kManaTide, EFFECT_INDEX_0);
                reads["own"] = AmountOf(p, kManaTide, EFFECT_INDEX_0);
                m_rec.Note("Mana Tide's amount on the friend " + std::to_string(reads["friend"]) + ", on him " + std::to_string(reads["own"]) +
                           "; his Spirit now " + std::to_string(int64(p->GetStat(STAT_SPIRIT))));
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps) || Kept(st, 0, "staged") != 1 || Kept(st, 0, "totem") != 1)
                {
                    return "BUG(staging: the steps did not all run, or the friend or the totem were not staged as wanted)";
                }
                int64 const before = Kept(st, 0, "spiritBefore");
                int64 const after = Kept(st, 0, "spiritAfter");
                int64 const buff = Kept(st, 0, "buff");
                int64 const percent = Kept(st, 0, "percent");
                if (buff <= 0 || after - before != buff || percent <= 0)
                {
                    return "BUG(staging: the timed buff did not raise his Spirit by its amount: " + std::to_string(before) + " to " + std::to_string(after) +
                           " for a buff of " + std::to_string(buff) + ")";
                }
                // his Spirit less the buff's rise, 200 percent of it, truncated as the engine's integer arithmetic does
                int64 const counted = BuffCounts() ? after : after - buff;
                int64 const want = counted * percent / 100;
                int64 const friendAmount = Kept(st, 1, "friend");
                int64 const own = Kept(st, 1, "own");
                bool const ok = friendAmount == want && own == want && want > 0 && want != percent;
                std::string const value = "spirit=" + std::to_string(friendAmount) + ",own=" + std::to_string(own);
                if (BuffCounts())
                {
                    return value + (ok ? "(OK: " : "(BUG: ") + "Mana Tide Totem counts Heart of Unliving's buff: " +
                           std::to_string(percent) + " percent of his " + std::to_string(counted) + " is " +
                           std::to_string(want) + ")";
                }
                std::string const detail =
                    "Mana Tide Totem gives each member " + std::to_string(percent) + " percent of the shaman's Spirit without his timed Spirit buffs (the 4.0.6 and "
                    "4.2.0 notes), here " + std::to_string(want) + " of his " + std::to_string(after - buff) + "; the master gives the flat " +
                    std::to_string(percent) + " whatever his Spirit";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kManaTide = 16191;
            static constexpr uint32 kManaTideTick = 39610;  ///< the dummy spell the totem's aura triggers every 2 s
            static constexpr uint32 kHeartsong = 74224;     ///< Spirit +200 for 15 s
            static constexpr float kFriendYards = 10.0f;
            static constexpr uint32 kDropMs = 2500;
            static constexpr uint32 kReadMs = 1000;
            static constexpr size_t kSteps = 2;

            bool m_staged = false;
        };

        /**
         * S3576 `shaman-mana-tide-heart`: S1730 with Expansive Mind (107962, Heart of Unliving's buff) in Heartsong's
         * place. `spirit=<the friend's 16191 amount>,own=<his own>`, both 200 percent of his Spirit with the buff in.
         */
        class ShamanManaTideHeart : public ShamanManaTideSpirit
        {
        public:
            ShamanManaTideHeart() : ShamanManaTideSpirit("shaman-mana-tide-heart", 3576, "spirit") {}

        protected:
            uint32 Buff() const override { return 107962; }
            bool BuffCounts() const override { return true; }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = ShamanManaTideSpirit::Prints();
                prints.push_back(
                    // 107962: 26 fields, fnv 26e43246
                    { 107962, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 29 }, { "eff0.EffectBasePoints", 88 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } }
                );
                return prints;
            }
        };
    }

    void RegisterShamanManaTideScenarios(Runner& r)
    {
        r.Register(new ShamanManaTideHealth());
        r.Register(new ShamanManaTideSpirit());
        r.Register(new ShamanManaTideHeart());
    }
}
