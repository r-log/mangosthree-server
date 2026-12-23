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

#include "Harness/Scenario.h"
#include "Harness/Harness.h"
#include "Harness/RecordedScenario.h"
#include "Harness/SpellRecorder.h"
#include "Harness/QuestFixture.h"
#include "Harness/SpellScenario.h"
#include "Harness/StagedCasterScenario.h"
#include "entities/creature/Creature.h"
#include "data/world/ObjectMgr.h"
#include "entities/player/Player.h"
#include "entities/player/PlayerRegistry.h"
#include "dbscripts/ScriptMgr.h"
#include "spells/pipeline/Spell.h"
#include "spells/pipeline/SpellRules.h"
#include "spells/auras/SpellAuras.h"
#include "spells/data/SpellMgr.h"
#include "combat/HitInheritance.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "combat/SpellBonus.h"
#include "data/hooks/GameConfig.h"
#include "data/dbc/DBCStores.h"
#include "Opcodes.h"
#include "entities/creature/Pet.h"
#include "entities/object/UpdateData.h"
#include "Harness/HarnessAI.h"
#include "session/WorldSession.h"
#include "WorldPacket.h"
#include "maps/Map.h"
#include "maps/MapManager.h"
#include "maps/MapPhase.h"
#include "maps/grid/CellImpl.h"
#include "maps/grid/GridNotifiers.h"
#include "maps/grid/GridNotifiersImpl.h"
#include "movement/MoveSpline.h"
#include "session/handlers/entities/MovementHandlers.h"
#include "session/handlers/entities/PetHandlers.h"
#include "session/handlers/spells/SpellHandlers.h"
#include "session/packets/spells/CastTargetsPacket.h"
#include "Harness/scenarios/mage/MageScenarioHelpers.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosMageIceBarrier.cpp
 * @brief Scenarios mirroring `spells/classes/mage/frost/IceBarrier.cpp`: MageFrostShatteredBarrier (1015),
 * MageFrostBarrierArmor (1024).
 */

namespace Harness
{
    using namespace MageScenarios;

