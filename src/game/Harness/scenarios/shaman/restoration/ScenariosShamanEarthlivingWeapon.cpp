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
#include "Opcodes.h"
#include "data/world/ObjectMgr.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanEarthlivingWeapon.cpp
 * @brief Earthliving Weapon's procs (1643): his direct heals roll the proc; a totem's heals never do. Blessing of the Eternals
 * (1735): the chance the row rolls, the threshold, Unleash Life, and no proc from a tick.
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
         *  4. one step of 2 s: two Healing Waves at the friend in one act (triggered, so instant, no time between them: inside
         *     one second), the friend at half health first: Earthliving keeps no internal cooldown, so both roll;
         *  5. one step of 11 s: Healing Stream Totem dropped (his triggered cast), whose heals (52042) tick at the friend
         *     and at him every 2 s for five ticks or more, with no cast of his own in the step;
         *  6. one step at its end: the totem ended and he and the friend leave the group.
         *
         * `earthliving`: `earthliving=waves=<landed>/10:<procs>,chain=<landed>:<procs>,pair=<landed>/2:<procs>,totem=heals<n>:procs<n>`,
         * a heal landed when its heal log of the cast's spell names the friend, a proc being a cast of Earthliving (51945) in the
         * step's windows. OK when the weapon holds enchantment 3345 and he holds 52007, each of the ten Healing Waves, the
         * Chain Heal and both of the pair landed, the totem healed the friend at least once, and no proc came in the totem's
         * step. The procs of the waves, of the Chain Heal and of the pair are printed and not judged (the engine's own chance is
         * 100 percent since the database moved the roll into the script, which rolls 20 percent a heal and a quarter of that for
         * the Chain Heal's heal under the seeded RNG). A totem's heal is the totem's own cast (Healing Stream's tick casts 52042
         * from the totem with no original caster), so its procs are the totem's and never reach 52007 on either build. The
         * master on the database of 22.16.036 rolls the engine's 100 percent for every heal its filter keeps, so its printed
         * counts move (every Healing Wave procs) and its judged line stays OK; the digest moves on both builds. The filter of
         * the shaman's heals is a roll: ShamanEarthlivingWeaponTest proves it (a random proc is not a record line).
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
                steps.push_back(Wait(kPairMs));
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
                if (k == kPairStep)
                {
                    HalveFriend();
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    if (friendPlayer)
                    {
                        p->CastSpell(friendPlayer, kHealingWave, true);
                        p->CastSpell(friendPlayer, kHealingWave, true);
                    }
                    m_rec.Note("two triggered Healing Waves at the friend in one act, no time between them: no internal cooldown holds the second back");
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
                uint32 const pairLanded = uint32(HealsOn(kPairStep, kHealingWave, friendGuid).size());
                uint32 const pairProcs = CountOf(st.seen[kPairStep].triggered, kEarthliving);
                uint32 const totemHeals = uint32(HealsOn(kTotemStep, kHealingStreamHeal, friendGuid).size());
                uint32 const totemProcs = CountOf(st.seen[kTotemStep].triggered, kEarthliving);
                bool const ok = staged && landed == kWaves && chainLanded == 1 && pairLanded == 2 && totemHeals >= 1 && totemProcs == 0;
                std::string const value = "earthliving=waves=" + U(landed) + "/" + U(kWaves) + ":" + U(waveProcs) + ",chain=" + U(chainLanded) + ":" +
                                          U(chainProcs) + ",pair=" + U(pairLanded) + "/2:" + U(pairProcs) + ",totem=heals" + U(totemHeals) + ":procs" + U(totemProcs);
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
            static constexpr uint32 kPairMs = 2000;
            static constexpr uint32 kTotemMs = 11000;
            static constexpr uint32 kEndMs = 700;
            static constexpr uint32 kImbueStep = 0;
            static constexpr uint32 kChainStep = 1 + kWaves;
            static constexpr uint32 kPairStep = kChainStep + 1;
            static constexpr uint32 kTotemStep = kPairStep + 1;
            static constexpr uint32 kEndStep = kTotemStep + 1;
            static constexpr size_t kSteps = kEndStep + 1;
        };

        /// The fingerprints of Blessing of the Eternals (51555 rank 2, 51554 rank 1), Riptide (61295), Unleash Elements (73680) and
        /// Unleash Life (73685), as prints.py writes them from the client data; the rest come from EarthlivingPrints().
        std::vector<SpellPrint> const& EternalsPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 51555: 26 fields, fnv ffb9ddbd
                { 51555, { { "eff0.present", 0 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 80 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 12 }, { "eff1.EffectSpellClassMask.Flags", 4503599627370496 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 51554: 26 fields, fnv 3ef6d241
                { 51554, { { "eff0.present", 0 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 40 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 12 }, { "eff1.EffectSpellClassMask.Flags", 4503599627370496 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 61295: 72 fields, fnv 2851010d
                { 61295, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 638 }, { "eff0.EffectBonusCoefficient", 1047770694 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 53 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 8 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectBasePoints", 133 }, { "eff1.EffectBonusCoefficient", 1038509670 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 25 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
                // 73680: 26 fields, fnv ece5df3e
                { 73680, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 73685: 72 fields, fnv bd8e64e0
                { 73685, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 479 }, { "eff0.EffectBonusCoefficient", 1045287666 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 41 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 448 }, { "eff1.EffectSpellClassMask.Flags2", 65552 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 22 }, { "eff2.EffectSpellClassMask.Flags2", 16 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
            };
            return prints;
        }

        /**
         * S1735 `shaman-blessing-of-the-eternals`: the Restoration stage, his main-hand mace imbued with Earthliving Weapon (51730,
         * as 1643 imbues it), Blessing of the Eternals rank 2 (51555: effect 1 holds 80) put on him by call with himself as its
         * caster, and a level 85 human mage friend in his group, 10 yards from him. Each Healing Wave is a 2.5 s cast under
         * Purification (a cast lands in its step's wait and is read in the next step, lesson 21), so each has its own step of 4.5 s
         * and acts at its start, with his mana full and the friend's health set first:
         *  0. the stage (1 s): the imbue, the rank;
         *  1-5. five Healing Waves at the friend at 20 percent of his health: below 35 percent the Blessing gives 80, so the proc
         *     rolls (20 + 80) percent: certain;
         *  6-30. twenty-five Healing Waves at the friend at 60 percent: no bonus, 20 percent each;
         *  31. Riptide at the friend (60 percent, its cooldown taken off by call): its direct heal may roll, and its HoT and any
         *     Earthliving HoT tick in the next two steps;
         *  32-33. nothing cast (4.5 s each): the ticks of Riptide's HoT and of Earthliving's land in these windows (at least one Riptide periodic heal log is judged: the window held a tick), and no
         *     Earthliving (51945) cast comes from a tick (the aura's proc flags name no periodic event);
         *  34. a Chain Heal at the friend at 20 percent: counted, not judged (a quarter of the chance);
         *  35. Unleash Elements (73680) at the friend at 20 percent, triggered (it casts Unleash Life, 73685, at him), the buff it
         *     leaves on him taken off after: Unleash Life's heal rolls the full chance, which the Blessing makes certain;
         *  36. the end: he and the friend leave the group.
         *
         * A proc is a cast of Earthliving (51945) in the step's windows. The Blessing reads the health the heal meets: the heal's procs
         * run before the heal is dealt (`Spell::DoAllEffectOnTarget`: ProcDamageAndSpell at SpellHit.cpp:204, then DealHeal at :207), so a friend at 20 percent is
         * below 35 percent at the row and one at 60 percent is not.
         *
         * `eternals`: `low=<steps that proc>/5,mid=<steps that proc>/25,tick=<casts in the tick steps>,unleash=<casts at the Unleash>`.
         * OK at `low=5/5` (the 100 percent case, judged), `1 <= mid <= 24` (20 percent each of 25: the chance of none is 0.38
         * percent, of all 25 nothing; a run of none fails about once in 260 and reads BUG as a miss of the chance, said in the
         * report), `tick=0` and `unleash=1`, with every Healing Wave landed, the rank and the enchantment held and Riptide's HoT
         * standing at the first tick step. The master on the database of 22.16.036 rolls the engine's 100 percent for every heal its
         * filter keeps, takes no Blessing, and gives Unleash Life none (its filter keeps no share for 73685): BUG at
         * `low=5/5,mid=25/25,tick=0,unleash=0`. The Chain Heal's count is printed in the detail, not judged.
         */
        class ShamanBlessingOfTheEternals : public RestorationProofScenario
        {
        public:
            ShamanBlessingOfTheEternals() : RestorationProofScenario("shaman-blessing-of-the-eternals", 1735, "eternals") {}

        protected:
            std::vector<uint32> Spells() const override { return { kHealingWave, kRiptide, kUnleashElementsSpell, kChainHealSpell }; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(kImbueMs));
                for (uint32 k = 1; k < kEndStep; ++k)
                {
                    steps.push_back(Wait(k == kUnleashStep ? kUnleashMs : kHealMs));
                }
                steps.push_back(Wait(kEndMs));
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = RestorationPrintsFor({});
                prints.insert(prints.end(), EarthlivingPrints().begin(), EarthlivingPrints().end());
                prints.insert(prints.end(), EternalsPrints().begin(), EternalsPrints().end());
                return prints;
            }

            void AfterStage(Player& p) override
            {
                RestorationProofScenario::AfterStage(p);
                bool const staged = StageFriend(p, kFriendYards);
                m_rec.Note(std::string("the friend, a level ") + U(kFriendLevel) + " mage, " + (staged ? "spawned" : "was not spawned") +
                           " in his group, " + std::to_string(int(kFriendYards)) + " yards away");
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
                    reads["cast"] = Imbue(*p, weapon, kEarthlivingWeaponSpell) ? 1 : 0;
                    reads["enchant"] = TemporaryEnchantOf(weapon);
                    reads["holds"] = Holds(p, kEarthlivingPassive);
                    PutAura(p, kEternalsRankTwo, p);
                    reads["eternals"] = Holds(p, kEternalsRankTwo);
                    reads["bonus"] = AmountOf(p, kEternalsRankTwo, EFFECT_INDEX_1);
                    m_rec.Note("his main-hand weapon " + std::string(weapon ? U(weapon->GetEntry()) : std::string("none")) + "; Earthliving Weapon cast at it: enchantment " +
                               std::to_string(Kept(st, k, "enchant")) + ", he " + (Kept(st, k, "holds") ? "holds " : "does not hold ") + U(kEarthlivingPassive) +
                               "; Blessing of the Eternals rank 2 " + (Kept(st, k, "eternals") ? "held" : "not held") + ", its bonus " + std::to_string(Kept(st, k, "bonus")));
                    return;
                }
                if (k == kEndStep)
                {
                    LeaveTheGroup(p);
                    return;
                }
                if (!friendPlayer)
                {
                    return;
                }
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                if (k >= kTickFirst && k <= kTickLast)
                {
                    reads["riptideHeld"] = Holds(friendPlayer, kRiptide);
                    m_rec.Note("nothing cast; Riptide's HoT " + std::string(Kept(st, k, "riptideHeld") ? "stands" : "is gone") + " on the friend");
                    return;
                }
                SetPercent(friendPlayer, IsLowStep(k) ? kLowPercent : kMidPercent);
                if (k == kChainStep || k == kUnleashStep)
                {
                    SetPercent(friendPlayer, kLowPercent);
                }
                reads["health"] = int64(friendPlayer->GetHealth());
                reads["maxHealth"] = int64(friendPlayer->GetMaxHealth());
                if (k == kRiptideStep)
                {
                    friendPlayer->Auras().RemoveAurasDueToSpell(kRiptide);
                    p->Casting().RemoveSpellCooldown(kRiptide, true);
                    reads["spell"] = int64(CastAsHandler(p, kRiptide, friendPlayer, uint8(k + 1)));
                }
                else if (k == kChainStep)
                {
                    reads["spell"] = int64(CastAsHandler(p, kChainHealSpell, friendPlayer, uint8(k + 1)));
                }
                else if (k == kUnleashStep)
                {
                    p->Casting().RemoveSpellCooldown(kUnleashElementsSpell, true);
                    p->CastSpell(friendPlayer, kUnleashElementsSpell, true);
                    p->Auras().RemoveAurasDueToSpell(kUnleashLifeSpell);
                    p->Casting().RemoveSpellCooldown(kUnleashLifeSpell, true);
                    reads["spell"] = int64(kUnleashElementsSpell);
                }
                else
                {
                    reads["spell"] = int64(CastAsHandler(p, kHealingWave, friendPlayer, uint8(k + 1)));
                }
                m_rec.Note("his " + U(uint32(Kept(st, k, "spell"))) + " at the friend, whose health is " + std::to_string(Kept(st, k, "health")) + " of " +
                           std::to_string(Kept(st, k, "maxHealth")));
            }

            std::string Own(St const& st) const override
            {
                bool staged = AllStepsRan(st, kSteps) && Kept(st, kImbueStep, "weapon") == 1 && Kept(st, kImbueStep, "cast") == 1 &&
                              Kept(st, kImbueStep, "enchant") == kEarthlivingEnchantment && Kept(st, kImbueStep, "holds") == 1 &&
                              Kept(st, kImbueStep, "friend") == 1 && Kept(st, kImbueStep, "eternals") == 1 && Kept(st, kImbueStep, "bonus") == kEternalsBonus &&
                              Kept(st, kTickFirst, "riptideHeld") == 1;
                ObjectGuid const friendGuid = m_friend;
                uint32 low = 0, mid = 0, tick = 0;
                for (uint32 k = kLowFirst; staged && k <= kMidLast; ++k)
                {
                    staged = Kept(st, k, "spell") == int64(kHealingWave) && !HealsOn(k, kHealingWave, friendGuid).empty() && Kept(st, k, "health") > 0 &&
                             Kept(st, k, "maxHealth") > 0;
                    uint32 const procs = CountOf(st.seen[k].triggered, kEarthliving);
                    if (IsLowStep(k))
                    {
                        low += procs >= 1 ? 1 : 0;
                    }
                    else
                    {
                        mid += procs >= 1 ? 1 : 0;
                    }
                }
                uint32 riptideTicks = 0;
                for (uint32 k = kTickFirst; k <= kTickLast; ++k)
                {
                    tick += CountOf(st.seen[k].triggered, kEarthliving);
                    riptideTicks += RiptideTicksIn(k);
                }
                // the window provably held a tick: at least one Riptide periodic heal log
                staged = staged && riptideTicks >= 1;
                uint32 const unleash = CountOf(st.seen[kUnleashStep].triggered, kEarthliving);
                uint32 const chain = CountOf(st.seen[kChainStep].triggered, kEarthliving);
                if (!staged)
                {
                    return "BUG(staging: the steps did not all run, or the weapon, the imbue, the Blessing, the friend, a Healing Wave or a Riptide periodic heal log in the tick steps were not staged as wanted)";
                }
                std::string const value = "low=" + U(low) + "/" + U(kLowCount) + ",mid=" + U(mid) + "/" + U(kMidCount) + ",tick=" + U(tick) + ",unleash=" + U(unleash);
                bool const ok = low == kLowCount && mid >= 1 && mid <= kMidCount - 1 && tick == 0 && unleash == 1;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       std::string("Earthliving rolls 20 percent a heal, the Blessing of the Eternals makes it certain on a friend below 35 percent of his health "
                                   "(five Healing Waves at 20 percent), a friend at 60 percent gets the plain 20 percent (twenty-five Healing Waves: some but not all "
                                   "proc), a tick of Riptide's or Earthliving's HoT casts none, and Unleash Life's heal at 20 percent procs; a Chain Heal at 20 percent "
                                   "cast Earthliving ") + U(chain) + " times, counted and not judged)";
            }

        private:
            static constexpr uint32 kEarthlivingPassive = 52007;
            static constexpr uint32 kEarthliving = 51945;
            static constexpr uint32 kEternalsRankTwo = 51555;
            static constexpr int64 kEarthlivingEnchantment = 3345;   ///< 51730 effect 0's enchantment
            static constexpr int64 kEternalsBonus = 80;              ///< 51555 effect 1
            static constexpr uint32 kLowPercent = 20;                ///< below the Blessing's 35 percent
            static constexpr uint32 kMidPercent = 60;
            static constexpr float kFriendYards = 10.0f;
            static constexpr uint32 kLowCount = 5;
            static constexpr uint32 kMidCount = 25;
            static constexpr uint32 kImbueMs = 1000;
            static constexpr uint32 kHealMs = 4500;
            static constexpr uint32 kUnleashMs = 2500;
            static constexpr uint32 kEndMs = 700;
            static constexpr uint32 kImbueStep = 0;
            static constexpr uint32 kLowFirst = 1;
            static constexpr uint32 kLowLast = kLowFirst + kLowCount - 1;
            static constexpr uint32 kMidFirst = kLowLast + 1;
            static constexpr uint32 kMidLast = kMidFirst + kMidCount - 1;
            static constexpr uint32 kRiptideStep = kMidLast + 1;
            static constexpr uint32 kTickFirst = kRiptideStep + 1;
            static constexpr uint32 kTickLast = kTickFirst + 1;
            static constexpr uint32 kChainStep = kTickLast + 1;
            static constexpr uint32 kUnleashStep = kChainStep + 1;
            static constexpr uint32 kEndStep = kUnleashStep + 1;
            static constexpr size_t kSteps = kEndStep + 1;

            static bool IsLowStep(uint32 k) { return k >= kLowFirst && k <= kLowLast; }

            /// How many periodic heal logs of Riptide (61295) step k's windows hold.
            uint32 RiptideTicksIn(uint32 k) const
            {
                uint32 count = 0;
                std::string const head = ".tick." + U(kRiptide) + "=";
                std::vector<std::string> const windows = StepWindows(k);
                for (size_t w = 0; w < windows.size(); ++w)
                {
                    std::vector<Recorder::Seen const*> logs = m_rec.SeenIn(windows[w], SMSG_PERIODICAURALOG);
                    for (size_t i = 0; i < logs.size(); ++i)
                    {
                        if (logs[i]->payload.empty())
                        {
                            continue;
                        }
                        std::vector<std::string> const fields = Trace::CombatLogFields(SMSG_PERIODICAURALOG, &logs[i]->payload[0], logs[i]->payload.size(), m_rec.Roles());
                        for (size_t f = 0; f < fields.size(); ++f)
                        {
                            count += fields[f].find(head) != std::string::npos ? 1 : 0;
                        }
                    }
                }
                return count;
            }

            /// `unit`'s health set to `percent` of its maximum.
            static void SetPercent(Player* unit, uint32 percent)
            {
                unit->SetHealth(unit->GetMaxHealth() * percent / 100);
            }
        };
    }

    void RegisterShamanEarthlivingWeaponScenarios(Runner& r)
    {
        r.Register(new ShamanEarthlivingWeapon());
        r.Register(new ShamanBlessingOfTheEternals());
    }
}
