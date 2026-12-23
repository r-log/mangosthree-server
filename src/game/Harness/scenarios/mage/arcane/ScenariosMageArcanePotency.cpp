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
 * @file ScenariosMageArcanePotency.cpp
 * @brief Scenarios mirroring `spells/classes/mage/arcane/ArcanePotency.cpp`: MageArcanePotencyChannels (1119),
 * MageArcanePotencyRankOne (1470).
 */

namespace Harness
{
    using namespace MageScenarios;

    /**
     * S1119 `mage-arcane-potency-channels`: Arcane Potency's crit on a staged Arcane mage's Arcane Missiles (5143) and
     * Blizzard (10). The buff of Arcane Potency's second rank (57531: two charges, +15% critical strike chance) names
     * neither Arcane Missiles' missile (7268) nor Blizzard's tick (42208) in its class mask; the client's hidden aura
     * 33713 (+15% critical strike chance for 10 s, class mask A 0x200080) names both. Staged as 1102 stages him:
     * Arcane Concentration 3 (12575), the first talent, so the stage learns the Arcane tree's spells; Arcane Missiles,
     * Blizzard and Arcane Potency 2 (31572) learned through Player::learnSpell, as the stage learns its spells. Once
     * staged, his Offensive State (79684), Mana Adept (76547) and Arcane Concentration are taken off, so no Arcane
     * Missiles!, no Clearcasting and no buff of Arcane Potency comes but the ones the steps cast. Before each cast at
     * the Camel he takes Precision (13843, +6% spell hit), so nothing misses, and the crit aura at -100, so nothing
     * crits. Steps, kShortMs apart unless named:
     *  1. 57531 cast by him at himself, triggered: two charges; then he selects the Camel, as a client does before it
     *     casts at it;
     *  2. a wait, at whose act he casts Arcane Missiles! (79683) at himself, triggered, so Arcane Missiles can be cast;
     *  3. Arcane Missiles at the Camel, kChannelMs before the next step: three missiles over 2.25 s;
     *  4. a wait, at whose act the scenario rolls the missile's crit (below);
     *  5. a wait, at whose act he casts Blizzard at the Camel's point as the cast handler starts a ground cast, after
     *     Precision, the crit aura and his mana are put as for a cast;
     *  6. a wait, kExpiryMs before the next step, at whose act the scenario rolls the tick's crit;
     *  7. a wait, past the hidden aura's 10 s from step 5.
     * Every read comes kSwingReadMs after its step acts, a cast's too, and keeps whether he holds 33713, the time it has
     * left and the charges of 57531 (0 for none). A roll takes the crit aura off him, reads his sheet critical strike
     * chance of the spell's school, rolls UnitCombat::IsSpellCrit for the spell at the Camel kRolls times, which
     * applies his spell modifiers as a hit does, and puts the aura back.
     *
     * `potency`: `hidden=<33713 at the reads of steps 3, 5 and 7: up or none>,left=<the ms 33713 had left at the reads
     * of steps 3 and 5, -1 for none>,charges=<the charges of 57531 at the reads of steps 1, 3 and 5>,missileCrit=<the
     * share of the 7268 rolls that crit>/<his arcane sheet chance>,tickCrit=<the share of the 42208 rolls>/<his frost
     * sheet chance>`, shares and chances in hundredths of a percent. OK at `hidden=up,up,none`, step 5's time left
     * within kRefreshSlackMs of step 3's (Blizzard cast the hidden aura again), `charges=2,1,0`, and each share within
     * kTolerance of its sheet chance plus 1500 (the hidden aura's 15). Without the hidden aura the record reads
     * `hidden=none,none,none`, `charges=2,2,2` and each share at its sheet chance.
     */
    class MageArcanePotencyChannels : public MageArcaneProofScenario
    {
    public:
        MageArcanePotencyChannels() : MageArcaneProofScenario("mage-arcane-potency-channels", 1119, "potency") {}

