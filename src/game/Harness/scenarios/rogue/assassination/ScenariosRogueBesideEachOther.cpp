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

#include "Harness/scenarios/rogue/RogueScenarioHelpers.h"
#include "entities/player/PlayerRegistry.h"

#include <memory>
#include <string>
#include <vector>

/**
 * @file ScenariosRogueBesideEachOther.cpp
 * @brief What of the rogue's stands beside what (2885, 2886): the bleeds and poisons of two rogues on one Camel, the
 * buffs that share an icon or an effect with Tricks of the Trade, and the diminishing returns Cheap Shot shares with
 * Kidney Shot.
 */

namespace Harness
{
    namespace
    {
        constexpr uint32 kRupture = 1943;
        constexpr uint32 kDeadlyPoison = 2818;
        constexpr uint32 kGarrote = 703;
        constexpr uint32 kSilence = 1330;
        constexpr uint32 kHemorrhage = 16511;
        constexpr uint32 kBleed = 89775;

        constexpr uint32 kTricks = 57934;           ///< the waiting Tricks of the Trade
        constexpr uint32 kTricksBuff = 57933;       ///< what the friend gets
        constexpr uint32 kTricksRunning = 59628;    ///< the rogue's own running Tricks
        constexpr uint32 kSubtletyBuff = 31665;
        constexpr uint32 kSubtletyLeft = 31666;
        constexpr uint32 kInsight = 74002;
        constexpr uint32 kCheapShot = 1833;
        constexpr uint32 kKidneyShot = 408;

        constexpr uint32 kActMs = 2000;
        constexpr uint32 kReadMs = 1000;

