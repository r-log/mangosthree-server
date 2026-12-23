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
 * @file ScenariosMageShatter.cpp
 * @brief Scenarios mirroring `spells/classes/mage/frost/Shatter.cpp`: MageFrostShatter (992).
 */

namespace Harness
{
    /**
     * S992 `mage-frost-shatter`: Shatter's second rank (12982) and Glyph of Frostbolt (56370, 5 percent more crit
     * chance for Frostbolt) on a staged Frost mage, who casts Ice Lance (30455) at a Camel that is not frozen and at one
     * Frost Nova (122) froze; Frostbolt (116) and the Mastery passive (86473) are learned, the mage holds no Fingers of
     * Frost, and the crit aura is held at -100 so no cast crits. An Ice Lance deals double damage to a frozen target (its
     * effect 1 value is 100), and Frostburn adds the mastery percent to it; the second rank of Shatter multiplies the
     * whole crit chance of a spell that counts its target as frozen by 3, the glyph's 5 included. Steps: three Ice
     * Lances; then five times Frost Nova, its cooldown taken off first, and Ice Lance. At the first cast's act for each
     * state of the Camel the scenario takes the crit aura off him, reads his Frostbolt crit chance and rolls
     * UnitCombat::IsSpellCrit for Frostbolt at the Camel kRolls times, which runs the CritChance hook and the spell
     * modifiers as a cast does, and puts the aura back.
     *
     * `shatter`: `iceLance=<frozen mean>,<plain mean>,ratio=<frozen over plain, in hundredths>,sheet=<his Frostbolt crit
     * chance>,chance=<unfrozen>,<frozen>`: the mean damage of the Ice Lances that did not crit, by the Camel's state
     * when each was cast, the sheet chance, and the share of the kRolls rolls that crit for the unfrozen and for the
     * frozen Camel, all in hundredths of a percent. OK when there are at least three Ice Lances of each state, the ratio
     * is between 190 and 240 (double, with Frostburn's 5 percent and the damage's spread; not triple), and the shares are
     * within kTolerance of (sheet + 5) for the unfrozen Camel and of 3 x (sheet + 5) for the frozen one; a hook that
     * multiplied the sheet alone would read 10 points below the second.
     */
    class MageFrostShatter : public MageProcScenario
    {
    public:
        MageFrostShatter() : MageProcScenario("mage-frost-shatter", 992, "shatter") {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override { return { { 11158, 1 } }; }
        std::vector<uint32> Spells() const override { return { kIceLance, kFrostNova, kFrostbolt, 86473 }; }
        std::vector<uint32> Glyphs() const override { return { kGlyphOfFrostboltSlot }; }
        int32 NonCritAuraPoints() const override { return -100; }
        bool NotesBeforeStep() const override { return true; }

        std::vector<Step> Steps() const override
        {
            std::vector<Step> steps = { Cast(kIceLance, false), Cast(kIceLance, false), Cast(kIceLance, false) };
            for (uint32 round = 0; round < 5; ++round)
            {
                Step nova = Cast(kFrostNova, false);
                nova.clearCooldown = true;
                steps.push_back(nova);
                steps.push_back(Cast(kIceLance, false));
            }
            return steps;
        }

        std::vector<SpellPrint> Prints() const override
        {
            return {
                // 30455: 49 fields, fnv c88f610e
                { 30455, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 160 }, { "eff0.EffectBonusCoefficient", 1052870967 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 27 }, { "eff0.EffectRealPointsPerLevel", 1078774989 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 122: 49 fields, fnv 2ec0d9e1
                { 122, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 18 }, { "eff0.EffectBonusCoefficient", 1044750795 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.EffectRadiusIndex_1", 32 }, { "eff0.EffectRealPointsPerLevel", 1056964608 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 26 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 7 }, { "eff1.EffectRadiusIndex_1", 32 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 116: 72 fields, fnv e7ba11a7
                { 116, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 17 }, { "eff1.EffectBonusCoefficient", 1064396915 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 3 }, { "eff1.EffectRealPointsPerLevel", 1056964608 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 118 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                // 12982: 49 fields, fnv 78c33ea5
                { 12982, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 112 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 911 }, { "eff0.EffectSpellClassMask.Flags", 5506664021758583 }, { "eff0.EffectSpellClassMask.Flags2", 160 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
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

        /// At each cast's act: the Camel's frozen state; and, at the first cast for each state, the sheet Frostbolt crit
        /// chance with the crit aura off and the number of kRolls rolls of UnitCombat::IsSpellCrit for Frostbolt at the
        /// Camel that crit, with the aura put back as it was.
        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
        {
            if (atRead || !IsCast(st.steps[k]))
            {
                return;
            }
            bool const frozen = target->Auras().IsFrozen();
            Seen& seen = st.seen[k];
            seen.reads["frozen"] = frozen ? 1 : 0;
            for (uint32 j = 0; j < k; ++j)
            {
                std::map<std::string, int64>::const_iterator done = st.seen[j].reads.find("rolls");
                std::map<std::string, int64>::const_iterator was = st.seen[j].reads.find("frozen");
                if (done != st.seen[j].reads.end() && was != st.seen[j].reads.end() && (was->second != 0) == frozen)
                {
                    m_rec.Note(std::string("the Camel ") + (frozen ? "frozen" : "not frozen") + ", read already");
                    return;
                }
            }
            SpellEntry const* bolt = sSpellStore.LookupEntry(kFrostbolt);
            if (!bolt)
            {
                return;
            }
            Aura const* critAura = p->Auras().GetAura(kCritAura, EFFECT_INDEX_0);
            int32 points = critAura ? critAura->GetModifier()->m_amount : 0;
            if (critAura)
            {
                p->Auras().RemoveAurasDueToSpell(kCritAura);
            }
            float const sheet = p->GetFloatValue(PLAYER_SPELL_CRIT_PERCENTAGE1 + SPELL_SCHOOL_FROST);
            uint32 crits = 0;
            for (uint32 roll = 0; roll < kRolls; ++roll)
            {
                crits += p->Combat().IsSpellCrit(target, bolt, SPELL_SCHOOL_MASK_FROST) ? 1 : 0;
            }
            if (points)
            {
                p->CastCustomSpell(p, kCritAura, &points, NULL, NULL, true);
            }
            seen.reads["rolls"] = kRolls;
            seen.reads["sheet"] = int64(std::lround(sheet * 100.0f));
            seen.reads["share"] = int64(crits) * 10000 / kRolls;
            m_rec.Note(std::string("the Camel ") + (frozen ? "frozen" : "not frozen") + ", his Frostbolt crit chance " +
                       U(uint64(seen.reads["sheet"])) + " hundredths of a percent with the crit aura off; " + U(crits) + " of " + U(kRolls) +
                       " IsSpellCrit rolls crit, " + U(uint64(seen.reads["share"])) + " hundredths of a percent");
        }

        std::string Own(St const& st) const override
        {
            uint64 frozenSum = 0, plainSum = 0;
            uint32 frozenCount = 0, plainCount = 0;
            for (uint32 k = 0; k < st.steps.size(); ++k)
            {
                Seen const& seen = st.seen[k];
                if (st.steps[k].spell != kIceLance || !seen.logRead || seen.crit || seen.missed)
                {
                    continue;
                }
                (seen.targetFrozen ? frozenSum : plainSum) += seen.amount;
                ++(seen.targetFrozen ? frozenCount : plainCount);
            }
            const uint64 frozenMean = frozenCount ? frozenSum / frozenCount : 0;
            const uint64 plainMean = plainCount ? plainSum / plainCount : 0;
            const uint64 ratio = plainMean ? frozenMean * 100 / plainMean : 0;

            int64 sheet = -1, plainShare = -1, frozenShare = -1;
            for (uint32 k = 0; k < st.steps.size(); ++k)
            {
                std::map<std::string, int64> const& reads = st.seen[k].reads;
                std::map<std::string, int64>::const_iterator share = reads.find("share");
                std::map<std::string, int64>::const_iterator frozen = reads.find("frozen");
                std::map<std::string, int64>::const_iterator sheetRead = reads.find("sheet");
                if (share == reads.end() || frozen == reads.end() || sheetRead == reads.end())
                {
                    continue;
                }
                (frozen->second ? frozenShare : plainShare) = share->second;
                sheet = sheetRead->second;
            }
            const int64 glyph = 500;
            const int64 plainWanted = sheet + glyph;
            const int64 frozenWanted = std::min<int64>(10000, 3 * (sheet + glyph));
            auto within = [](int64 value, int64 wanted) { return value >= 0 && (value > wanted ? value - wanted : wanted - value) <= kTolerance; };
            const bool sharesOk = sheet >= 0 && within(plainShare, plainWanted) && within(frozenShare, frozenWanted);
            const bool ok = frozenCount >= 3 && plainCount >= 3 && ratio >= 190 && ratio <= 240 && sharesOk;
            const std::string value = "iceLance=" + U(frozenMean) + "," + U(plainMean) + ",ratio=" + U(ratio) + ",sheet=" +
                                      U(uint64(sheet < 0 ? 0 : sheet)) + ",chance=" + U(uint64(plainShare < 0 ? 0 : plainShare)) + "," +
                                      U(uint64(frozenShare < 0 ? 0 : frozenShare));
            const std::string detail = U(frozenCount) + " Ice Lances at a frozen Camel and " + U(plainCount) +
                                       " at an unfrozen one that did not crit; the share of " + U(kRolls) + " IsSpellCrit rolls for Frostbolt that crit, wanted " +
                                       U(uint64(plainWanted < 0 ? 0 : plainWanted)) + " and " + U(uint64(frozenWanted < 0 ? 0 : frozenWanted)) +
                                       " within " + U(uint32(kTolerance)) + ": " + (sharesOk ? "as Shatter's rank 2 triples the sheet chance and the glyph's 5 for the frozen one only" : "not as wanted") + ")";
            return ok ? value + "(OK: " + detail : "BUG(" + value + ": " + detail;
        }

    private:
        static constexpr uint32 kIceLance = 30455;
        static constexpr uint32 kFrostNova = 122;
        static constexpr uint32 kFrostbolt = 116;
        static constexpr uint32 kGlyphOfFrostboltSlot = 319;
        static constexpr uint32 kRolls = 2000;
        static constexpr int64 kTolerance = 350;
    };

    void RegisterMageShatterScenarios(Runner& r)
    {
        r.Register(new MageFrostShatter());
    }
}
