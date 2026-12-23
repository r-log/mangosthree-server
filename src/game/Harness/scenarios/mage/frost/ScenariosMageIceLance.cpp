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
 * @file ScenariosMageIceLance.cpp
 * @brief Scenarios for Ice Lance (30455). No mechanic file mirrors it: MageFrostIceLance (957), MageFrostPetOwnerHit (943).
 */

namespace Harness
{
    /**
     * S957 `mage-frost-ice-lance`: Ice Lance (30455) at a frozen Camel and at an unfrozen one, cast by a staged Frost
     * mage: Early Frost 2, Piercing Ice 3, Ice Floes 3 and Improved Cone of Cold 2 (the ten points the third tier
     * asks), then Fingers of Frost 3 (83074); Glyph of Ice Lance (322), kMasteryRating mastery rating and the Mastery
     * passive (86473), as a level-85 Frost mage has them; Ice Lance, Frost Nova (122) and Frostbolt (116) learned. Ice
     * Lance's done damage is multiplied when the target is frozen, or when Fingers of Frost (44544) on him lets it act
     * as if it were. Steps: Ice Lance at the Camel; Frost Nova, which freezes it; Ice Lance at the frozen Camel; then
     * three rounds of three Frostbolts and an Ice Lance, every Frostbolt's hit a chance for Fingers of Frost; the
     * first Frostbolt of a round starts Early Frost's lockout, so the next two take the full cast time. One cast every
     * 4.7 s: under the harness's seed base no Ice Lance crits; an Ice Lance cast while he holds a charge has it, and
     * uses the charge it finds. A Frostbolt may crit: its crit plays no part in the record.
     *
     * `iceLance`: each Ice Lance's state when cast (`frozen`, `fingers` when 44544 was on him and the Camel not frozen,
     * else `plain`) and its amount; OK when there is a frozen one and a plain one, and each frozen or fingers one dealt
     * more than twice the largest plain one.
     */
    class MageFrostIceLance : public MageProcScenario
    {
    public:
        MageFrostIceLance() : MageFrostIceLance("mage-frost-ice-lance", 957, "iceLance") {}

    protected:
        MageFrostIceLance(char const* name, int order, char const* category)
            : MageProcScenario(name, order, category) {}

        std::vector<std::pair<uint32, uint32> > Talents() const override
        {
            return { { 9862, 1 }, { 11157, 2 }, { 9846, 2 }, { 11325, 1 }, { 9876, 2 } };
        }
        std::vector<uint32> Spells() const override { return { 30455, 122, 116, 86473 }; }
        std::vector<uint32> Glyphs() const override { return { 322 }; }
        int32 MasteryRating() const override { return kMasteryRating; }

