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

#include "Harness/scenarios/paladin/PaladinScenarioHelpers.h"
#include "Harness/scenarios/paladin/protection/ProtectionPathPrints.h"
#include "spells/SpellCooldownMgr.h"

#include <algorithm>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPaladinGrandCrusader.cpp
 * @brief The scenario of Grand Crusader (2175): its buff after Hammer of the Righteous, and the end of Avenger's
 * Shield's cooldown the buff brings.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The prints of the Protection path with Judgement (20271) and its hits (54158, 31804), Grand Crusader
        /// (85043), its buff (85416) and the Holy Power it gives (98057), Crusader Strike (35395), Glyph of Dazing
        /// Shield (56414) and the daze it casts (63529), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& GrandCrusaderPrints()
        {
            static std::vector<SpellPrint> const prints = ProtectionPathPrints(
            {
// 20271: 26 fields, fnv cea984e9
{ 20271, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 54158: 26 fields, fnv 78e37b50
{ 54158, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1048576000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 31804: 26 fields, fnv f546586c
{ 31804, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1046764061 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 85043: 26 fields, fnv 946f02b5
{ 85043, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 140737488355328 }, { "eff0.EffectTriggerSpell", 85416 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 85416: 26 fields, fnv 456549cc
{ 85416, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 16384 }, { "eff0.EffectTriggerSpell", 98057 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 98057: 26 fields, fnv aaddb678
{ 98057, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 9 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 35395: 72 fields, fnv 0a1bc219
{ 35395, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 135 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 30 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 9 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 56414: 26 fields, fnv 67258ee5
{ 56414, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 2305843009213693952 }, { "eff0.EffectTriggerSpell", 63529 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 63529: 26 fields, fnv 921fc7c0
{ 63529, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S2175 `paladin-grand-crusader-reset`: a level 85 human paladin of the Protection path and Grand Crusader's
         * second rank (85043, put on him by call), with a one-hander and a shield, every seal off him, and three Camels
         * a yard beyond one another's sides, all within 8 yards of him. Five steps 2.5 s apart, each acting at its
         * start and read 1.5 s later, every roll of every cast a plain hit but where a step says:
         *  - 1: Avenger's Shield (31935, made ready first) at the first Camel: its cooldown is stored (running);
         *  - 2: Hammer of the Righteous (53595, made ready first), the chance of 85043 armed to land (the roll is made
         *    for every event a cast gives, so it is armed several times): read 85416 on him and the shield's cooldown;
         *  - 3: his Holy Power set to 0, Avenger's Shield again with its cooldown left alone, the three Camels in its
         *    reach: its casts, the Holy Power it left and 85416 are read;
         *  - 4: 85416 taken off him, Crusader Strike (35395, made ready first) with the hit roll forced to a miss and
         *    the chance of 85043 armed to land: 85416 is read (a missed strike gives none).
         *
         * `grandCrusaderReset`: `hammer=<buff|no>,ready=<yes|no>,power=<Holy Power|->[,buff=<gone|stays>],
         * miss=<yes|no>`: `hammer` whether the Hammer gave him 85416, `ready` whether the shield's cooldown was gone
         * after it, `power` his Holy Power after the second shield (the staged 0 and the 1 that 85416 gives with its
         * first landed hit, `-` when the shield did not go off) and `buff` whether 85416 stands after it, `miss`
         * whether the missed strike gave 85416. OK at `hammer=buff,ready=yes,power=1,buff=gone,miss=no`: the Hammer's
         * strike rolls the talent and the buff ends the shield's cooldown at once. Without the row the Hammer gives
         * no buff and the shield stays on cooldown: `hammer=no,ready=no,power=-,miss=no` (BUG). INVALID when his
         * gear, the talent, the three Camels, the casts, his staged 0 Holy Power or the cooldown the first shield
         * stores did not hold.
         */
        class PaladinGrandCrusaderReset : public PaladinSealScenario
        {
        public:
            PaladinGrandCrusaderReset()
                : PaladinSealScenario("paladin-grand-crusader-reset", 2175, "grandCrusaderReset") {}

        protected:
            /// The path of the tree, then Grand Crusader's second rank (tier 2, behind Hammer of the Righteous).
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return PaladinTalents(Appended(ProtPath(), { kGrandCrusader }));
            }

            /// The spells he casts besides the weapon skills and the path's Hammer of the Righteous, and the tree's
            /// mastery.
            std::vector<uint32> KitSpells() const override
            {
                return Appended({ kAvengersShield, kCrusaderStrike }, ProtMasteryKit());
            }

            /// The two Camels after the first: a yard beyond it, at its two sides; all within 8 yards of him.
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { 1.0f, kCamelSide }, { 1.0f, -kCamelSide } };
            }

            /// A one-hander and a shield: Avenger's Shield wants a shield held.
            void AfterStage(Player& p) override
            {
                m_hands = GiveOneHandAndShield(p);
                m_rec.Note(std::string("his one-hander and shield: ") + (m_hands ? "equipped" : "not equipped"));
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(WaitRead(kStepMs, kReadMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return GrandCrusaderPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (!p || !camel || st.targets.size() < kCamels)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    Read(st, k, *p, reads);
                    DropForced();
                    DropForcedProcs();
                    return;
                }
                std::vector<Creature*> camels;
                for (ObjectGuid const& guid : st.targets)
                {
                    camels.push_back(Get(guid));
                }
                switch (k)
                {
                    case kSetupStep:
                        SealsOff(*p);
                        PutAura(p, kGrandCrusader, p);
                        p->Auras().RemoveAurasDueToSpell(kBuff);
                        reads["rank"] = Holds(p, kGrandCrusader);
                        break;
                    case kFirstShieldStep:
                        reads["pack"] = int64(CamelPack(*p, camels, kCamels, kReachYards));
                        Act(*p, *camel, k, kAvengersShield, reads);
                        break;
                    case kHammerStep:
                        reads["pack"] = int64(CamelPack(*p, camels, 1, kReachYards));
                        ReadyCast(*p, kHammerOfTheRighteous);
                        ArmSealRolls(*p);
                        DropForcedProcs();
                        ForceProcs(*p, kGrandCrusader, true);
                        Cast(*p, *camel, k, kHammerOfTheRighteous, reads);
                        break;
                    case kSecondShieldStep:
                        // the cooldown of the shield is left as the Hammer left it: no ReadyAgain between
                        reads["pack"] = int64(CamelPack(*p, camels, kCamels, kReachYards));
                        reads["before"] = int64(SetHolyPower(*p, 0));
                        SetMana(*p, p->GetMaxPower(POWER_MANA));
                        ArmSealRolls(*p);
                        Cast(*p, *camel, k, kAvengersShield, reads);
                        break;
                    case kMissStep:
                        reads["pack"] = int64(CamelPack(*p, camels, 1, kReachYards));
                        p->Auras().RemoveAurasDueToSpell(kBuff);
                        ReadyCast(*p, kCrusaderStrike);
                        DropForced();
                        Force(*p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Miss);
                        DropForcedProcs();
                        ForceProcs(*p, kGrandCrusader, true);
                        Cast(*p, *camel, k, kCrusaderStrike, reads);
                        break;
                    default:
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (!m_hands || st.targets.size() < kCamels || Kept(st, kSetupStep, "rank") != 1 ||
                    Kept(st, kFirstShieldStep, "pack") != int64(kCamels) || Kept(st, kFirstShieldStep, "went") != 1 ||
                    Kept(st, kFirstShieldStep, "cooldown") != 1 || Kept(st, kHammerStep, "went") != 1 ||
                    Kept(st, kMissStep, "went") != 1 || Kept(st, kHammerStep, "pack") != 1 ||
                    Kept(st, kSecondShieldStep, "pack") != int64(kCamels) ||
                    Kept(st, kSecondShieldStep, "before") != 0 || Kept(st, kMissStep, "pack") != 1)
                {
                    return "INVALID(his one-hander and shield, Grand Crusader, the Camels, a cast, his staged 0 Holy "
                           "Power or the cooldown the first shield stores did not hold; the notes name which)";
                }
                bool const buff = Kept(st, kHammerStep, "buff") == 1;
                bool const shield = Kept(st, kSecondShieldStep, "went") == 1;
                std::string value = std::string("hammer=") + (buff ? "buff" : "no") + ",ready=" +
                                    Word(Kept(st, kHammerStep, "ready") == 1) + ",power=" +
                                    (shield ? std::to_string(Kept(st, kSecondShieldStep, "power")) : "-");
                if (shield)
                {
                    value += std::string(",buff=") + (Kept(st, kSecondShieldStep, "buff") == 1 ? "stays" : "gone");
                }
                value += std::string(",miss=") + Word(Kept(st, kMissStep, "buff") == 1);
                bool const ok = value == "hammer=buff,ready=yes,power=1,buff=gone,miss=no";
                std::string const detail =
                    "Grand Crusader's proc of 20 percent rolls for a landed Hammer of the Righteous as for Crusader "
                    "Strike, its buff (85416) ends Avenger's Shield's cooldown when it lands, the shield cast with "
                    "the cooldown still stored then goes off and its first landed hit spends the buff and gives 1 "
                    "Holy Power (0 staged, 1 from 98057); a Crusader Strike forced to a miss gives none";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// His cast of `spell` at `camel` by call in step k, the packets and the forced answers' log noted first so
            /// that the read can tell whether it went off.
            void Cast(Player& p, Creature& camel, uint32 k, uint32 spell, std::map<std::string, int64>& reads)
            {
                reads["from"] = int64(m_rec.Packets().size());
                reads["cast"] = CastAsHandler(&p, spell, &camel, uint8(k + 1)) ? 1 : 0;
                reads["spell"] = int64(spell);
                p.Combat().AttackStop();
                m_rec.Note("step " + U(k + 1) + ": " + U(spell) + " cast at the first Camel, " +
                           (reads["cast"] ? "accepted" : "refused"));
            }

            /// A cast of `spell` made ready first, every roll of it a plain hit.
            void Act(Player& p, Creature& camel, uint32 k, uint32 spell, std::map<std::string, int64>& reads)
            {
                ReadyCast(p, spell);
                ArmSealRolls(p);
                Cast(p, camel, k, spell, reads);
            }

            /// What step k kept at its read: whether its cast went off, and the reads the step names.
            void Read(St const& st, uint32 k, Player& p, std::map<std::string, int64>& reads) const
            {
                if (k == kSetupStep)
                {
                    return;
                }
                uint32 const went = CastsSince(m_rec, size_t(Kept(st, k, "from")), p, uint32(Kept(st, k, "spell")));
                reads["went"] = went >= 1 ? 1 : 0;
                switch (k)
                {
                    case kFirstShieldStep:
                        reads["cooldown"] = OnCooldown(p, kAvengersShield) ? 1 : 0;
                        break;
                    case kHammerStep:
                        reads["buff"] = Holds(&p, kBuff);
                        reads["ready"] = OnCooldown(p, kAvengersShield) ? 0 : 1;
                        break;
                    case kSecondShieldStep:
                        reads["power"] = int64(HolyPower(p));
                        reads["buff"] = Holds(&p, kBuff);
                        break;
                    case kMissStep:
                        reads["buff"] = Holds(&p, kBuff);
                        break;
                    default:
                        break;
                }
            }

            /// Whether the store holds a cooldown entry of `spell` (the stepped clock never runs one out).
            static bool OnCooldown(Player& p, uint32 spell)
            {
                auto const& stored = p.Casting().GetSpellCooldownMgr().GetSpellCooldownMap();
                return stored.find(spell) != stored.end();
            }

            static constexpr uint32 kAvengersShield = 31935;
            static constexpr uint32 kCrusaderStrike = 35395;
            static constexpr uint32 kHammerOfTheRighteous = 53595;
            static constexpr uint32 kGrandCrusader = 85043;
            static constexpr uint32 kBuff = 85416;
            static constexpr float kCamelSide = 3.0f;
            static constexpr float kReachYards = 8.0f;
            static constexpr uint32 kCamels = 3;
            static constexpr uint32 kStepMs = 2500;
            static constexpr uint32 kReadMs = 1500;
            static constexpr uint32 kSetupStep = 0;
            static constexpr uint32 kFirstShieldStep = 1;
            static constexpr uint32 kHammerStep = 2;
            static constexpr uint32 kSecondShieldStep = 3;
            static constexpr uint32 kMissStep = 4;
            static constexpr size_t kSteps = 5;

            bool m_hands = false;
        };
    }

    void RegisterPaladinGrandCrusaderScenarios(Runner& r)
    {
        r.Register(new PaladinGrandCrusaderReset());
    }
}