        /**
         * S2885 `rogue-bleeds-together`: two level 85 orc rogues at the Camel. Step 1: two doses of Deadly Poison of
         * his and one of the other's, then his Rupture. Step 2: all cleared, his Rupture, then his and the other's
         * first dose. Step 3: all cleared, his Garrote, then the other's. Step 4: all cleared, his Rupture, his dose
         * and Glyph of Hemorrhage's bleed, cast by itself. Every strike and poison lands, and the Camel turns its back
         * on each rogue before his Garrote.
         *
         * `doses=<his>/<other's>,rupture=<0|1>,garrote=<bleed>/<silence>,both=<his bleed>/<other's>,three=<n>`. BUG
         * on the base: `doses=0/0,rupture=0,garrote=1/1,both=1/1,three=1` (the Rupture takes both rogues' doses off,
         * a dose the Rupture, the bleed the dose). OK: `doses=2/1,rupture=1,garrote=1/1,both=1/1,three=3`.
         */
        class RogueBleedsTogether : public RogueProofScenario
        {
        public:
            RogueBleedsTogether() : RogueProofScenario("rogue-bleeds-together", 2885, "roguesBleedTogether") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { WaitRead(kActMs, kReadMs), WaitRead(kActMs, kReadMs), WaitRead(kActMs, kReadMs),
                         WaitRead(kActMs, kReadMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(0, {
// 1943: 26 fields, fnv 512a350a
{ 1943, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.EffectPointsPerResource", 1073741824 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 2818: 26 fields, fnv e625c1c4
{ 2818, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 703: 72 fields, fnv b1d1359e
{ 703, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 80 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 1330 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 1330: 26 fields, fnv ee01506c
{ 1330, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 27 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 9 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 16511: 72 fields, fnv fce42816
{ 16511, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 97 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1066443735 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 255 }, { "eff2.EffectBasePoints", 30 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 15 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 89775: 26 fields, fnv 0b36fab2
{ 89775, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.EffectSpellClassMask.Flags", 1126033369589759 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    });
            }

            void AfterStage(Player& p) override
            {
                RogueProofScenario::AfterStage(p);
                Player* mate = FriendCaster(CLASS_ROGUE);
                m_mate = mate ? mate->GetObjectGuid() : ObjectGuid();
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                Player* mate = sPlayerRegistry.Find(m_mate);
                if (!Mark(st, k, atRead) || !p || !mate || !camel)
                {
                    return;
                }
                if (atRead)
                {
                    if (k + 1 == kSteps)
                    {
                        GroupBreak(*p);
                    }
                    return;
                }
                Clear(*camel);
                ObjectGuid const his = p->GetObjectGuid();
                if (k == 0)
                {
                    Poison(*p, *camel);
                    Poison(*p, *camel);
                    Poison(*mate, *camel);
                    m_staged = m_staged && Doses(*camel, kDeadlyPoison, his) == 2;
                    Rupture(*p, *camel);
                    m_doses = std::to_string(Doses(*camel, kDeadlyPoison, his)) + "/" +
                              std::to_string(Doses(*camel, kDeadlyPoison, mate->GetObjectGuid()));
                }
                else if (k == 1)
                {
                    Rupture(*p, *camel);
                    m_staged = m_staged && Holds(camel, kRupture) == 1;
                    Poison(*p, *camel);
                    Poison(*mate, *camel);
                    m_rupture = Holds(camel, kRupture);
                }
                else if (k == 2)
                {
                    SpellCastResult const first = Garrote(*p, *camel);
                    m_garrote =
                        std::to_string(By(*camel, kGarrote, his)) + "/" + std::to_string(Holds(camel, kSilence));
                    SpellCastResult const second = Garrote(*mate, *camel);
                    m_both = std::to_string(By(*camel, kGarrote, his)) + "/" +
                             std::to_string(By(*camel, kGarrote, mate->GetObjectGuid()));
                    if (first != SPELL_CAST_OK || second != SPELL_CAST_OK)
                    {
                        m_refused = RefusalName(int32(first)) + "/" + RefusalName(int32(second));
                    }
                }
                else
                {
                    Rupture(*p, *camel);
                    Poison(*p, *camel);
                    ArmStrike(*p, Combat::ForcedOutcome::Hit);
                    p->CastSpell(camel, kBleed, true);
                    m_three = Holds(camel, kRupture) + Holds(camel, kDeadlyPoison) + Holds(camel, kBleed);
                }
                DropForced();
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(staging: a step did not run)";
                }
                if (!m_staged)
                {
                    return "INVALID(the doses or the Rupture did not land)";
                }
                if (!m_refused.empty())
                {
                    return "INVALID(a Garrote was refused: " + m_refused + ")";
                }
                std::string const value = "doses=" + m_doses + ",rupture=" + std::to_string(m_rupture) + ",garrote=" +
                                          m_garrote + ",both=" + m_both + ",three=" + std::to_string(m_three);
                bool const ok = value == "doses=2/1,rupture=1,garrote=1/1,both=1/1,three=3";
                return value + (ok ? "(OK: " : "(BUG: ") + "Rupture, Deadly Poison and the Hemorrhage bleed run "
                       "together, any number of rogues', and two Garrotes stand with their silence)";
            }

        private:
            static void Clear(Unit& target)
            {
                for (uint32 spell : { kRupture, kDeadlyPoison, kGarrote, kSilence, kHemorrhage, kBleed })
                {
                    target.Auras().RemoveAurasDueToSpell(spell);
                }
            }

            static void Poison(Player& p, Unit& target)
            {
                DropForced();
                ArmPoison(p, Combat::ForcedOutcome::Hit);
                p.CastSpell(&target, kDeadlyPoison, true);
            }

            static void Rupture(Player& p, Unit& target)
            {
                SetCombo(p, target, 5);
                ArmStrike(p, Combat::ForcedOutcome::Hit);
                p.CastSpell(&target, kRupture, true);
            }

            /// Garrote and the silence it triggers, both landing, from behind: the spell is refused from the front, a
            /// triggered cast too. The answer is what CheckCast gives that cast.
            SpellCastResult Garrote(Player& p, Creature& camel)
            {
                PlaceBehind(p, camel, 3.0f);
                ArmStrikes(p, Combat::ForcedOutcome::Hit, Combat::ForcedOutcome::Hit);
                SpellEntry const* info = sSpellStore.LookupEntry(kGarrote);
                if (!info)
                {
                    return SPELL_FAILED_UNKNOWN;
                }
                std::unique_ptr<Spell> probe(new Spell(&p, info, true));
                probe->m_targets.setUnitTarget(&camel);
                SpellCastResult const result = probe->CheckCast(true);
                p.CastSpell(&camel, kGarrote, true);
                return result;
            }

            static int64 By(Unit const& unit, uint32 spell, ObjectGuid caster)
            {
                return unit.Auras().GetSpellAuraHolder(spell, caster) ? 1 : 0;
            }

            static constexpr size_t kSteps = 4;

            ObjectGuid m_mate;
            bool m_staged = true;
            int64 m_rupture = -1;
            int64 m_three = -1;
            std::string m_refused;
            std::string m_doses;
            std::string m_garrote;
            std::string m_both;
        };

        /**
         * S2886 `rogue-tricks-beside`: the rogue, a second rogue of his group and a hostile player. In steps 1 to 3
         * the second rogue's own Tricks of the Trade lands its buff (57933) on him: while his Tricks waits, while his
         * Tricks runs, and under Master of Subtlety (31665). In step 4 he holds 31666 and a stack of Combat Insight
         * comes. Step 5: Cheap Shot on the hostile player from Stealth; step 6, when its stun has ended: Kidney Shot
         * with five points.
         *
         * `waits=<0|1>,runs=<0|1>,subtle=<0|1>,insight=<0|1>,kidney=<ms>`: what of his stayed, and the Kidney Shot
         * stun's length.
         */
        class RogueTricksBeside : public RogueProofScenario
        {
        public:
            RogueTricksBeside() : RogueProofScenario("rogue-tricks-beside", 2886, "rogueTricksBeside") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { WaitRead(kActMs, kReadMs), WaitRead(kActMs, kReadMs), WaitRead(kActMs, kReadMs),
                         WaitRead(kActMs, kReadMs), WaitRead(kStunMs, kReadMs), WaitRead(kActMs, kReadMs) };
            }

            std::vector<uint32> KitSpells() const override { return { kStealth }; }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(0, {
// 1784: 72 fields, fnv 675dbb43
{ 1784, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 30 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 16 }, { "eff1.EffectBasePoints", 40 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1084227584 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 129 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 57933: 26 fields, fnv 5edcf018
{ 57933, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 57 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 57934: 49 fields, fnv 9abb0dcc
{ 57934, { { "eff0.present", 1 }, { "eff0.Effect", 130 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 30000 }, { "eff0.ImplicitTarget_0", 57 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 59628: 26 fields, fnv aa165a8b
{ 59628, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 31665: 26 fields, fnv 4e01b340
{ 31665, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 31666: 26 fields, fnv 722e91fc
{ 31666, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 226 }, { "eff0.EffectAuraPeriod", 6000 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 74002: 26 fields, fnv cee7118c
{ 74002, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1833: 49 fields, fnv f276c564
{ 1833, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 80 }, { "eff1.EffectBasePoints", 2 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 408: 49 fields, fnv e61c2a97
{ 408, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 87 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 98877: 26 fields, fnv fcb99c41
{ 98877, { { "eff0.present", 1 }, { "eff0.Effect", 176 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    });
            }

            void AfterStage(Player& p) override
            {
                RogueProofScenario::AfterStage(p);
                Player* mate = FriendCaster(CLASS_ROGUE);
                m_mate = mate ? mate->GetObjectGuid() : ObjectGuid();
                float const x = P0.x + 2.5f;
                float const y = P0.y - 1.5f;
                Player* other = SpawnPlayer(x, y, Ground(x, y, P0.z), 3.14159f);
                StagePlan plan;
                plan.level = 85;
                m_other = other && StagePlayer(*other, plan) ? other->GetObjectGuid() : ObjectGuid();
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                Player* mate = sPlayerRegistry.Find(m_mate);
                Player* other = sPlayerRegistry.Find(m_other);
                if (!Mark(st, k, atRead) || !p || !mate || !other || !camel)
                {
                    return;
                }
                if (atRead)
                {
                    if (k + 1 == kSteps)
                    {
                        GroupBreak(*p);
                    }
                    return;
                }
                if (k < kStunStep)
                {
                    Clear(*p);
                    Clear(*mate);
                }
                if (k == 0)
                {
                    Wait57934(*p, *mate);
                    Tricks(*mate, *p, *camel);
                    m_waits = Holds(p, kTricks);
                    m_staged = m_staged && Holds(p, kTricksBuff) == 1;
                }
                else if (k == 1)
                {
                    Tricks(*p, *mate, *camel);
                    m_staged = m_staged && Holds(p, kTricksRunning) == 1;
                    Tricks(*mate, *p, *camel);
                    m_runs = Holds(p, kTricksRunning);
                    m_staged = m_staged && Holds(p, kTricksBuff) == 1;
                }
                else if (k == 2)
                {
                    p->CastSpell(p, kSubtletyBuff, true);
                    m_staged = m_staged && Holds(p, kSubtletyBuff) == 1;
                    Tricks(*mate, *p, *camel);
                    m_subtle = Holds(p, kSubtletyBuff);
                    m_staged = m_staged && Holds(p, kTricksBuff) == 1;
                }
                else if (k == 3)
                {
                    p->CastSpell(p, kSubtletyLeft, true);
                    m_staged = m_staged && Holds(p, kSubtletyLeft) == 1;
                    p->CastSpell(p, kInsight, true);
                    m_insight = Holds(p, kSubtletyLeft);
                    m_staged = m_staged && Holds(p, kInsight) == 1;
                }
                else if (k == kStunStep)
                {
                    p->SetFFAPvP(true);
                    other->SetFFAPvP(true);
                    m_staged = m_staged && EnterStealth(*p);
                    p->ClearComboPoints();
                    ArmStrike(*p, Combat::ForcedOutcome::Hit);
                    m_staged = m_staged && Strike(*p, *other, kCheapShot) == SPELL_CAST_OK &&
                               Holds(other, kCheapShot) == 1;
                    p->Combat().CombatStop();
                }
                else
                {
                    m_staged = m_staged && Holds(other, kCheapShot) == 0;
                    ReadyAgain(*p, kKidneyShot);
                    SetCombo(*p, *other, 5);
                    ArmStrike(*p, Combat::ForcedOutcome::Hit);
                    m_staged = m_staged && Strike(*p, *other, kKidneyShot) == SPELL_CAST_OK;
                    p->Combat().CombatStop();
                    SpellAuraHolder const* stun = other->Auras().GetSpellAuraHolder(kKidneyShot);
                    m_kidney = stun ? stun->GetAuraMaxDuration() : 0;
                }
                DropForced();
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(staging: a step did not run)";
                }
                if (!m_staged)
                {
                    return "INVALID(an aura or a stun the reading needs did not land)";
                }
                std::string const value = "waits=" + std::to_string(m_waits) + ",runs=" + std::to_string(m_runs) +
                                          ",subtle=" + std::to_string(m_subtle) + ",insight=" +
                                          std::to_string(m_insight) + ",kidney=" + std::to_string(m_kidney);
                bool const ok = value == "waits=1,runs=1,subtle=1,insight=1,kidney=3000";
                return value + (ok ? "(OK: " : "(BUG: ") + "another rogue's Tricks ends nothing of his, Combat Insight "
                       "leaves Master of Subtlety, and Cheap Shot halves the Kidney Shot after it)";
            }

        private:
            static void Clear(Player& p)
            {
                for (uint32 spell : { kTricks, kTricksBuff, kTricksRunning, kSubtletyBuff, kSubtletyLeft, kInsight })
                {
                    p.Auras().RemoveAurasDueToSpell(spell);
                }
            }

            /// `rogue`'s Tricks of the Trade on `friendly`, waiting for his next attack.
            static void Wait57934(Player& rogue, Player& friendly)
            {
                ReadyAgain(rogue, kTricks);
                rogue.CastSpell(&friendly, kTricks, true);
            }

            /// The same, then the white swing at the Camel that it waits for: the buff lands on `friendly`.
            static void Tricks(Player& rogue, Player& friendly, Unit& camel)
            {
                Wait57934(rogue, friendly);
                DropForced();
                Swing(rogue, camel, BASE_ATTACK, Combat::ForcedOutcome::Hit);
            }

            static constexpr uint32 kStunMs = 4500;     ///< past Cheap Shot's 4 s
            static constexpr uint32 kStunStep = 4;
            static constexpr size_t kSteps = 6;

            ObjectGuid m_mate;
            ObjectGuid m_other;
            bool m_staged = true;
            int64 m_waits = -1;
            int64 m_runs = -1;
            int64 m_subtle = -1;
            int64 m_insight = -1;
            int64 m_kidney = -1;
        };
    }

    void RegisterRogueBesideEachOtherScenarios(Runner& r)
    {
        r.Register(new RogueBleedsTogether());
        r.Register(new RogueTricksBeside());
    }
}
