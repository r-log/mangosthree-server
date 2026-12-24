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
#include "entities/player/PlayerRegistry.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPaladinSacredCleansing.cpp
 * @brief The scenario of Sacred Cleansing (2145): the magic effect Cleanse removes with the talent and not without it.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2145 casts, puts on a friend or reaches beyond the Holy prints: Cleanse
        /// (4987), Sacred Cleansing (53551), the magic effect (Slow 31589), the poison (744) and the disease (Creeping
        /// Mold 6278), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& SacredCleansingPrints()
        {
            static std::vector<SpellPrint> const prints = HolyPrints(
            {
// 4987: 72 fields, fnv 77a04fe8
{ 4987, { { "eff0.present", 1 }, { "eff0.Effect", 38 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 4 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 38 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 3 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 38 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 1 }, { "eff2.ImplicitTarget_0", 21 }, { "eff2.EffectIndex", 2 } } },
// 53551: 26 fields, fnv e7fad7b0
{ 53551, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 23 }, { "eff0.EffectSpellClassMask.Flags", 4096 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 31589: 72 fields, fnv b6a65259
{ 31589, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -60 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.EffectSpellClassMask.Flags", 14684919 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 218 }, { "eff1.EffectBasePoints", -60 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 12589815 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 216 }, { "eff2.EffectBasePoints", -30 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags", 4194437 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 744: 26 fields, fnv fa674942
{ 744, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectBonusCoefficient", 1036831949 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 6278: 26 fields, fnv d1add945
{ 6278, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 5000 }, { "eff0.EffectBasePoints", 7 }, { "eff0.EffectBonusCoefficient", 1036831949 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S2145 `paladin-sacred-cleansing`: a level 85 human paladin with the Holy path (HolyPath), taught Cleanse
         * (4987), and a mage in his group six yards to his left. Cleanse's three effects dispel one poison, one
         * disease and, in the client's data, 0 magic effects: Sacred Cleansing (53551) adds 1 to the third effect. Two
         * steps, 3 s apart, each acting at its start with a magic effect (Slow, 15 s, dispel type magic), a poison and
         * a
         * disease put on the friend by call (the Camel's), his mana full and Cleanse ready, Cleanse cast at the friend
         * as the cast handler makes it, and read 1.8 s after:
         *  - 0: without the talent;
         *  - 1: with Sacred Cleansing put on him by call.
         * The effects the friend keeps are taken off before each step.
         *
         * `sacredCleansing`: `without: magic <n> poison <n> disease <n>; with: <n>/<n>/<n>` (one line), each the
         * number of that kind Cleanse removed (1 or 0). OK at `without: magic 0 poison 1 disease 1; with: 1/1/1`: the
         * magic effect leaves only with the talent (a dispel of 0 takes one effect unless Spells::ZeroDispelTakesNone
         * names the spell, and with this change it names Cleanse). On a tree without it the zero reads as one:
         * `without:
         * magic 1 poison 1 disease 1; with: 1/1/1` (BUG). INVALID when a cast was refused or the three effects were
         * not all on
         * the friend before it.
         */
        class PaladinSacredCleansing : public PaladinHolyScenario
        {
        public:
            PaladinSacredCleansing() : PaladinHolyScenario("paladin-sacred-cleansing", 2145, "sacredCleansing") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return PaladinTalents(HolyPath()); }

            std::vector<uint32> KitSpells() const override { return { kCleanse }; }

            void AfterStage(Player& /*p*/) override
            {
                m_friend = ObjectGuid();
                if (Player* mate = InjuredFriend(CLASS_MAGE, kFriendYards, kFriendDegrees, kFullPercent))
                {
                    m_friend = mate->GetObjectGuid();
                }
                m_rec.Note(std::string("the friend ") + (m_friend ? "spawned" : "NOT spawned"));
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kStepMs), Wait(kStepMs) };
            }

            std::vector<SpellPrint> Prints() const override { return SacredCleansingPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                Player* mate = sPlayerRegistry.Find(m_friend);
                if (!p || !camel || !mate)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    reads["magic"] = Holds(mate, kMagic) ? 0 : 1;
                    reads["poison"] = Holds(mate, kPoison) ? 0 : 1;
                    reads["disease"] = Holds(mate, kDisease) ? 0 : 1;
                    m_rec.Note("step " + U(k + 1) + ": Cleanse removed magic " + std::to_string(reads["magic"]) +
                               ", poison " + std::to_string(reads["poison"]) + ", disease " +
                               std::to_string(reads["disease"]));
                    return;
                }
                if (k == kWithStep)
                {
                    PutAura(p, kSacredCleansing, p);
                }
                reads["talent"] = Holds(p, kSacredCleansing);
                for (uint32 effect : { kMagic, kPoison, kDisease })
                {
                    mate->Auras().RemoveAurasDueToSpell(effect);
                    PutAura(mate, effect, camel);
                }
                reads["before"] = Holds(mate, kMagic) + Holds(mate, kPoison) + Holds(mate, kDisease);
                ReadyAgain(*p, kCleanse);
                SetMana(*p, p->GetMaxPower(POWER_MANA));
                reads["cast"] = CastAsHandler(p, kCleanse, mate, uint8(k + 1)) != 0 ? 1 : 0;
                m_rec.Note("step " + U(k + 1) + ": Cleanse at the friend " + (k == kWithStep ? "with" : "without") +
                           " the talent, " + std::to_string(reads["before"]) + " of 3 effects on him before");
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "INVALID(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (!m_friend)
                {
                    return "INVALID(the friend was not staged)";
                }
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    if (Kept(st, k, "cast") != 1)
                    {
                        return "INVALID(the spellbook refused Cleanse at step " + U(k + 1) + ")";
                    }
                    if (Kept(st, k, "before") != 3)
                    {
                        return "INVALID(the magic effect, the poison and the disease were not all on the friend before step " +
                               U(k + 1) + ")";
                    }
                }
                if (Kept(st, kWithoutStep, "talent") != 0 || Kept(st, kWithStep, "talent") != 1)
                {
                    return "INVALID(Sacred Cleansing stood on him at step 1 or not at step 2)";
                }
                std::string const value = "without: magic " + std::to_string(Kept(st, kWithoutStep, "magic")) +
                                          " poison " + std::to_string(Kept(st, kWithoutStep, "poison")) +
                                          " disease " + std::to_string(Kept(st, kWithoutStep, "disease")) +
                                          "; with: " + Slashed({ Kept(st, kWithStep, "magic"),
                                                                  Kept(st, kWithStep, "poison"),
                                                                  Kept(st, kWithStep, "disease") });
                bool const ok = Kept(st, kWithoutStep, "magic") == 0 && Kept(st, kWithoutStep, "poison") == 1 &&
                                Kept(st, kWithoutStep, "disease") == 1 && Kept(st, kWithStep, "magic") == 1 &&
                                Kept(st, kWithStep, "poison") == 1 && Kept(st, kWithStep, "disease") == 1;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Cleanse removes one poison and one disease, and a magic effect only with Sacred Cleansing)";
            }

        private:
            ObjectGuid m_friend;

            static constexpr uint32 kCleanse = 4987;
            static constexpr uint32 kSacredCleansing = 53551;
            /// Slow (magic, 15 s), Poison (poison, 15 s) and Creeping Mold (disease, 15 s), put on the friend by call.
            static constexpr uint32 kMagic = 31589;
            static constexpr uint32 kPoison = 744;
            static constexpr uint32 kDisease = 6278;
            static constexpr float kFriendYards = 6.0f;
            static constexpr float kFriendDegrees = 90.0f;
            static constexpr float kFullPercent = 100.0f;
            static constexpr size_t kSteps = 2;
            static constexpr uint32 kWithoutStep = 0;
            static constexpr uint32 kWithStep = 1;
            static constexpr uint32 kStepMs = 3000;
        };
    }

    void RegisterPaladinSacredCleansingScenarios(Runner& r)
    {
        r.Register(new PaladinSacredCleansing());
    }
}
