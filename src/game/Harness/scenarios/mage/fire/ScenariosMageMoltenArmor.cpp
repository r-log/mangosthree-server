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
 * @file ScenariosMageMoltenArmor.cpp
 * @brief Scenarios for Molten Armor (30482). No mechanic file mirrors it: MageFireMoltenArmor (988),
 * MageFireMoltenArmorProcs (948), MageFireGlyphs (987).
 */

namespace Harness
{
    using namespace MageScenarios;

    /**
     * S988 `mage-fire-molten-armor`: Molten Armor (30482) on a Fire mage staged as MageFireProofScenario stages him, and
     * its damage on the melee hits he takes. Its effect 0 procs on a hit he takes (proc flags 0x222a8, chance 100, no
     * charges) and casts 34913 at the attacker: school damage of 190 at 85 (SpellScaling 38: 0.203 of a mage's spell
     * scaling at 85), bonus coefficient 0, so his spell power adds nothing and his percent auras make 190 x 1.2875 =
     * 244.6, 244 once truncated. A swing he dodges, or one that misses him, casts nothing: without a spell_proc_event row
     * the proc asks for a hit (SpellMgr::IsSpellProcEventCanTriggeredBy). Its effect 1 takes 5 off the crit chance of
     * his attackers (aura 197), its effect 2 adds 3 to his spell crit (aura 57). Steps:
     *  1. Molten Armor cast through the CAST_SPELL handler's calls, which put Precision (13843, +6 spell hit, so no
     *     34913 misses the level-85 Camel) and the crit aura at -100 on him first; at the read his fire spell crit
     *     stands 3 above the staged one with the crit aura's -100 counted, and his attackers' crit chance is 5 lower;
     *  2.-6. five swings of the Camel at him.
     *
     * `moltenArmor`: `procs=<the 34913 casts>/<the swings that hit>,amount=<their amounts, one when all are equal>,
     * holder=<kept, or changed>,crit=<his crit rise>/<his attackers' crit change>`; OK when each swing that hit logged
     * one 34913 of 244 that did not crit and took 244 off the Camel's health, each other swing logged none and took
     * nothing, at least one swing hit, the holder on him read `eff 0x7 charges 0 stack 1` at every read, his crit rose
     * by 3 and his attackers' fell by 5.
     */
    class MageFireMoltenArmor : public MageFireProofScenario
    {
    public:
        MageFireMoltenArmor() : MageFireProofScenario("mage-fire-molten-armor", 988, "moltenArmor") {}

    protected:
        std::vector<uint32> Spells() const override { return { kMoltenArmor }; }
        bool TakesDamage() const override { return true; }
        uint32 CasterAura() const override { return kPrecision; }
        uint32 Watched() const override { return kMoltenArmor; }

        std::vector<Step> Steps() const override
        {
            std::vector<Step> steps = { AuraCast(kMoltenArmor, 0) };
            steps.insert(steps.end(), kSwings, Swing());
            return steps;
        }

