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
 * @file ScenariosShamanCleanseSpirit.cpp
 * @brief Cleanse Spirit (1671): a Curse only, a Magic effect too with Improved Cleanse Spirit.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Cleanse Spirit (51886), Improved Cleanse Spirit (77130), Curse of Weakness (702) and Slow (31589), as
        /// prints.py writes them from the client data.
        std::vector<SpellPrint> const& CleanseSpiritPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 51886: 49 fields, fnv 92d0af8b
                { 51886, { { "eff0.present", 1 }, { "eff0.Effect", 38 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 38 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 77130: 26 fields, fnv 218baab6
                { 77130, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 12 }, { "eff0.EffectSpellClassMask.Flags", 34359738368 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 702: 26 fields, fnv 8231c667
                { 702, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 31589: 72 fields, fnv b6a65259
                { 31589, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -60 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.EffectSpellClassMask.Flags", 14684919 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 218 }, { "eff1.EffectBasePoints", -60 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 12589815 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 216 }, { "eff2.EffectBasePoints", -30 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags", 4194437 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
            };
            return prints;
        }

        /**
         * S1671 `shaman-cleanse-spirit`: a level 85 dwarf shaman at 3000 spell power (the crit aura at -100) who knows Cleanse
         * Spirit (51886) and a level 85 human mage friend in his group, 10 yards from him. Cleanse Spirit's first effect
         * dispels one Curse (value 1) and its second one Magic effect at value 0, which Improved Cleanse Spirit (77130) raises by
         * one. Two steps of 2 s, each putting a Curse (Curse of Weakness, 702) and a Magic debuff (Slow, 31589) on the friend as
         * the GM aura command puts them (his as their caster), taking the spell's cooldown off him by call, and casting Cleanse
         * Spirit at him, triggered, then reading his holders at the step's read:
         *  1. without the improvement;
         *  2. with 77130 put on him by call (him the caster), as the talent's passive is.
         *
         * `cleanseSpirit`: `cleanseSpirit=first=<curse>/<magic>,improved=<curse>/<magic>`, each 1 for a holder left on the friend
         * and 0 for one gone. OK at `first=0/1,improved=0/0`: the curse goes both times and the Magic effect only with the
         * improvement. The master reads the second effect's 0 as 1 and takes the Magic effect the first time too: BUG at
         * `first=0/0`. A step that finds the holders not both on him before the cast reads BUG (staging).
         */
        class ShamanCleanseSpirit : public ShamanProofScenario
        {
        public:
            ShamanCleanseSpirit() : ShamanProofScenario("shaman-cleanse-spirit", 1671, "cleanseSpirit") {}

        protected:
            std::vector<uint32> Spells() const override { return { kCleanseSpirit }; }

            void AfterStage(Player& p) override
            {
                ShamanProofScenario::AfterStage(p);
                bool const staged = StageFriend(p, kFriendYards);
                m_rec.Note(std::string("the friend, a level ") + U(kFriendLevel) + " mage, " + (staged ? "spawned" : "was not spawned") +
                           " in his group, " + std::to_string(int(kFriendYards)) + " yards away");
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kStepMs), Wait(kStepMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = PrintsFor({});
                prints.insert(prints.end(), CleanseSpiritPrints().begin(), CleanseSpiritPrints().end());
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                Player* friendPlayer = Friend();
                if (atRead)
                {
                    reads["read"] = 1;
                    reads["curseAfter"] = Holds(friendPlayer, kCurse);
                    reads["magicAfter"] = Holds(friendPlayer, kMagic);
                    m_rec.Note("at the read: the curse " + std::string(reads["curseAfter"] ? "is" : "is not") + " on the friend, the Magic debuff " +
                               (reads["magicAfter"] ? "is" : "is not"));
                    if (k == kSteps - 1)
                    {
                        LeaveTheGroup(p);
                    }
                    return;
                }
                reads["ran"] = 1;
                reads["friend"] = friendPlayer ? 1 : 0;
                if (!friendPlayer)
                {
                    m_rec.Note("the friend was not spawned");
                    return;
                }
                if (k == 1)
                {
                    PutAura(p, kImprovement, p);
                    m_rec.Note(std::string("his ") + U(kImprovement) + (p->Auras().HasAura(kImprovement) ? " put on him" : " not held"));
                }
                friendPlayer->Auras().RemoveAurasDueToSpell(kCurse);
                friendPlayer->Auras().RemoveAurasDueToSpell(kMagic);
                PutAura(friendPlayer, kCurse, p);
                PutAura(friendPlayer, kMagic, p);
                reads["curseBefore"] = Holds(friendPlayer, kCurse);
                reads["magicBefore"] = Holds(friendPlayer, kMagic);
                m_rec.Note("on the friend before the cast: the curse " + std::string(reads["curseBefore"] ? "held" : "not held") + ", the Magic debuff " +
                           (reads["magicBefore"] ? "held" : "not held"));
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                p->Casting().RemoveSpellCooldown(kCleanseSpirit, true);
                m_rec.Note("he casts Cleanse Spirit at the friend, triggered");
                p->CastSpell(friendPlayer, kCleanseSpirit, true);
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps) || Kept(st, 0, "friend") != 1 || Kept(st, 0, "curseBefore") != 1 || Kept(st, 0, "magicBefore") != 1 ||
                    Kept(st, 1, "curseBefore") != 1 || Kept(st, 1, "magicBefore") != 1)
                {
                    return "BUG(staging: the steps did not all run, or the friend did not hold both debuffs before a cast)";
                }
                std::string const first = U(uint32(Kept(st, 0, "curseAfter"))) + "/" + U(uint32(Kept(st, 0, "magicAfter")));
                std::string const improved = U(uint32(Kept(st, 1, "curseAfter"))) + "/" + U(uint32(Kept(st, 1, "magicAfter")));
                bool const ok = first == "0/1" && improved == "0/0";
                std::string const line = "first=" + first + ",improved=" + improved;
                std::string const detail =
                    "Cleanse Spirit (51886) cast at a friend who holds a Curse (702) and a Magic debuff (31589) takes the curse and leaves the Magic "
                    "debuff (second effect's value 0), and with Improved Cleanse Spirit (77130) takes both (" + std::string(ok ? "so it did" : "it did not") + ")";
                return line + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kCleanseSpirit = 51886;
            static constexpr uint32 kImprovement = 77130;
            static constexpr uint32 kCurse = 702;
            static constexpr uint32 kMagic = 31589;
            static constexpr uint32 kStepMs = 2000;
            static constexpr uint32 kSteps = 2;
            static constexpr uint32 kFriendLevel = 85;
            static constexpr float kFriendYards = 10.0f;
        };
    }

    void RegisterShamanCleanseSpiritScenarios(Runner& r)
    {
        r.Register(new ShamanCleanseSpirit());
    }
}