        std::vector<Step> Steps() const override
        {
            Step bolt = Cast(116, false);
            bolt.critAllowed = true;
            return { Cast(30455, false), Cast(122, false), Cast(30455, false), bolt, bolt, bolt, Cast(30455, false),
                     bolt, bolt, bolt, Cast(30455, false), bolt, bolt, bolt, Cast(30455, false) };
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
                // 83074: 26 fields, fnv ab3597ca
                { 83074, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 44544 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 44544: 26 fields, fnv 65bc81c5
                { 44544, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 262 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.EffectSpellClassMask.Flags", 4503599627370496 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                { 74396, { { "absent", 1 } } },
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

        uint32 Watched() const override { return 44544; }
        bool NotesBeforeStep() const override { return true; }
        uint32 CastEveryMs() const override { return 4700; }

        std::string Own(St const& st) const override
        {
            std::string value, text;
            uint32 largestPlain = 0;
            bool anyFrozen = false, anyPlain = false;
            for (uint32 k = 0; k < st.steps.size(); ++k)
            {
                Seen const& seen = st.seen[k];
                if (st.steps[k].spell != 30455 || !seen.logRead)
                {
                    continue;
                }
                const bool fingers = !seen.targetFrozen && seen.watchedBefore != "none" && !seen.watchedBefore.empty();
                if (!seen.targetFrozen && !fingers)
                {
                    anyPlain = true;
                    largestPlain = std::max(largestPlain, seen.amount);
                }
                anyFrozen = anyFrozen || seen.targetFrozen;
            }
            bool ok = anyFrozen && anyPlain;
            for (uint32 k = 0; k < st.steps.size(); ++k)
            {
                Seen const& seen = st.seen[k];
                if (st.steps[k].spell != 30455)
                {
                    continue;
                }
                const bool fingers = !seen.targetFrozen && seen.watchedBefore != "none" && !seen.watchedBefore.empty();
                const char* state = seen.targetFrozen ? "frozen" : fingers ? "fingers" : "plain";
                const std::string amount = seen.logRead ? U(seen.amount) : std::string("none");
                value += (value.empty() ? "" : ",") + std::string(state) + ":" + amount;
                text += (text.empty() ? "" : "; ") + U(k + 1) + " " + state + " " + amount;
                if (seen.targetFrozen || fingers)
                {
                    ok = ok && seen.logRead && seen.amount > 2 * largestPlain;
                }
            }
            const std::string detail = "Ice Lance by step: " + text + "; the largest plain one " + U(largestPlain) + ")";
            return ok ? value + "(OK: " + detail : "BUG(" + value + ": " + detail;
        }

    private:
        static constexpr int32 kMasteryRating = 1500;
    };

    /**
     * S943 `mage-pet-owner-hit`: a Water Elemental (510) that a Frost mage owns casts Waterbolt (31707) at a Camel
     * three levels above it. The mage is staged as 957 stages him and holds Don't Miss! (73411, +100 spell hit and
     * +100 hit), which keeps him at his spell hit cap; the Camel is level 88 and holds nothing; the pet is built
     * kPetOffset yards to his side after he is staged and holds nothing of its own. Twenty steps, one every 3 s: the
     * pet casts Waterbolt at the Camel. S946 `mage-pet-owner-hit-uncapped` is the same without
     * Don't Miss! and with kHitRating (820) of spell hit rating put on him, so his hit is above 0 and under the cap.
     *
     * `petHit`: `misses=<casts whose SPELL_GO lists the Camel as missed>/<casts seen>,owner=<his spell hit field>,
     * pet=<the pet's spell hit field>,share=<the spell hit of Combat::OwnerShareOf(pet)>/<its expertise>`; OK when
     * every one of the twenty casts was seen, the owner's field is 100 (S946: above 0 and under the spell cap), the
     * pet's own field is 0 and the share is the spell cap of 17 with 650 expertise and no cast missed (S946: the
     * owner's hit in proportion, and no miss is asked of it): the owner's hit is read at each roll, not copied into the
     * pet.
     */
    class MageFrostPetOwnerHit : public MageFrostIceLance
    {
    public:
        MageFrostPetOwnerHit() : MageFrostPetOwnerHit("mage-pet-owner-hit", 943, true) {}
        MageFrostPetOwnerHit(char const* name, int order, bool capped) : MageFrostIceLance(name, order, "petHit"), m_capped(capped) {}

    protected:
        std::vector<Step> Steps() const override
        {
            std::vector<Step> steps;
            for (uint32 i = 0; i < kCasts; ++i)
            {
                steps.push_back(PetCast(kWaterbolt, kPetCastEveryMs));
            }
            return steps;
        }

        std::vector<SpellPrint> Prints() const override
        {
            std::vector<SpellPrint> prints = MageFrostIceLance::Prints();
            prints.push_back(
                { 73411, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } }
            );
            prints.push_back(
                { 31707, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 255 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 73 }, { "eff0.EffectRealPointsPerLevel", 1094189056 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } }
            );
            return prints;
        }

        uint32 Watched() const override { return 0; }
        bool NotesBeforeStep() const override { return false; }
        uint32 CasterAura() const override { return m_capped ? kDontMiss : 0; }
        bool CasterAuraPut() const override { return true; }
        uint32 TargetLevel() const override { return kTargetLevel; }
        uint32 PetEntry() const override { return kWaterElemental; }

        void AfterStage(Player& p) override
        {
            if (!m_capped)
            {
                p.ApplyRatingMod(CR_HIT_SPELL, kHitRating, true);
            }
        }
        uint32 CastReadMs() const override { return kPetCastReadMs; }

        std::string Own(St const& st) const override
        {
            uint32 seen = 0, missed = 0;
            for (uint32 k = 0; k < st.steps.size(); ++k)
            {
                seen += st.seen[k].goSeen ? 1 : 0;
                missed += st.seen[k].missed ? 1 : 0;
            }
            float owner = 0.0f, pet = 0.0f;
            Combat::OwnerHitShare share;
            if (Player* p = sPlayerRegistry.Find(st.player))
            {
                owner = p->Combat().m_modSpellHitChance;
                if (Pet* own = p->GetPet())
                {
                    pet = own->Combat().m_modSpellHitChance;
                    share = Combat::OwnerShareOf(*own);
                }
            }
            const Combat::HitCaps caps = Combat::BossHitCaps();
            const float wantShare = m_capped ? caps.spell : Combat::InheritedHit(owner, caps.spell, caps.spell);
            const int32 wantExpertise = m_capped ? 650 : Combat::InheritedExpertise(owner, caps.spell);
            char buf[160];
            snprintf(buf, sizeof(buf), "misses=%u/%u,owner=%.0f,pet=%.0f,share=%.2f/%d", missed, seen, owner, pet, share.spell, share.expertise);
            const bool ownerOk = m_capped ? owner == 100.0f : (owner > 0.0f && owner < caps.spell);
            const bool shareOk = std::fabs(share.spell - wantShare) < 0.005f && share.expertise == wantExpertise;
            const bool ok = seen == kCasts && (!m_capped || missed == 0) && ownerOk && pet == 0.0f && shareOk;
            return (ok ? "OK(" : "BUG(") + std::string(buf) + ")";
        }

    private:
        static constexpr uint32 kCasts = 20;
        static constexpr uint32 kWaterbolt = 31707;
        static constexpr uint32 kDontMiss = 73411;
        static constexpr uint32 kWaterElemental = 510;
        static constexpr uint32 kTargetLevel = 88;
        static constexpr int32 kHitRating = 820;
        static constexpr uint32 kPetCastEveryMs = 3000;
        static constexpr uint32 kPetCastReadMs = 2900;

        bool m_capped;
    };

    void RegisterMageIceLanceScenarios(Runner& r)
    {
        r.Register(new MageFrostIceLance());
        r.Register(new MageFrostPetOwnerHit());
        r.Register(new MageFrostPetOwnerHit("mage-pet-owner-hit-uncapped", 946, false));
    }
}
