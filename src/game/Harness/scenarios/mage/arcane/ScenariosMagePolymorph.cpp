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
 * @file ScenariosMagePolymorph.cpp
 * @brief Scenarios mirroring `spells/classes/mage/arcane/Polymorph.cpp`: MageArcaneImprovedPolymorph (1105),
 * MageArcanePolymorphGlyph (1115), MagePolymorphDamage (1025), MageArcanePolymorphBreakAi (1472),
 * MageArcanePolymorphGlyphGround (1476).
 */

namespace Harness
{
    using namespace MageScenarios;

    /**
     * S1105 `mage-arcane-improved-polymorph`: Improved Polymorph (11210 and 12592, ranks 1 and 2 of 2) on a staged
     * Arcane mage. When damage breaks his Polymorph (118), the Camel it held is stunned, for 1.5 s by the first rank
     * (83046) and for 3 s by the second (83047), and marked for 10 s by Improved Polymorph Marker (87515); a break
     * while the Camel holds the marker stuns nothing; a Polymorph that runs out, is dispelled or is removed by the
     * plain call stuns nothing and marks nothing. Staged with Improved Counterspell 1, an Arcane talent that touches
     * none of these spells, so the stage learns the Arcane tree's spells; Polymorph, Fire Blast (2136) and Improved
     * Polymorph 1 learned through Player::learnSpell, as the stage learns its spells (the talent stands on the fourth
     * row, which asks for points this stage does not spend); Improved Polymorph 2 learned at step 3. Once staged, his
     * Offensive State (79684) and Mana Adept (76547) are taken off. Three Camels stand ten yards ahead: A (the first),
     * B and C; each takes him as its victim at the first step, so a Polymorph that ends sends it after him and not
     * home, where it would evade the next cast. Before each cast he takes Precision (13843), so nothing misses, and the
     * crit aura at -100. Each Fire Blast first takes its cooldown off him by call; its hit lands within its cast.
     * Steps, kEveryMs apart unless named:
     *  1. Polymorph at A;  2. Fire Blast at A;  3. a wait at A, kShortMs before the next step: he learns rank 2;
     *  4. Polymorph at B;  5. Fire Blast at B;  6. Polymorph at B;  7. Fire Blast at B, inside the marker's 10 s;
     *  8. Polymorph at C;  9. a wait at C, kShortMs before the next step: his Polymorph's time on C set to 0, so C
     *     removes it as run out at its next update;
     * 10. Polymorph at C; 11. his Polymorph dispelled off C (UnitAuras::RemoveAuraHolderDueToSpellByDispel), kShortMs before
     *     the next step;
     * 12. Polymorph at C; 13. his Polymorph taken off C by the plain call (UnitAuras::RemoveAurasDueToSpell), kShortMs
     *     before the next step;
     * 14. Polymorph at C; 15. Fire Blast at C.
     * Right after each step acts and at its read, the scenario keeps whether the step's Camel holds his Polymorph,
     * which of 83046 and 83047 it holds with that holder's full duration, and the time its 87515 has left and its full
     * duration.
     *
     * `polymorph`: `rank1=<2>,rank2=<5>,again=<7>,expire=<9>,dispel=<11>,remove=<13>,after=<15>,landed=<n>/7`, by step
     * number, each `<Polymorph>/<stun>/<marker>`: `gone` or `held`; `83046@<ms>`, `83047@<ms>` or `none`; `87515@<ms>`
     * for a marker with its full time left, `kept` for one with less, `none`. A Fire Blast, the dispel and the removal
     * are read right after they act, the run-out at its read; `landed` counts the Polymorph casts whose Camel holds
     * his Polymorph at their read. OK when rank1 is gone/83046@1500/87515@10000, rank2 and after
     * gone/83047@3000/87515@10000, again gone/none/kept, expire, dispel and remove gone/none/none, and landed 7/7.
     */
    class MageArcaneImprovedPolymorph : public MageProcScenario
    {
    public:
        MageArcaneImprovedPolymorph() : MageProcScenario("mage-arcane-improved-polymorph", 1105, "polymorph") {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override { return { { 9166, 0 } }; }
        std::vector<uint32> Spells() const override { return { kPolymorph, kFireBlast, kRankOne }; }
        std::vector<uint32> SpellsLearnedLater() const override { return { kRankTwo }; }
        uint32 CasterAura() const override { return kPrecision; }
        int32 NonCritAuraPoints() const override { return -100; }
        uint32 TargetCount() const override { return 3; }
        uint32 CastEveryMs() const override { return kEveryMs; }
        uint32 CastReadMs() const override { return kReadMs; }

        void AfterStage(Player& p) override
        {
            for (uint32 spell : { kOffensiveState, kManaAdept })
            {
                const bool held = p.Auras().HasAura(spell);
                p.Auras().RemoveAurasDueToSpell(spell);
                m_rec.Note("his " + U(spell) + (held ? " taken off" : " was not on him"));
            }
            m_rec.Note("his " + U(kRankOne) + (p.Auras().HasAura(kRankOne) ? " on him" : " not on him") + "; " + U(kRankTwo) +
                       (p.Auras().HasAura(kRankTwo) ? " on him" : " not on him"));
        }

        std::vector<Step> Steps() const override
        {
            return { PolymorphAt(kCamelA), BlastAt(kCamelA), Aimed(Wait(kShortMs), kCamelA),
                     PolymorphAt(kCamelB), BlastAt(kCamelB), PolymorphAt(kCamelB), BlastAt(kCamelB),
                     PolymorphAt(kCamelC), Aimed(Wait(kShortMs), kCamelC),
                     PolymorphAt(kCamelC), Aimed(Removal(kPolymorph, AURA_REMOVE_BY_DISPEL, kShortMs), kCamelC),
                     PolymorphAt(kCamelC), Aimed(Removal(kPolymorph, AURA_REMOVE_BY_DEFAULT, kShortMs), kCamelC),
                     PolymorphAt(kCamelC), BlastAt(kCamelC) };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return {
                // 118: 49 fields, fnv ffbe2272
                { 118, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 56 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 16372 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 2136: 26 fields, fnv 30ec504c
                { 2136, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 23 }, { "eff0.EffectBonusCoefficient", 1054582243 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 9 }, { "eff0.EffectRealPointsPerLevel", 1058642330 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 11210: 26 fields, fnv 3507e48b
                { 11210, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1500 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 64 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 12592: 26 fields, fnv fa6c88f6
                { 12592, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 64 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 83046: 26 fields, fnv 296931cd
                { 83046, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 83047: 26 fields, fnv 296931cd
                { 83047, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 87515: 26 fields, fnv ba87eed9
                { 87515, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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
            if (!atRead)
            {
                Act(st, k, p, target);
            }
            std::map<std::string, int64>& reads = st.seen[k].reads;
            const std::string at = atRead ? "" : "act.";
            SpellAuraHolder const* polymorph = target->Auras().GetSpellAuraHolder(kPolymorph, p->GetObjectGuid());
            SpellAuraHolder const* stunOne = target->Auras().GetSpellAuraHolder(kStunOne);
            SpellAuraHolder const* stunTwo = target->Auras().GetSpellAuraHolder(kStunTwo);
            SpellAuraHolder const* stun = stunTwo ? stunTwo : stunOne;
            SpellAuraHolder const* marker = target->Auras().GetSpellAuraHolder(kMarker);
            reads[at + "polymorph"] = polymorph ? 1 : 0;
            reads[at + "stun"] = stun ? int64(stun->GetId()) : 0;
            reads[at + "stunMax"] = stun ? int64(stun->GetAuraMaxDuration()) : -1;
            reads[at + "marker"] = marker ? int64(marker->GetAuraDuration()) : -1;
            reads[at + "markerMax"] = marker ? int64(marker->GetAuraMaxDuration()) : -1;
            const std::string stunText = stun ? U(stun->GetId()) + " for " + std::to_string(reads[at + "stunMax"]) +
                                                    " ms"
                                              : std::string("no stun");
            const std::string markerText = marker ? std::to_string(reads[at + "marker"]) + " of " +
                                                    std::to_string(reads[at + "markerMax"]) + " ms left"
                                                  : std::string("none");
            m_rec.Note(std::string(atRead ? "at the read" : "right after the step acts") + ": his " + U(kPolymorph) +
                       " on the Camel " + (polymorph ? "held" : "gone") + "; " + stunText + "; " + U(kMarker) + " " +
                       markerText);
        }

        std::string Own(St const& st) const override
        {
            if (st.steps.size() != kSteps)
            {
                return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
            }
            const std::string rank1 = State(st, kBlastA, "act.");
            const std::string rank2 = State(st, kBlastB, "act.");
            const std::string again = State(st, kAgainB, "act.");
            const std::string expire = State(st, kExpireStep, "");
            const std::string dispel = State(st, kDispelStep, "act.");
            const std::string remove = State(st, kRemoveStep, "act.");
            const std::string after = State(st, kBlastC, "act.");
            uint32 landed = 0;
            uint32 casts = 0;
            for (uint32 k = 0; k < st.steps.size(); ++k)
            {
                if (st.steps[k].spell == kPolymorph && IsCast(st.steps[k]))
                {
                    ++casts;
                    landed += Kept(st, k, "polymorph") == 1 ? 1 : 0;
                }
            }
            const bool ok = rank1 == "gone/83046@1500/87515@10000" && rank2 == "gone/83047@3000/87515@10000" &&
                            again == "gone/none/kept" && expire == "gone/none/none" && dispel == "gone/none/none" &&
                            remove == "gone/none/none" && after == "gone/83047@3000/87515@10000" && landed == casts &&
                            casts == 7;
            return (ok ? "OK(" : "BUG(") + std::string("rank1=") + rank1 + ",rank2=" + rank2 + ",again=" + again +
                   ",expire=" + expire + ",dispel=" + dispel + ",remove=" + remove + ",after=" + after + ",landed=" +
                   U(landed) + "/" + U(casts) + "; each: his Polymorph on the step's Camel, the stun it holds with " +
                   "its full duration, the marker with its full duration when it has all of it left or kept when " +
                   "less; a Fire Blast, the dispel and the removal right after they act, the run-out at its read)";
        }

    private:
        static constexpr uint32 kPolymorph = 118;
        static constexpr uint32 kFireBlast = 2136;
        static constexpr uint32 kRankOne = 11210;
        static constexpr uint32 kRankTwo = 12592;
        static constexpr uint32 kStunOne = 83046;
        static constexpr uint32 kStunTwo = 83047;
        static constexpr uint32 kMarker = 87515;
        static constexpr uint32 kOffensiveState = 79684;
        static constexpr uint32 kManaAdept = 76547;
        static constexpr uint32 kPrecision = 13843;
        static constexpr uint32 kEveryMs = 2400;
        static constexpr uint32 kReadMs = 2200;
        static constexpr uint32 kShortMs = 600;
        static constexpr uint32 kCamelA = 0;
        static constexpr uint32 kCamelB = 1;
        static constexpr uint32 kCamelC = 2;
        static constexpr uint32 kBlastA = 1;
        static constexpr uint32 kLearnStep = 2;
        static constexpr uint32 kBlastB = 4;
        static constexpr uint32 kAgainB = 6;
        static constexpr uint32 kExpireStep = 8;
        static constexpr uint32 kDispelStep = 10;
        static constexpr uint32 kRemoveStep = 12;
        static constexpr uint32 kBlastC = 14;
        static constexpr size_t kSteps = 15;

        /// `step` aimed at the Camel of index `camel`.
        static Step Aimed(Step step, uint32 camel)
        {
            step.target = camel;
            return step;
        }

        /// His Polymorph at the Camel of index `camel`.
        static Step PolymorphAt(uint32 camel)
        {
            return AuraCastAt(kPolymorph, camel, 0);
        }

        /// His Fire Blast at the Camel of index `camel`, its cooldown taken off him by call first; no crit.
        static Step BlastAt(uint32 camel)
        {
            Step step = Aimed(Cast(kFireBlast, false), camel);
            step.clearCooldown = true;
            return step;
        }

        /// A read ReadOwn kept for step k; -1 when it kept none of that name.
        static int64 Kept(St const& st, uint32 k, std::string const& name)
        {
            std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
            return i == st.seen[k].reads.end() ? -1 : i->second;
        }

        /// Step k's `<Polymorph>/<stun>/<marker>` from the reads kept under `at` ("act." right after it acted, "" at
        /// its read).
        static std::string State(St const& st, uint32 k, std::string const& at)
        {
            const int64 polymorph = Kept(st, k, at + "polymorph");
            const int64 stun = Kept(st, k, at + "stun");
            const int64 marker = Kept(st, k, at + "marker");
            const int64 markerMax = Kept(st, k, at + "markerMax");
            const std::string polymorphText = polymorph < 0 ? "?" : polymorph ? "held" : "gone";
            const int64 stunMax = Kept(st, k, at + "stunMax");
            const std::string stunText = stun > 0 ? std::to_string(stun) + "@" + std::to_string(stunMax)
                                                  : std::string("none");
            const std::string markerText = marker < 0 ? std::string("none")
                                         : marker == markerMax ? U(kMarker) + "@" + std::to_string(markerMax)
                                                               : std::string("kept");
            return polymorphText + "/" + stunText + "/" + markerText;
        }

        /// What step k does besides the base's step, right after it acts: every Camel takes him as its victim at the
        /// first step, he learns Improved Polymorph 2 at the learn step, and his Polymorph's time on C is set to 0 at
        /// the run-out step.
        void Act(St& st, uint32 k, Player* p, Creature* target)
        {
            if (k == 0)
            {
                for (ObjectGuid const& guid : st.targets)
                {
                    if (Creature* camel = Get(guid))
                    {
                        const bool attacking = camel->Combat().Attack(p, false);
                        m_rec.Note(std::string("a Camel takes him as its victim: ") +
                                   (attacking ? "it does" : "refused"));
                    }
                }
            }
            else if (k == kLearnStep)
            {
                p->learnSpell(kRankTwo, false);
                m_rec.Note("he learns " + U(kRankTwo) + (p->HasSpell(kRankTwo) ? " (known, " : " (unknown, ") +
                           (p->Auras().HasAura(kRankTwo) ? "its aura on him); " : "no aura); ") + U(kRankOne) +
                           (p->Auras().HasAura(kRankOne) ? " still on him" : " no longer on him"));
            }
            else if (k == kExpireStep)
            {
                SpellAuraHolder* polymorph = target->Auras().GetSpellAuraHolder(kPolymorph, p->GetObjectGuid());
                if (polymorph)
                {
                    polymorph->SetAuraDuration(0);
                }
                m_rec.Note(std::string("his ") + U(kPolymorph) + " on the Camel " +
                           (polymorph ? "set to 0 ms left: it runs out at the Camel's next update" : "not found"));
            }
        }
    };

    /**
     * S1115 `mage-arcane-polymorph-glyph`: Glyph of Polymorph (56375) on a staged Arcane mage: his Polymorph (118) also
     * takes every damage over time effect off its target as it lands, whoever cast the effect, so the target's next
     * tick time passes and the Polymorph holds. Without the glyph the damage over time effects stay, and their first
     * tick after the Polymorph lands breaks it. Staged with Improved Counterspell 1, an Arcane talent that touches none
     * of these spells, so the stage learns the Arcane tree's spells; Polymorph and Living Bomb (44457, 3 s ticks)
     * learned through Player::learnSpell, as the stage learns its spells. Once staged, his Offensive State (79684) and
     * Mana Adept (76547) are taken off. Three Camels stand ten yards ahead: A (the first), B and C; C is the other
     * caster: Blaze (16898, a creature's damage over time, 3 s ticks) is put on A and on B with C as its caster, as
     * PutReadyAura puts it. Before each cast he takes Precision (13843), so nothing misses, and the crit aura at -100.
     * Steps, kEveryMs apart unless named:
     *  1. Living Bomb at A; right after it, A and B take him as their victim, so a Polymorph that ends sends the Camel
     *     after him and not home, where it would evade, and Blaze is put on A;
     *  2. Polymorph at A, kHoldMs before the next step: it lands after the first tick of both effects and is read
     *     before the second;
     *  3. a wait at A, kShortMs before the next step, read after the second tick's time; at its read both effects are
     *     taken off A by call;
     *  4. Glyph of Polymorph cast at himself, triggered, as GlyphMgr::ApplyGlyph casts it;
     *  5. Living Bomb at B; right after it, Blaze is put on B;
     *  6. Polymorph at B, kHoldMs before the next step, timed as at A;
     *  7. a wait at B, kShortMs before the next step, read after the second tick's time; at its read whatever is left
     *     of both effects is taken off B by call.
     * At each read the scenario keeps whether the step's Camel holds his Polymorph, his Living Bomb and C's Blaze, and
     * whether he holds the glyph.
     *
     * `polymorphGlyph`: `bare=<1>:<2>:<3>,glyph=<5>:<6>:<7>,glyphOn=<2>/<6>`, by step number: `<1>` and `<5>` are
     * `<Living Bomb>/<Blaze>`, the others `<Polymorph>/<Living Bomb>/<Blaze>`, each `held` or `gone`; `glyphOn` 1 when
     * he holds the glyph at that step's read, else 0. OK when bare is held/held:held/held/held:gone/held/held, glyph
     * held/held:held/gone/gone:held/gone/gone and glyphOn 0/1.
     */
    class MageArcanePolymorphGlyph : public MageProcScenario
    {
    public:
        MageArcanePolymorphGlyph() : MageProcScenario("mage-arcane-polymorph-glyph", 1115, "polymorphGlyph") {}

    protected:
        /// For the scenario that stages him as 1115 does (1476).
        MageArcanePolymorphGlyph(char const* name, int order, char const* ownCategory)
            : MageProcScenario(name, order, ownCategory) {}

        std::vector<std::pair<uint32, uint32> > Talents() const override { return { { 9166, 0 } }; }
        std::vector<uint32> Spells() const override { return { kPolymorph, kLivingBomb }; }
        uint32 CasterAura() const override { return kPrecision; }
        int32 NonCritAuraPoints() const override { return -100; }
        uint32 TargetCount() const override { return 3; }
        uint32 CastEveryMs() const override { return kEveryMs; }
        uint32 CastReadMs() const override { return kReadMs; }

        void AfterStage(Player& p) override
        {
            for (uint32 spell : { kOffensiveState, kManaAdept })
            {
                const bool held = p.Auras().HasAura(spell);
                p.Auras().RemoveAurasDueToSpell(spell);
                m_rec.Note("his " + U(spell) + (held ? " taken off" : " was not on him"));
            }
            m_rec.Note("his " + U(kGlyph) + (p.Auras().HasAura(kGlyph) ? " on him" : " not on him"));
        }

        std::vector<Step> Steps() const override
        {
            return { AuraCastAt(kLivingBomb, kCamelA, 0), AuraCastAt(kPolymorph, kCamelA, kHoldMs),
                     Aimed(Wait(kShortMs), kCamelA), SelfAura(kGlyph),
                     AuraCastAt(kLivingBomb, kCamelB, 0), AuraCastAt(kPolymorph, kCamelB, kHoldMs),
                     Aimed(Wait(kShortMs), kCamelB) };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return {
                // 118: 49 fields, fnv ffbe2272
                { 118, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 56 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 16372 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 44457: 49 fields, fnv 87d07253
                { 44457, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 153 }, { "eff0.EffectBonusCoefficient", 1048844435 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 12582935 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 44461 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 16898: 26 fields, fnv 40ccdc35
                { 16898, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 56375: 26 fields, fnv 93ec9d0f
                { 56375, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 8796093022208 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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
            Creature* other = st.targets.size() > kCamelC ? Get(st.targets[kCamelC]) : NULL;
            if (!atRead)
            {
                Act(st, k, p, target, other);
                return;
            }
            std::map<std::string, int64>& reads = st.seen[k].reads;
            const bool polymorph = target->Auras().GetSpellAuraHolder(kPolymorph, p->GetObjectGuid()) != NULL;
            const bool bomb = target->Auras().GetSpellAuraHolder(kLivingBomb, p->GetObjectGuid()) != NULL;
            const bool blaze = other && target->Auras().GetSpellAuraHolder(kBlaze, other->GetObjectGuid()) != NULL;
            reads["polymorph"] = polymorph ? 1 : 0;
            reads["bomb"] = bomb ? 1 : 0;
            reads["blaze"] = blaze ? 1 : 0;
            reads["glyph"] = p->Auras().HasAura(kGlyph) ? 1 : 0;
            m_rec.Note("at the read: his " + U(kPolymorph) + " on the Camel " + (polymorph ? "held" : "gone") +
                       "; his " + U(kLivingBomb) + " " + (bomb ? "held" : "gone") + "; the other Camel's " +
                       U(kBlaze) + " " + (blaze ? "held" : "gone") + "; his " + U(kGlyph) +
                       (reads["glyph"] ? " on him" : " not on him"));
            if (k == kWaitA || k == kWaitB)
            {
                target->Auras().RemoveAurasDueToSpell(kLivingBomb);
                target->Auras().RemoveAurasDueToSpell(kBlaze);
                m_rec.Note(U(kLivingBomb) + " and " + U(kBlaze) + " taken off the Camel by call: " +
                           HolderOf(target, kLivingBomb) + ", " + HolderOf(target, kBlaze));
            }
        }

        std::string Own(St const& st) const override
        {
            if (st.steps.size() != kSteps)
            {
                return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
            }
            const std::string bare = Effects(st, kBombA) + ":" + State(st, kPolymorphA) + ":" + State(st, kWaitA);
            const std::string glyph = Effects(st, kBombB) + ":" + State(st, kPolymorphB) + ":" + State(st, kWaitB);
            const std::string glyphOn = std::to_string(Kept(st, kPolymorphA, "glyph")) + "/" +
                                        std::to_string(Kept(st, kPolymorphB, "glyph"));
            const bool ok = bare == "held/held:held/held/held:gone/held/held" &&
                            glyph == "held/held:held/gone/gone:held/gone/gone" && glyphOn == "0/1";
            return (ok ? "OK(" : "BUG(") + std::string("bare=") + bare + ",glyph=" + glyph + ",glyphOn=" + glyphOn +
                   "; each Camel: his Living Bomb and the other Camel's Blaze at the bomb's read, then his "
                   "Polymorph, his Living Bomb and Blaze at the Polymorph's read, before the second tick's time, "
                   "and at the wait's read, after it)";
        }

    protected:
        static constexpr uint32 kPolymorph = 118;
        static constexpr uint32 kLivingBomb = 44457;
        static constexpr uint32 kBlaze = 16898;
        static constexpr uint32 kGlyph = 56375;
        static constexpr uint32 kOffensiveState = 79684;
        static constexpr uint32 kManaAdept = 76547;
        static constexpr uint32 kPrecision = 13843;
        static constexpr uint32 kEveryMs = 2400;
        static constexpr uint32 kReadMs = 2200;
        static constexpr uint32 kHoldMs = 4500;
        static constexpr uint32 kShortMs = 600;
        static constexpr int32 kBlazeMs = 30000;
        static constexpr uint32 kCamelA = 0;
        static constexpr uint32 kCamelB = 1;
        static constexpr uint32 kCamelC = 2;
        static constexpr uint32 kBombA = 0;
        static constexpr uint32 kPolymorphA = 1;
        static constexpr uint32 kWaitA = 2;
        static constexpr uint32 kBombB = 4;
        static constexpr uint32 kPolymorphB = 5;
        static constexpr uint32 kWaitB = 6;
        static constexpr size_t kSteps = 7;

        /// `step` aimed at the Camel of index `camel`.
        static Step Aimed(Step step, uint32 camel)
        {
            step.target = camel;
            return step;
        }

        /// A read ReadOwn kept for step k; -1 when it kept none of that name.
        static int64 Kept(St const& st, uint32 k, std::string const& name)
        {
            std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
            return i == st.seen[k].reads.end() ? -1 : i->second;
        }

        /// `held`, `gone`, or `?` when step k kept no read of that name.
        static std::string Held(St const& st, uint32 k, std::string const& name)
        {
            const int64 value = Kept(st, k, name);
            return value < 0 ? "?" : value ? "held" : "gone";
        }

        /// Step k's `<Living Bomb>/<Blaze>`.
        static std::string Effects(St const& st, uint32 k)
        {
            return Held(st, k, "bomb") + "/" + Held(st, k, "blaze");
        }

        /// Step k's `<Polymorph>/<Living Bomb>/<Blaze>`.
        static std::string State(St const& st, uint32 k)
        {
            return Held(st, k, "polymorph") + "/" + Effects(st, k);
        }

        /// What step k does besides the base's step, right after it acts: at Living Bomb at A, A and B take him as
        /// their victim and Blaze is put on A with C as its caster; at Living Bomb at B, Blaze is put on B.
        void Act(St& st, uint32 k, Player* p, Creature* target, Creature* other)
        {
            if (k == kBombA)
            {
                for (uint32 camel : { kCamelA, kCamelB })
                {
                    if (Creature* victim = Get(st.targets[camel]))
                    {
                        const bool attacking = victim->Combat().Attack(p, false);
                        m_rec.Note(std::string("a Camel takes him as its victim: ") +
                                   (attacking ? "it does" : "refused"));
                    }
                }
            }
            if ((k == kBombA || k == kBombB) && other)
            {
                PutReadyAura(target, kBlaze, kBlazeMs, other);
                m_rec.Note(U(kBlaze) + " put on the Camel with the other Camel as its caster: " +
                           HolderOf(target, kBlaze) + "; his " + U(kLivingBomb) + " on it: " +
                           HolderOf(target, kLivingBomb));
            }
        }
    };

    /**
     * S1025 `mage-polymorph-damage`: Polymorph (118) and Wyvern Sting (19386) on the Camel break on any damage that
     * gets through, a direct hit or a periodic tick, and not on reactive damage, a heal or a hit the absorbs take
     * whole; a broken Wyvern Sting of his casts its damage over time (24131); Hex (51514) breaks on a chance per hit. A
     * Fire mage staged as MageFireProofScenario stages him, with Polymorph, Fireball (133), Living Bomb (44457) and
     * Molten Armor (30482) learned and Precision on him before each cast; no cast crits. Power Word: Shield (17),
     * Wyvern Sting and Hex are put on the Camel as PutReadyAura puts them, the shield at kShieldAmount and the Wyvern
     * Sting with him as its caster. Steps:
     *  1. Molten Armor cast at himself; the Camel takes him as its victim, so a confuse that ends sends it after him
     *     and not home, where it would evade the next cast;
     *  2.-3. Polymorph at the Camel; a Fireball at it;
     *  4.-7. Polymorph; Living Bomb at the sheep; a wait read before the bomb's first tick, and one read after it, at
     *     whose read the bomb is taken off the Camel;
     *  8.-10. Polymorph; Molten Armor's hit (34913) cast at the Camel by call as the armor's proc casts it; a Fireball;
     *  11.-14. Polymorph; the shield put on the Camel; a Fireball, which the shield takes whole; kSwings melee swings
     *     of his at the Camel by call (UnitCombat::AttackerStateUpdate), which the shield takes whole too;
     *  15. the sheep's side of the proc call a Flash Heal (2061) of kHealAmount on it makes
     *     (Spell::DoAllEffectOnTarget: UnitAuras::ProcDamageAndSpell with the taken-positive-spell flag);
     *  16.-17. Polymorph and the shield taken off the Camel and Wyvern Sting put on; a Fireball, at whose read the
     *     damage over time is taken off the Camel;
     *  18. kHexHits times: Hex put on the Camel when it does not hold it, then the proc call a Living Bomb tick of
     *     a tick of half of 8% of the Camel's maximum health (read at the act) makes (Aura::PeriodicTick:
     *     UnitAuras::ProcDamageAndSpell with the periodic and damage-taken flags), Hex's age set to kAgeMs by call (the
     *     holder's duration cut, its maximum kept) before each call: Hex breaks by a chance of the hit's damage over
     *     8% of the holder's maximum health, and not in its first half second (the retail 4.3.4 sniff, build 15595),
     *     so each call breaks it at one in two.
     *
     * `polymorphDamage`: `direct=<118 after the Fireball>,tick=<118 before the tick>/<after it>,armor=<118 after
     * 34913>/<after the Fireball>,absorbed=<118 after the absorbed Fireball>/<after the absorbed swings>,heal=<118
     * after the heal>,sting=<19386 after the Fireball>,wakeUp=<24131 after it>,hex=<hits that took Hex off>/<hits>`, 1
     * for held and 0 for gone. OK when each Polymorph and the Wyvern Sting landed, the values read
     * `direct=0,tick=1/0,armor=1/0,absorbed=1/1,heal=1,sting=0,wakeUp=1`, the shield fell by the Fireball and by at
     * least one swing while the Camel's health did not fall, and Hex went on at least one hit and stayed on at least
     * one (a chance of one in two a hit: forty hits all one way happen once in a trillion). Master breaks Hex by the
     * hit over 25 x 85 - 150 = 1975, which a 3100 tick always passes: every hit breaks it and the line reads BUG.
     */
    class MagePolymorphDamage : public MageFireProofScenario
    {
    public:
        MagePolymorphDamage() : MageFireProofScenario("mage-polymorph-damage", 1025, "polymorphDamage") {}

    protected:
        std::vector<uint32> Spells() const override { return { kPolymorph, kFireball, kLivingBomb, kMoltenArmor }; }
        uint32 CasterAura() const override { return kPrecision; }
        uint32 Watched() const override { return kPolymorph; }
        bool WatchedOnTarget() const override { return true; }
        bool NotesBeforeStep() const override { return true; }

        std::vector<Step> Steps() const override
        {
            return { AuraCast(kMoltenArmor, 0),
                     AuraCast(kPolymorph, 0), Cast(kFireball, false),
                     AuraCast(kPolymorph, 0), AuraCast(kLivingBomb, kBombEveryMs), Wait(kBeforeTickEveryMs),
                     Wait(kSwingEveryMs),
                     AuraCast(kPolymorph, 0), Wait(kSwingEveryMs), Cast(kFireball, false),
                     AuraCast(kPolymorph, 0), Wait(kSwingEveryMs), Cast(kFireball, false), Wait(kSwingEveryMs),
                     Wait(kSwingEveryMs), Wait(kSwingEveryMs), Cast(kFireball, false),
                     Wait(kSwingEveryMs) };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return ProofPrints({
                // 118: 49 fields, fnv ffbe2272
                { 118, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 56 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 16372 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 133: 26 fields, fnv 81dba6e7
                { 133, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 13 }, { "eff0.EffectBonusCoefficient", 1067332927 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 9 }, { "eff0.EffectRealPointsPerLevel", 1058642330 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 44457: 49 fields, fnv 87d07253
                { 44457, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 153 }, { "eff0.EffectBonusCoefficient", 1048844435 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 12582935 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 44461 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 30482: 72 fields, fnv 920fa0aa
                { 30482, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 34913 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 197 }, { "eff1.EffectBasePoints", -5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 57 }, { "eff2.EffectBasePoints", 3 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 1792 }, { "eff2.EffectMiscValue_1", 4 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 34913: 26 fields, fnv aa3af5ec
                { 34913, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 75 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 17: 26 fields, fnv bff13de9
                { 17, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 19386: 26 fields, fnv 0a8cca4e
                { 19386, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 10 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 51514: 72 fields, fnv e2d49f1b
                { 51514, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 56 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 13321 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 60 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 260 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 754 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                // 2061: 26 fields, fnv b42e3764
                { 2061, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectBonusCoefficient", 1060739482 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.EffectRealPointsPerLevel", 1072902963 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 24131: 26 fields, fnv f85d4807
                { 24131, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
        }

        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
        {
            Seen& seen = st.seen[k];
            if (atRead)
            {
                seen.reads["poly"] = target->Auras().HasAura(kPolymorph) ? 1 : 0;
                seen.reads["sting"] = target->Auras().HasAura(kWyvernSting) ? 1 : 0;
                seen.reads["wakeUp"] = target->Auras().HasAura(kWyvernStingDot) ? 1 : 0;
                seen.reads["shield"] = ShieldLeft(target);
                seen.reads["health"] = target->GetHealth();
                if (k == kAfterTickStep)
                {
                    target->Auras().RemoveAurasDueToSpell(kLivingBomb);
                    m_rec.Note(U(kLivingBomb) + " taken off the Camel: " + HolderOf(target, kLivingBomb));
                }
                else if (k == kStingHit)
                {
                    m_rec.Note(U(kWyvernStingDot) + " on the Camel: " + HolderOf(target, kWyvernStingDot) +
                               "; taken off it");
                    target->Auras().RemoveAurasDueToSpell(kWyvernStingDot);
                }
                return;
            }
            seen.reads["healthBefore"] = target->GetHealth();
            seen.reads["shieldBefore"] = ShieldLeft(target);
            if (k == 0)
            {
                // a creature with no victim runs home when its confuse ends, and evades every spell on the way
                // (Unit::SetConfused, Creature::IsInEvadeMode); the silenced Camel takes the mage as its victim, as
                // a creature fighting him has him
                const bool attacking = target->Combat().Attack(p, false);
                m_rec.Note(std::string("the Camel takes him as its victim: ") + (attacking ? "it does" : "refused"));
            }
            else if (k == kStrikeStep)
            {
                p->CastSpell(target, kMoltenArmorHit, true, NULL, p->Auras().GetAura(kMoltenArmor, EFFECT_INDEX_0));
                m_rec.Note(U(kMoltenArmorHit) + " cast at the Camel by call; " + U(kPolymorph) + " on it: " +
                           HolderOf(target, kPolymorph));
            }
            else if (k == kShieldStep)
            {
                PutReadyAura(target, kShield, kAuraMs);
                if (Aura* shield = target->Auras().GetAura(kShield, EFFECT_INDEX_0))
                {
                    shield->GetModifier()->m_amount = kShieldAmount;
                }
                m_rec.Note(U(kShield) + " put on the Camel: " + HolderOf(target, kShield) + ", absorbing " +
                           std::to_string(ShieldLeft(target)));
            }
            else if (k == kSwingStep)
            {
                uint32 taken = 0;
                // Precision's melee hit counts only with a weapon of its classes, and his staff is none: the swings are
                // made with its 6 percent all the same, so that they roll and draw as with a fitting weapon
                const float hitAsStaged = p->Combat().m_modMeleeHitChance;
                p->Combat().m_modMeleeHitChance = kPrecisionMeleeHit + p->GetRatingBonusValue(CR_HIT_MELEE);
                for (uint32 i = 0; i < kSwings; ++i)
                {
                    const int64 before = ShieldLeft(target);
                    p->Combat().AttackerStateUpdate(target);
                    taken += ShieldLeft(target) < before ? 1 : 0;
                }
                p->Combat().m_modMeleeHitChance = hitAsStaged;
                seen.reads["swingsTaken"] = taken;
                seen.reads["healthAfterSwings"] = target->GetHealth();
                m_rec.Note("his " + U(kSwings) + " swings at the Camel: the shield took " + U(taken) + ", " +
                           std::to_string(ShieldLeft(target)) + " left; " + U(kPolymorph) + " on it: " +
                           HolderOf(target, kPolymorph));
            }
            else if (k == kHealStep)
            {
                p->Auras().ProcDamageAndSpell(target, PROC_FLAG_NONE, PROC_FLAG_TAKEN_POSITIVE_SPELL, PROC_EX_NORMAL_HIT,
                                      kHealAmount, BASE_ATTACK, sSpellStore.LookupEntry(kFlashHeal));
                m_rec.Note("the sheep's proc of a heal of " + U(kHealAmount) + " by call; " + U(kPolymorph) +
                           " on it: " + HolderOf(target, kPolymorph));
            }
            else if (k == kStingStep)
            {
                target->Auras().RemoveAurasDueToSpell(kPolymorph);
                target->Auras().RemoveAurasDueToSpell(kShield);
                PutReadyAura(target, kWyvernSting, kAuraMs, p);
                seen.reads["stingPut"] = target->Auras().HasAura(kWyvernSting) ? 1 : 0;
                m_rec.Note(U(kPolymorph) + " and " + U(kShield) + " taken off the Camel; " + U(kWyvernSting) +
                           " put on it: " + HolderOf(target, kWyvernSting));
            }
            else if (k == kHexStep)
            {
                SpellEntry const* bomb = sSpellStore.LookupEntry(kLivingBomb);
                const uint32 tickDamage = target->GetMaxHealth() * 8 / 100 / 2;
                uint32 broke = 0;
                for (uint32 i = 0; i < kHexHits; ++i)
                {
                    if (!target->Auras().HasAura(kHex))
                    {
                        PutReadyAura(target, kHex, kAuraMs);
                    }
                    if (SpellAuraHolder* hex = target->Auras().GetSpellAuraHolder(kHex))
                    {
                        hex->SetAuraDuration(hex->GetAuraMaxDuration() - kAgeMs);
                    }
                    p->Auras().ProcDamageAndSpell(target, PROC_FLAG_ON_DO_PERIODIC,
                                          PROC_FLAG_ON_TAKE_PERIODIC | PROC_FLAG_TAKEN_ANY_DAMAGE, PROC_EX_NORMAL_HIT,
                                          tickDamage, BASE_ATTACK, bomb);
                    broke += target->Auras().HasAura(kHex) ? 0 : 1;
                }
                seen.reads["hexBroke"] = broke;
                m_rec.Note(U(kHexHits) + " tick procs of " + U(tickDamage) + " (the Camel's maximum health " +
                           U(target->GetMaxHealth()) + ", Hex aged " + std::to_string(kAgeMs) + " ms, a break chance of " +
                           std::to_string(int(100.0f * float(tickDamage) / (0.08f * float(target->GetMaxHealth())) + 0.5f)) +
                           "% a tick) at the Camel under " + U(kHex) + ": it went on " + U(broke));
            }
        }

        std::string Own(St const& st) const override
        {
            const uint32 polymorphs[] = { kFirstPoly, kTickPoly, kStrikePoly, kAbsorbPoly };
            bool landed = Kept(st, kStingStep, "stingPut") == 1;
            for (uint32 k : polymorphs)
            {
                landed = landed && Kept(st, k, "poly") == 1;
            }
            const int64 direct = Kept(st, kDirectHit, "poly");
            const int64 beforeTick = Kept(st, kBeforeTickStep, "poly");
            const int64 afterTick = Kept(st, kAfterTickStep, "poly");
            const int64 afterStrike = Kept(st, kStrikeStep, "poly");
            const int64 afterArmorHit = Kept(st, kStrikeHit, "poly");
            const int64 afterAbsorbedHit = Kept(st, kAbsorbedHit, "poly");
            const int64 afterSwings = Kept(st, kSwingStep, "poly");
            const int64 afterHeal = Kept(st, kHealStep, "poly");
            const int64 sting = Kept(st, kStingHit, "sting");
            const int64 wakeUp = Kept(st, kStingHit, "wakeUp");
            const int64 hexBroke = Kept(st, kHexStep, "hexBroke");
            const int64 shieldBefore = Kept(st, kAbsorbedHit, "shieldBefore");
            const int64 shieldAfter = Kept(st, kAbsorbedHit, "shield");
            const bool hitTaken = shieldAfter >= 0 && shieldAfter < shieldBefore &&
                                  Kept(st, kAbsorbedHit, "health") >= Kept(st, kAbsorbedHit, "healthBefore");
            const bool swingsTaken = Kept(st, kSwingStep, "swingsTaken") >= 1 &&
                                     Kept(st, kSwingStep, "healthAfterSwings") >= Kept(st, kSwingStep, "healthBefore");
            const bool ok = landed && direct == 0 && beforeTick == 1 && afterTick == 0 && afterStrike == 1 &&
                            afterArmorHit == 0 && afterAbsorbedHit == 1 && afterSwings == 1 && afterHeal == 1 &&
                            sting == 0 && wakeUp == 1 && hitTaken && swingsTaken && hexBroke >= 1 &&
                            hexBroke < int64(kHexHits);
            const std::string value = "direct=" + std::to_string(direct) +
                                      ",tick=" + std::to_string(beforeTick) + "/" + std::to_string(afterTick) +
                                      ",armor=" + std::to_string(afterStrike) + "/" + std::to_string(afterArmorHit) +
                                      ",absorbed=" + std::to_string(afterAbsorbedHit) + "/" +
                                      std::to_string(afterSwings) +
                                      ",heal=" + std::to_string(afterHeal) +
                                      ",sting=" + std::to_string(sting) + ",wakeUp=" + std::to_string(wakeUp) +
                                      ",hex=" + std::to_string(hexBroke) + "/" + U(kHexHits);
            const std::string detail =
                std::string("each Polymorph and the Wyvern Sting ") + (landed ? "landed" : "did not all land") +
                "; the shield read " + std::to_string(shieldBefore) + " before the absorbed Fireball and " +
                std::to_string(shieldAfter) + " after it, the Camel's health " +
                std::to_string(Kept(st, kAbsorbedHit, "healthBefore")) + " and " +
                std::to_string(Kept(st, kAbsorbedHit, "health")) + "; the shield took " +
                std::to_string(Kept(st, kSwingStep, "swingsTaken")) + " of " + U(kSwings) + " swings, the health " +
                std::to_string(Kept(st, kSwingStep, "healthBefore")) + " and " +
                std::to_string(Kept(st, kSwingStep, "healthAfterSwings")) +
                "; wanted direct=0,tick=1/0,armor=1/0,absorbed=1/1,heal=1,sting=0,wakeUp=1, the shield taking the "
                "Fireball and a swing with no health lost, and Hex both gone and kept";
            return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
        }

    private:
        static constexpr uint32 kPolymorph = 118;
        static constexpr uint32 kFireball = 133;
        static constexpr uint32 kLivingBomb = 44457;
        static constexpr uint32 kMoltenArmor = 30482;
        static constexpr uint32 kMoltenArmorHit = 34913;
        static constexpr uint32 kShield = 17;
        static constexpr uint32 kWyvernSting = 19386;
        static constexpr uint32 kWyvernStingDot = 24131;
        static constexpr uint32 kHex = 51514;
        static constexpr uint32 kFlashHeal = 2061;
        static constexpr uint32 kHealAmount = 5000;
        static constexpr int32 kShieldAmount = 100000;
        static constexpr int32 kAuraMs = 60000;
        static constexpr uint32 kSwings = 6;
        static constexpr float kPrecisionMeleeHit = 6.0f;    ///< 13843 effect 0
        static constexpr uint32 kHexHits = 40;
        static constexpr int32 kAgeMs = 600;
        static constexpr uint32 kBombEveryMs = 2000;
        static constexpr uint32 kBeforeTickEveryMs = 1500;
        static constexpr uint32 kFirstPoly = 1;
        static constexpr uint32 kDirectHit = 2;
        static constexpr uint32 kTickPoly = 3;
        static constexpr uint32 kBeforeTickStep = 5;
        static constexpr uint32 kAfterTickStep = 6;
        static constexpr uint32 kStrikePoly = 7;
        static constexpr uint32 kStrikeStep = 8;
        static constexpr uint32 kStrikeHit = 9;
        static constexpr uint32 kAbsorbPoly = 10;
        static constexpr uint32 kShieldStep = 11;
        static constexpr uint32 kAbsorbedHit = 12;
        static constexpr uint32 kSwingStep = 13;
        static constexpr uint32 kHealStep = 14;
        static constexpr uint32 kStingStep = 15;
        static constexpr uint32 kStingHit = 16;
        static constexpr uint32 kHexStep = 17;

        /// What the Camel's Power Word: Shield has left to absorb; -1 when it holds none.
        static int64 ShieldLeft(Unit* unit)
        {
            Aura* shield = unit->Auras().GetAura(kShield, EFFECT_INDEX_0);
            return shield ? int64(shield->GetModifier()->m_amount) : -1;
        }
    };

    /**
     * S1472 `mage-arcane-polymorph-break-ai`: a Polymorph (118) on an idle beast broken by a Fireball (133), with the
     * Camel's real AI. The claim (frost-mage/polymorph-review.md:120-123): "A Polymorph on an idle beast ... broken by
     * a Fireball: the mob turns on the mage, it does not run home and evade. Real AI sets the victim through
     * CreatureAI::AttackedBy (CreatureAI.cpp:52-58)". A staged Camel is Silenced (its AI is the harness's decorator
     * around nothing), so the scenario gives it a factory AI (Creature::AIM_Initialize, as Scenario.cpp:409-432 and the
     * charm scenarios of ScenariosControl.cpp do) and never sets its victim by hand: the claim is that none is needed.
     * The AI is started before the Polymorph: AIM_Initialize after it would clear the confuse's claim
     * (MotionMaster::Initialize, MotionMaster.cpp:723-727, Arbiter.cpp:522-524) and the break path would never run.
     * With the AI live the Polymorph's hit runs AttackedBy (SpellHit.cpp:434) and the confuse claim is laid over the
     * chase, so the break has a victim to release the Camel to.
     * A Fire mage staged as MageFireProofScenario stages him (as 1025), with Polymorph and Fireball learned, Precision
     * on him before each cast and no cast crits. Steps:
     *  1. a wait, at whose act the Camel's AI is initialised and its victim recorded (the Camel is not hostile to
     *     him: 980);
     *  2. Polymorph at the Camel, a beast; step 3 acts kSettleMs (4000) after it, past this step's read (CastReadMs,
     *     3600), so the Fireball's cast and hit fall in step 3's windows (at 2500 the read came after step 3's act and
     *     the hit was counted to this step);
     *  3. Fireball at the Camel: its hit breaks 118; at its act the Polymorph and the Camel's victim are noted
     *     (what the chase held while it was confused);
     *  4. a wait, read kFireballToReadMs after the Fireball starts: the Polymorph, the Camel's victim, whether it
     *     evades and whether it is in combat. Fireball takes 2500 ms at 85 (scaling CastTimeMax 2500) and about 0.42 s
     *     of flight, so the hit is at +2.9 s and the read at +6.8 s (kFireballToReadMs 6500 and the base's
     *     kSwingReadMs 300), about 3.9 s after the hit.
     * The Camel's swings land on him (it chases and swings every 2000 ms, from about 7.3 s), so the scenario declares
     * `TakesDamage()`: the damage-received criteria (5371, 5372) that fire are the plan's, not a leak.
     *
     * `breakAi`: `sheep=<118 held at the read: 1 or 0>,victim=<him, none or other>,evade=<IsInEvadeMode: 1 or
     * 0>,combat=<IsInCombat: 1 or 0>`. OK at `sheep=0,victim=him,evade=0,combat=1`: the Fireball broke the Polymorph
     * and the mob took the mage as its victim, in combat, not at home. The judge tells "sent home" from "broken" by the
     * pair `victim` and `evade`: a Camel the break sent home reads `victim=none,evade=1,combat=0`, one the break
     * released to its chase reads `victim=him,evade=0,combat=1`; the Fireball's own hit is a hit on it and is the only
     * other thing that could hand it the mage, which the victim noted at step 3's act (the Polymorph still held, the
     * chase from the Polymorph's threat) separates out. The victim right after the AI's start and at step 3's act
     * are noted, not judged. A pin on what the engine's AI does after the harness gives it one
     * (not a by-hand Attack).
     * On master the record reads the same line: the victim comes from the engine's CreatureAI::AttackedBy and the break
     * from the damage, neither the Mage stack's (from the code, not run). A mob that walked home reads
     * `victim=none,evade=1,combat=0`.
     */
    class MageArcanePolymorphBreakAi : public MageFireProofScenario
    {
    public:
        MageArcanePolymorphBreakAi() : MageFireProofScenario("mage-arcane-polymorph-break-ai", 1472, "breakAi") {}

    protected:
        std::vector<uint32> Spells() const override { return { kPolymorph, kFireball }; }
        uint32 CasterAura() const override { return kPrecision; }
        bool TakesDamage() const override { return true; }

        std::vector<Step> Steps() const override
        {
            Step fireball = Cast(kFireball, false);
            fireball.everyMs = kFireballToReadMs;
            return { Wait(kAiMs), AuraCast(kPolymorph, kSettleMs), fireball, Wait(kShortMs) };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return ProofPrints({
// 118: 49 fields, fnv ffbe2272
{ 118, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 56 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 16372 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 133: 26 fields, fnv 81dba6e7
{ 133, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 13 }, { "eff0.EffectBonusCoefficient", 1067332927 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 9 }, { "eff0.EffectRealPointsPerLevel", 1058642330 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
        }

        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
        {
            std::map<std::string, int64>& reads = st.seen[k].reads;
            if (!atRead && k == kAiStep)
            {
                const bool started = target->AIM_Initialize();
                reads["victimAfterInit"] = VictimCode(target, p);
                m_rec.Note(std::string("the Camel's AI initialised: ") + (started ? "yes" : "refused") + "; its victim " +
                           Num(reads["victimAfterInit"]) + " (0 none, 1 him, 2 other)");
            }
            else if (!atRead && k == kHitStep)
            {
                reads["sheepBeforeBreak"] = target->Auras().GetSpellAuraHolder(kPolymorph, p->GetObjectGuid()) ? 1 : 0;
                reads["victimBeforeBreak"] = VictimCode(target, p);
                m_rec.Note("before the break: " + U(kPolymorph) + " " + HolderOf(target, kPolymorph) + ", victim " +
                           Num(reads["victimBeforeBreak"]) + " (0 none, 1 him, 2 other)");
            }
            else if (atRead && k == kReadStep)
            {
                reads["sheep"] = target->Auras().GetSpellAuraHolder(kPolymorph, p->GetObjectGuid()) ? 1 : 0;
                reads["victim"] = VictimCode(target, p);
                reads["evade"] = target->IsInEvadeMode() ? 1 : 0;
                reads["combat"] = target->IsInCombat() ? 1 : 0;
                m_rec.Note("at the read: " + U(kPolymorph) + " " + HolderOf(target, kPolymorph) + ", victim " +
                           Num(reads["victim"]) + " (0 none, 1 him, 2 other), evading " + Num(reads["evade"]) +
                           ", in combat " + Num(reads["combat"]));
            }
        }

        std::string Own(St const& st) const override
        {
            if (st.steps.size() != kSteps || st.seen.size() != kSteps)
            {
                return "BUG(the steps did not run)";
            }
            const int64 sheep = Kept(st, kReadStep, "sheep");
            const int64 victim = Kept(st, kReadStep, "victim");
            const int64 evade = Kept(st, kReadStep, "evade");
            const int64 combat = Kept(st, kReadStep, "combat");
            const std::string who = victim == 1 ? "him" : victim == 0 ? "none" : victim == 2 ? "other" : "?";
            const std::string value = "sheep=" + Num(sheep) + ",victim=" + who + ",evade=" + Num(evade) + ",combat=" +
                                      Num(combat);
            const bool landed = st.seen[kHitStep].logRead;
            const bool ok = landed && sheep == 0 && victim == 1 && evade == 0 && combat == 1;
            const std::string detail = std::string("wanted the Polymorph gone, the Camel's victim the mage, not evading "
                                                   "and in combat, about 3.9 s after the Fireball hit; the Fireball ") +
                                       (landed ? "hit" : "did not hit") + "; right after the AI's start its victim "
                                       "was " + Num(Kept(st, kAiStep, "victimAfterInit")) + ", before the break it held "
                                       "the Polymorph " + Num(Kept(st, kHitStep, "sheepBeforeBreak")) + " and its victim "
                                       "was " + Num(Kept(st, kHitStep, "victimBeforeBreak")) + " (0 none, 1 him, 2 other))";
            return ok ? value + "(OK: " + detail : "BUG(" + value + ": " + detail;
        }

    private:
        static constexpr uint32 kPolymorph = 118;
        static constexpr uint32 kFireball = 133;
        static constexpr uint32 kSettleMs = 4000;
        static constexpr uint32 kAiMs = 800;
        static constexpr uint32 kFireballToReadMs = 6500;
        static constexpr uint32 kShortMs = 1000;
        static constexpr uint32 kAiStep = 0;
        static constexpr uint32 kHitStep = 2;
        static constexpr uint32 kReadStep = 3;
        static constexpr size_t kSteps = 4;

        /// 0 for no victim, 1 for `mage`, 2 for any other unit.
        static int64 VictimCode(Creature* camel, Player* mage)
        {
            Unit* victim = camel->getVictim();
            return !victim ? 0 : victim == mage ? 1 : 2;
        }

        /// A read ReadOwn kept for step k; -1 when it kept none of that name.
        static int64 Kept(St const& st, uint32 k, std::string const& name)
        {
            std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
            return i == st.seen[k].reads.end() ? -1 : i->second;
        }

        static std::string Num(int64 v)
        {
            return std::to_string(v);
        }
    };

    /**
     * S1476 `mage-arcane-polymorph-glyph-ground-dot`: Glyph of Polymorph (56375) and a ground damage over time, staged
     * as 1115 stages him with Flamestrike (2120) learned too. The claim (arcane-mage/pr13-review.md:97-98): "ground
     * DoTs (Flamestrike 2120/88148 ...) come back from their dynamic object on its next update, so a sheep standing in
     * one still breaks." The glyph takes every damage over time effect off the target as the Polymorph lands
     * (Polymorph.cpp:83-90, GlyphOfPolymorphRemoves), but a persistent area aura is put back by the dynamic object that
     * owns it on its next update (SpellAuras.cpp:1293-1320, the PersistentAreaAura re-put), and its next tick breaks
     * the Polymorph as 1025's `tick=1/0` shows. No record has run this path: this one does. Before each cast he takes
     * Precision (13843), so nothing misses, and the crit aura at -100. Steps:
     *  1. Glyph of Polymorph cast at himself, triggered, as 1115 casts it;
     *  2. a wait, at whose act the Camel takes him as its victim (1115's way: a sheep with no victim walks home when it
     *     ends) and he casts Flamestrike at the Camel's point as the cast handler starts a ground cast (1119's
     *     CastAtPoint): an 8 s aura of 8 yards with a tick every 2 s, cast in 2 s, so its ticks come at about 4, 6 and 8
     *     s from this step; it is on the Camel before the Polymorph;
     *  3. Polymorph at the Camel, kFlamestrikeToPolymorphMs after step 2, which lands 1.7 s after it starts, at about
     *     4.7 s from step 2 between the ticks at about 4 and 6 s; read 0.5 s after it lands;
     *  4. a wait of 2.5 s after that read (kPolymorphToWaitMs after step 3), at about 7.7 s from step 2, past the tick
     *     at about 6 s.
     * Each read keeps whether the Camel holds his Polymorph (`sheep`), whether it holds Flamestrike's holder (`dot`) and
     * whether he holds the glyph.
     *
     * `glyphGround`: `sheep=<step 3's read>/<step 4's>,dot=<step 3's read>/<step 4's>`, 1 for held and 0 for gone. OK
     * at `sheep=1/0` and `dot=<print>/1`, judged at step 4 with the glyph on him: the Polymorph holds at the first
     * read, the dynamic object has put its DoT back by the second and its tick has broken the Polymorph; the first
     * `dot` is a print, since the re-put may come before the read (a holder re-put within a tick reads 1 whether or
     * not the glyph took the DoT off, SpellAuras.cpp:1279-1326 and :3047-3050, so the first read cannot show the
     * removal; the holder's time left, printed at each read, tells a re-put one, about 7.5 s, from the original,
     * about 4.8 s). A path no record ran, traced above: the glyph's
     * removal is Polymorph.cpp:83-90, the re-put SpellAuras.cpp:1293-1320, the break 1025's tick.
     * On master, without the Mage stack's Polymorph.cpp, the glyph removes nothing and the record reads
     * `sheep=1/0,dot=1/1` (from the code, not run); the OK line is the claim that the sheep still breaks, and the first `dot`
     * prints whether the glyph's removal showed. A DoT that was not put back reads `sheep=1/1,dot=0/0`.
     * The box (063c1c89e) reads that: `sheep=1/1,dot=0/0`, a standing BUG and an engine finding (#942). The DoT was on
     * the Camel and ticked before the Polymorph; the glyph took it off and the dynamic object, still alive with the
     * Camel inside, never put it back. UnitAuras::RemoveSpellAuraHolder takes each aura off first (UnitAuras.cpp;
     * SpellAuraHolder::RemoveAura empties its slot, SpellAuras.cpp:2835), so _RemoveSpellAuraHolder's IsPersistent
     * (SpellAuras.cpp:3046-3050) finds no aura and RemoveAffected never runs: the Camel stays in the affected set and
     * the re-put returns at IsAffecting (:1279). Only leaving the range clears it (:1200).
     */
    class MageArcanePolymorphGlyphGround : public MageArcanePolymorphGlyph
    {
    public:
        MageArcanePolymorphGlyphGround()
            : MageArcanePolymorphGlyph("mage-arcane-polymorph-glyph-ground-dot", 1476, "glyphGround") {}

    protected:
        std::vector<uint32> Spells() const override
        {
            std::vector<uint32> spells = MageArcanePolymorphGlyph::Spells();
            spells.push_back(kFlamestrike);
            return spells;
        }
        uint32 TargetCount() const override { return 1; }

        std::vector<Step> Steps() const override
        {
            Step flamestrike = Wait(kFlamestrikeToPolymorphMs);
            flamestrike.spell = kFlamestrike;
            return { SelfAura(kGlyph, kGlyphMs), flamestrike, AuraCast(kPolymorph, kPolymorphToWaitMs), Wait(kShortMs) };
        }

        std::vector<SpellPrint> Prints() const override
        {
            std::vector<SpellPrint> prints = MageArcanePolymorphGlyph::Prints();
            const std::vector<SpellPrint> own = {
// 2120: 49 fields, fnv 410d23b3
{ 2120, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 51 }, { "eff0.EffectBonusCoefficient", 1041596678 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 17 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.EffectRealPointsPerLevel", 1058642330 }, { "eff0.ImplicitTarget_0", 16 }, { "eff1.present", 1 }, { "eff1.Effect", 27 }, { "eff1.EffectAura", 3 }, { "eff1.EffectAuraPeriod", 2000 }, { "eff1.EffectBasePoints", 12 }, { "eff1.EffectBonusCoefficient", 1031396131 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 14 }, { "eff1.EffectRadiusIndex_1", 14 }, { "eff1.ImplicitTarget_0", 28 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 88148: 49 fields, fnv d69ff162
{ 88148, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 51 }, { "eff0.EffectBonusCoefficient", 1041596678 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 17 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.EffectRealPointsPerLevel", 1058642330 }, { "eff0.ImplicitTarget_0", 16 }, { "eff1.present", 1 }, { "eff1.Effect", 27 }, { "eff1.EffectAura", 3 }, { "eff1.EffectAuraPeriod", 2000 }, { "eff1.EffectBasePoints", 12 }, { "eff1.EffectBonusCoefficient", 1031396131 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 14 }, { "eff1.ImplicitTarget_0", 28 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            };
            prints.insert(prints.end(), own.begin(), own.end());
            return prints;
        }

        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
        {
            std::map<std::string, int64>& reads = st.seen[k].reads;
            if (!atRead)
            {
                if (k == kFlamestrikeStep)
                {
                    const bool attacking = target->Combat().Attack(p, false);
                    m_rec.Note(std::string("the Camel takes him as its victim: ") + (attacking ? "it does" : "refused"));
                    ReadyToCast(p);
                    CastAtPoint(p, kFlamestrike, target->Where().X(), target->Where().Y(), target->Where().Z(),
                                uint8(k + 1));
                }
                else if (k == kPolymorphStep)
                {
                    reads["dotBefore"] = target->Auras().GetSpellAuraHolder(kFlamestrike) ? 1 : 0;
                    m_rec.Note("before the Polymorph: " + U(kFlamestrike) + " on the Camel " + HolderOf(target, kFlamestrike));
                }
                return;
            }
            reads["sheep"] = target->Auras().GetSpellAuraHolder(kPolymorph, p->GetObjectGuid()) ? 1 : 0;
            reads["dot"] = target->Auras().GetSpellAuraHolder(kFlamestrike) ? 1 : 0;
            reads["glyph"] = p->Auras().HasAura(kGlyph) ? 1 : 0;
            SpellAuraHolder const* ground = target->Auras().GetSpellAuraHolder(kFlamestrike);
            reads["dotLeftMs"] = ground ? int64(ground->GetAuraDuration()) : -1;
            m_rec.Note("at the read: the time left on the Camel's " + U(kFlamestrike) + " holder: " +
                       std::to_string(reads["dotLeftMs"]) + " ms (-1 none; about 7.5 s for a holder the dynamic "
                       "object put back, about 4.8 s for the original); his " + U(kPolymorph) + " on the Camel " + HolderOf(target, kPolymorph) + "; " +
                       U(kFlamestrike) + " " + HolderOf(target, kFlamestrike) + "; his " + U(kGlyph) +
                       (reads["glyph"] ? " on him" : " not on him"));
        }

        std::string Own(St const& st) const override
        {
            if (st.steps.size() != kSteps || st.seen.size() != kSteps)
            {
                return "BUG(the steps did not run)";
            }
            const int64 sheepFirst = Kept(st, kPolymorphStep, "sheep");
            const int64 sheepLast = Kept(st, kLastStep, "sheep");
            const int64 dotFirst = Kept(st, kPolymorphStep, "dot");
            const int64 dotLast = Kept(st, kLastStep, "dot");
            const std::string value = "sheep=" + std::to_string(sheepFirst) + "/" + std::to_string(sheepLast) +
                                      ",dot=" + std::to_string(dotFirst) + "/" + std::to_string(dotLast);
            const bool glyph = Kept(st, kPolymorphStep, "glyph") == 1;
            const bool ok = glyph && sheepFirst == 1 && sheepLast == 0 && dotLast == 1;
            const std::string detail = std::string("wanted the Polymorph held at the first read and gone at the second, "
                                                   "the DoT back on the Camel at the second (the first is a print), "
                                                   "with the glyph on him; the glyph ") +
                                       (glyph ? "was" : "was not") + " on him, and the DoT was on the Camel before the "
                                       "Polymorph " + std::to_string(Kept(st, kPolymorphStep, "dotBefore")) +
                                       " (1 held); the 2120 holder's time left at the two reads " +
                                       std::to_string(Kept(st, kPolymorphStep, "dotLeftMs")) + "/" +
                                       std::to_string(Kept(st, kLastStep, "dotLeftMs")) + " ms (a print: about 7.5 s "
                                       "for a re-put holder, 4.8 s for the original))";
            return ok ? value + "(OK: " + detail : "BUG(" + value + ": " + detail;
        }

    private:
        static constexpr uint32 kFlamestrike = 2120;
        static constexpr uint32 kGlyphMs = 600;
        static constexpr uint32 kFlamestrikeToPolymorphMs = 3000;
        static constexpr uint32 kPolymorphToWaitMs = 4700;
        static constexpr uint32 kFlamestrikeStep = 1;
        static constexpr uint32 kPolymorphStep = 2;
        static constexpr uint32 kLastStep = 3;
        static constexpr size_t kSteps = 4;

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

        /// His cast of `spellId` at the point (x, y, z) as the cast handler starts a ground cast (1119's CastAtPoint):
        /// the spellbook check, then a spell whose targets hold the point alone, started (Spell::SpellStart).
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
    };

    void RegisterMagePolymorphScenarios(Runner& r)
    {
        r.Register(new MageArcaneImprovedPolymorph());
        r.Register(new MageArcanePolymorphGlyph());
        r.Register(new MagePolymorphDamage());
        r.Register(new MageArcanePolymorphBreakAi());
        r.Register(new MageArcanePolymorphGlyphGround());
    }
}
