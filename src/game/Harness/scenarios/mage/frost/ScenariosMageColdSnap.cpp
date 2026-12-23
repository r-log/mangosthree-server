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
 * @file ScenariosMageColdSnap.cpp
 * @brief Scenarios mirroring `spells/classes/mage/frost/ColdSnap.cpp`: MageFrostCooldowns (1020).
 */

namespace Harness
{
    using namespace MageScenarios;

    /**
     * S1020 `mage-frost-cooldowns`: the cooldowns of a staged Frost mage's spells, Ice Floes on them, Cold Snap's
     * reach, Ice Block and Hypothermia, and Glyph of Ice Block. Staged with Piercing Ice 1 (talent 11157), so the stage
     * teaches the Frost tree's spells, Summon Water Elemental (31687) among them; Frost Nova (122), Cone of Cold (120),
     * Ice Block (45438), Ice Barrier (11426), Deep Freeze (44572), Ring of Frost (82676), Icy Veins (12472), Cold Snap
     * (11958) and Ice Floes 3 (55094: cooldown -20% on the spells of its mask, Frost Nova, Cone of Cold, Ice Barrier,
     * Cold Snap, Ice Block and Icy Veins) learned; Glyph of Ice Block (321) and Glyph of Deep Freeze (696). His target
     * is a Felflame Infernal (1) (35262) at its template's level 82, a creature of the world database that runs no AI,
     * binds no script and whose template is immune to stuns and not to roots (MechanicImmuneMask 0xC01); the notes call
     * it the Camel. Steps, kStepMs apart:
     *  1. Ice Block, with Hypothermia (41425);
     *  2. its cancel, as the client's right-click does;
     *  3. Frost Nova, which freezes the Infernal: (368..426 + int(1197 x 0.193)) x 1.25 = 748..821;
     *  4. Deep Freeze at the frozen Infernal, whose stun it is immune to, so Deep Freeze Immunity State (71761) casts
     *     Deep Freeze's damage (71757) at it: (1158..1450 + int(1197 x 2.058)) x 1.25 x 1.2 = 5431..5869;
     *  5. Cone of Cold: (752..822 + int(1197 x 0.214)) x 1.25 = 1260..1347;
     *  6. Ice Barrier;
     *  7. a wait at whose act he casts Ring of Frost at a point kRingBehind yards behind him;
     *  8. a wait at whose act the cooldowns of Summon Water Elemental are started by call
     *     (UnitCasting::AddSpellAndCategoryCooldowns, the call its cast makes; the cast itself loads and saves a pet
     *     through the character database);
     *  9. Icy Veins;
     * 10. Cold Snap;
     * 11. Ice Block again, under Hypothermia;
     * 12. a wait at whose act Hypothermia is taken off him by call;
     * 13. Frost Nova;
     * 14. Ice Block.
     * 1.25 is Frost Specialization's, 1.2 the glyph's; the amounts may lie one point outside their band. Right after
     * each step that starts a cooldown acts, the scenario keeps the seconds left of it (Player::GetSpellCooldownDelay,
     * a wall-clock count that moments do not move); right after the first Ice Block, the full durations of Ice Block
     * and Hypothermia on him; right after Cold Snap, the seconds left of the eight others and whether he holds
     * Hypothermia; right after the last Ice Block, whether Frost Nova is on cooldown.
     *
     * `cooldowns`: `cd=<Ice Block, Frost Nova, Deep Freeze, Cone of Cold, Ice Barrier, Ring of Frost, Summon Water
     * Elemental, Icy Veins, Cold Snap>,snap=<the first eight after Cold Snap>,hypothermia=<Ice Block's duration>/
     * <Hypothermia's>/<held or gone after Cold Snap>,again=<step 11's refusal>,glyph=<Frost Nova after step 14: reset
     * or held>,damage=<Frost Nova>/<the 71757 hits>/<Cone of Cold>`. OK at `cd=240,20,30,8,24,120,180,144,384,
     * snap=0,0,0,0,0,0,0,0,hypothermia=10000/30000/held,again=CASTER_AURASTATE,glyph=reset` with each damage in its
     * band, one 71757 hit and no crit: Ice Floes takes 20% off the six spells of its mask, category cooldowns included,
     * and nothing off the others; Cold Snap ends every cooldown but its own and leaves Hypothermia, which still refuses
     * Ice Block; Glyph of Ice Block ends Frost Nova's cooldown when Ice Block is cast.
     */
    class MageFrostCooldowns : public MageFrostProofScenario
    {
    public:
        MageFrostCooldowns() : MageFrostProofScenario("mage-frost-cooldowns", 1020, "cooldowns") {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override { return { { 11157, 0 } }; }
        std::vector<uint32> Spells() const override
        {
            return { kFrostNova, kConeOfCold, kIceBlock, kIceBarrier, kDeepFreeze, kRing, kIcyVeins, kColdSnap,
                     kIceFloes };
        }
        std::vector<uint32> Glyphs() const override { return { kGlyphOfIceBlockSlot, kGlyphOfDeepFreezeSlot }; }
        uint32 TargetEntry() const override { return kInfernal; }
        uint32 TargetLevel() const override { return kInfernalLevel; }
        uint32 CastEveryMs() const override { return kStepMs; }
        uint32 CastReadMs() const override { return kReadMs; }

        std::vector<Step> Steps() const override
        {
            Step deepFreeze = AuraCast(kDeepFreeze, kStepMs);
            deepFreeze.refusal = true;
            Step again = AuraCast(kIceBlock, kStepMs);
            again.refusal = true;
            Step ring = Wait(kStepMs);
            ring.spell = kRing;
            Step summon = Wait(kStepMs);
            summon.spell = kSummon;
            Step thaw = Wait(kStepMs);
            thaw.spell = kHypothermia;
            return { AuraCast(kIceBlock, kStepMs), SelfRemoval(kIceBlock, kStepMs), Cast(kFrostNova, false),
                     deepFreeze, Cast(kConeOfCold, false), AuraCast(kIceBarrier, kStepMs), ring, summon,
                     AuraCast(kIcyVeins, kStepMs), AuraCast(kColdSnap, kStepMs), again, thaw, Cast(kFrostNova, false),
                     AuraCast(kIceBlock, kStepMs) };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return ProofPrints({
                // 45438: 72 fields, fnv b987a018
                { 45438, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 39 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 39 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 126 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 41425: 26 fields, fnv ba87eed9
                { 41425, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 122: 49 fields, fnv 2ec0d9e1
                { 122, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 18 }, { "eff0.EffectBonusCoefficient", 1044750795 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.EffectRadiusIndex_1", 32 }, { "eff0.EffectRealPointsPerLevel", 1056964608 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 26 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 7 }, { "eff1.EffectRadiusIndex_1", 32 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 44572: 26 fields, fnv 8e0a4500
                { 44572, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 12 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 120: 72 fields, fnv 491702bc
                { 120, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -60 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.EffectRadiusIndex_0", 32 }, { "eff0.ImplicitTarget_0", 104 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 97 }, { "eff1.EffectBonusCoefficient", 1046160081 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 11 }, { "eff1.EffectRadiusIndex_0", 32 }, { "eff1.EffectRealPointsPerLevel", 1061997773 }, { "eff1.ImplicitTarget_0", 104 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 118 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.EffectRadiusIndex_0", 32 }, { "eff2.ImplicitTarget_0", 104 }, { "eff2.EffectIndex", 2 } } },
                // 11426: 26 fields, fnv 89b76b89
                { 11426, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 438 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1077097267 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 82676: 49 fields, fnv dc06c2d5
                { 82676, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 44199 }, { "eff0.EffectMiscValue_1", 3018 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.ImplicitTarget_0", 87 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 23 }, { "eff1.EffectAuraPeriod", 100 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 82691: 26 fields, fnv f045cca8
                { 82691, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 13 }, { "eff0.EffectRadiusIndex_1", 9 }, { "eff0.ImplicitTarget_0", 87 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 91264: 26 fields, fnv 49f88bfc
                { 91264, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 31687: 26 fields, fnv d28624ba
                { 31687, { { "eff0.present", 1 }, { "eff0.Effect", 56 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 510 }, { "eff0.EffectRadiusIndex_0", 7 }, { "eff0.ImplicitTarget_0", 47 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 12472: 49 fields, fnv 36653c44
                { 12472, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 65 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 9 }, { "eff1.EffectSpellClassMask.Flags", 2270493210052789 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 11958: 26 fields, fnv 1b2f1172
                { 11958, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 56372: 26 fields, fnv d884c4b5
                { 56372, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 32 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 63090: 26 fields, fnv bac91c0b
                { 63090, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags2", 32 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 55094: 26 fields, fnv 74d9d345
                { 55094, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -20 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 70939974828608 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 11151: 26 fields, fnv 4b0a6fa0
                { 11151, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 17592186175520 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
        }

        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*target*/) override
        {
            if (atRead)
            {
                return;
            }
            std::map<std::string, int64>& reads = st.seen[k].reads;
            Step const& step = st.steps[k];
            if (k == kThawStep)
            {
                const bool held = p->Auras().HasAura(kHypothermia);
                p->Auras().RemoveAurasDueToSpell(kHypothermia);
                m_rec.Note("his " + U(kHypothermia) + (held ? " taken off by call" : " was not on him"));
                return;
            }
            if (k == kRingStep)
            {
                ReadyToCast(p);
                const float x = P0.x - kRingBehind;
                CastAtPoint(p, kRing, x, P0.y, Ground(x, P0.y, P0.z), uint8(k + 1));
            }
            else if (k == kSummonStep)
            {
                if (SpellEntry const* summon = sSpellStore.LookupEntry(kSummon))
                {
                    p->Casting().AddSpellAndCategoryCooldowns(summon, 0);
                }
                m_rec.Note("the cooldowns of " + U(kSummon) + " started by call; stored keys [" + CooldownKeys(p) +
                           "]");
            }
            else if (step.selfRemoval)
            {
                return;
            }
            reads["cd"] = SecondsLeft(p, step.spell);
            std::string text = "right after the act: " + U(step.spell) + " " + Shown(reads["cd"]) + " s left";
            if (k == kFirstBlockStep)
            {
                reads["block"] = HolderDuration(p, kIceBlock);
                reads["hypothermia"] = HolderDuration(p, kHypothermia);
                text += "; " + U(kIceBlock) + " lasts " + Shown(reads["block"]) + ", " + U(kHypothermia) + " " +
                        Shown(reads["hypothermia"]);
            }
            else if (k == kColdSnapStep)
            {
                for (uint32 spell : kSnapped)
                {
                    reads["after." + U(spell)] = SecondsLeft(p, spell);
                    text += "; " + U(spell) + " " + Shown(reads["after." + U(spell)]);
                }
                reads["held"] = p->Auras().HasAura(kHypothermia) ? 1 : 0;
                text += std::string("; ") + U(kHypothermia) + (reads["held"] ? " held" : " gone");
            }
            else if (k == kGlyphStep)
            {
                reads["nova"] = HasCooldownKey(p, kFrostNova) ? 1 : 0;
                text += std::string("; ") + U(kFrostNova) + (reads["nova"] ? " on cooldown" : " off cooldown");
            }
            m_rec.Note(text + "; stored keys [" + CooldownKeys(p) + "]");
        }

        std::string Own(St const& st) const override
        {
            if (st.steps.size() != kSteps || st.seen.size() != kSteps)
            {
                return "BUG(the steps did not run)";
            }
            std::string cd, snap;
            for (uint32 k : { kFirstBlockStep, kFirstNovaStep, kDeepFreezeStep, kConeStep, kBarrierStep, kRingStep,
                              kSummonStep, kIcyVeinsStep, kColdSnapStep })
            {
                cd += (cd.empty() ? "" : ",") + Shown(Kept(st, k, "cd"));
            }
            for (uint32 spell : kSnapped)
            {
                snap += (snap.empty() ? "" : ",") + Shown(Kept(st, kColdSnapStep, "after." + U(spell)));
            }
            const int64 block = Kept(st, kFirstBlockStep, "block");
            const int64 hypothermia = Kept(st, kFirstBlockStep, "hypothermia");
            const int64 held = Kept(st, kColdSnapStep, "held");
            const int32 again = CastFailedResult(kAgainStep, kIceBlock);
            const int64 nova = Kept(st, kGlyphStep, "nova");
            bool deepCrit = false;
            const std::vector<uint32> deep = DamageOf(st, kDeepFreezeDamage, kDeepFreezeStep, kDeepFreezeStep, 0,
                                                      deepCrit);

            const std::string value = "cd=" + cd + ",snap=" + snap + ",hypothermia=" + Shown(block) + "/" +
                                      Shown(hypothermia) + "/" + (held == 1 ? "held" : held == 0 ? "gone" : "none") +
                                      ",again=" + CastResultName(again) + ",glyph=" +
                                      (nova == 0 ? "reset" : nova == 1 ? "held" : "none") + ",damage=" +
                                      AmountText(st, kFirstNovaStep) + "/" + Plus(deep) + "/" +
                                      AmountText(st, kConeStep);
            const bool ok = cd == "240,20,30,8,24,120,180,144,384" && snap == "0,0,0,0,0,0,0,0" && block == 10000 &&
                            hypothermia == 30000 && held == 1 && again == SPELL_FAILED_CASTER_AURASTATE && nova == 0 &&
                            HitInBand(st, kFirstNovaStep, 748, 821) && deep.size() == 1 && !deepCrit &&
                            InBand(deep[0], 5431, 5869) && HitInBand(st, kConeStep, 1260, 1347);
            const std::string detail = "wanted the cooldowns 240,20,30,8,24,120,180,144,384 s (Ice Floes "
                                       "3's -20% on Ice Block, Frost Nova, Cone of Cold, Ice Barrier, Icy Veins "
                                       "and Cold Snap, none on Deep Freeze, Ring of Frost and Summon Water "
                                       "Elemental), all eight others ended by Cold Snap, Ice Block 10000 ms and "
                                       "Hypothermia 30000 ms, Hypothermia kept through Cold Snap and refusing Ice "
                                       "Block, Frost Nova's cooldown reset by the glyphed Ice Block, Frost Nova "
                                       "748..821, one 71757 hit 5431..5869 and Cone of Cold 1260..1347, no crit" +
                                       (deepCrit ? std::string("; a 71757 hit crit") : std::string()) + ")";
            return ok ? value + "(OK: " + detail : "BUG(" + value + ": " + detail;
        }

    private:
        static constexpr uint32 kFrostNova = 122;
        static constexpr uint32 kConeOfCold = 120;
        static constexpr uint32 kIceBlock = 45438;
        static constexpr uint32 kHypothermia = 41425;
        static constexpr uint32 kIceBarrier = 11426;
        static constexpr uint32 kDeepFreeze = 44572;
        static constexpr uint32 kDeepFreezeDamage = 71757;
        static constexpr uint32 kRing = 82676;
        static constexpr uint32 kSummon = 31687;
        static constexpr uint32 kIcyVeins = 12472;
        static constexpr uint32 kColdSnap = 11958;
        static constexpr uint32 kIceFloes = 55094;
        static constexpr uint32 kGlyphOfIceBlockSlot = 321;
        static constexpr uint32 kGlyphOfDeepFreezeSlot = 696;
        static constexpr uint32 kInfernal = 35262;
        static constexpr uint32 kInfernalLevel = 82;
        static constexpr float kRingBehind = 15.0f;
        static constexpr uint32 kStepMs = 2000;
        static constexpr uint32 kReadMs = 1500;
        static constexpr uint32 kFirstBlockStep = 0;
        static constexpr uint32 kFirstNovaStep = 2;
        static constexpr uint32 kDeepFreezeStep = 3;
        static constexpr uint32 kConeStep = 4;
        static constexpr uint32 kBarrierStep = 5;
        static constexpr uint32 kRingStep = 6;
        static constexpr uint32 kSummonStep = 7;
        static constexpr uint32 kIcyVeinsStep = 8;
        static constexpr uint32 kColdSnapStep = 9;
        static constexpr uint32 kAgainStep = 10;
        static constexpr uint32 kThawStep = 11;
        static constexpr uint32 kGlyphStep = 13;
        static constexpr size_t kSteps = 14;
        /// The spells whose cooldowns Cold Snap is to end, in the order of the `snap` reads.
        static constexpr uint32 kSnapped[] = { kIceBlock, kFrostNova, kDeepFreeze, kConeOfCold, kIceBarrier, kRing,
                                               kSummon, kIcyVeins };
    };

    void RegisterMageColdSnapScenarios(Runner& r)
    {
        r.Register(new MageFrostCooldowns());
    }
}
