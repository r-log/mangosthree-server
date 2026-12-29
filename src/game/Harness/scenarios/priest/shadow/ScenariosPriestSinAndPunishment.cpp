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

#include "Harness/StagedCasterScenario.h"
#include "Harness/scenarios/priest/PriestScenarioHelpers.h"
#include "spells/SpellCooldownMgr.h"
#include "Utilities/WorldClock.h"

#include <ctime>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPriestSinAndPunishment.cpp
 * @brief The Shadow priest's Sin and Punishment scenario, order 1239: what a dispel of Vampiric Touch does to the unit
 * that made it, and the cooldown a critical Mind Flay cuts.
 */

namespace Harness
{
    using namespace PriestScenarios;

    namespace
    {
        /**
         * S1239 `priest-sin-and-punishment`: the fear a dispelled Vampiric Touch gives and the cooldown a critical Mind
         * Flay cuts. Staged as PriestVampiricScenario stages him, with Vampiric Embrace 1, Mind Melt 2, Paralysis 2,
         * Vampiric Touch 1 and Sin and Punishment 2 (87100) as the talents after the filler: the points the tree asks
         * for before tier 5 (25) are the filler's twenty and the five talents before it, whose second ranks Mind Melt
         * (33371) and Paralysis (87195) are holders that proc besides Improved Devouring Plague's and Phantasm's. Three
         * more Camels stand on the line across from the first, which is the one he casts at: the dispeller H,
         * kHostileAcross yards from it, a second hostile S kSecondAcross yards on, 4 yards from H, and a third U
         * kThirdAcross yards on, 10 yards from H. The Camel's own faction template (7) names no friend, so at the first
         * step the four Camels are set by call to template 15, the same faction with itself as its friend: neutral to him
         * as before, and friends to one another, so that H's Dispel Magic takes the harmful Vampiric Touch off the first
         * Camel as it would off a friend, and the fear takes the Camels around H as it takes the allies of a dispeller;
         * none of them calls for assistance (set by call), so the friendship draws none into the fight. H holds Precision (put by call,
         * as the aura command puts it), so that nothing he casts misses the others. Steps:
         *  1. a wait: the data read, the distances noted, Precision put on H;
         *  2. Vampiric Touch at the first Camel;
         *  3. a wait, at whose act H casts Dispel Magic (97690), triggered, at the first Camel, by call: the dispel
         *     path the spell makes (Spell::EffectDispel, UnitAuras::RemoveAuraHolderDueToSpellByDispel with H as the
         *     dispeller); Vampiric Touch on the first Camel read before and after, and the fear (87204) read on H, S, U
         *     and the first Camel;
         *  4. a wait: the Shadowfiend's cooldown (34433) put in his store by call for 300 s, its stored end read;
         *  5. Mind Flay at the first Camel with the crit aura at +100 (a certain crit on every tick), the step lasting
         *     4 s, which holds its three ticks;
         *  6. a wait: the Shadowfiend's stored end read and the cooldown put again by call;
         *  7. Mind Flay with the crit aura at -100 (no tick crits);
         *  8. a wait: the stored end read, every judgement made.
         * The cooldown store runs on time(NULL), which the stepped clock does not advance: the cooldown is put by call
         * and read by call, and a cut is the difference between the end put and the end stored, which time does not
         * change.
         *
         * `sinAndPunishment`: `vt=<his Vampiric Touch on the first Camel before the dispel>/<after>,backlash=<hits of
         * 64085 he dealt in the dispel's step>,fear=<87204 on H>/<S>/<U>/<the first Camel>,cut=<seconds off the
         * Shadowfiend's cooldown after the first Mind Flay>/<its critical ticks> of <its ticks>,plain=<seconds off
         * after the second>/<its critical ticks> of <its ticks>`, a fear 0 for none, 1 for his and 2 for another's.
         * With C the rank's effect 0 value (100) and T its effect 1 value (10): OK when C is 100, his Vampiric Touch
         * stood and was taken off the first Camel, no 64085 came, H and S hold his fear and U and the first Camel none,
         * the first Mind Flay's ticks were all critical, at least one, and took T seconds off the cooldown for each,
         * and the second Mind Flay's ticks were none critical, at least one, and took nothing off. On a tree that keeps
         * the backlash and has no Sin and Punishment the dispel is followed by a hit of 64085 on the first Camel, no
         * fear holds, and the cooldown is the same after the critical Mind Flay, which is BUG.
         */
        class PriestSinAndPunishment : public PriestVampiricScenario
        {
        public:
            PriestSinAndPunishment() : PriestVampiricScenario("priest-sin-and-punishment", 1239, "sinAndPunishment") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                std::vector<std::pair<uint32, uint32> > talents = Filler();
                talents.push_back({ kVampiricEmbraceTalent, 0 });
                talents.push_back({ kMindMelt, 1 });
                talents.push_back({ kParalysis, 1 });
                talents.push_back({ kVampiricTouchTalent, 0 });
                talents.push_back({ kSinAndPunishmentTalent, 1 });
                return talents;
            }

