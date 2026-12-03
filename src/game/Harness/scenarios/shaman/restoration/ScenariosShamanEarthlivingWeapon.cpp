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
 * @file ScenariosShamanEarthlivingWeapon.cpp
 * @brief Earthliving Weapon's procs (1643): his direct heals roll the proc; a totem's heals never do.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Earthliving Weapon (51730: the enchantment at effect 0), its equip spell (52007: the proc
        /// holder, which triggers 51945), Earthliving (51945: the heal over time), Glyph of Earthliving Weapon (55439) and
        /// the heals he casts: Healing Wave (331), Healing Surge (8004), Greater Healing Wave (77472) and Chain Heal (1064),
        /// as prints.py writes them from the client data.
        std::vector<SpellPrint> const& EarthlivingPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 51730: 49 fields, fnv d4d1ca2e
                { 51730, { { "eff0.present", 1 }, { "eff0.Effect", 54 }, { "eff0.EffectBasePoints", 1800 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3345 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 52007: 49 fields, fnv c895976c
                { 52007, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 780 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1088841318 }, { "eff0.EffectTriggerSpell", 51945 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 135 }, { "eff1.EffectBasePoints", 110 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 51945: 26 fields, fnv bfb00ac5
                { 51945, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 8 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 29 }, { "eff0.EffectBonusCoefficient", 1030590824 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 55439: 49 fields, fnv c8693536
                { 55439, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 22 }, { "eff0.EffectSpellClassMask.Flags", 2251799813685248 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 16384 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 331: 26 fields, fnv aa4b5bdb
                { 331, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 33 }, { "eff0.EffectBonusCoefficient", 1050320830 }, { "eff0.EffectChainAmplitude", 1045220557 }, { "eff0.EffectDieSides", 11 }, { "eff0.EffectRealPointsPerLevel", 1060320051 }, { "eff0.ImplicitTarget_0", 45 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 8004: 26 fields, fnv a93c29ef
                { 8004, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 161 }, { "eff0.EffectBonusCoefficient", 1056394183 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 25 }, { "eff0.EffectRealPointsPerLevel", 1071225242 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 77472: 26 fields, fnv 15b43baa
                { 77472, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 33 }, { "eff0.EffectBonusCoefficient", 1064799568 }, { "eff0.EffectChainAmplitude", 1045220557 }, { "eff0.EffectDieSides", 11 }, { "eff0.EffectRealPointsPerLevel", 1060320051 }, { "eff0.ImplicitTarget_0", 45 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 1064: 26 fields, fnv 49ad2047
                { 1064, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 319 }, { "eff0.EffectBonusCoefficient", 1051931443 }, { "eff0.EffectChainAmplitude", 1060320051 }, { "eff0.EffectChainTargets", 4 }, { "eff0.EffectDieSides", 49 }, { "eff0.EffectRealPointsPerLevel", 1075838976 }, { "eff0.ImplicitTarget_0", 45 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1643 `shaman-earthliving-weapon`: a level 85 dwarf shaman at 3000 spell power (the crit aura at -100) with the
         * one-hand mace of his start outfit in his main hand, who has learned Healing Wave (331) and Chain Heal (1064), and
         * a level 85 human mage, the friend, 25 yards from him in his group at half health. Earthliving Weapon (51730) is
         * cast at the weapon (a triggered cast with the item as its target); the weapon holds enchantment 3345 and he holds
         * its equip spell 52007. Steps, each a wait whose act is named:
         *  1. at 0.3 s: the weapon imbued;
         *  2. ten steps, each at 4.5 s from the one before: Healing Wave at the friend, his mana full and his friend at half
         *     health again first (through the cast handler's calls, as the spellbook casts it);
         *  3. one step: Chain Heal at the friend, the same way;
         *  4. one step of 11 s: Healing Stream Totem dropped (his triggered cast), whose heals (52042) tick at the friend
         *     and at him every 2 s for five ticks or more, with no cast of his own in the step;
         *  5. one step at its end: the totem ended and he and the friend leave the group.
         *
         * `earthliving`: `earthliving=waves=<landed>/10:<procs>,chain=<landed>:<procs>,totem=heals<n>:procs<n>`, a heal
         * landed when its heal log of the cast's spell names the friend, a proc being a cast of Earthliving (51945) in the
         * step's windows. OK when the weapon holds enchantment 3345 and he holds 52007, each of the ten Healing Waves and the
         * Chain Heal landed, the totem healed the friend at least once, and no proc came in the totem's step. The procs of the
         * waves and of the Chain Heal are printed and not judged (the proc is 20 percent a heal and a quarter of that for the
         * Chain Heal's heal, rolled under the seeded RNG). The master reads the same: a totem's heal is the totem's own
         * cast (Healing Stream's tick casts 52042 from the totem with no original caster), so its procs are the
         * totem's and never reach 52007 on either build. The filter of the shaman's heals is a roll:
         * ShamanEarthlivingWeaponTest proves it (a random proc is not a record line).
         */
        class ShamanEarthlivingWeapon : public ShamanProofScenario
        {
        public:
            ShamanEarthlivingWeapon() : ShamanProofScenario("shaman-earthliving-weapon", 1643, "earthliving") {}

        protected:
            std::vector<uint32> Spells() const override { return { kHealingWave, kChainHeal }; }

            bool Heals() const override { return true; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(kImbueMs));
                for (uint32 i = 0; i < kWaves; ++i)
                {
                    steps.push_back(Wait(kHealMs));
                }
                steps.push_back(Wait(kHealMs));
                steps.push_back(Wait(kTotemMs));
                steps.push_back(Wait(kEndMs));
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = PrintsFor({ kHealingStreamTotemSpell, kHealingStream, 52041, kHealingStreamHeal });
                prints.insert(prints.end(), EarthlivingPrints().begin(), EarthlivingPrints().end());
                return prints;
            }

            void AfterStage(Player& p) override
            {
                ShamanProofScenario::AfterStage(p);
                bool const staged = StageFriend(p, kFriendYards);
                m_rec.Note(std::string("the friend, a level ") + U(kFriendLevel) + " mage, " + (staged ? "spawned" : "was not spawned") +
                           " in his group, " + std::to_string(int(kFriendYards)) + " yards away, at half health");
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
                Player* friendPlayer = Friend();
                reads["friend"] = friendPlayer ? 1 : 0;
                if (k == kImbueStep)
                {
                    Item* weapon = MainHandWeapon(*p);
                    reads["weapon"] = weapon ? 1 : 0;
                    reads["cast"] = Imbue(*p, weapon, kEarthlivingWeapon) ? 1 : 0;
                    reads["enchant"] = TemporaryEnchantOf(weapon);
                    reads["holds"] = Holds(p, kEarthlivingPassive);
                    m_rec.Note("his main-hand weapon " + std::string(weapon ? U(weapon->GetEntry()) : std::string("none")) +
                               "; Earthliving Weapon cast at it: enchantment " + std::to_string(reads["enchant"]) + ", he " +
                               (reads["holds"] ? "holds " : "does not hold ") + U(kEarthlivingPassive));
                    return;
                }
                if (k == kEndStep)
                {
                    EndTotems(p);
                    LeaveTheGroup(p);
                    return;
                }
                if (k == kTotemStep)
                {
                    HalveFriend();
                    DropTotem(*p, kHealingStreamTotemSpell);
                    Totem* totem = FirstTotem(*p);
                    reads["totem"] = totem ? 1 : 0;
                    m_rec.Note(TotemText(ReadTotem(totem)));
                    return;
                }
                uint32 const spell = k == kChainStep ? kChainHeal : kHealingWave;
                HalveFriend();
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                reads["spell"] = friendPlayer ? int64(CastAsHandler(p, spell, friendPlayer, uint8(k + 1))) : 0;
                m_rec.Note("he casts " + U(spell) + " at the friend: the cast handler answered " + std::to_string(reads["spell"]));
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                ObjectGuid const friendGuid = m_friend;
                bool const staged = Kept(st, kImbueStep, "weapon") == 1 && Kept(st, kImbueStep, "cast") == 1 &&
                                    Kept(st, kImbueStep, "enchant") == kEarthlivingEnchantment && Kept(st, kImbueStep, "holds") == 1 &&
                                    Kept(st, kTotemStep, "totem") == 1 && Kept(st, kImbueStep, "friend") == 1;
                uint32 landed = 0, waveProcs = 0;
                for (uint32 k = kImbueStep + 1; k < kChainStep; ++k)
                {
                    landed += HealsOn(k, kHealingWave, friendGuid).empty() ? 0 : 1;
                    waveProcs += CountOf(st.seen[k].triggered, kEarthliving);
                }
                uint32 const chainLanded = HealsOn(kChainStep, kChainHeal, friendGuid).empty() ? 0 : 1;
                uint32 const chainProcs = CountOf(st.seen[kChainStep].triggered, kEarthliving);
                uint32 const totemHeals = uint32(HealsOn(kTotemStep, kHealingStreamHeal, friendGuid).size());
                uint32 const totemProcs = CountOf(st.seen[kTotemStep].triggered, kEarthliving);
                bool const ok = staged && landed == kWaves && chainLanded == 1 && totemHeals >= 1 && totemProcs == 0;
                std::string const value = "earthliving=waves=" + U(landed) + "/" + U(kWaves) + ":" + U(waveProcs) + ",chain=" + U(chainLanded) + ":" +
                                          U(chainProcs) + ",totem=heals" + U(totemHeals) + ":procs" + U(totemProcs);
                std::string const detail =
                    std::string("his direct heals roll Earthliving's proc (") + U(kEarthliving) + ", a heal over time on the healed unit) and a totem's heals never do; "
                    "a totem's heal is the totem's own cast, on either build" +
                    (staged ? std::string() : std::string("; the staging did not hold (the weapon, the imbue, the friend or the totem)"));
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kHealingWave = 331;
            static constexpr uint32 kChainHeal = 1064;
            static constexpr uint32 kEarthlivingWeapon = 51730;
            static constexpr uint32 kEarthlivingPassive = 52007;
            static constexpr uint32 kEarthliving = 51945;
            static constexpr int64 kEarthlivingEnchantment = 3345;   ///< 51730 effect 0's enchantment
            static constexpr float kFriendYards = 25.0f;
            static constexpr uint32 kWaves = 10;
            static constexpr uint32 kImbueMs = 1000;
            static constexpr uint32 kHealMs = 4500;
            static constexpr uint32 kTotemMs = 11000;
            static constexpr uint32 kEndMs = 700;
            static constexpr uint32 kImbueStep = 0;
            static constexpr uint32 kChainStep = 1 + kWaves;
            static constexpr uint32 kTotemStep = kChainStep + 1;
            static constexpr uint32 kEndStep = kTotemStep + 1;
            static constexpr size_t kSteps = kEndStep + 1;
        };
    }

    void RegisterShamanEarthlivingWeaponScenarios(Runner& r)
    {
        r.Register(new ShamanEarthlivingWeapon());
    }
}
