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
 * @file ScenariosMageArcaneBlast.cpp
 * @brief Scenarios mirroring `spells/classes/mage/arcane/ArcaneBlast.cpp`: MageArcaneBlastStacks (1101).
 */

namespace Harness
{
    /**
     * S1101 `mage-arcane-blast-stacks`: Arcane Blast's buff (36032) on a staged Arcane mage. Each Arcane Blast
     * (30451) puts a stack of it on him, four at most, for 6 s; each stack adds 10% to the damage of Arcane Blast and
     * Arcane Explosion (1449), 150% to Arcane Blast's mana cost and takes 0.1 s off its cast time; Glyph of Arcane
     * Blast (62210) makes the damage 13% a stack. Arcane Blast and Arcane Explosion leave the stacks on him; the cast
     * of any other Arcane damage spell of his, Arcane Barrage (44425) and Arcane Missiles (5143) here, takes them off.
     * Staged with Improved Counterspell (11255, rank 1 of 2, an Arcane talent that touches none of these spells), so
     * the stage learns the Arcane tree's spells, Arcane Barrage among them; Arcane Blast, Arcane Explosion and Arcane
     * Missiles learned; kSpellPower spell power, so the base damage's roll moves a hit by less than one percent. Once
     * staged, his Offensive State (79684) and Mana Adept (76547) are taken off, so no Arcane Missiles! comes but the
     * one step 20 casts and the mana a cast spends moves no damage. The Camel stands kDistance yards ahead, inside
     * Arcane Explosion's 10 yards. Before each cast at the Camel he takes Precision (13843, +6% spell hit), so nothing
     * misses, and the crit aura at -100, so nothing crits. Steps, kEveryMs apart unless named:
     *  1. Arcane Explosion, with no stack on him; then he selects the Camel, as a client does before it casts at it;
     *  2-3. Arcane Blast twice; 4. the Camel's health set to its maximum, kHealthMs before the next step;
     *  5-6. Arcane Blast twice; 7. the Camel's health again;
     *  8. Arcane Blast, the fifth: four stacks when it starts;
     *  9. Arcane Explosion at four stacks;
     * 10. Arcane Barrage at four stacks; 11. the Camel's health again;
     * 12. Glyph of Arcane Blast cast by him at himself, triggered, as a glyph slot applies its spell;
     * 13-14. Arcane Blast twice; 15. the Camel's health; 16-17. Arcane Blast twice; 18. the Camel's health;
     * 19. Arcane Blast, the glyph run's fifth;
     * 20. Arcane Missiles! (79683) cast by him at himself, triggered, so Arcane Missiles can be cast;
     * 21. Arcane Missiles at the Camel, at four stacks.
     * Right after each step acts and at its read, kReadMs after a cast, the stacks of 36032 on him are kept; at the
     * read also the amount of its effect 0. A cast's mana cost is his maximum mana less the first SMSG_POWER_UPDATE of
     * his mana below it in the cast's windows; its cast time is its SMSG_SPELL_START's; its damage its damage log's.
     *
     * `stacks`: `run=<steps 2, 3, 5, 6 and 8>,explosion=<step 9's damage over step 1's>@<the stacks at step 8's
     * read>/<right after step 9 acts>/<at its read>,barrage=<the stacks at step 9's read>/<right after step 10
     * acts>/<when the client saw 36032 go>,glyph=<62210 on him at step 12's read>:<steps 13, 14, 16, 17 and
     * 19>,buff=<36032's effect 0 at the reads of steps 8 and 19>,missiles=<the stacks at step 20's read>/<at step 21's
     * read>/<when the client saw 36032 go>`. An Arcane Blast reads `<the stacks at the read before it>:<its cost in
     * percent of its run's first>%/<its cast time>ms/x<its damage over its run's first>`. When the client saw 36032
     * go: `cast` when the SMSG_AURA_UPDATE that clears its slot came before the step's first damage log of Arcane
     * Barrage or of a missile (7268), `hit` when after it, `none` when none came in the step's windows. OK when each
     * run reads 0, 1, 2, 3 and 4 stacks, costs of 100, 250, 400, 550 and 700%, cast times of 2000, 1900, 1800, 1700
     * and 1600 ms, the fifth Arcane Blast's damage within kRatioSlack of x1.40 (x1.52 in the glyph run) and four
     * stacks at its read; Arcane Explosion's damage within kRatioSlack of x1.40 at 4/4/4; Arcane Barrage at 4/0/cast;
     * the glyph on him; 36032's effect 0 at 40 and 52; and Arcane Missiles at 4/0/cast.
     */
    class MageArcaneBlastStacks : public MageProcScenario
    {
    public:
        MageArcaneBlastStacks() : MageProcScenario("mage-arcane-blast-stacks", 1101, "stacks") {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override { return { { 9166, 0 } }; }
        std::vector<uint32> Spells() const override { return { kArcaneBlast, kArcaneExplosion, kArcaneMissiles }; }
        int32 SpellPower() const override { return kSpellPower; }
        uint32 CasterAura() const override { return kPrecision; }
        int32 NonCritAuraPoints() const override { return -100; }
        float TargetDistance() const override { return kDistance; }
        uint32 CastEveryMs() const override { return kEveryMs; }
        uint32 CastReadMs() const override { return kReadMs; }
        uint32 Watched() const override { return kBuff; }
        bool NotesBeforeStep() const override { return true; }

        void AfterStage(Player& p) override
        {
            for (uint32 spell : { kOffensiveState, kManaAdept })
            {
                const bool held = p.Auras().HasAura(spell);
                p.Auras().RemoveAurasDueToSpell(spell);
                m_rec.Note("his " + U(spell) + (held ? " taken off" : " was not on him"));
            }
        }

        std::vector<Step> Steps() const override
        {
            return { Cast(kArcaneExplosion, false), Cast(kArcaneBlast, false), Cast(kArcaneBlast, false), TargetHealth(100, kHealthMs),
                     Cast(kArcaneBlast, false), Cast(kArcaneBlast, false), TargetHealth(100, kHealthMs), Cast(kArcaneBlast, false),
                     Cast(kArcaneExplosion, false), Cast(kArcaneBarrage, false), TargetHealth(100, kHealthMs), SelfAura(kGlyph),
                     Cast(kArcaneBlast, false), Cast(kArcaneBlast, false), TargetHealth(100, kHealthMs), Cast(kArcaneBlast, false),
                     Cast(kArcaneBlast, false), TargetHealth(100, kHealthMs), Cast(kArcaneBlast, false), SelfAura(kMissilesBuff),
                     AuraCast(kArcaneMissiles, 0) };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return {
                // 30451: 49 fields, fnv d3aeb596
                { 30451, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 841 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 137 }, { "eff0.EffectRealPointsPerLevel", 1084227584 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 536870912 }, { "eff1.EffectTriggerSpell", 36032 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 36032: 72 fields, fnv 62406494
                { 36032, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 536875008 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 150 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 14 }, { "eff1.EffectSpellClassMask.Flags", 536870912 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 107 }, { "eff2.EffectBasePoints", -100 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 10 }, { "eff2.EffectSpellClassMask.Flags", 536870912 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 1449: 26 fields, fnv 175668c5
                { 1449, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 31 }, { "eff0.EffectBonusCoefficient", 1044281033 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 5 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.EffectRealPointsPerLevel", 1053609165 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 44425: 26 fields, fnv 6c64d138
                { 44425, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 345 }, { "eff0.EffectBonusCoefficient", 1063792935 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 78 }, { "eff0.EffectRealPointsPerLevel", 1075838976 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 62210: 26 fields, fnv 34f4f9d7
                { 62210, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.EffectSpellClassMask.Flags2", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 5143: 72 fields, fnv e5fc61f3
                { 5143, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 23 }, { "eff1.EffectAuraPeriod", 750 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 7268 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", 100 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 9 }, { "eff2.EffectSpellClassMask.Flags", 2048 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 7268: 26 fields, fnv ac6e503b
                { 7268, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 24 }, { "eff0.EffectBonusCoefficient", 1049515524 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1050253722 }, { "eff0.ImplicitTarget_0", 77 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 79683: 26 fields, fnv 0d0f7f9c
                { 79683, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 79808: 26 fields, fnv 0d0f7f9c
                { 79808, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 79684: 26 fields, fnv 8068d7f8
                { 79684, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 79683 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 71761: 26 fields, fnv 6b2bec1a
                { 71761, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 71757 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 71757: 26 fields, fnv 73f2d232
                { 71757, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1468 }, { "eff0.EffectBonusCoefficient", 1073985094 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 273 }, { "eff0.EffectRealPointsPerLevel", 1110704128 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 11255: 26 fields, fnv cb63d629
                { 11255, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 18469 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 18469: 26 fields, fnv 3204750c
                { 18469, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 27 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 13843: 49 fields, fnv c66a1548
                { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 23434: 26 fields, fnv 6bb46cc2
                { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
        }

        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
        {
            std::map<std::string, int64>& reads = st.seen[k].reads;
            SpellAuraHolder const* buff = p->Auras().GetSpellAuraHolder(kBuff);
            const int64 stacks = buff ? int64(buff->GetStackAmount()) : 0;
            if (!atRead)
            {
                if (k == 0)
                {
                    p->SetSelectionGuid(target->GetObjectGuid());
                    m_rec.Note("he selects the Camel, as a client does before it casts at it");
                }
                reads["stacksAfterAct"] = stacks;
                reads["maxMana"] = int64(p->GetMaxPower(POWER_MANA));
                m_rec.Note("right after the step acts: " + U(kBuff) + " " + HolderOf(p, kBuff) + "; his maximum mana " +
                           U(p->GetMaxPower(POWER_MANA)));
                return;
            }
            Aura const* bonus = p->Auras().GetAura(kBuff, EFFECT_INDEX_0);
            reads["stacks"] = stacks;
            reads["bonus"] = bonus ? int64(bonus->GetModifier()->m_amount) : 0;
            reads["glyph"] = p->Auras().HasAura(kGlyph) ? 1 : 0;
            m_rec.Note("at the read: " + U(kBuff) + " " + HolderOf(p, kBuff) + ", its effect 0 at " + std::to_string(reads["bonus"]) +
                       "; " + U(kGlyph) + (reads["glyph"] ? " on him" : " not on him"));
        }

        std::string Own(St const& st) const override
        {
            if (st.steps.size() != kSteps)
            {
                return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
            }
            bool runOk = false;
            bool glyphRunOk = false;
            const std::string run = Run(st, kRun, kPlainTop, runOk);
            const std::string glyphRun = Run(st, kGlyphRun, kGlyphTop, glyphRunOk);
            const double explosionRatio = Ratio(st, kExplosionStacked, kExplosionAlone);
            const std::string explosionStacks = Num(StacksBefore(st, kExplosionStacked)) + "/" + Num(Kept(st, kExplosionStacked, "stacksAfterAct")) +
                                                "/" + Num(Kept(st, kExplosionStacked, "stacks"));
            const std::string barrage = Num(StacksBefore(st, kBarrage)) + "/" + Num(Kept(st, kBarrage, "stacksAfterAct")) + "/" +
                                        BuffClearOrder(kBarrage, kArcaneBarrage);
            const std::string glyph = Num(Kept(st, kGlyphStep, "glyph"));
            const std::string buff = Num(Kept(st, kRun[kRunCasts - 1], "bonus")) + "/" + Num(Kept(st, kGlyphRun[kRunCasts - 1], "bonus"));
            const std::string missiles = Num(StacksBefore(st, kMissilesStep)) + "/" + Num(Kept(st, kMissilesStep, "stacks")) + "/" +
                                         BuffClearOrder(kMissilesStep, kMissile);

            const std::string value = "run=" + run + ",explosion=" + RatioText(explosionRatio) + "@" + explosionStacks + ",barrage=" + barrage +
                                      ",glyph=" + glyph + ":" + glyphRun + ",buff=" + buff + ",missiles=" + missiles;
            const bool ok = runOk && Near(explosionRatio, kPlainTop) && explosionStacks == "4/4/4" && barrage == "4/0/cast" && glyph == "1" &&
                            glyphRunOk && buff == "40/52" && missiles == "4/0/cast";
            return (ok ? "OK(" : "BUG(") + value + "; an Arcane Blast reads <stacks before it>:<its cost in percent of its run's " +
                   "first>/<its cast time>/<its damage over its run's first>; Arcane Explosion's damage over the first's @ the " +
                   "stacks before it/right after it/at its read; Arcane Barrage and Arcane Missiles: the stacks before/after/when " +
                   "the client saw 36032 go)";
        }

    private:
        static constexpr uint32 kArcaneBlast = 30451;
        static constexpr uint32 kBuff = 36032;
        static constexpr uint32 kArcaneExplosion = 1449;
        static constexpr uint32 kArcaneBarrage = 44425;
        static constexpr uint32 kArcaneMissiles = 5143;
        static constexpr uint32 kMissile = 7268;
        static constexpr uint32 kMissilesBuff = 79683;
        static constexpr uint32 kGlyph = 62210;
        static constexpr uint32 kOffensiveState = 79684;
        static constexpr uint32 kManaAdept = 76547;
        static constexpr uint32 kPrecision = 13843;
        static constexpr int32 kSpellPower = 15000;
        static constexpr uint32 kEveryMs = 2400;
        static constexpr uint32 kReadMs = 2200;
        static constexpr uint32 kHealthMs = 400;
        static constexpr float kDistance = 6.0f;
        static constexpr double kPlainTop = 1.40;
        static constexpr double kGlyphTop = 1.52;
        static constexpr double kRatioSlack = 0.03;
        static constexpr uint32 kRunCasts = 5;
        static constexpr uint32 kRun[kRunCasts] = { 1, 2, 4, 5, 7 };
        static constexpr uint32 kGlyphRun[kRunCasts] = { 12, 13, 15, 16, 18 };
        static constexpr uint32 kExplosionAlone = 0;
        static constexpr uint32 kExplosionStacked = 8;
        static constexpr uint32 kBarrage = 9;
        static constexpr uint32 kGlyphStep = 11;
        static constexpr uint32 kMissilesStep = 20;
        static constexpr size_t kSteps = 21;

        static std::string Num(int64 v)
        {
            return std::to_string(v);
        }

        /// A read ReadOwn kept for step k; -1 when it kept none of that name.
        static int64 Kept(St const& st, uint32 k, char const* name)
        {
            std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
            return i == st.seen[k].reads.end() ? -1 : i->second;
        }

        /// The stacks of 36032 on him at the read of the step before step k; 0 for the first step.
        static int64 StacksBefore(St const& st, uint32 k)
        {
            return k ? Kept(st, k - 1, "stacks") : 0;
        }

        /// Step k's damage over step `base`'s, each its own spell's first damage log, read and no crit; -1 otherwise.
        static double Ratio(St const& st, uint32 k, uint32 base)
        {
            Seen const& seen = st.seen[k];
            Seen const& first = st.seen[base];
            if (!seen.logRead || !first.logRead || seen.crit || first.crit || !seen.amount || !first.amount)
            {
                return -1.0;
            }
            return double(seen.amount) / double(first.amount);
        }

        static std::string RatioText(double ratio)
        {
            if (ratio < 0.0)
            {
                return "x?";
            }
            char buf[32];
            snprintf(buf, sizeof(buf), "x%.2f", ratio);
            return buf;
        }

        static bool Near(double ratio, double wanted)
        {
            return ratio >= 0.0 && std::fabs(ratio - wanted) <= kRatioSlack;
        }

        /// Step k's mana cost: his maximum mana, kept right after the step acted, less the first SMSG_POWER_UPDATE of his
        /// mana below it in the step's windows; -1 when none came.
        int64 CostOf(St const& st, uint32 k) const
        {
            const int64 maxMana = Kept(st, k, "maxMana");
            if (maxMana <= 0)
            {
                return -1;
            }
            Trace::Roles const& roles = m_rec.Roles();
            for (std::string const& window : StepWindows(k))
            {
                std::vector<Recorder::Seen const*> powers = m_rec.SeenIn(window, SMSG_POWER_UPDATE);
                for (Recorder::Seen const* seen : powers)
                {
                    uint64 unit = 0;
                    uint8 type = 0;
                    uint32 value = 0;
                    if (!seen->payload.empty() && Trace::ReadPowerUpdate(&seen->payload[0], seen->payload.size(), unit, type, value) &&
                        unit == roles.self && type == POWER_MANA && int64(value) < maxMana)
                    {
                        return maxMana - int64(value);
                    }
                }
            }
            return -1;
        }

        /// The five Arcane Blasts of a run, `steps` their indices: each `<stacks before it>:<cost>%/<cast time>ms/x<damage>`
        /// joined by `+`, the cost in percent of the run's first, rounded, and the damage over the first's. `ok` is set when
        /// the n-th (from 0) starts at n stacks, costs 100 + 150n percent, casts in 2000 - 100n ms, the fifth's damage is
        /// within kRatioSlack of `top` and four stacks stand at its read.
        std::string Run(St const& st, uint32 const (&steps)[kRunCasts], double top, bool& ok) const
        {
            const uint32 first = steps[0];
            const int64 firstCost = CostOf(st, first);
            std::string text;
            ok = firstCost > 0;
            for (uint32 n = 0; n < kRunCasts; ++n)
            {
                const uint32 k = steps[n];
                const int64 stacks = StacksBefore(st, k);
                const int64 cost = CostOf(st, k);
                const int64 percent = firstCost > 0 && cost >= 0 ? (cost * 200 + firstCost) / (2 * firstCost) : -1;
                const CastPath path = CastPathOf(k);
                text += (n ? "+" : "") + Num(stacks) + ":" + Num(percent) + "%/" + U(path.castTime) + "ms/" + RatioText(Ratio(st, k, first));
                ok = ok && stacks == int64(n) && percent == int64(100 + 150 * n) && path.start == kArcaneBlast &&
                     path.castTime == 2000 - 100 * n;
            }
            ok = ok && Near(Ratio(st, steps[kRunCasts - 1], first), top) && Kept(st, steps[kRunCasts - 1], "stacks") == 4;
            return text;
        }

        /// When the client saw 36032 go in step k: following his SMSG_AURA_UPDATE packets from the record's start, the
        /// slot 36032 was last put in, `cast` when the packet that clears that slot came in the step's windows before his
        /// first damage log of `hitSpell` there (or with no such log), `hit` when after it, `none` when no such packet came
        /// in the step's windows.
        std::string BuffClearOrder(uint32 k, uint32 hitSpell) const
        {
            Trace::Roles const& roles = m_rec.Roles();
            const std::vector<std::string> windows = StepWindows(k);
            const std::string hit = "hit self.hit." + U(hitSpell) + "=";
            int32 slot = -1;
            bool hitSeen = false;
            for (Recorder::Seen const& seen : m_rec.Packets())
            {
                if (seen.payload.empty())
                {
                    continue;
                }
                const bool inStep = std::find(windows.begin(), windows.end(), seen.window) != windows.end();
                if (seen.opcode == SMSG_AURA_UPDATE)
                {
                    std::string text;
                    uint32 updateSlot = 0, spell = 0;
                    if (!Trace::DecodeAuraUpdate(&seen.payload[0], seen.payload.size(), roles, text) ||
                        sscanf(text.c_str(), "target=self slot=%u spell=%u", &updateSlot, &spell) != 2)
                    {
                        continue;
                    }
                    if (spell == kBuff)
                    {
                        slot = int32(updateSlot);
                    }
                    else if (spell == 0 && int32(updateSlot) == slot)
                    {
                        slot = -1;
                        if (inStep)
                        {
                            return hitSeen ? "hit" : "cast";
                        }
                    }
                }
                else if (inStep && seen.opcode == SMSG_SPELLNONMELEEDAMAGELOG && !hitSeen)
                {
                    std::vector<std::string> fields = Trace::CombatLogFields(SMSG_SPELLNONMELEEDAMAGELOG, &seen.payload[0], seen.payload.size(), roles);
                    hitSeen = fields.size() == 1 && fields[0].compare(0, hit.size(), hit) == 0;
                }
            }
            return "none";
        }
    };

    void RegisterMageArcaneBlastScenarios(Runner& r)
    {
        r.Register(new MageArcaneBlastStacks());
    }
}