            /// H, S and U, across from the first Camel.
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { 0.0f, kHostileAcross }, { 0.0f, kSecondAcross }, { 0.0f, kThirdAcross } };
            }

            std::vector<Step> Steps() const override
            {
                Step critical = AuraCast(kMindFlay, kFlayEveryMs);
                critical.crit = true;
                return { Wait(kSetupMs), AuraCast(kVampiricTouch, kTouchEveryMs), Wait(kDispelMs), Wait(kPutMs), critical,
                         Wait(kCutMs), AuraCast(kMindFlay, kFlayEveryMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = CommonPrints();
                std::vector<SpellPrint> own = {
                    // 34914: 72 fields, fnv 824c50e2
                    { 34914, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 3 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectBasePoints", 90 }, { "eff1.EffectBonusCoefficient", 1051998552 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 4 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                    // 15407: 49 fields, fnv ed22f9ac
                    { 15407, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1049851068 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 33 }, { "eff1.EffectBasePoints", -50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 11 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 87100: 49 fields, fnv 8b721719
                    { 87100, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags2", 1048576 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 87204: 49 fields, fnv 3c9efd2d
                    { 87204, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 7 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 24 }, { "eff0.EffectRadiusIndex_0", 29 }, { "eff0.EffectRadiusIndex_1", 29 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 30 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 31 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 29 }, { "eff1.EffectRadiusIndex_1", 29 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 30 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 97690: 26 fields, fnv 9dbcd9cd
                    { 97690, { { "eff0.present", 1 }, { "eff0.Effect", 38 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 64085: 26 fields, fnv b0ecfb0e
                    { 64085, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 33371: 49 fields, fnv a685e54f
                    { 33371, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 2251799822082048 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 231 }, { "eff1.EffectBasePoints", -50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 7 }, { "eff1.EffectSpellClassMask.Flags", 4398080098304 }, { "eff1.EffectTriggerSpell", 87160 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 87160: 26 fields, fnv 386aedc9
                    { 87160, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 8192 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 87195: 26 fields, fnv 2314f755
                    { 87195, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags2", 1048576 }, { "eff0.EffectTriggerSpell", 87194 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 87194: 26 fields, fnv 371f5111
                    { 87194, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 7 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
                prints.insert(prints.end(), own.begin(), own.end());
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Seen& seen = st.seen[k];
                if (atRead)
                {
                    if (k == kEnd)
                    {
                        Judge(st, seen);
                    }
                    return;
                }
                Creature* hostile = st.targets.size() > kHostile ? Get(st.targets[kHostile]) : NULL;
                if (k == kSetup)
                {
                    seen.reads["chance"] = DataValue(kSinAndPunishmentRank2, EFFECT_INDEX_0);
                    seen.reads["cutData"] = DataValue(kSinAndPunishmentRank2, EFFECT_INDEX_1);
                    if (hostile)
                    {
                        PutAura(hostile, kPrecision);
                    }
                    Creature* second = st.targets.size() > kSecond ? Get(st.targets[kSecond]) : NULL;
                    Creature* third = st.targets.size() > kThird ? Get(st.targets[kThird]) : NULL;
                    Creature* camels[] = { target, hostile, second, third };
                    for (Creature* camel : camels)
                    {
                        if (camel)
                        {
                            camel->setFaction(kKinTemplate);
                            camel->SetNoCallAssistance(true);
                            camel->SetNoSearchAssistance(true);
                        }
                    }
                    seen.reads["kin"] = hostile && second && third && target->IsFriendlyTo(hostile) && hostile->IsFriendlyTo(second) &&
                                        hostile->IsFriendlyTo(third) && !p->IsFriendlyTo(target) ? 1 : 0;
                    m_rec.Note("the four Camels set to faction template " + U(kKinTemplate) + ": friends to one another and not to him " +
                               Shown(seen.reads["kin"]));
                    m_rec.Note("Sin and Punishment's chance " + Shown(seen.reads["chance"]) + ", its cut " + Shown(seen.reads["cutData"]) +
                               " s; yards from H to the first Camel " + Shown(Yards(hostile, target)) + ", to S " + Shown(Yards(hostile, second)) +
                               ", to U " + Shown(Yards(hostile, third)) + "; Precision put on H: " +
                               (hostile ? HolderOf(hostile, kPrecision) : std::string("no H")));
                }
                else if (k == kDispel)
                {
                    seen.reads["vtBefore"] = target->Auras().GetSpellAuraHolder(kVampiricTouch, p->GetObjectGuid()) ? 1 : 0;
                    if (hostile)
                    {
                        hostile->CastSpell(target, kDispelMagic, true);
                    }
                    seen.reads["vtAfter"] = target->Auras().GetSpellAuraHolder(kVampiricTouch, p->GetObjectGuid()) ? 1 : 0;
                    Unit* units[] = { hostile, st.targets.size() > kSecond ? Get(st.targets[kSecond]) : NULL,
                                      st.targets.size() > kThird ? Get(st.targets[kThird]) : NULL, target };
                    char const* names[] = { "fearH", "fearS", "fearU", "fearT" };
                    std::string text;
                    for (size_t i = 0; i < 4; ++i)
                    {
                        seen.reads[names[i]] = FearOf(units[i], p->GetObjectGuid());
                        text += std::string(i ? ", " : "") + names[i] + " " + Shown(seen.reads[names[i]]);
                    }
                    m_rec.Note("H casts " + U(kDispelMagic) + " at the first Camel, triggered: his Vampiric Touch on it " +
                               Shown(seen.reads["vtBefore"]) + " before and " + Shown(seen.reads["vtAfter"]) + " after; " + text);
                }
                else if (k == kPut)
                {
                    PutShadowfiend(p);
                    seen.reads["end0"] = ShadowfiendEnd(p);
                    // the stored end is wall-clock time: the trace names only whether one is stored, the cuts below are differences
                    m_rec.Note("his Shadowfiend's cooldown put for " + U(kShadowfiendSeconds) + " s: an end stored " +
                               Shown(seen.reads["end0"] > 0 ? 1 : 0));
                }
                else if (k == kCut)
                {
                    seen.reads["end"] = ShadowfiendEnd(p);
                    seen.reads["cut"] = seen.reads["end"] > 0 ? Kept(st, kPut, "end0") - seen.reads["end"] : -1;
                    PutShadowfiend(p);
                    seen.reads["end1"] = ShadowfiendEnd(p);
                    m_rec.Note("after the first Mind Flay his Shadowfiend's stored end is " + Shown(seen.reads["cut"]) +
                               " s earlier; put again: an end stored " + Shown(seen.reads["end1"] > 0 ? 1 : 0));
                }
                else if (k == kEnd)
                {
                    seen.reads["end"] = ShadowfiendEnd(p);
                    seen.reads["cut"] = seen.reads["end"] > 0 ? Kept(st, kCut, "end1") - seen.reads["end"] : -1;
                    m_rec.Note("after the second Mind Flay his Shadowfiend's stored end is " + Shown(seen.reads["cut"]) + " s earlier");
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                const int64 chance = Kept(st, kSetup, "chance");
                const int64 kin = Kept(st, kSetup, "kin");
                const int64 cutData = Kept(st, kSetup, "cutData");
                const int64 vtBefore = Kept(st, kDispel, "vtBefore");
                const int64 vtAfter = Kept(st, kDispel, "vtAfter");
                const int64 fearH = Kept(st, kDispel, "fearH");
                const int64 fearS = Kept(st, kDispel, "fearS");
                const int64 fearU = Kept(st, kDispel, "fearU");
                const int64 fearT = Kept(st, kDispel, "fearT");
                const int64 backlash = Kept(st, kEnd, "backlash");
                const int64 criticalCut = Kept(st, kCut, "cut");
                const int64 criticalTicks = Kept(st, kEnd, "critTicks");
                const int64 criticalCrits = Kept(st, kEnd, "critCrits");
                const int64 plainCut = Kept(st, kEnd, "cut");
                const int64 plainTicks = Kept(st, kEnd, "plainTicks");
                const int64 plainCrits = Kept(st, kEnd, "plainCrits");

                const bool ok = kin == 1 && chance == 100 && cutData > 0 && vtBefore == 1 && vtAfter == 0 && backlash == 0 && fearH == 1 &&
                                fearS == 1 && fearU == 0 && fearT == 0 && criticalTicks >= 1 && criticalCrits == criticalTicks &&
                                criticalCut == criticalCrits * cutData && plainTicks >= 1 && plainCrits == 0 && plainCut == 0;
                const std::string value = "kin=" + Shown(kin) + ",vt=" + Shown(vtBefore) + "/" + Shown(vtAfter) + ",backlash=" + Shown(backlash) + ",fear=" +
                                          Shown(fearH) + "/" + Shown(fearS) + "/" + Shown(fearU) + "/" + Shown(fearT) + ",cut=" +
                                          Shown(criticalCut) + "/" + Shown(criticalCrits) + " of " + Shown(criticalTicks) + ",plain=" +
                                          Shown(plainCut) + "/" + Shown(plainCrits) + " of " + Shown(plainTicks);
                const std::string detail =
                    "wanted the four Camels friends to one another, the rank's chance " + Shown(chance) + " at 100, his Vampiric Touch on the first Camel before the dispel and gone "
                    "after, no hit of 64085, his fear on H and on S, none on U (10 yards from H) and none on the first Camel (20 yards from "
                    "H), every tick of the first Mind Flay critical and each taking " + Shown(cutData) +
                    " s off the Shadowfiend's cooldown, and no tick of the second critical or taking anything off";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kDispelMagic = 97690;
            static constexpr uint32 kKinTemplate = 15;          ///< faction 7 (the Camel's) with faction 7 as its friend
            static constexpr uint32 kFear = 87204;
            static constexpr uint32 kBacklash = 64085;
            static constexpr uint32 kShadowfiend = 34433;
            static constexpr uint32 kSinAndPunishmentRank2 = 87100;
            static constexpr uint32 kShadowfiendSeconds = 300;
            static constexpr float kHostileAcross = 20.0f;
            static constexpr float kSecondAcross = 24.0f;
            static constexpr float kThirdAcross = 30.0f;

            static constexpr uint32 kSetupMs = 900;
            static constexpr uint32 kTouchEveryMs = 2000;
            static constexpr uint32 kDispelMs = 3500;
            static constexpr uint32 kPutMs = 700;
            static constexpr uint32 kFlayEveryMs = 4000;
            static constexpr uint32 kCutMs = 700;
            static constexpr uint32 kEndMs = 600;

            static constexpr uint32 kSetup = 0;
            static constexpr uint32 kDispel = 2;
            static constexpr uint32 kPut = 3;
            static constexpr uint32 kCritical = 4;
            static constexpr uint32 kCut = 5;
            static constexpr uint32 kPlain = 6;
            static constexpr uint32 kEnd = 7;
            static constexpr size_t kSteps = kEnd + 1;

            /// The index of H, S and U among the Camels the scenario spawned: the first Camel is 0, the extra Camels
            /// follow in ExtraTargets' order.
            static constexpr size_t kHostile = 1;
            static constexpr size_t kSecond = 2;
            static constexpr size_t kThird = 3;

            /// 0 when `unit` holds no fear (87204), 1 when the holder is `priest`'s, 2 when it is another's.
            static int64 FearOf(Unit* unit, ObjectGuid priest)
            {
                SpellAuraHolder* holder = unit ? unit->Auras().GetSpellAuraHolder(kFear) : NULL;
                return !holder ? 0 : holder->GetCasterGuid() == priest ? 1 : 2;
            }

            /// The end the Shadowfiend's cooldown holds in his store, on the wall clock; 0 when it holds none.
            static int64 ShadowfiendEnd(Player* p)
            {
                SpellCooldowns const& cooldowns = p->Casting().GetSpellCooldownMgr().GetSpellCooldownMap();
                SpellCooldowns::const_iterator itr = cooldowns.find(kShadowfiend);
                return itr == cooldowns.end() ? 0 : int64(itr->second.endMs) / 1000;
            }

            /// The Shadowfiend's cooldown put in his store for kShadowfiendSeconds, as a cast puts it.
            static void PutShadowfiend(Player* p)
            {
                p->Casting().GetSpellCooldownMgr().AddSpellCooldown(kShadowfiend, 0, 
                    WorldClock::NowUnixMs() + int64(kShadowfiendSeconds) * 1000);
            }

            /// The judgements that read the logs, made at the last step: the hits of the backlash in the dispel's step
            /// and the ticks of each Mind Flay with how many were critical.
            void Judge(St const& st, Seen& seen)
            {
                const uint64 camel = st.target.GetRawValue();
                seen.reads["backlash"] = int64(HitAmounts(kDispel, kBacklash).size());
                std::vector<Tick> const critical = TicksOn(kCritical, kMindFlay, camel, SPELL_AURA_PERIODIC_DAMAGE);
                std::vector<Tick> const plain = TicksOn(kPlain, kMindFlay, camel, SPELL_AURA_PERIODIC_DAMAGE);
                int64 criticalCrits = 0;
                int64 plainCrits = 0;
                for (size_t i = 0; i < critical.size(); ++i)
                {
                    criticalCrits += critical[i].crit ? 1 : 0;
                }
                for (size_t i = 0; i < plain.size(); ++i)
                {
                    plainCrits += plain[i].crit ? 1 : 0;
                }
                seen.reads["critTicks"] = int64(critical.size());
                seen.reads["critCrits"] = criticalCrits;
                seen.reads["plainTicks"] = int64(plain.size());
                seen.reads["plainCrits"] = plainCrits;
                m_rec.Note("hits of " + U(kBacklash) + " in the dispel's step " + Shown(seen.reads["backlash"]) + "; the first Mind Flay's ticks " +
                           Shown(seen.reads["critTicks"]) + ", critical " + Shown(criticalCrits) + "; the second's " +
                           Shown(seen.reads["plainTicks"]) + ", critical " + Shown(plainCrits));
            }
        };
    }

    void RegisterPriestSinAndPunishmentScenarios(Runner& r)
    {
        r.Register(new PriestSinAndPunishment());
    }
}
