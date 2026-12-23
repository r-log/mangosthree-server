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
 * @file ScenariosMageFrostburn.cpp
 * @brief Scenarios mirroring `spells/classes/mage/frost/Frostburn.cpp`: MageFrostMastery (1000), MageFrostPassives (1021).
 */

namespace Harness
{
    using namespace MageScenarios;

    /**
     * S1000 `mage-frost-mastery`: a staged Frost mage's mastery and Frostburn (76613), the Frost tree's mastery effect,
     * with and without the Mastery passive (86473). Staged with Shatter 2 (12982), so the stage teaches the Frost
     * tree's spells, Frostburn and Frost Specialization (84669, whose MASTERY aura is -6) among them, and not the
     * passive. Steps, waits each: the stage as it is; the passive learned (Player::learnSpell); the passive unlearned
     * (Player::removeSpell); kRatingGain mastery rating added (Player::ApplyRatingMod) without it; the passive learned
     * again. At each read the scenario notes his mastery (PLAYER_MASTERY), Frostburn's effect-0 amount, the points his
     * mastery rating gives and whether he holds the passive.
     *
     * `mastery`: `points=<his mastery at each read, in hundredths>,frostburn=<Frostburn's amount at each read>,held=<1
     * at each read where he held 86473>`. OK at `points=0,200,0,0,<200 and the rating's points>`, Frostburn at each
     * read kFrostburnPerPoint times the mastery, truncated (`0,5,0,0,...`), within one, and `held=0,1,0,0,1`: his
     * mastery counts once he holds the passive, its 8 less Frost Specialization's 6 and his rating, and is 0 without
     * it, rating and all.
     */
    class MageFrostMastery : public MageProcScenario
    {
    public:
        MageFrostMastery() : MageProcScenario("mage-frost-mastery", 1000, "mastery") {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override { return { { 11158, 1 } }; }
        std::vector<uint32> SpellsLearnedLater() const override { return { kMasteryPassive }; }

        std::vector<Step> Steps() const override
        {
            return { Wait(300), Wait(300), Wait(300), Wait(300), Wait(300) };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return {
                // 86473: 26 fields, fnv d7de8265
                { 86473, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 318 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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

        /// At a step's act: the passive learned, unlearned, the rating added or the passive learned again, by the
        /// step. At each read: his mastery, Frostburn's amount, his rating's points and whether he holds the passive.
        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*target*/) override
        {
            if (!atRead)
            {
                if (k == kLearnStep || k == kRelearnStep)
                {
                    p->learnSpell(kMasteryPassive, false);
                }
                else if (k == kUnlearnStep)
                {
                    p->removeSpell(kMasteryPassive);
                }
                else if (k == kRatingStep)
                {
                    p->ApplyRatingMod(CR_MASTERY, kRatingGain, true);
                }
                return;
            }
            Seen& seen = st.seen[k];
            Aura const* frostburn = p->Auras().GetAura(kFrostburn, EFFECT_INDEX_0);
            seen.reads["points"] = int64(std::lround(p->GetFloatValue(PLAYER_MASTERY) * 100.0f));
            seen.reads["frostburn"] = frostburn ? int64(frostburn->GetModifier()->m_amount) : kNone;
            seen.reads["rating"] = int64(std::lround(p->GetRatingBonusValue(CR_MASTERY) * 100.0f));
            seen.reads["held"] = p->Auras().HasAura(kMasteryPassive) ? 1 : 0;
            m_rec.Note("his mastery " + std::to_string(seen.reads["points"]) + " hundredths, Frostburn " +
                       std::to_string(seen.reads["frostburn"]) + ", his rating's points " +
                       std::to_string(seen.reads["rating"]) + " hundredths, the Mastery passive " +
                       (seen.reads["held"] ? "held" : "not held"));
        }

        std::string Own(St const& st) const override
        {
            std::string points, frostburn, held;
            bool ok = st.seen.size() == kReads;
            for (uint32 k = 0; k < st.seen.size(); ++k)
            {
                const int64 point = Kept(st, k, "points");
                const int64 amount = Kept(st, k, "frostburn");
                const int64 holds = Kept(st, k, "held");
                const int64 counted = k == kRelearnStep ? 200 + Kept(st, k, "rating") : k == kLearnStep ? 200 : 0;
                const int64 wantedAmount = int64(kFrostburnPerPoint * float(counted) / 100.0f);
                const int64 wantedHeld = k == kLearnStep || k == kRelearnStep ? 1 : 0;
                ok = ok && point != kNone && amount >= 0 &&
                     (point > counted ? point - counted : counted - point) <= 1 &&
                     (amount > wantedAmount ? amount - wantedAmount : wantedAmount - amount) <= 1 &&
                     holds == wantedHeld;
                points += (k ? "," : "") + std::to_string(point);
                frostburn += (k ? "," : "") + std::to_string(amount);
                held += (k ? "," : "") + std::to_string(holds);
            }
            ok = ok && Kept(st, kRatingStep, "rating") > 0;
            const std::string value = "points=" + points + ",frostburn=" + frostburn + ",held=" + held;
            const std::string detail = "wanted his mastery 0 without the Mastery passive, rating and all, and 2 points "
                                       "and his rating's with it, Frostburn 2.5 a point truncated, each within one, "
                                       "held 0,1,0,0,1)";
            return ok ? value + "(OK: " + detail : "BUG(" + value + ": " + detail;
        }

    private:
        static constexpr uint32 kMasteryPassive = 86473;
        static constexpr uint32 kFrostburn = 76613;
        static constexpr int32 kRatingGain = 1000;
        /// Frostburn's effect-0 bonus coefficient in the client's data: its amount per point of mastery.
        static constexpr float kFrostburnPerPoint = 2.5f;
        static constexpr uint32 kLearnStep = 1;
        static constexpr uint32 kUnlearnStep = 2;
        static constexpr uint32 kRatingStep = 3;
        static constexpr uint32 kRelearnStep = 4;
        static constexpr uint32 kReads = 5;
        static constexpr int64 kNone = -1;

        /// A read kept by ReadOwn for step k, kNone when the step kept none of that name.
        static int64 Kept(St const& st, uint32 k, char const* name)
        {
            if (k >= st.seen.size())
            {
                return kNone;
            }
            std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
            return i == st.seen[k].reads.end() ? kNone : i->second;
        }
    };

    /**
     * S1021 `mage-frost-passives`: the Frost passives and glyphs that change a hit, a slow, a cost, a range or a crit
     * chance, on a staged Frost mage: Piercing Ice 3 (talent 11157), then Permafrost 3 (12571), Ice Shards 2 (12487),
     * Enduring Winter 3 (86508) and the Mastery passive (86473) learned, with Frostbolt (116), Ice Lance (30455), Cone
     * of Cold (120) and Frost Nova (122); Glyphs of Frostbolt (319), Ice Lance (322) and Cone of Cold (330) in the
     * three prime slots. Frost Specialization multiplies every frost hit by 1.25 and Frostbolt's by 1.15 more; a
     * spell's spell power share is int(1197 x its coefficient). The stage read notes his modifiers: Frostbolt's crit +5
     * from 0 (the glyph), Ice Lance's damage 105 and Cone of Cold's 125 from 100 (the glyphs), Frostbolt's damage 115
     * from 100 (Frost Specialization), Ice Lance's range 40 from 35 (Ice Shards 2). Steps, none of which may crit:
     *  1. Frostbolt: (728..928 + 1128) x 1.25 x 1.15 = 2668..2955, at a cost of int(13% of his base mana 17418) = 2264
     *     times 0.9 (Enduring Winter 3) = 2037; its slow on the Camel -50 (-40 and Permafrost's -10) and its healing
     *     effect -10 (0 and Permafrost's -10);
     *  2. Ice Lance: (356..452 + 452) x 1.25 x 1.05 = 1060..1186;
     *  3. Cone of Cold: (752..822 + 256) x 1.25 x 1.25 = 1575..1684; its slow -70 and its healing effect -10;
     *  4. Frost Nova, which freezes the Camel;
     *  5. Ice Lance at the frozen Camel: twice the hit and Frostburn's 5% (his mastery 2, the Mastery passive's 8 less
     *     Frost Specialization's 6 with no rating, at 2.5 a point): (808..904) x 1.25 x 1.05 x 2 x 1.05 = 2227..2491;
     *  6. a wait at whose act his frost spell crit is read, Piercing Ice's aura (12953) taken off him by call, and his
     *     crit read again.
     * The amounts may lie one point outside their band, for the float product of the percent auras. The slows and the
     * healing effects are the effect-0 and effect-2 amounts of the holders on the Camel at the cast's read.
     *
     * `passives`: `frostbolt=<a>/<cost>/<slow>/<healing>,iceLance=<a>,coneOfCold=<a>/<slow>/<healing>,frozen=<a>/<the
     * Camel frozen at the cast: 1 or 0>/<his mastery in hundredths>/<Frostburn>,mods=<the five reads>,piercing=<the
     * frost crit Piercing Ice gives, in hundredths>,frostNova=<a>`; OK when each amount lies in its band, the cost is
     * 2037, the slows -50 and -70, both healing effects -10, the Camel frozen with his mastery 200 and Frostburn 5, the
     * reads 5/105/125/115/40 and Piercing Ice 300. Frost Nova's hit is recorded, not judged: its root is on the Camel
     * before its damage bonuses are applied.
     */
    class MageFrostPassives : public MageFrostProofScenario
    {
    public:
        MageFrostPassives() : MageFrostProofScenario("mage-frost-passives", 1021, "passives") {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override { return { { 11157, 2 } }; }
        std::vector<uint32> Spells() const override
        {
            return { kFrostbolt, kIceLance, kConeOfCold, kFrostNova, kPermafrost, kIceShards, kEnduringWinter,
                     kMasteryPassive };
        }
        std::vector<uint32> Glyphs() const override
        {
            return { kGlyphOfFrostboltSlot, kGlyphOfIceLanceSlot, kGlyphOfConeOfColdSlot };
        }

        std::vector<ModifierRead> Modifiers() const override
        {
            return { { kFrostbolt, SPELLMOD_CRITICAL_CHANCE, 0.0f }, { kIceLance, SPELLMOD_DAMAGE, 100.0f },
                     { kConeOfCold, SPELLMOD_DAMAGE, 100.0f }, { kFrostbolt, SPELLMOD_DAMAGE, 100.0f },
                     { kIceLance, SPELLMOD_RANGE, 35.0f } };
        }

        std::vector<Step> Steps() const override
        {
            return { Cast(kFrostbolt, false), Cast(kIceLance, false), Cast(kConeOfCold, false), Cast(kFrostNova, false),
                     Cast(kIceLance, false), Wait(kWaitMs) };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return ProofPrints({
                // 116: 72 fields, fnv e7ba11a7
                { 116, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 17 }, { "eff1.EffectBonusCoefficient", 1064396915 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 3 }, { "eff1.EffectRealPointsPerLevel", 1056964608 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 118 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                // 30455: 49 fields, fnv c88f610e
                { 30455, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 160 }, { "eff0.EffectBonusCoefficient", 1052870967 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 27 }, { "eff0.EffectRealPointsPerLevel", 1078774989 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 120: 72 fields, fnv 491702bc
                { 120, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -60 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.EffectRadiusIndex_0", 32 }, { "eff0.ImplicitTarget_0", 104 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 97 }, { "eff1.EffectBonusCoefficient", 1046160081 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 11 }, { "eff1.EffectRadiusIndex_0", 32 }, { "eff1.EffectRealPointsPerLevel", 1061997773 }, { "eff1.ImplicitTarget_0", 104 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 118 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.EffectRadiusIndex_0", 32 }, { "eff2.ImplicitTarget_0", 104 }, { "eff2.EffectIndex", 2 } } },
                // 122: 49 fields, fnv 2ec0d9e1
                { 122, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 18 }, { "eff0.EffectBonusCoefficient", 1044750795 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.EffectRadiusIndex_1", 32 }, { "eff0.EffectRealPointsPerLevel", 1056964608 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 26 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 7 }, { "eff1.EffectRadiusIndex_1", 32 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 12953: 26 fields, fnv 5ddaf0d2
                { 12953, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 17592186175520 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 12571: 72 fields, fnv 72a29738
                { 12571, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 17592187093536 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 3 }, { "eff1.EffectSpellClassMask.Flags", 17592187093536 }, { "eff1.EffectSpellClassMask.Flags2", 24576 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 107 }, { "eff2.EffectBasePoints", -10 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 23 }, { "eff2.EffectSpellClassMask.Flags", 1049120 }, { "eff2.EffectSpellClassMask.Flags2", 24592 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 91394: 26 fields, fnv 4d0666bf
                { 91394, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 5 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 12487: 49 fields, fnv 1f5c0d29
                { 12487, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 112 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 988 }, { "eff0.EffectSpellClassMask.Flags", 128 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 5 }, { "eff1.EffectSpellClassMask.Flags", 131072 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 86508: 72 fields, fnv afbb619a
                { 86508, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 72 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 84 }, { "eff0.EffectMiscValue_1", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 42 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 8 }, { "eff1.EffectSpellClassMask.Flags", 4398046511104 }, { "eff1.EffectTriggerSpell", 57669 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
                // 57669: 26 fields, fnv b2f8c526
                { 57669, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 24 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 86473: 26 fields, fnv d7de8265
                { 86473, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 318 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 56370: 26 fields, fnv 1d9314ee
                { 56370, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 32 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 56377: 26 fields, fnv dc9e8aed
                { 56377, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 131072 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 56364: 26 fields, fnv 308ed68d
                { 56364, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 512 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
        }

        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
        {
            std::map<std::string, int64>& reads = st.seen[k].reads;
            if (atRead && (k == kFrostboltStep || k == kConeStep))
            {
                const uint32 spell = st.steps[k].spell;
                reads["slow"] = EffectAmount(target, spell, 0);
                reads["healing"] = EffectAmount(target, spell, 2);
                m_rec.Note(U(spell) + " on the Camel: " + HolderOf(target, spell) + "; its effect 0 " +
                           Shown(reads["slow"]) + ", its effect 2 " + Shown(reads["healing"]));
            }
            else if (!atRead && k == kFrozenStep)
            {
                reads["mastery"] = int64(std::lround(p->GetFloatValue(PLAYER_MASTERY) * 100.0f));
                reads["frostburn"] = EffectAmount(p, kFrostburn, 0);
                m_rec.Note("his mastery " + Shown(reads["mastery"]) + " hundredths, Frostburn " +
                           Shown(reads["frostburn"]) + "; the Camel " +
                           (st.seen[k].targetFrozen ? "frozen" : "not frozen") + " when the cast ran");
            }
            else if (!atRead && k == kPiercingStep)
            {
                const float with = p->GetFloatValue(PLAYER_SPELL_CRIT_PERCENTAGE1 + SPELL_SCHOOL_FROST);
                p->Auras().RemoveAurasDueToSpell(kPiercingIce);
                const float without = p->GetFloatValue(PLAYER_SPELL_CRIT_PERCENTAGE1 + SPELL_SCHOOL_FROST);
                reads["piercing"] = int64(std::lround((with - without) * 100.0f));
                char buf[160];
                snprintf(buf, sizeof(buf), "his frost spell crit %.2f%% with %u, %.2f%% once it is taken off", with,
                         kPiercingIce, without);
                m_rec.Note(buf);
            }
        }

        std::string Own(St const& st) const override
        {
            if (st.steps.size() != kSteps || st.seen.size() != kSteps)
            {
                return "BUG(the steps did not run)";
            }
            const float wanted[] = { 5.0f, 105.0f, 125.0f, 115.0f, 40.0f };
            const size_t count = sizeof(wanted) / sizeof(wanted[0]);
            std::string mods;
            bool modsOk = st.modifiers.size() == count;
            for (size_t i = 0; i < st.modifiers.size(); ++i)
            {
                char buf[32];
                snprintf(buf, sizeof(buf), "%.0f", st.modifiers[i]);
                mods += (i ? "/" : "") + std::string(buf);
                modsOk = modsOk && i < count && std::fabs(st.modifiers[i] - wanted[i]) < 0.01f;
            }
            const uint32 cost = st.seen[kFrostboltStep].cost;
            const int64 boltSlow = Kept(st, kFrostboltStep, "slow");
            const int64 boltHealing = Kept(st, kFrostboltStep, "healing");
            const int64 coneSlow = Kept(st, kConeStep, "slow");
            const int64 coneHealing = Kept(st, kConeStep, "healing");
            const bool frozen = st.seen[kFrozenStep].targetFrozen;
            const int64 mastery = Kept(st, kFrozenStep, "mastery");
            const int64 frostburn = Kept(st, kFrozenStep, "frostburn");
            const int64 piercing = Kept(st, kPiercingStep, "piercing");

            const std::string value = "frostbolt=" + AmountText(st, kFrostboltStep) + "/" + U(cost) + "/" +
                                      Shown(boltSlow) + "/" + Shown(boltHealing) + ",iceLance=" +
                                      AmountText(st, kLanceStep) + ",coneOfCold=" + AmountText(st, kConeStep) + "/" +
                                      Shown(coneSlow) + "/" + Shown(coneHealing) + ",frozen=" +
                                      AmountText(st, kFrozenStep) + "/" + (frozen ? "1" : "0") + "/" + Shown(mastery) +
                                      "/" + Shown(frostburn) + ",mods=" + (mods.empty() ? std::string("none") : mods) +
                                      ",piercing=" + Shown(piercing) + ",frostNova=" + AmountText(st, kNovaStep);
            const bool ok = HitInBand(st, kFrostboltStep, 2668, 2955) && cost == 2037 && boltSlow == -50 &&
                            boltHealing == -10 && HitInBand(st, kLanceStep, 1060, 1186) &&
                            HitInBand(st, kConeStep, 1575, 1684) && coneSlow == -70 && coneHealing == -10 && frozen &&
                            mastery == 200 && frostburn == 5 && HitInBand(st, kFrozenStep, 2227, 2491) && modsOk &&
                            piercing == 300;
            const std::string detail = "wanted Frostbolt 2668..2955 at 2037 mana with its slow -50 and healing "
                                       "effect -10, Ice Lance 1060..1186, Cone of Cold 1575..1684 with -70 and -10, "
                                       "the frozen Ice Lance 2227..2491 with his mastery 200 and Frostburn 5, the "
                                       "reads 5/105/125/115/40 and 300 from Piercing Ice; Frost Nova recorded)";
            return ok ? value + "(OK: " + detail : "BUG(" + value + ": " + detail;
        }

    private:
        static constexpr uint32 kFrostbolt = 116;
        static constexpr uint32 kIceLance = 30455;
        static constexpr uint32 kConeOfCold = 120;
        static constexpr uint32 kFrostNova = 122;
        static constexpr uint32 kPiercingIce = 12953;
        static constexpr uint32 kPermafrost = 12571;
        static constexpr uint32 kIceShards = 12487;
        static constexpr uint32 kEnduringWinter = 86508;
        static constexpr uint32 kMasteryPassive = 86473;
        static constexpr uint32 kFrostburn = 76613;
        static constexpr uint32 kGlyphOfFrostboltSlot = 319;
        static constexpr uint32 kGlyphOfIceLanceSlot = 322;
        static constexpr uint32 kGlyphOfConeOfColdSlot = 330;
        static constexpr uint32 kWaitMs = 1000;
        static constexpr uint32 kFrostboltStep = 0;
        static constexpr uint32 kLanceStep = 1;
        static constexpr uint32 kConeStep = 2;
        static constexpr uint32 kNovaStep = 3;
        static constexpr uint32 kFrozenStep = 4;
        static constexpr uint32 kPiercingStep = 5;
        static constexpr size_t kSteps = 6;
    };

    void RegisterMageFrostburnScenarios(Runner& r)
    {
        r.Register(new MageFrostMastery());
        r.Register(new MageFrostPassives());
    }
}
