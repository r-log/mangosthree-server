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

#include "Harness/scenarios/warrior/WarriorScenarioHelpers.h"
#include "data/dbc/DBCStores.h"
#include "Utilities/WorldClock.h"

#include <ctime>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarriorBoomingVoice.cpp
 * @brief The scenario of the talent Booming Voice (1917): the shouts' cooldown and the rage of the shouts and of
 * Charge.
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of Battle Shout (6673), its rage bonus (92049), Commanding Shout (469), Charge (100) and
        /// what it casts, Charge Stun (7922) and Charge Rage Bonus (109128), as prints.py writes them from the client
        /// data, besides the Fury path's (FuryPathPrints): Booming Voice rank 2 (12835) is on the path.
        std::vector<SpellPrint> const& BoomingVoicePrints()
        {
            static std::vector<SpellPrint> const prints = FuryPathPrints(
            {
// 6673: 72 fields, fnv 70500e8d
{ 6673, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 29 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 10 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 29 }, { "eff1.EffectBasePoints", 15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectRadiusIndex_0", 10 }, { "eff1.ImplicitTarget_0", 56 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectBasePoints", 100 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 92049 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 92049: 49 fields, fnv 8989968c
{ 92049, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 200 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 94 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 469: 49 fields, fnv 089d67ed
{ 469, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 29 }, { "eff0.EffectBasePoints", 1080 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectRadiusIndex_0", 10 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 92049 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 100: 49 fields, fnv e3496402
{ 100, { { "eff0.present", 1 }, { "eff0.Effect", 96 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 150 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 36 }, { "eff1.EffectRadiusIndex_1", 36 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 7922: 26 fields, fnv 4fd159da
{ 7922, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectChainTargets", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 109128: 49 fields, fnv bf83a848
{ 109128, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 150 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 94 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1917 `warrior-booming-voice`: a level 85 human warrior in Battle Stance, staged as a Fury warrior
         * (FuryPath(): it holds Booming Voice rank 2, 12835), taught Battle Shout (6673), Commanding Shout (469) and
         * Charge (100), a level 81 Camel twenty yards ahead (Charge's range; the level keeps Charge Stun from missing,
         * as in scenario 1814). Seven steps, each a wait whose act is made by call, 2.5 s apart:
         *  1. the talent's holder on him;
         *  2. Battle Shout, his rage 0 first and his cooldowns off (the spell's, the shouts' category 1261 and the
         *     global cooldown): his rage right after the cast and the cooldown the cast stored, read from the stored
         *     entry against the clock read before and after the cast (whole seconds, no clock value printed); then
         *     Commanding Shout at once, the category still stored (only its global cooldown cancelled): refused;
         *  3. Commanding Shout, the cooldowns off again, his rage 0 first: his rage right after the cast;
         *  4. Charge at the Camel, his rage 0 first, its landing area planned: Charge Rage Bonus's energize in the
         *     step's windows (SMSG_SPELLENERGIZELOG), and the value 109128 reckons for its first effect (Charge casts
         *     it with the dummy effect's 150 as its base points);
         *  5. the talent's holder taken off by call; Battle Shout as in the second step;
         *  6. Commanding Shout as in the third;
         *  7. the value 109128 reckons for its first effect, read as in the fourth (a second Charge is refused in the
         *     combat the first started).
         *
         * The 4.3.4 client data: Booming Voice rank 2 (12835) effect 0 aura 107 op 11 (the cooldown) -30000 on
         * [0x10000, 0x80] (Battle Shout, Commanding Shout) and effect 1 aura 107 op 3 (the effect 1 value, flat) +100
         * on [0, 0, 0x2] (92049, the shouts' rage, and 109128, Charge's); Battle Shout and Commanding Shout share the
         * category 1261 for 60000 ms, and each casts 92049 (an energize of 200 in tenths); Charge's dummy effect holds
         * 150, which it hands 109128. The cut is read from the stored entry (the spell modifier applies to the spell's
         * and the category's time).
         *
         * `boomingVoice`: `with=<Battle Shout's rage>/<Commanding Shout's>/<the cooldown stored by Battle Shout in
         * ms>/<Commanding Shout's refusal>/<Charge's rage>,without=<the same>,call=<109128's value with>/<without>`,
         * the rage in the engine's tenths, Charge's the energize amount in the log with the talent and the value read
         * by call without. OK at `with=300/300/30000/not-ready/250,without=200/200/60000/not-ready/150,call=250/150` on
         * both trees: the data's modifiers act through UnitCombat::CalculateSpellDamage and the cooldown manager, no
         * class script reads them.
         */
        class WarriorBoomingVoice : public WarriorFuryScenario
        {
        public:
            WarriorBoomingVoice() : WarriorFuryScenario("warrior-booming-voice", 1917, "boomingVoice") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kBattleShout, kCommandingShout, kChargeSpell }; }
            float TargetDistance() const override { return kCamelYards; }
            uint32 TargetLevel() const override { return kCamelLevel; }

            void AfterStage(Player& p) override
            {
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps(kSteps);
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps[k] = Wait(k == kStage || k == kEnd ? kShortMs : kStepMs);
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return BoomingVoicePrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                switch (k)
                {
                    case kStage:
                        reads["held"] = Holds(p, kBoomingVoice);
                        m_rec.Note("his Booming Voice (" + U(kBoomingVoice) + "): " + HolderOf(p, kBoomingVoice));
                        break;
                    case kBattleWith:
                    case kBattleWithout:
                        if (k == kBattleWithout)
                        {
                            p->Auras().RemoveAurasDueToSpell(kBoomingVoice);
                            reads["held"] = Holds(p, kBoomingVoice);
                            m_rec.Note("his Booming Voice taken off by call: " + HolderOf(p, kBoomingVoice));
                        }
                        Shout(*p, k, kBattleShout, k == kBattleWith ? kCutWithSeconds : kCutWithoutSeconds, reads);
                        // the other shout at once: the global cooldown cancelled, the category still stored
                        CancelGlobal(*p, kCommandingShout);
                        SetRage(*p, 0);
                        CastAsHandler(p, kCommandingShout, p, uint8(k + 1));
                        reads["refusedRage"] = int64(p->GetPower(POWER_RAGE));
                        break;
                    case kCommandWith:
                    case kCommandWithout:
                        Shout(*p, k, kCommandingShout, k == kCommandWith ? kCutWithSeconds : kCutWithoutSeconds, reads);
                        break;
                    case kCharge:
                        PlanExploration(st, camel->Where().X(), camel->Where().Y(), camel->Where().Z());
                        SetRage(*p, 0);
                        p->Casting().RemoveSpellCooldown(kChargeSpell, true);
                        CastAsHandler(p, kChargeSpell, camel, uint8(k + 1));
                        reads["rage"] = int64(p->GetPower(POWER_RAGE));
                        reads["call"] = CastValueOf(*p, camel, kChargeRageBonus, EFFECT_INDEX_0);
                        m_rec.Note("his Charge at the Camel: his rage right after it " + std::to_string(reads["rage"]) + " tenths; the value " +
                                   U(kChargeRageBonus) + " reckons for its energize " + std::to_string(reads["call"]));
                        break;
                    default:
                        reads["call"] = CastValueOf(*p, camel, kChargeRageBonus, EFFECT_INDEX_0);
                        m_rec.Note("without Booming Voice the value " + U(kChargeRageBonus) + " reckons for its energize: " + std::to_string(reads["call"]));
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(kSteps) + ")";
                }
                std::string const chargeRage = EnergizeAmounts(kCharge, kChargeRageBonus);
                std::string const refusedWith = RefusalName(CastFailedResult(kBattleWith, kCommandingShout));
                std::string const refusedWithout = RefusalName(CastFailedResult(kBattleWithout, kCommandingShout));
                std::string const value =
                    "with=" + std::to_string(Kept(st, kBattleWith, "rage")) + "/" + std::to_string(Kept(st, kCommandWith, "rage")) + "/" +
                    std::to_string(Kept(st, kBattleWith, "cooldownMs")) + "/" + refusedWith + "/" + (chargeRage.empty() ? std::string("none") : chargeRage) +
                    ",without=" + std::to_string(Kept(st, kBattleWithout, "rage")) + "/" + std::to_string(Kept(st, kCommandWithout, "rage")) + "/" +
                    std::to_string(Kept(st, kBattleWithout, "cooldownMs")) + "/" + refusedWithout + "/" + std::to_string(Kept(st, kEnd, "call")) +
                    ",call=" + std::to_string(Kept(st, kCharge, "call")) + "/" + std::to_string(Kept(st, kEnd, "call"));
                bool const staged = Kept(st, kStage, "held") == 1 && Kept(st, kBattleWithout, "held") == 0 && CastFailedResult(kBattleWith, kBattleShout) < 0 &&
                                    CastFailedResult(kBattleWithout, kBattleShout) < 0 && CastFailedResult(kCommandWith, kCommandingShout) < 0 &&
                                    CastFailedResult(kCommandWithout, kCommandingShout) < 0 && CastFailedResult(kCharge, kChargeSpell) < 0;
                if (!staged)
                {
                    return "INVALID(Booming Voice was not on him at the start or not taken off, or a cast the scenario needs was refused: " + value + ")";
                }
                bool const ok = value == "with=300/300/30000/not-ready/250,without=200/200/60000/not-ready/150,call=250/150" &&
                                Kept(st, kBattleWith, "refusedRage") == 0 && Kept(st, kBattleWithout, "refusedRage") == 0;
                std::string const detail =
                    "Booming Voice rank 2 adds 10 rage to the shouts (92049) and to Charge (109128) and cuts the shared cooldown of the shouts to "
                    "30 s from 60 s, and the second shout is refused by that category in either case; Charge's rage is the energize of its "
                    "cast with the talent and the value 109128 reckons for the dummy effect's 150 without it";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The steps, in order.
            enum : uint32
            {
                kStage, kBattleWith, kCommandWith, kCharge, kBattleWithout, kCommandWithout, kEnd,
                kSteps
            };

            static constexpr uint32 kBoomingVoice = 12835;
            static constexpr uint32 kBattleShout = 6673;
            static constexpr uint32 kCommandingShout = 469;
            static constexpr uint32 kChargeSpell = 100;
            static constexpr uint32 kChargeRageBonus = 109128;      ///< Charge's energize: effect 0 holds 150 in tenths
            static constexpr uint32 kShoutCategory = 1261;          ///< the shouts' category, 60000 ms
            static constexpr int64 kCutWithSeconds = 30;
            static constexpr int64 kCutWithoutSeconds = 60;
            static constexpr float kCamelYards = 20.0f;
            static constexpr uint32 kCamelLevel = 81;
            static constexpr uint32 kShortMs = 500;
            static constexpr uint32 kStepMs = 2500;

            /// The global cooldown of `spell` taken off him.
            static void CancelGlobal(Player& p, uint32 spell)
            {
                if (SpellEntry const* info = sSpellStore.LookupEntry(spell))
                {
                    p.GetGlobalCooldownMgr().CancelGlobalCooldown(info);
                }
            }

            /// His cast of the shout `spell` at himself with the spell's cooldown, the shouts' category and the global
            /// cooldown off and his rage 0 first: his rage right after it, and the cooldown it stored (the spell's own
            /// entry, against the clock read before and after the cast; `wantSeconds` the whole seconds it should be).
            void Shout(Player& p, uint32 k, uint32 spell, int64 wantSeconds, std::map<std::string, int64>& reads)
            {
                p.Casting().RemoveSpellCooldown(spell, true);
                p.Casting().RemoveSpellCategoryCooldown(kShoutCategory, true);
                CancelGlobal(p, spell);
                SetRage(p, 0);
                int64 const before = WorldClock::NowUnixMs();
                CastAsHandler(&p, spell, &p, uint8(k + 1));
                int64 const after = WorldClock::NowUnixMs();
                reads["rage"] = int64(p.GetPower(POWER_RAGE));
                reads["cooldownMs"] = StoredCooldownMsOf(p, spell, before, after, wantSeconds);
                m_rec.Note("his " + U(spell) + ": his rage right after it " + std::to_string(reads["rage"]) + " tenths, its cooldown stored " +
                           std::to_string(reads["cooldownMs"]) + " ms");
            }
        };
    }

    void RegisterWarriorBoomingVoiceScenarios(Runner& r)
    {
        r.Register(new WarriorBoomingVoice());
    }
}