        std::vector<SpellPrint> Prints() const override
        {
            return ProofPrints({
                // 30482: 72 fields, fnv 920fa0aa
                { 30482, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 34913 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 197 }, { "eff1.EffectBasePoints", -5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 57 }, { "eff2.EffectBasePoints", 3 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 1792 }, { "eff2.EffectMiscValue_1", 4 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 34913: 26 fields, fnv aa3af5ec
                { 34913, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 75 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
        }

        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
        {
            Seen& seen = st.seen[k];
            if (!atRead)
            {
                seen.reads["camel"] = target->GetHealth();
                if (st.steps[k].swing)
                {
                    m_rec.Note("the Camel's health right after the swing " + U(target->GetHealth()));
                }
            }
            else if (st.steps[k].spell == kMoltenArmor)
            {
                const float crit = p->GetFloatValue(PLAYER_SPELL_CRIT_PERCENTAGE1 + SPELL_SCHOOL_FIRE);
                const float rise = crit - st.stagedFireCrit - float(NonCritAuraPoints());
                seen.reads["critRise"] = int64(std::lround(rise * 100.0f));
                seen.reads["critTaken"] = p->Auras().GetTotalAuraModifier(SPELL_AURA_MOD_ATTACKER_SPELL_AND_WEAPON_CRIT_CHANCE);
                char buf[256];
                snprintf(buf, sizeof(buf),
                         "30482 on him: maximum duration %d; spell crit %.2f%% (fire), %.2f at the stage read and %d from the crit aura since: "
                         "%+.2f from Molten Armor; his attackers' crit chance changed by %lld",
                         HolderDuration(p, kMoltenArmor), crit, st.stagedFireCrit, NonCritAuraPoints(), rise,
                         (long long)seen.reads["critTaken"]);
                m_rec.Note(buf);
            }
        }

        std::string Own(St const& st) const override
        {
            uint32 hits = 0;
            size_t procs = 0;
            bool ok = true;
            std::set<std::string> distinct;
            std::string amounts, swings;
            for (uint32 k = 1; k < st.steps.size(); ++k)
            {
                Seen const& seen = st.seen[k];
                const bool hit = seen.read && seen.healthAfter < seen.healthBefore;
                const std::vector<std::string> lines = HitAmounts(k, kMoltenArmorHit);
                const int64 before = Kept(st, k - 1, "camel");
                const int64 after = Kept(st, k, "camel");
                const int64 loss = before >= 0 && after >= 0 ? before - after : -1;
                std::string text;
                for (size_t i = 0; i < lines.size(); ++i)
                {
                    text += (i ? "," : "") + lines[i];
                    amounts += (amounts.empty() ? "" : ",") + lines[i];
                    distinct.insert(lines[i]);
                }
                hits += hit ? 1 : 0;
                procs += lines.size();
                ok = ok && seen.read &&
                     (hit ? lines.size() == 1 && lines[0] == U(kAmount) && loss == int64(kAmount) : lines.empty() && loss == 0);
                swings += "; " + U(k + 1) + (hit ? " hit" : " not hit") + ": 34913 [" + text + "], the Camel's health -" +
                          std::to_string(loss);
            }
            bool holderKept = true;
            std::string holders;
            for (uint32 k = 0; k < st.steps.size(); ++k)
            {
                holderKept = holderKept && st.seen[k].holder == kHolder;
                holders += (k ? "," : "") + (st.seen[k].holder.empty() ? std::string("unread") : st.seen[k].holder);
            }
            const int64 critRise = Kept(st, kArmorStep, "critRise");
            const int64 critTaken = Kept(st, kArmorStep, "critTaken");
            char crit[48];
            snprintf(crit, sizeof(crit), "%+.2f/%lld", critRise / 100.0, (long long)critTaken);
            const std::string amount = amounts.empty() ? std::string("none") : distinct.size() == 1 ? *distinct.begin() : amounts;
            const std::string value = "procs=" + std::to_string(procs) + "/" + U(hits) + ",amount=" + amount + ",holder=" +
                                      (holderKept ? "kept" : "changed") + ",crit=" + crit;
            ok = ok && hits > 0 && holderKept && critRise >= 299 && critRise <= 301 && critTaken == -5;
            const std::string detail = "each swing that hits him casts 34913 once for 190 x 1.2875 = " + U(kAmount) +
                                       " at the Camel, no other swing casts it" + swings + "; the holder at each read " + holders +
                                       ", wanted " + kHolder + "; his crit +3 and his attackers' -5 wanted)";
            return value + (ok ? "(OK: " : "(BUG: ") + detail;
        }

    private:
        static constexpr uint32 kMoltenArmor = 30482;
        static constexpr uint32 kMoltenArmorHit = 34913;
        static constexpr uint32 kAmount = 244;
        static constexpr uint32 kSwings = 5;
        static constexpr uint32 kArmorStep = 0;
        static constexpr char const* kHolder = "eff 0x7 charges 0 stack 1";
    };

    /**
     * S948 `mage-fire-molten-armor-procs`: Molten Armor's hit (34913) starts procs, never ignites, never starts another
     * Molten Armor and never breaks Polymorph, Blind or Frost Nova. A Fire mage staged as in 968 (Burning Soul 3,
     * Improved Fire Blast 2, Ignite 3, Impact 2; kSpellPower spell power), Polymorph (118) learned, Precision on him
     * before each cast and Increased Critical Spell on him at kArmorCritAuraPoints from the first step to the end, so
     * every 34913 crits. The Camel holds Molten Armor (30482) too, put on it in the first step, and its -5 to the crit
     * chance of a spell cast at it would leave 99.23% at +100, where his sheet crit with his Molten Armor reads
     * 104.23%; at kArmorCritAuraPoints it leaves 109.23%. Steps: Molten Armor cast at himself; kSwings swings of the
     * Camel at him, each hit of which casts 34913 at the Camel; Polymorph cast at the Camel; then three phases in which
     * the Camel holds Polymorph, Blind (2094) and Frost Nova (122), and in each step of a phase he casts 34913 at it by
     * call as the armor's proc does (triggered, naming the holder of 30482), each read kSwingReadMs after: kStrikes,
     * kBlindStrikes and kNovaStrikes steps. Blind and Frost Nova are put on the Camel as the GM aura command puts an
     * aura, ready as a cast leaves it and for kPhaseAuraMs, the aura of the phase before taken off it.
     *
     * `armorProcs`: `crits=<34913 hits that crit>/<34913 hits>,ignite=<steps with 12654 on the Camel or cast>,
     * impact=<swings after which 64343 was on him>,answered=<34913 hits the Camel dealt>,
     * poly=<the Camel's 118 after the cast, then after each strike, 1 held>,
     * blind=<the Camel's 2094 after each strike, 1 held>,nova=<strikes after which its 122 was held>/<strikes>`.
     * OK when every 34913 hit crit and each swing that hit logged one, nothing of Ignite (12654) was ever on the Camel
     * or cast, Impact's 64343 was on him after at least one swing, the Camel dealt no 34913, Polymorph landed and each
     * strike logged one 34913 and left the Camel's aura of its phase on.
     */
    class MageFireMoltenArmorProcs : public MageFireProofScenario
    {
    public:
        MageFireMoltenArmorProcs() : MageFireProofScenario("mage-fire-molten-armor-procs", 948, "armorProcs") {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override
        {
            return { { 10531, 2 }, { 10523, 1 }, { 10529, 2 }, { 10537, 1 } };
        }
        std::vector<uint32> Spells() const override { return { kMoltenArmor, kPolymorph }; }
        bool TakesDamage() const override { return true; }
        uint32 CasterAura() const override { return kPrecision; }
        uint32 Watched() const override { return kPolymorph; }
        bool WatchedOnTarget() const override { return true; }
        int32 NonCritAuraPoints() const override { return kArmorCritAuraPoints; }

        std::vector<Step> Steps() const override
        {
            std::vector<Step> steps = { AuraCast(kMoltenArmor, 0) };
            steps.insert(steps.end(), kSwings, Swing());
            steps.push_back(AuraCast(kPolymorph, 0));
            steps.insert(steps.end(), kStrikes + kBlindStrikes + kNovaStrikes, Wait(kSwingEveryMs));
            return steps;
        }

        std::vector<SpellPrint> Prints() const override
        {
            return ProofPrints({
                // 30482: 72 fields, fnv 920fa0aa
                { 30482, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 34913 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 197 }, { "eff1.EffectBasePoints", -5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 57 }, { "eff2.EffectBasePoints", 3 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 1792 }, { "eff2.EffectMiscValue_1", 4 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 34913: 26 fields, fnv aa3af5ec
                { 34913, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 75 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 64343: 26 fields, fnv d38ef595
                { 64343, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 12355 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 12355: 49 fields, fnv 58da00a3
                { 12355, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 12 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 32 }, { "eff1.ImplicitTarget_0", 53 }, { "eff1.ImplicitTarget_1", 16 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 12357: 26 fields, fnv c557c869
                { 12357, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 64343 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 12846: 26 fields, fnv 378f106d
                { 12846, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 12654: 49 fields, fnv ac3e5e56
                { 12654, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 118: 49 fields, fnv ffbe2272
                { 118, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 56 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 16372 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 122: 49 fields, fnv 2ec0d9e1
                { 122, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 18 }, { "eff0.EffectBonusCoefficient", 1044750795 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.EffectRadiusIndex_1", 32 }, { "eff0.EffectRealPointsPerLevel", 1056964608 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 26 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 7 }, { "eff1.EffectRadiusIndex_1", 32 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 2094: 49 fields, fnv dc461f15
                { 2094, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -60 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
        }

        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
        {
            Seen& seen = st.seen[k];
            if (!atRead)
            {
                seen.reads["igniteHeld"] = target->Auras().GetSpellAuraHolder(kIgniteDot) ? 1 : 0;
                if (k == 0)
                {
                    PutReadyAura(target, kMoltenArmor, kPhaseAuraMs);
                    m_rec.Note("30482 put on the Camel: " + HolderOf(target, kMoltenArmor));
                }
                if (k == kBlindStart || k == kNovaStart)
                {
                    target->Auras().RemoveAurasDueToSpell(PhaseAura(k - 1));
                    PutReadyAura(target, PhaseAura(k), kPhaseAuraMs);
                    m_rec.Note(U(PhaseAura(k)) + " put on the Camel: " + HolderOf(target, PhaseAura(k)));
                }
                if (k >= kFirstStrike)
                {
                    const uint32 phaseAura = PhaseAura(k);
                    p->CastSpell(target, kMoltenArmorHit, true, NULL, p->Auras().GetAura(kMoltenArmor, EFFECT_INDEX_0));
                    seen.reads["heldAfterStrike"] = target->Auras().GetSpellAuraHolder(phaseAura) ? 1 : 0;
                    m_rec.Note("34913 cast at the Camel by call; " + U(phaseAura) + " on it: " + HolderOf(target, phaseAura));
                }
            }
            else
            {
                seen.reads["igniteHeld"] = std::max<int64>(seen.reads["igniteHeld"], target->Auras().GetSpellAuraHolder(kIgniteDot) ? 1 : 0);
                seen.reads["held"] = target->Auras().GetSpellAuraHolder(PhaseAura(k)) ? 1 : 0;
                seen.reads["impact"] = p->Auras().HasAura(kImpactBuff) ? 1 : 0;
                p->Auras().RemoveAurasDueToSpell(kImpactBuff);
            }
        }

        std::string Own(St const& st) const override
        {
            uint32 hits = 0;
            uint32 casts = 0;
            uint32 crits = 0;
            uint32 ignite = 0;
            uint32 impact = 0;
            uint32 answered = 0;
            uint32 novaHeld = 0;
            bool ok = true;
            std::string swings;
            for (uint32 k = 1; k < st.steps.size(); ++k)
            {
                Seen const& seen = st.seen[k];
                const bool swing = k <= kSwings;
                const bool strike = k >= kFirstStrike;
                const std::vector<std::string> lines = HitAmounts(k, kMoltenArmorHit);
                const bool hit = swing && seen.read && seen.healthAfter < seen.healthBefore;
                for (size_t i = 0; i < lines.size(); ++i)
                {
                    ++casts;
                    crits += !lines[i].empty() && lines[i][lines[i].size() - 1] == 'c' ? 1 : 0;
                }
                answered += OtherHits(k, kMoltenArmorHit);
                if (swing)
                {
                    hits += hit ? 1 : 0;
                    ok = ok && seen.read && (hit ? lines.size() == 1 : lines.empty());
                    impact += Kept(st, k, "impact") == 1 ? 1 : 0;
                    swings += "; " + U(k + 1) + (hit ? " hit" : " not hit") + ": 34913 [" + (lines.empty() ? std::string("") : lines[0]) + "]";
                }
                if (strike)
                {
                    ok = ok && lines.size() == 1 && Kept(st, k, "heldAfterStrike") == 1 && Kept(st, k, "held") == 1;
                    novaHeld += k >= kNovaStart && Kept(st, k, "heldAfterStrike") == 1 ? 1 : 0;
                }
                ignite += Kept(st, k, "igniteHeld") == 1 || Triggered(seen, kIgniteDot) ? 1 : 0;
            }
            std::string poly = U(Kept(st, kPolyStep, "held") == 1 ? 1 : 0);
            std::string blind;
            for (uint32 k = kFirstStrike; k < kNovaStart; ++k)
            {
                std::string& phase = k < kBlindStart ? poly : blind;
                phase += (phase.empty() ? "" : "+") + U(Kept(st, k, "heldAfterStrike") == 1 ? 1 : 0);
            }
            ok = ok && hits > 0 && casts == crits && ignite == 0 && impact > 0 && answered == 0 &&
                 Kept(st, kPolyStep, "held") == 1;
            const std::string value = "crits=" + U(crits) + "/" + U(casts) + ",ignite=" + U(ignite) + ",impact=" + U(impact) +
                                      ",answered=" + U(answered) + ",poly=" + poly + ",blind=" + blind +
                                      ",nova=" + U(novaHeld) + "/" + U(kNovaStrikes);
            const std::string detail = "each swing that hits him casts 34913 once and every one crits; no 12654 on the Camel or cast; Impact's "
                                       "64343 on him after at least one swing; the Camel deals no 34913; the Camel's 118 held after the "
                                       "cast and after each of " + U(kStrikes) + " strikes, its 2094 after each of " + U(kBlindStrikes) +
                                       ", its 122 after each of " + U(kNovaStrikes) + swings;
            return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
        }

    private:
        static constexpr uint32 kMoltenArmor = 30482;
        static constexpr uint32 kMoltenArmorHit = 34913;
        static constexpr uint32 kIgniteDot = 12654;
        static constexpr uint32 kImpactBuff = 64343;
        static constexpr uint32 kPolymorph = 118;
        static constexpr uint32 kBlind = 2094;
        static constexpr uint32 kFrostNova = 122;
        static constexpr uint32 kSwings = 50;
        static constexpr uint32 kStrikes = 3;
        static constexpr uint32 kBlindStrikes = 3;
        static constexpr uint32 kNovaStrikes = 30;
        /// Increased Critical Spell's points on him: 10 above kCritAuraPoints, so the Camel's Molten Armor (-5) leaves
        /// every 34913 above 100%.
        static constexpr int32 kArmorCritAuraPoints = kCritAuraPoints + 10;
        static constexpr int32 kPhaseAuraMs = 120000;
        static constexpr uint32 kPolyStep = kSwings + 1;
        static constexpr uint32 kFirstStrike = kSwings + 2;
        static constexpr uint32 kBlindStart = kFirstStrike + kStrikes;
        static constexpr uint32 kNovaStart = kBlindStart + kBlindStrikes;

        /// The aura the Camel holds at step k: Polymorph, then Blind from kBlindStart, then Frost Nova from kNovaStart.
        static uint32 PhaseAura(uint32 k) { return k >= kNovaStart ? kFrostNova : k >= kBlindStart ? kBlind : kPolymorph; }

        /// The damage logs of `spell` in step k's windows that the mage did not deal.
        uint32 OtherHits(uint32 k, uint32 spell) const
        {
            Trace::Roles const& roles = m_rec.Roles();
            uint32 count = 0;
            const std::string marker = ".hit." + U(spell) + "=";
            const std::vector<std::string> windows = StepWindows(k);
            for (size_t w = 0; w < windows.size(); ++w)
            {
                std::vector<Recorder::Seen const*> logs = m_rec.SeenIn(windows[w], SMSG_SPELLNONMELEEDAMAGELOG);
                for (size_t i = 0; i < logs.size(); ++i)
                {
                    if (logs[i]->payload.empty())
                    {
                        continue;
                    }
                    std::vector<std::string> fields = Trace::CombatLogFields(SMSG_SPELLNONMELEEDAMAGELOG, &logs[i]->payload[0],
                                                                             logs[i]->payload.size(), roles);
                    if (fields.size() == 1 && fields[0].find(marker) != std::string::npos &&
                        fields[0].compare(0, 9, "hit self.") != 0)
                    {
                        ++count;
                    }
                }
            }
            return count;
        }
    };

    /**
     * S987 `mage-fire-glyphs`: six Fire glyphs on a Fire mage staged with FireTalents(), Critical Mass 3, Pyromaniac 2
     * and Living Bomb (31 points, Living Bomb's tier asks 30): Glyph of Pyroblast (320), Glyph of Molten Armor (328) and
     * Glyph of Living Bomb (928) in the three prime slots, Glyph of Blast Wave (611) and Glyph of Dragon's Breath (331)
     * major, Glyph of Armors (923) minor; Molten Armor (30482) learned. The stage read notes each glyph's modifier through
     * his modifier manager: Pyroblast's and Pyroblast!'s crit +5 from 0; Molten Armor's effect 3 +2 from 3; Living Bomb's
     * periodic damage and its explosion's damage from 100: +3 from the glyph and +15 from Critical Mass 3 (12873's
     * effects 2 and 1), 118; Blast Wave's duration +1000 from 3000; Dragon's Breath's cooldown -3000 from 20000; Molten
     * Armor's duration +1800000 from 1800000. Steps:
     *  1. Molten Armor cast at himself: its holder lasts 3600000 ms and his sheet's fire spell crit rises by 5 (3 and the
     *     glyph's 2);
     *  2. Blast Wave, which must not crit: its slow's holder on the Camel right after the cast lasts 4000 ms;
     *  3. Living Bomb, left to run out: each tick (234 + int(1197 x 0.258) = 308) x 1.2875 x 1.18 = 823.
     *
     * `glyphs`: `mods=<the eight values>,moltenArmor=<its maximum duration>/<the crit rise>,blastWave=<the slow's maximum
     * duration>,bomb=<the ticks of 44457>`; OK when the values are 5/5/5/118/118/4000/17000/3600000, Molten Armor lasts
     * 3600000 and raises his crit by 5, the slow lasts 4000 and every tick is 823 (one point either side); BUG with the
     * value in the detail otherwise.
     */
    class MageFireGlyphs : public MageFirePassiveScenario
    {
    public:
        MageFireGlyphs() : MageFirePassiveScenario("mage-fire-glyphs", 987, "glyphs") {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override
        {
            std::vector<std::pair<uint32, uint32> > talents = FireTalents();
            talents.push_back(std::make_pair(10541u, 2u));
            talents.push_back(std::make_pair(10559u, 1u));
            talents.push_back(std::make_pair(10577u, 0u));
            return talents;
        }
        std::vector<uint32> Spells() const override { return { kMoltenArmor }; }
        std::vector<uint32> Glyphs() const override { return { 320, 328, 928, 611, 331, 923 }; }
        bool TakesDamage() const override { return true; }

        std::vector<Step> Steps() const override
        {
            return { SelfAura(kMoltenArmor), Cast(kBlastWave, false), AuraCast(kLivingBomb, kBombEveryMs) };
        }

        std::vector<ModifierRead> Modifiers() const override
        {
            return { { 11366, SPELLMOD_CRITICAL_CHANCE, 0.0f }, { 92315, SPELLMOD_CRITICAL_CHANCE, 0.0f }, { kMoltenArmor, SPELLMOD_EFFECT3, 3.0f },
                     { kLivingBomb, SPELLMOD_DOT, 100.0f }, { 44461, SPELLMOD_DAMAGE, 100.0f }, { kBlastWave, SPELLMOD_DURATION, 3000.0f },
                     { 31661, SPELLMOD_COOLDOWN, 20000.0f }, { kMoltenArmor, SPELLMOD_DURATION, 1800000.0f } };
        }

        std::vector<SpellPrint> Prints() const override
        {
            std::vector<SpellPrint> own = {
                // 30482: 72 fields, fnv 920fa0aa
                { 30482, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 34913 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 197 }, { "eff1.EffectBasePoints", -5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 57 }, { "eff2.EffectBasePoints", 3 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 1792 }, { "eff2.EffectMiscValue_1", 4 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 34913: 26 fields, fnv aa3af5ec
                { 34913, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 75 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 11113: 49 fields, fnv ac35ef1b
                { 11113, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 153 }, { "eff0.EffectBonusCoefficient", 1041395352 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 33 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.EffectRealPointsPerLevel", 1065353216 }, { "eff0.ImplicitTarget_0", 16 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 33 }, { "eff1.EffectBasePoints", -70 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 11 }, { "eff1.EffectRadiusIndex_0", 14 }, { "eff1.ImplicitTarget_0", 16 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 44457: 49 fields, fnv 87d07253
                { 44457, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 153 }, { "eff0.EffectBonusCoefficient", 1048844435 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 12582935 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 44461 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 44461: 26 fields, fnv f40ea43f
                { 44461, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 306 }, { "eff0.EffectBonusCoefficient", 1057216266 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.EffectSpellClassMask.Flags", 12582935 }, { "eff0.ImplicitTarget_0", 53 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
            const std::vector<SpellPrint> criticalMass = CriticalMassPrints();
            own.insert(own.end(), criticalMass.begin(), criticalMass.end());
            return PassivePrints(own);
        }

        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
        {
            Step const& step = st.steps[k];
            Seen& seen = st.seen[k];
            if (atRead && step.self && step.spell == kMoltenArmor)
            {
                const float crit = p->GetFloatValue(PLAYER_SPELL_CRIT_PERCENTAGE1 + SPELL_SCHOOL_FIRE);
                seen.reads["duration"] = HolderDuration(p, kMoltenArmor);
                seen.reads["critRise"] = int64(std::lround((crit - st.stagedFireCrit) * 100.0f));
                char buf[160];
                snprintf(buf, sizeof(buf), "30482 on him: maximum duration %lld; spell crit %.2f%% (fire), %.2f at the stage read",
                         (long long)seen.reads["duration"], crit, st.stagedFireCrit);
                m_rec.Note(buf);
            }
            else if (!atRead && step.spell == kBlastWave)
            {
                seen.reads["duration"] = HolderDuration(target, kBlastWave);
                m_rec.Note("11113 on the Camel right after the cast: " + HolderOf(target, kBlastWave) + ", maximum duration " +
                           std::to_string(seen.reads["duration"]));
            }
        }

        std::string Own(St const& st) const override
        {
            const float wanted[] = { 5.0f, 5.0f, 5.0f, 118.0f, 118.0f, 4000.0f, 17000.0f, 3600000.0f };
            const size_t count = sizeof(wanted) / sizeof(wanted[0]);
            std::string mods;
            bool ok = st.modifiers.size() == count;
            for (size_t i = 0; i < st.modifiers.size(); ++i)
            {
                char buf[32];
                snprintf(buf, sizeof(buf), "%.0f", st.modifiers[i]);
                mods += (i ? "/" : "") + std::string(buf);
                ok = ok && i < count && std::fabs(st.modifiers[i] - wanted[i]) < 0.01f;
            }

            const int64 armorDuration = Kept(st, kArmorStep, "duration");
            const int64 critRise = Kept(st, kArmorStep, "critRise");
            const int64 slowDuration = Kept(st, kBlastWaveStep, "duration");
            const std::vector<uint32> ticks = TickAmounts(kBombStep, kLivingBomb);
            std::string tickText;
            bool ticksOk = !ticks.empty();
            for (size_t i = 0; i < ticks.size(); ++i)
            {
                tickText += (i ? "+" : "") + U(ticks[i]);
                ticksOk = ticksOk && InBand(ticks[i], kBombTick, kBombTick);
            }

            char rise[32];
            snprintf(rise, sizeof(rise), "%+.2f", critRise / 100.0);
            const std::string value = "mods=" + (mods.empty() ? std::string("none") : mods) + ",moltenArmor=" + std::to_string(armorDuration) +
                                      "/" + rise + ",blastWave=" + std::to_string(slowDuration) + ",bomb=" +
                                      (tickText.empty() ? std::string("none") : tickText);
            ok = ok && armorDuration == 3600000 && critRise >= 499 && critRise <= 501 && slowDuration == 4000 && ticksOk;
            const std::string detail = "the reads 11366 and 92315 crit, 30482 effect 3, 44457 periodic, 44461 damage, 11113 duration, 31661 "
                                       "cooldown, 30482 duration, wanted 5,5,5,118,118,4000,17000,3600000; Molten Armor 3600000 ms and +5.00 "
                                       "spell crit; Blast Wave's slow 4000 ms; each Living Bomb tick " + U(kBombTick) + ")";
            return ok ? value + "(OK: " + detail : "BUG(" + value + ": " + detail;
        }

    private:
        static constexpr uint32 kMoltenArmor = 30482;
        static constexpr uint32 kLivingBomb = 44457;
        static constexpr uint32 kBombEveryMs = 14000;
        static constexpr uint32 kBombTick = 823;
        static constexpr uint32 kArmorStep = 0;
        static constexpr uint32 kBlastWaveStep = 1;
        static constexpr uint32 kBombStep = 2;
    };

    void RegisterMageMoltenArmorScenarios(Runner& r)
    {
        r.Register(new MageFireMoltenArmor());
        r.Register(new MageFireMoltenArmorProcs());
        r.Register(new MageFireGlyphs());
    }
}