    /**
     * S1015 `mage-frost-shattered-barrier`: Shattered Barrier (54787, rank 2 of 2) and Glyph of Ice Barrier (63095) on
     * a staged Frost mage: Piercing Ice 1, then Ice Barrier (11426) and the talent's second rank learned as spells, and
     * kSpellPower spell power. Shattered Barrier's freeze (83073, a 4 s root on every enemy within 10 yards of him) is
     * cast when damage uses up his barrier's last point, and at no other removal; Glyph of Ice Barrier raises the whole
     * absorb, its spell power part included, by its 30%. Three Camels stand ahead of him on a line: A kNearYards out, B
     * kSecondOffset and C kFarOffset yards beyond A, so A and B stand within the freeze's 10 yards and C outside them;
     * each casts Hit Me (100446, +20% spell hit for whoever casts at it) on itself at its spawn, so the freeze never
     * misses one. Steps:
     *  1. Ice Barrier at himself, without the glyph;
     *  2. a wait, at which the glyph's aura is put on him as the GM aura command puts it;
     *  3. Ice Barrier at himself again: the new barrier, with the glyph, replaces the first;
     *  4. the Camel's blow of kBlow frost damage at him: the barrier absorbs its whole amount and is removed as broken;
     *  5. a wait of kRootsOutMs, past the freeze's 4 s;
     *  6. Ice Barrier; 7. a wait, at which his barrier is dispelled (UnitAuras::RemoveAuraHolderDueToSpellByDispel);
     *  8. Ice Barrier; 9. his barrier cancelled as the client's right-click does;
     * 10. Ice Barrier, kExpireEveryMs before the next step, so it runs out its 60 s; 11. a wait.
     * Each Ice Barrier but the first has its cooldown taken off him by call first. Right after each step acts the
     * scenario keeps the amount of his barrier and, for each Camel, whether it holds his 83073 and that holder's full
     * duration.
     *
     * `barrier`: `amount=<step 1's>/<step 3's> break=<A><B><C> dealt=<the health step 4 took> silent=<replace><dispel>
     * <cancel><expire>`: each Camel a digit, 1 when it held his 83073 right after step 4; each silent removal a digit,
     * 1 when an SMSG_SPELL_GO of 83073 came in its windows or a Camel held his 83073 right after it (step 3's
     * replacement, step 7's dispel, step 9's cancel, and step 10's barrier running out, read right after step 11).
     * OK at amount=U/G with G = U + int(U x 30 / 100), break=110 with an SMSG_SPELL_GO of 83073 in step 4's windows and
     * each 83073 held for a full kFreezeMs, dealt = kBlow - G, silent=0000, his barrier on him right after steps 6, 8
     * and 10 and gone right after steps 4, 7, 9 and 11.
     */
    class MageFrostShatteredBarrier : public MageProcScenario
    {
    public:
        MageFrostShatteredBarrier() : MageProcScenario("mage-frost-shattered-barrier", 1015, "barrier") {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override { return { { kPiercingIceTalent, 0 } }; }
        std::vector<uint32> Spells() const override { return { kIceBarrier, kShatteredBarrierTwo }; }
        int32 SpellPower() const override { return kSpellPower; }
        uint32 TargetAura() const override { return kHitMe; }
        float TargetDistance() const override { return kNearYards; }
        uint32 CastEveryMs() const override { return kBarrierEveryMs; }
        uint32 CastReadMs() const override { return kBarrierReadMs; }
        uint32 Watched() const override { return kIceBarrier; }

        std::vector<std::pair<float, float> > ExtraTargets() const override
        {
            return { { kSecondOffset, 0.0f }, { kFarOffset, 0.0f } };
        }

        std::vector<Step> Steps() const override
        {
            return { SelfAura(kIceBarrier), Wait(kShortMs), Barrier(0), Blow(kBlow, SPELL_SCHOOL_MASK_FROST, kShortMs),
                     Wait(kRootsOutMs), Barrier(0), Wait(kShortMs), Barrier(0), SelfRemoval(kIceBarrier, kShortMs),
                     Barrier(kExpireEveryMs), Wait(kShortMs) };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return {
                // 11151: 26 fields, fnv 4b0a6fa0
                { 11151, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 17592186175520 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 11426: 26 fields, fnv 89b76b89
                { 11426, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 438 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1077097267 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 54787: 26 fields, fnv 07d15130
                { 54787, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 83073: 26 fields, fnv f15f9a73
                { 83073, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 26 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 7 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 63095: 26 fields, fnv 6fd3532c
                { 63095, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectSpellClassMask.Flags", 4294967296 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 100446: 72 fields, fnv d831e1e8
                { 100446, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 49 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 184 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 186 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 76613: 49 fields, fnv a5f94991
                { 76613, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1075838976 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 911 }, { "eff0.EffectSpellClassMask.Flags", 4943714068337271 }, { "eff0.EffectSpellClassMask.Flags2", 32 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 250 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 79684: 26 fields, fnv 8068d7f8
                { 79684, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 79683 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 79683: 26 fields, fnv 0d0f7f9c
                { 79683, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 71761: 26 fields, fnv 6b2bec1a
                { 71761, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 71757 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 71757: 26 fields, fnv 73f2d232
                { 71757, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1468 }, { "eff0.EffectBonusCoefficient", 1073985094 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 273 }, { "eff0.EffectRealPointsPerLevel", 1110704128 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
        }

        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
        {
            if (atRead)
            {
                return;
            }
            std::map<std::string, int64>& reads = st.seen[k].reads;
            if (k == kGlyphStep)
            {
                PutAura(p, kGlyphOfIceBarrier);
                m_rec.Note("Glyph of Ice Barrier's aura put on him: " + HolderOf(p, kGlyphOfIceBarrier));
            }
            else if (k == kDispelStep)
            {
                m_rec.Note("his " + U(kIceBarrier) + " dispelled by the Camel: " + HolderOf(p, kIceBarrier));
                p->Auras().RemoveAuraHolderDueToSpellByDispel(kIceBarrier, 1, p->GetObjectGuid(), target);
            }
            Aura const* barrier = p->Auras().GetAura(kIceBarrier, EFFECT_INDEX_0);
            reads["amount"] = barrier ? barrier->GetModifier()->m_amount : -1;
            std::string text;
            for (uint32 camel = 0; camel < st.targets.size(); ++camel)
            {
                Creature* c = Get(st.targets[camel]);
                SpellAuraHolder* root = c ? c->Auras().GetSpellAuraHolder(kFreeze, p->GetObjectGuid()) : NULL;
                reads["root" + U(camel)] = root ? 1 : 0;
                reads["rootMs" + U(camel)] = root ? root->GetAuraMaxDuration() : -1;
                const std::string yards = c ? std::to_string(int(c->Where().DistanceTo(p->Where()))) : std::string("?");
                text += (camel ? "; " : "") + std::string("Camel ") + U(camel + 1) + " at " + yards + " yd: " +
                        HolderOf(c, kFreeze) +
                        (root ? " of " + std::to_string(root->GetAuraMaxDuration()) + " ms" : std::string()) +
                        (c && c->Auras().IsFrozen() ? ", frozen" : "");
            }
            char buf[96];
            snprintf(buf, sizeof(buf), "his barrier's amount %lld; frost spell power %d; ", (long long)reads["amount"],
                     p->Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_FROST));
            m_rec.Note(buf + std::string("his ") + U(kFreeze) + " on each Camel: " + text);
        }

        std::string Own(St const& st) const override
        {
            if (st.steps.size() != kSteps)
            {
                return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
            }
            const int64 plain = Kept(st, kPlainStep, "amount");
            const int64 glyphed = Kept(st, kGlyphedStep, "amount");
            const int64 wanted = plain > 0 ? plain + plain * kGlyphPercent / 100 : -2;
            Seen const& blow = st.seen[kBlowStep];
            const int64 dealt = int64(blow.healthBefore) - int64(blow.healthAfter);
            std::string broke;
            bool fullRoots = true;
            for (uint32 camel = 0; camel < kCamels; ++camel)
            {
                const bool rooted = Kept(st, kBlowStep, "root" + U(camel)) == 1;
                broke += rooted ? "1" : "0";
                fullRoots = fullRoots && (!rooted || Kept(st, kBlowStep, "rootMs" + U(camel)) == kFreezeMs);
            }
            const bool freezeGo = Triggered(blow, kFreeze);
            const std::string silent = Froze(st, kGlyphedStep, kGlyphedStep) + Froze(st, kDispelStep, kDispelStep) +
                                       Froze(st, kCancelStep, kCancelStep) + Froze(st, kExpireStep, kLastStep);
            const bool held = Kept(st, kDispelBarrierStep, "amount") > 0 &&
                              Kept(st, kCancelBarrierStep, "amount") > 0 && Kept(st, kExpireStep, "amount") > 0;
            const bool gone = Kept(st, kBlowStep, "amount") == -1 && Kept(st, kDispelStep, "amount") == -1 &&
                              Kept(st, kCancelStep, "amount") == -1 && Kept(st, kLastStep, "amount") == -1;
            const bool ok = plain > 0 && glyphed == wanted && broke == "110" && freezeGo && fullRoots &&
                            dealt == int64(kBlow) - glyphed && silent == "0000" && held && gone;
            const std::string value = "amount=" + std::to_string(plain) + "/" + std::to_string(glyphed) + " break=" +
                                      broke + " dealt=" + std::to_string(dealt) + " silent=" + silent;
            const std::string detail = "the glyphed amount wanted " + std::to_string(wanted) + "; " + U(kFreeze) +
                                       (freezeGo ? " went" : " did not go") + " in the blow's windows; the roots " +
                                       (fullRoots ? "held their full time" : "short") + "; his barrier " +
                                       (held ? "on him" : "missing") + " before each removal, " +
                                       (gone ? "gone" : "kept") + " after each";
            return (ok ? "OK(" : "BUG(") + value + "; " + detail + ")";
        }

    private:
        static constexpr uint32 kPiercingIceTalent = 11157;
        static constexpr uint32 kIceBarrier = 11426;
        static constexpr uint32 kShatteredBarrierTwo = 54787;
        static constexpr uint32 kFreeze = 83073;
        static constexpr uint32 kGlyphOfIceBarrier = 63095;
        static constexpr uint32 kHitMe = 100446;
        static constexpr int64 kGlyphPercent = 30;
        static constexpr int64 kFreezeMs = 4000;
        static constexpr int32 kSpellPower = 1000;
        static constexpr uint32 kBlow = 25000;
        static constexpr float kNearYards = 5.0f;
        static constexpr float kSecondOffset = 2.0f;
        static constexpr float kFarOffset = 11.0f;
        static constexpr uint32 kCamels = 3;
        static constexpr uint32 kBarrierEveryMs = 1000;
        static constexpr uint32 kBarrierReadMs = 400;
        static constexpr uint32 kShortMs = 1000;
        static constexpr uint32 kRootsOutMs = 5000;
        static constexpr uint32 kExpireEveryMs = 61000;
        static constexpr uint32 kPlainStep = 0;
        static constexpr uint32 kGlyphStep = 1;
        static constexpr uint32 kGlyphedStep = 2;
        static constexpr uint32 kBlowStep = 3;
        static constexpr uint32 kDispelBarrierStep = 5;
        static constexpr uint32 kDispelStep = 6;
        static constexpr uint32 kCancelBarrierStep = 7;
        static constexpr uint32 kCancelStep = 8;
        static constexpr uint32 kExpireStep = 9;
        static constexpr uint32 kLastStep = 10;
        static constexpr size_t kSteps = 11;

        /// Ice Barrier at himself with its cooldown taken off him by call first, `everyMs` before the next step (0 for
        /// a cast step's own).
        static Step Barrier(uint32 everyMs)
        {
            Step step = SelfAura(kIceBarrier, everyMs);
            step.clearCooldown = true;
            return step;
        }

        /// A read ReadOwn kept for step k; -2 when it kept none of that name.
        static int64 Kept(St const& st, uint32 k, std::string const& name)
        {
            std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
            return i == st.seen[k].reads.end() ? -2 : i->second;
        }

        /// "1" when an SMSG_SPELL_GO of 83073 came in the windows of steps `from` to `to`, or a Camel held his 83073
        /// right after step `to` acted; "0" otherwise.
        static std::string Froze(St const& st, uint32 from, uint32 to)
        {
            bool froze = false;
            for (uint32 k = from; k <= to; ++k)
            {
                froze = froze || Triggered(st.seen[k], kFreeze);
            }
            for (uint32 camel = 0; camel < kCamels; ++camel)
            {
                froze = froze || Kept(st, to, "root" + U(camel)) == 1;
            }
            return froze ? "1" : "0";
        }
    };

    /**
     * S1024 `mage-frost-barrier-armor`: Ice Barrier (11426) and Frost Armor (7302) with Glyph of Frost Armor (948, its
     * aura 98397: +2 on Frost Armor's second effect, its mana) and Glyph of Armors (923, its aura 89749: +30 minutes),
     * on a staged Frost mage: Piercing Ice 1 (talent 11157), then Ice Barrier, Frost Armor and Frostbolt (116) learned.
     * The stage read notes Frost Armor's duration 3600000 from 1800000 and its second effect 2 from 0. Steps:
     *  1. Frost Armor: its holder lasts 3600000 ms, his physical damage taken is multiplied by 0.85 and its mana effect
     *     is 2;
     *  2.-4. three swings of the Camel at him: each that hits has Frost Armor cast Chilled (7321) on the Camel, -30%
     *     movement and -20% attack speed;
     *  5. Ice Barrier: it absorbs 8069 + int(1197 x 0.87) = 9110;
     *  6. Frostbolt, which the Camel's swing strikes kSwingAtMs in: the shield takes the swing whole, his health stays,
     *     the cast is not pushed back and takes its 2000 ms;
     *  7. a wait of kTickWaitMs.
     * Every 5 s Frost Armor gives him 2% of his maximum mana: its SMSG_PERIODICAURALOG packets in the steps' windows.
     *
     * `armor`: `armor=<duration>/<physical taken, in hundredths>/<the mana effect>,chilled=<the first swing step at
     * whose read the Camel holds 7321>:<its effect 0>/<its effect 1>,barrier=<the shield after step 5>,struck=<what the
     * swing took off the shield>/<his health kept or lost>/<the pushbacks>/<the cast time>,mana=<each tick, joined
     * by +>/<2% of his maximum mana>`; OK at `armor=3600000/85/2`, Chilled -30/-20 after a swing that hit,
     * `barrier=9110`, the swing taking more than 0 off the shield, his health kept, no pushback and 2000, and at least
     * one tick, each 2% of his maximum mana.
     */
    class MageFrostBarrierArmor : public MageFrostProofScenario
    {
    public:
        MageFrostBarrierArmor() : MageFrostProofScenario("mage-frost-barrier-armor", 1024, "armor") {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override { return { { 11157, 0 } }; }
        std::vector<uint32> Spells() const override { return { kIceBarrier, kFrostArmor, kFrostbolt }; }
        std::vector<uint32> Glyphs() const override { return { kGlyphOfFrostArmorSlot, kGlyphOfArmorsSlot }; }

        std::vector<ModifierRead> Modifiers() const override
        {
            return { { kFrostArmor, SPELLMOD_DURATION, 1800000.0f }, { kFrostArmor, SPELLMOD_EFFECT2, 0.0f } };
        }

        std::vector<Step> Steps() const override
        {
            return { AuraCast(kFrostArmor, 0), Swing(), Swing(), Swing(), AuraCast(kIceBarrier, 0),
                     CastStruckAt(kFrostbolt, kSwingAtMs), Wait(kTickWaitMs) };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return ProofPrints({
                // 7302: 72 fields, fnv 6382ffc7
                { 7302, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 21 }, { "eff1.EffectAuraPeriod", 5000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 42 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 7321 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 7321: 72 fields, fnv 80d7371c
                { 7321, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 342 }, { "eff1.EffectBasePoints", -20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 8 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 118 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                // 11426: 26 fields, fnv 89b76b89
                { 11426, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 438 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1077097267 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 116: 72 fields, fnv e7ba11a7
                { 116, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 17 }, { "eff1.EffectBonusCoefficient", 1064396915 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 3 }, { "eff1.EffectRealPointsPerLevel", 1056964608 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 118 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                // 98397: 26 fields, fnv f1ebe67f
                { 98397, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 12 }, { "eff0.EffectSpellClassMask.Flags", 33554432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 89749: 26 fields, fnv 7ad1f284
                { 89749, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 1800000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 302252032 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 11151: 26 fields, fnv 4b0a6fa0
                { 11151, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 17592186175520 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
        }

        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
        {
            std::map<std::string, int64>& reads = st.seen[k].reads;
            if (!atRead && k == kArmorStep)
            {
                reads["duration"] = HolderDuration(p, kFrostArmor);
                const float taken = p->Auras().GetTotalAuraMultiplierByMiscMask(SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN,
                                                                        SPELL_SCHOOL_MASK_NORMAL);
                reads["taken"] = int64(std::lround(taken * 100.0f));
                reads["mana"] = EffectAmount(p, kFrostArmor, 1);
                m_rec.Note(U(kFrostArmor) + " on him: " + HolderOf(p, kFrostArmor) + ", maximum duration " +
                           Shown(reads["duration"]) + "; physical taken " + Shown(reads["taken"]) +
                           " hundredths; its effect 1 " + Shown(reads["mana"]));
            }
            else if (atRead && st.steps[k].swing)
            {
                reads["chilled0"] = EffectAmount(target, kChilled, 0);
                reads["chilled1"] = EffectAmount(target, kChilled, 1);
                m_rec.Note(U(kChilled) + " on the Camel: " + HolderOf(target, kChilled) + "; its effects " +
                           Shown(reads["chilled0"]) + " and " + Shown(reads["chilled1"]));
            }
            else if (!atRead && k == kBarrierStep)
            {
                reads["barrier"] = EffectAmount(p, kIceBarrier, 0);
                m_rec.Note(U(kIceBarrier) + " on him absorbs " + Shown(reads["barrier"]));
            }
            else if (atRead && k == kStruckStep)
            {
                reads["left"] = EffectAmount(p, kIceBarrier, 0);
                m_rec.Note(U(kIceBarrier) + " on him after the swing absorbs " + Shown(reads["left"]));
            }
            else if (!atRead && k == kTickStep)
            {
                reads["maxMana"] = p->GetMaxPower(POWER_MANA);
            }
        }

        std::string Own(St const& st) const override
        {
            if (st.steps.size() != kSteps || st.seen.size() != kSteps)
            {
                return "BUG(the steps did not run)";
            }
            const int64 duration = Kept(st, kArmorStep, "duration");
            const int64 taken = Kept(st, kArmorStep, "taken");
            const int64 manaEffect = Kept(st, kArmorStep, "mana");

            std::string chilled = "none";
            bool chilledOk = false;
            for (uint32 k = kArmorStep + 1; k < kBarrierStep; ++k)
            {
                const int64 slow = Kept(st, k, "chilled0");
                if (slow == kNone || slow == kAbsent)
                {
                    continue;
                }
                const int64 attack = Kept(st, k, "chilled1");
                chilled = U(k + 1) + ":" + Shown(slow) + "/" + Shown(attack);
                chilledOk = st.seen[k].healthAfter < st.seen[k].healthBefore && slow == -30 && attack == -20;
                break;
            }

            const int64 barrier = Kept(st, kBarrierStep, "barrier");
            const int64 left = Kept(st, kStruckStep, "left");
            const int64 absorbed = barrier > 0 && left != kNone && left != kAbsent ? barrier - left : kNone;
            Seen const& struck = st.seen[kStruckStep];
            const bool kept = struck.swingHealthBefore && struck.swingHealthAfter == struck.swingHealthBefore;
            const CastPath path = CastPathOf(kStruckStep);
            const std::string delays = Plus(CastDelays(kStruckStep));
            const std::string castTime = path.start == kFrostbolt ? U(path.castTime) : std::string("none");

            const std::vector<uint32> ticks = ManaTicks(st);
            const int64 maxMana = Kept(st, kTickStep, "maxMana");
            const int64 share = maxMana > 0 ? maxMana * kManaPercent / 100 : kNone;
            bool ticksOk = !ticks.empty();
            for (size_t i = 0; i < ticks.size(); ++i)
            {
                ticksOk = ticksOk && int64(ticks[i]) == share;
            }

            const std::string value = "armor=" + Shown(duration) + "/" + Shown(taken) + "/" + Shown(manaEffect) +
                                      ",chilled=" + chilled + ",barrier=" + Shown(barrier) + ",struck=" +
                                      Shown(absorbed) + "/" + (kept ? "kept" : "lost") + "/" + delays + "/" + castTime +
                                      ",mana=" + Plus(ticks) + "/" + Shown(share);
            const bool ok = duration == 3600000 && taken == 85 && manaEffect == 2 && chilledOk && barrier == 9110 &&
                            absorbed > 0 && kept && delays == "none" && castTime == "2000" && ticksOk;
            const std::string detail = "wanted Frost Armor 3600000 ms with physical taken 85 and its mana effect 2, "
                                       "Chilled -30/-20 on the Camel after a swing that hit, Ice Barrier 9110, the "
                                       "struck Frostbolt's swing on the shield with his health kept, no pushback and "
                                       "2000 ms, and each mana tick 2% of his maximum; his health around the swing " +
                                       U(struck.swingHealthBefore) + "->" + U(struck.swingHealthAfter) + ")";
            return ok ? value + "(OK: " + detail : "BUG(" + value + ": " + detail;
        }

    private:
        static constexpr uint32 kIceBarrier = 11426;
        static constexpr uint32 kFrostArmor = 7302;
        static constexpr uint32 kChilled = 7321;
        static constexpr uint32 kFrostbolt = 116;
        static constexpr uint32 kGlyphOfFrostArmorSlot = 948;
        static constexpr uint32 kGlyphOfArmorsSlot = 923;
        static constexpr uint32 kSwingAtMs = 500;
        static constexpr uint32 kTickWaitMs = 5500;
        static constexpr int64 kManaPercent = 2;
        static constexpr uint32 kArmorStep = 0;
        static constexpr uint32 kBarrierStep = 4;
        static constexpr uint32 kStruckStep = 5;
        static constexpr uint32 kTickStep = 6;
        static constexpr size_t kSteps = 7;

        /// The mana of Frost Armor's ticks on him, in order: the SMSG_PERIODICAURALOG packets of 7302 in the steps'
        /// windows, each entry of its mana aura (21).
        std::vector<uint32> ManaTicks(St const& st) const
        {
            std::vector<uint32> amounts;
            for (uint32 k = 0; k < st.steps.size(); ++k)
            {
                const std::vector<std::string> windows = StepWindows(k);
                for (size_t w = 0; w < windows.size(); ++w)
                {
                    std::vector<Recorder::Seen const*> logs = m_rec.SeenIn(windows[w], SMSG_PERIODICAURALOG);
                    for (size_t i = 0; i < logs.size(); ++i)
                    {
                        Trace::PeriodicAuraLog log;
                        if (logs[i]->payload.empty() ||
                            !Trace::ReadPeriodicAuraLog(&logs[i]->payload[0], logs[i]->payload.size(), log) ||
                            log.spell != kFrostArmor || log.target != st.player.GetRawValue())
                        {
                            continue;
                        }
                        for (size_t e = 0; e < log.entries.size(); ++e)
                        {
                            if (log.entries[e].aura == kManaAura)
                            {
                                amounts.push_back(log.entries[e].amount);
                            }
                        }
                    }
                }
            }
            return amounts;
        }

        static constexpr uint32 kManaAura = 21;
    };

    void RegisterMageIceBarrierScenarios(Runner& r)
    {
        r.Register(new MageFrostShatteredBarrier());
        r.Register(new MageFrostBarrierArmor());
    }
}