    protected:
        /// For the scenario that stages him as 1119 does (1470).
        MageArcanePotencyChannels(char const* name, int order, char const* ownCategory)
            : MageArcaneProofScenario(name, order, ownCategory) {}

        std::vector<std::pair<uint32, uint32> > Talents() const override { return { { 9154, 2 } }; }
        std::vector<uint32> Spells() const override { return { kArcaneMissiles, kBlizzard, kArcanePotency }; }
        uint32 CasterAura() const override { return kPrecision; }
        int32 NonCritAuraPoints() const override { return -100; }
        uint32 CastReadMs() const override { return kSwingReadMs; }
        uint32 Watched() const override { return kPotencyBuff; }
        bool NotesBeforeStep() const override { return true; }

        void AfterStage(Player& p) override
        {
            TakeOff(p, { kOffensiveState, kManaAdept, kConcentration });
            m_rec.Note("his " + U(kArcanePotency) + (p.Auras().HasAura(kArcanePotency) ? " on him" : " not on him") + "; " +
                       U(kArcaneMissiles) + (p.HasSpell(kArcaneMissiles) ? " known" : " unknown") + "; " + U(kBlizzard) +
                       (p.HasSpell(kBlizzard) ? " known" : " unknown"));
        }

        std::vector<Step> Steps() const override
        {
            Step blizzard = Wait(kShortMs);
            blizzard.spell = kBlizzard;
            return { SelfAura(kPotencyBuff, kShortMs), Wait(kShortMs), AuraCast(kArcaneMissiles, kChannelMs), Wait(kShortMs),
                     blizzard, Wait(kExpiryMs), Wait(kShortMs) };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return ArcanePrints({
                // 12575: 26 fields, fnv a496fe3b
                { 12575, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 12536 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 12536: 26 fields, fnv 1683686a
                { 12536, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -1000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 721555055317751 }, { "eff0.EffectSpellClassMask.Flags2", 2048 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 31572: 26 fields, fnv fcbab467
                { 31572, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 12 }, { "eff0.EffectSpellClassMask.Flags", 146028888064 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 57531: 26 fields, fnv f488a708
                { 57531, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 158639453246071 }, { "eff0.EffectSpellClassMask.Flags2", 132 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 33713: 26 fields, fnv 785b1272
                { 33713, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 2097280 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 5143: 72 fields, fnv e5fc61f3
                { 5143, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 23 }, { "eff1.EffectAuraPeriod", 750 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 7268 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", 100 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 9 }, { "eff2.EffectSpellClassMask.Flags", 2048 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 7268: 26 fields, fnv ac6e503b
                { 7268, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 24 }, { "eff0.EffectBonusCoefficient", 1049515524 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1050253722 }, { "eff0.ImplicitTarget_0", 77 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 10: 49 fields, fnv 5c992065
                { 10, { { "eff0.present", 1 }, { "eff0.Effect", 27 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectBonusCoefficient", 1039382086 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.EffectRealPointsPerLevel", 1036831949 }, { "eff0.ImplicitTarget_0", 28 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 23 }, { "eff1.EffectAuraPeriod", 1000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 42208 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 42208: 26 fields, fnv 6c68b897
                { 42208, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 36 }, { "eff0.EffectBonusCoefficient", 1042670420 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.EffectRadiusIndex_1", 14 }, { "eff0.EffectRealPointsPerLevel", 1036831949 }, { "eff0.ImplicitTarget_0", 76 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
        }

        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
        {
            std::map<std::string, int64>& reads = st.seen[k].reads;
            if (atRead)
            {
                SpellAuraHolder const* hidden = p->Auras().GetSpellAuraHolder(kHiddenAura);
                SpellAuraHolder const* buff = p->Auras().GetSpellAuraHolder(kPotencyBuff);
                reads["hidden"] = hidden ? 1 : 0;
                reads["left"] = hidden ? int64(hidden->GetAuraDuration()) : kNone;
                reads["charges"] = buff ? int64(buff->GetAuraCharges()) : 0;
                m_rec.Note("at the read: " + U(kHiddenAura) + " " + HolderOf(p, kHiddenAura) + ", its time left " +
                           Num(reads["left"]) + "; " + U(kPotencyBuff) + " " + HolderOf(p, kPotencyBuff));
                return;
            }
            if (k == kBuffStep)
            {
                p->SetSelectionGuid(target->GetObjectGuid());
                m_rec.Note("he selects the Camel, as a client does before it casts at it; his " + U(kPotencyBuff) + " " +
                           HolderOf(p, kPotencyBuff));
            }
            else if (k == kMissilesBuffStep)
            {
                p->CastSpell(p, kMissilesBuff, true);
                m_rec.Note("he casts " + U(kMissilesBuff) + " at himself, triggered: " + HolderOf(p, kMissilesBuff));
            }
            else if (k == kMissileRollStep)
            {
                Roll(reads, p, target, kMissile, SPELL_SCHOOL_ARCANE, SPELL_SCHOOL_MASK_ARCANE);
            }
            else if (k == kBlizzardStep)
            {
                ReadyToCast(p);
                CastAtPoint(p, kBlizzard, target->Where().X(), target->Where().Y(), target->Where().Z(), uint8(k + 1));
            }
            else if (k == kTickRollStep)
            {
                Roll(reads, p, target, kBlizzardTick, SPELL_SCHOOL_FROST, SPELL_SCHOOL_MASK_FROST);
            }
        }

        std::string Own(St const& st) const override
        {
            if (st.steps.size() != kSteps || st.seen.size() != kSteps)
            {
                return "BUG(the steps did not run)";
            }
            std::string hidden;
            for (uint32 k : { kMissilesStep, kBlizzardStep, kExpiryStep })
            {
                const int64 held = Kept(st, k, "hidden");
                hidden += std::string(hidden.empty() ? "" : ",") + (held == 1 ? "up" : held == 0 ? "none" : "-");
            }
            const int64 leftMissiles = Kept(st, kMissilesStep, "left");
            const int64 leftBlizzard = Kept(st, kBlizzardStep, "left");
            const std::string charges = Num(Kept(st, kBuffStep, "charges")) + "," + Num(Kept(st, kMissilesStep, "charges")) +
                                        "," + Num(Kept(st, kBlizzardStep, "charges"));
            const int64 missileShare = Kept(st, kMissileRollStep, "share");
            const int64 missileSheet = Kept(st, kMissileRollStep, "sheet");
            const int64 tickShare = Kept(st, kTickRollStep, "share");
            const int64 tickSheet = Kept(st, kTickRollStep, "sheet");
            auto within = [](int64 share, int64 sheet)
            {
                const int64 wanted = sheet + kHiddenCrit;
                return share >= 0 && sheet >= 0 && (share > wanted ? share - wanted : wanted - share) <= kTolerance;
            };
            const bool refreshed = leftMissiles > 0 && leftBlizzard > 0 && leftBlizzard + kRefreshSlackMs >= leftMissiles;
            const bool ok = hidden == "up,up,none" && refreshed && charges == "2,1,0" && within(missileShare, missileSheet) &&
                            within(tickShare, tickSheet);
            const std::string value = "hidden=" + hidden + ",left=" + Num(leftMissiles) + "," + Num(leftBlizzard) +
                                      ",charges=" + charges + ",missileCrit=" + Num(missileShare) + "/" + Num(missileSheet) +
                                      ",tickCrit=" + Num(tickShare) + "/" + Num(tickSheet);
            const std::string detail = "wanted 33713 up at the two channels' reads and gone 10 s after the second, its time "
                                       "at the second read within " + U(uint32(kRefreshSlackMs)) + " ms of the first's or "
                                       "above it, one charge of 57531 taken by each channel, and each share of " +
                                       U(kRolls) + " IsSpellCrit rolls within " + U(uint32(kTolerance)) + " of the sheet "
                                       "chance plus " + U(uint32(kHiddenCrit)) + ", in hundredths of a percent)";
            return ok ? value + "(OK: " + detail : "BUG(" + value + ": " + detail;
        }

    protected:
        static constexpr uint32 kConcentration = 12575;
        static constexpr uint32 kArcanePotency = 31572;
        static constexpr uint32 kPotencyBuff = 57531;
        static constexpr uint32 kHiddenAura = 33713;
        static constexpr uint32 kArcaneMissiles = 5143;
        static constexpr uint32 kMissile = 7268;
        static constexpr uint32 kMissilesBuff = 79683;
        static constexpr uint32 kBlizzard = 10;
        static constexpr uint32 kBlizzardTick = 42208;
        static constexpr uint32 kShortMs = 1000;
        static constexpr uint32 kChannelMs = 3000;
        static constexpr uint32 kExpiryMs = 12000;
        static constexpr uint32 kRolls = 2000;
        static constexpr int64 kHiddenCrit = 1500;
        static constexpr int64 kTolerance = 200;
        static constexpr int64 kRefreshSlackMs = 1000;
        static constexpr uint32 kBuffStep = 0;
        static constexpr uint32 kMissilesBuffStep = 1;
        static constexpr uint32 kMissilesStep = 2;
        static constexpr uint32 kMissileRollStep = 3;
        static constexpr uint32 kBlizzardStep = 4;
        static constexpr uint32 kTickRollStep = 5;
        static constexpr uint32 kExpiryStep = 6;
        static constexpr size_t kSteps = 7;

        /// What a cast step puts on him before its cast, for the cast a step's own act makes: Precision when he does not
        /// hold it, by a triggered self-cast, the crit aura at NonCritAuraPoints, and his mana at its maximum.
        void ReadyToCast(Player* p)
        {
            if (!p->Auras().HasAura(kPrecision))
            {
                p->CastSpell(p, kPrecision, true);
            }
            int32 points = NonCritAuraPoints();
            Aura const* critAura = p->Auras().GetAura(kCritAura, EFFECT_INDEX_0);
            if (!critAura || critAura->GetModifier()->m_amount != points)
            {
                p->Auras().RemoveAurasDueToSpell(kCritAura);
                p->CastCustomSpell(p, kCritAura, &points, NULL, NULL, true);
            }
            p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
        }

        /// His cast of `spellId` at the point (x, y, z) as the cast handler starts a ground cast: the spellbook check,
        /// then a spell whose targets hold the point alone, started (Spell::SpellStart).
        void CastAtPoint(Player* p, uint32 spellId, float x, float y, float z, uint8 castCount)
        {
            SpellEntry const* info = sSpellStore.LookupEntry(spellId);
            if (!info || !p->HasActiveSpell(spellId))
            {
                m_rec.Note("his spellbook refuses " + U(spellId));
                return;
            }
            SpellCastTargets targets;
            targets.setDestination(x, y, z);
            Spell* spell = new Spell(p, info, false, p->GetObjectGuid(), NULL);
            spell->m_cast_count = castCount;
            spell->m_glyphIndex = 0;
            spell->SpellStart(&targets, NULL);
            char buf[160];
            snprintf(buf, sizeof(buf), "he casts %u at (%.2f, %.2f, %.2f), %.2f yards from him", spellId, x, y, z,
                     p->Where().DistanceTo(Geometry::Vector3(x, y, z)));
            m_rec.Note(buf);
        }

        /// Keeps in `reads` his sheet critical strike chance of `school` with the crit aura off him (`sheet`) and the
        /// share of kRolls rolls of UnitCombat::IsSpellCrit for `spellId` of `schoolMask` at the Camel that crit
        /// (`share`), both in hundredths of a percent; the crit aura is taken off him for the rolls and put back at the
        /// points it held. Nothing kept when the spell store lacks the spell.
        void Roll(std::map<std::string, int64>& reads, Player* p, Creature* target, uint32 spellId, SpellSchools school,
                  SpellSchoolMask schoolMask)
        {
            SpellEntry const* info = sSpellStore.LookupEntry(spellId);
            if (!info)
            {
                m_rec.Note("no spell " + U(spellId));
                return;
            }
            Aura const* critAura = p->Auras().GetAura(kCritAura, EFFECT_INDEX_0);
            int32 points = critAura ? critAura->GetModifier()->m_amount : 0;
            if (critAura)
            {
                p->Auras().RemoveAurasDueToSpell(kCritAura);
            }
            const float sheet = p->GetFloatValue(PLAYER_SPELL_CRIT_PERCENTAGE1 + school);
            uint32 crits = 0;
            for (uint32 roll = 0; roll < kRolls; ++roll)
            {
                crits += p->Combat().IsSpellCrit(target, info, schoolMask) ? 1 : 0;
            }
            if (points)
            {
                p->CastCustomSpell(p, kCritAura, &points, NULL, NULL, true);
            }
            reads["sheet"] = int64(std::lround(sheet * 100.0f));
            reads["share"] = int64(crits) * 10000 / kRolls;
            m_rec.Note("his " + U(spellId) + " crit chance " + Num(reads["sheet"]) + " hundredths of a percent with the crit "
                       "aura off; " + U(crits) + " of " + U(kRolls) + " IsSpellCrit rolls at the Camel crit, " +
                       Num(reads["share"]) + " hundredths; his " + U(kHiddenAura) + " " + HolderOf(p, kHiddenAura) + ", " +
                       U(kPotencyBuff) + " " + HolderOf(p, kPotencyBuff));
        }
    };

    /**
     * S1470 `mage-arcane-potency-rank-one`: Arcane Potency's first rank (31571) on a staged Arcane mage, staged as 1119
     * stages him with 31571 learned for 31572. The client's data names the rank's buff (57529: two charges, +7%
     * critical strike chance) and its hidden aura (33421: +7% critical strike chance for 10 s, stackable to 4, class
     * mask A 0x200080, which names Arcane Missiles' missile 7268). The claim (mage-close/progress.md:133) is that
     * "rank 1's hidden aura 33421 stacks to 4 as the client data says ... two channels within 10 s gets +14 %", and
     * (:142) that "Glyph of Arcane Blast (62210, +3 on C 0x4) also matches 33421's mask ... +10 %". A channel takes a
     * charge as it starts and casts the hidden aura at himself (ArcanePotency.cpp:84-91), so a second channel within
     * the 10 s adds a stack (UnitAuras.cpp: the same caster) and the aura's amount is the base of one stack
     * times the stacks (SpellAuras.cpp:3305-3340). Steps, kShortMs apart unless named:
     *  1. 57529 cast by him at himself, triggered: two charges; he then selects the Camel;
     *  2. a wait, at whose act he casts Arcane Missiles! (79683) at himself, triggered;
     *  3. Arcane Missiles at the Camel, kChannelMs before the next step;
     *  4. a wait, at whose act he casts Blizzard at the Camel's point as the cast handler starts a ground cast
     *     (1119's CastAtPoint), kExpiryMs before the next step;
     *  5. a wait, past the hidden aura's 10 s from step 4;
     *  6. Glyph of Arcane Blast (62210) cast at himself, triggered, as 1115 casts 56375; 7. 57529 again;
     *  8. a wait, at whose act he casts 79683; 9. Arcane Missiles.
     * Every read comes kSwingReadMs after its step acts, a cast's too; a channel casts at the next update, so each is
     * judged at its read. The scenario reads at steps 3, 4, 5 and 9 the stacks of 33421 (0 for none), the critical
     * strike chance his spell modifiers add to the missile 7268 (SpellModMgr::ApplySpellMod, SPELLMOD_CRITICAL_CHANCE,
     * rounded to the percent) and the charges of 57529 (0 for none).
     *
     * `potencyOne`: `stacks=<the four reads>,crit=<the four reads>,charges=<the four reads>`. OK at
     * `stacks=1,2,0,1,crit=7,14,0,10,charges=1,0,0,1`: 33421's +7 a stack (client data: effect 0, +7, 4 stacks, 10 s)
     * for one channel and for two, none after 10 s, and 7 + 3 under the glyph (62210: SPELLMOD_EFFECT1 +3 on C 0x4,
     * which 33421 carries); each channel takes one of 57529's two charges, and the last takes the holder. A pin (the
     * ruling). Without the hidden aura the record reads `stacks=0,0,0,0` and `charges=2,2,2,2`.
     */
    class MageArcanePotencyRankOne : public MageArcanePotencyChannels
    {
    public:
        MageArcanePotencyRankOne() : MageArcanePotencyChannels("mage-arcane-potency-rank-one", 1470, "potencyOne") {}

    protected:
        std::vector<uint32> Spells() const override { return { kArcaneMissiles, kBlizzard, kRankOneRow }; }
        uint32 Watched() const override { return kRankOneBuff; }

        std::vector<Step> Steps() const override
        {
            Step blizzard = Wait(kExpiryMs);
            blizzard.spell = kBlizzard;
            return { SelfAura(kRankOneBuff, kShortMs), Wait(kShortMs), AuraCast(kArcaneMissiles, kChannelMs), blizzard,
                     Wait(kShortMs), SelfAura(kBlastGlyph, kShortMs), SelfAura(kRankOneBuff, kShortMs), Wait(kShortMs),
                     AuraCast(kArcaneMissiles, kShortMs) };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return ArcanePrints({
// 12575: 26 fields, fnv a496fe3b
{ 12575, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 12536 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12536: 26 fields, fnv 1683686a
{ 12536, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -1000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 721555055317751 }, { "eff0.EffectSpellClassMask.Flags2", 2048 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 31571: 26 fields, fnv 6b0c0eae
{ 31571, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 7 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 12 }, { "eff0.EffectSpellClassMask.Flags", 146028888064 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 57529: 26 fields, fnv 73b24535
{ 57529, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 7 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 158639453246071 }, { "eff0.EffectSpellClassMask.Flags2", 132 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 33421: 26 fields, fnv a26ac81f
{ 33421, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 7 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 2097280 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 62210: 26 fields, fnv 34f4f9d7
{ 62210, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.EffectSpellClassMask.Flags2", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5143: 72 fields, fnv e5fc61f3
{ 5143, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 23 }, { "eff1.EffectAuraPeriod", 750 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 7268 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", 100 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 9 }, { "eff2.EffectSpellClassMask.Flags", 2048 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 7268: 26 fields, fnv ac6e503b
{ 7268, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 24 }, { "eff0.EffectBonusCoefficient", 1049515524 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1050253722 }, { "eff0.ImplicitTarget_0", 77 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 10: 49 fields, fnv 5c992065
{ 10, { { "eff0.present", 1 }, { "eff0.Effect", 27 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectBonusCoefficient", 1039382086 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.EffectRealPointsPerLevel", 1036831949 }, { "eff0.ImplicitTarget_0", 28 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 23 }, { "eff1.EffectAuraPeriod", 1000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 42208 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 42208: 26 fields, fnv 6c68b897
{ 42208, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 36 }, { "eff0.EffectBonusCoefficient", 1042670420 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.EffectRadiusIndex_1", 14 }, { "eff0.EffectRealPointsPerLevel", 1036831949 }, { "eff0.ImplicitTarget_0", 76 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
        }

        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
        {
            std::map<std::string, int64>& reads = st.seen[k].reads;
            if (atRead)
            {
                SpellAuraHolder const* hidden = p->Auras().GetSpellAuraHolder(kRankOneHidden);
                SpellAuraHolder const* buff = p->Auras().GetSpellAuraHolder(kRankOneBuff);
                float added = 0.0f;
                if (SpellModMgr* mods = p->GetSpellMods())
                {
                    mods->ApplySpellMod(kMissile, SPELLMOD_CRITICAL_CHANCE, added);
                }
                reads["stacks"] = hidden ? int64(hidden->GetStackAmount()) : 0;
                reads["crit"] = int64(added + 0.5f);
                reads["charges"] = buff ? int64(buff->GetAuraCharges()) : 0;
                char text[192];
                snprintf(text, sizeof(text), "at the read: %u %s, %lld stack(s); critical strike chance his modifiers add "
                         "to %u: %.2f; %u charges %lld", kRankOneHidden, hidden ? "held" : "gone",
                         (long long)reads["stacks"], kMissile, added, kRankOneBuff, (long long)reads["charges"]);
                m_rec.Note(text);
                return;
            }
            if (k == kBuffStep)
            {
                p->SetSelectionGuid(target->GetObjectGuid());
                m_rec.Note("he selects the Camel, as a client does before it casts at it; his " + U(kRankOneBuff) + " " +
                           HolderOf(p, kRankOneBuff));
            }
            else if (k == kFirstMissilesBuffStep || k == kSecondMissilesBuffStep)
            {
                p->CastSpell(p, kMissilesBuff, true);
                m_rec.Note("he casts " + U(kMissilesBuff) + " at himself, triggered: " + HolderOf(p, kMissilesBuff));
            }
            else if (k == kBlizzardAtStep)
            {
                ReadyToCast(p);
                CastAtPoint(p, kBlizzard, target->Where().X(), target->Where().Y(), target->Where().Z(), uint8(k + 1));
            }
        }

        std::string Own(St const& st) const override
        {
            if (st.steps.size() != kProofSteps || st.seen.size() != kProofSteps)
            {
                return "BUG(the steps did not run)";
            }
            const uint32 reads[] = { kFirstChannelStep, kSecondChannelStep, kExpiredStep, kGlyphChannelStep };
            std::string stacks, crit, charges;
            for (uint32 k : reads)
            {
                stacks += (stacks.empty() ? "" : ",") + Num(Kept(st, k, "stacks"));
                crit += (crit.empty() ? "" : ",") + Num(Kept(st, k, "crit"));
                charges += (charges.empty() ? "" : ",") + Num(Kept(st, k, "charges"));
            }
            const std::string value = "stacks=" + stacks + ",crit=" + crit + ",charges=" + charges;
            const bool ok = stacks == "1,2,0,1" && crit == "7,14,0,10" && charges == "1,0,0,1";
            const std::string detail = "wanted 33421 at one stack for the first channel and two for the second inside "
                                       "its 10 s, +7 percent a stack (7 then 14) on Arcane Missiles' missile, gone "
                                       "after the 12 s wait, then one stack at 7 + 3 = 10 under Glyph of Arcane "
                                       "Blast, and one charge of 57529 taken by each channel)";
            return ok ? value + "(OK: " + detail : "BUG(" + value + ": " + detail;
        }

    private:
        static constexpr uint32 kRankOneRow = 31571;
        static constexpr uint32 kRankOneBuff = 57529;
        static constexpr uint32 kRankOneHidden = 33421;
        static constexpr uint32 kBlastGlyph = 62210;
        static constexpr uint32 kFirstMissilesBuffStep = 1;
        static constexpr uint32 kFirstChannelStep = 2;
        static constexpr uint32 kBlizzardAtStep = 3;
        static constexpr uint32 kSecondChannelStep = 3;
        static constexpr uint32 kExpiredStep = 4;
        static constexpr uint32 kSecondMissilesBuffStep = 7;
        static constexpr uint32 kGlyphChannelStep = 8;
        static constexpr size_t kProofSteps = 9;
    };

    void RegisterMageArcanePotencyScenarios(Runner& r)
    {
        r.Register(new MageArcanePotencyChannels());
        r.Register(new MageArcanePotencyRankOne());
    }
}
