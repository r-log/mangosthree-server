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
 * @file ScenariosMagePyroblast.cpp
 * @brief Scenarios for Pyroblast (11366). No mechanic file mirrors it: MageFirePyroblastHaste (962),
 * MageFirePyroblastRefresh (963), MageFirePyroblastPath (989).
 */

namespace Harness
{
    using namespace MageScenarios;

    /**
     * What the Pyroblast! scenarios share (962, 963): a staged mage who learned Pyroblast! (92315) casts it at the Camel.
     * Its effect 1 is a periodic damage aura of period 3000 over the spell's 12000 ms, and the spell carries
     * AttributesEx5 0x2000, under which the client hastes the period and rounds the tick count. Pyroblast! asks for Hot
     * Streak (48108) on its caster (SpellAuraRestrictions), so each cast step puts it on him first (CasterAura). The
     * Camel's 92315 holder is the watched one, and each read records its periodic timing.
     */
    class MagePyroblastScenario : public MageProcScenario
    {
    public:
        MagePyroblastScenario(char const* name, int order, char const* ownCategory) : MageProcScenario(name, order, ownCategory) {}

    protected:
        static constexpr uint32 kPyroblast = 92315;
        static constexpr uint32 kHotStreak = 48108;

        std::vector<std::pair<uint32, uint32> > Talents() const override { return std::vector<std::pair<uint32, uint32> >(); }
        std::vector<uint32> Spells() const override { return { kPyroblast }; }
        uint32 CasterAura() const override { return kHotStreak; }
        uint32 Watched() const override { return kPyroblast; }
        bool WatchedOnTarget() const override { return true; }
        bool ReadsPeriodic() const override { return true; }

        std::vector<SpellPrint> Prints() const override
        {
            return {
                // 92315: 49 fields, fnv 7ef90b4a
                { 92315, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 140 }, { "eff0.EffectBonusCoefficient", 1069925007 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 47 }, { "eff0.EffectRealPointsPerLevel", 1072902963 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 3 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectBasePoints", 14 }, { "eff1.EffectBonusCoefficient", 1043878380 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 48108: 26 fields, fnv 28b4e817
                { 48108, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 332 }, { "eff0.EffectBasePoints", 92315 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags2", 4096 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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

        /// The ticks of Pyroblast! in the periodic logs he is sent in step k's four windows, as the recorder's `tick`
        /// lines read them.
        uint32 Ticks(uint32 k) const
        {
            Trace::Roles const& roles = m_rec.Roles();
            const std::string tick = "self.tick." + U(kPyroblast) + "=";
            uint32 ticks = 0;
            const char* suffixes[] = { "", "+tick", "-read", "-read+tick" };
            for (const char* suffix : suffixes)
            {
                std::vector<Recorder::Seen const*> logs = m_rec.SeenIn("step" + U(k + 1) + suffix, SMSG_PERIODICAURALOG);
                for (size_t i = 0; i < logs.size(); ++i)
                {
                    if (logs[i]->payload.empty())
                    {
                        continue;
                    }
                    std::vector<std::string> fields = Trace::CombatLogFields(SMSG_PERIODICAURALOG, &logs[i]->payload[0],
                                                                             logs[i]->payload.size(), roles);
                    for (size_t f = 0; f < fields.size(); ++f)
                    {
                        if (fields[f].find(tick) != std::string::npos)
                        {
                            ++ticks;
                        }
                    }
                }
            }
            return ticks;
        }

        /// The watched holder's periodic timing a read recorded, as text.
        static std::string PeriodicText(Seen const& seen)
        {
            return seen.periodicRead ? "period " + std::to_string(seen.period) + ", next tick in " + std::to_string(seen.timer) +
                                           ", duration " + std::to_string(seen.duration) + "/" + std::to_string(seen.maxDuration)
                                     : std::string("no holder with a periodic effect");
        }
    };

    /**
     * S962 `mage-fire-pyroblast-haste`: Pyroblast! (92315) at the Camel by a staged mage with kHasteRating haste rating:
     * 3201 / 128.057 (gtCombatRatings at 85) = 24.9966% spell haste, so his cast-haste multiplier is
     * 100 / 124.9966 = 0.80002. The client's rule for a spell with AttributesEx5 0x2000: the period is
     * round(3000 x 0.80002) = 2400, and the duration round(12000 / 2400) = 5 periods, 12000 ms. One cast, read
     * kCastReadMs after it; the kEveryMs before the end cover every tick.
     *
     * `periodic`: `period=<the period of the Camel's 92315 holder's periodic aura, at the read>,duration=<the holder's
     * maximum duration>,ticks=<the ticks of 92315 in the step's windows>`; OK when they are the client's 2400, 12000
     * and 5.
     */
    class MageFirePyroblastHaste : public MagePyroblastScenario
    {
    public:
        MageFirePyroblastHaste() : MagePyroblastScenario("mage-fire-pyroblast-haste", 962, "periodic") {}

    protected:
        int32 HasteRating() const override { return kHasteRating; }

        std::vector<Step> Steps() const override
        {
            Step pyroblast = Cast(kPyroblast, false);
            pyroblast.everyMs = kEveryMs;
            return { pyroblast };
        }

        std::string Own(St const& st) const override
        {
            Seen const& seen = st.seen[0];
            const uint32 ticks = Ticks(0);
            const std::string value = "period=" + std::to_string(seen.period) + ",duration=" + std::to_string(seen.maxDuration) +
                                      ",ticks=" + U(ticks);
            const bool ok = seen.periodicRead && seen.period == kPeriod && seen.maxDuration == kDuration && ticks == kTicks;
            const std::string detail = "the Camel's 92315 holder at the read: " + PeriodicText(seen) + "; " + U(ticks) +
                                       " ticks in the step's windows; the client's rule at the staged multiplier gives period " +
                                       std::to_string(kPeriod) + ", duration " + std::to_string(kDuration) + ", " + U(kTicks) + " ticks)";
            return value + (ok ? "(OK: " : "(BUG: ") + detail;
        }

    private:
        static constexpr int32 kHasteRating = 3201;
        static constexpr uint32 kEveryMs = 16000;
        static constexpr int32 kPeriod = 2400;
        static constexpr int32 kDuration = 12000;
        static constexpr uint32 kTicks = 5;
    };

    /**
     * S963 `mage-fire-pyroblast-refresh`: Pyroblast! (92315) cast at the Camel twice by a staged mage without haste, the
     * second kRefreshMs after the first. The missile takes the same time on both casts, so the first holder's ticks come
     * 3.0, 6.0 and 9.0 s after the first landing and the second landing 7.8 s after it, 1.2 s before the third tick.
     * The rule for a periodic effect its caster applies again: the time to the next tick is kept and the full duration
     * comes after it, so the new holder lasts 12000 + 1200 = 13200 ms and ticks 9.0, 12.0, 15.0, 18.0 and 21.0 s after
     * the first landing: five ticks after the two before.
     *
     * `refresh`: `duration=<the maximum duration of the Camel's 92315 holder at the second read>,ticks=<the ticks of 92315
     * in both steps' windows>`; OK when they are 13200 and 7.
     */
    class MageFirePyroblastRefresh : public MagePyroblastScenario
    {
    public:
        MageFirePyroblastRefresh() : MagePyroblastScenario("mage-fire-pyroblast-refresh", 963, "refresh") {}

    protected:
        std::vector<Step> Steps() const override
        {
            Step first = Cast(kPyroblast, false);
            first.everyMs = kRefreshMs;
            Step second = Cast(kPyroblast, false);
            second.everyMs = kEveryMs;
            return { first, second };
        }

        std::string Own(St const& st) const override
        {
            Seen const& second = st.seen[1];
            const uint32 before = Ticks(0), after = Ticks(1);
            const std::string value = "duration=" + std::to_string(second.maxDuration) + ",ticks=" + U(before + after);
            const bool ok = second.periodicRead && second.maxDuration == kDuration && before + after == kTicks;
            const std::string detail = "the Camel's 92315 holder at the first read: " + PeriodicText(st.seen[0]) + "; at the second read: " +
                                       PeriodicText(second) + "; ticks " + U(before) + " in the first step's windows and " + U(after) +
                                       " in the second's; the rule gives duration " + std::to_string(kDuration) + " and " + U(kTicks) +
                                       " ticks)";
            return value + (ok ? "(OK: " : "(BUG: ") + detail;
        }

    private:
        static constexpr uint32 kRefreshMs = 7800;
        static constexpr uint32 kEveryMs = 15000;
        static constexpr int32 kDuration = 13200;
        static constexpr uint32 kTicks = 7;
    };

    /**
     * S989 `mage-fire-pyroblast-path`: the instant Pyroblast's way through the server, on a Fire mage staged as
     * MageFireProofScenario stages him who learned Pyroblast! (92315). Pyroblast! asks for Hot Streak (48108) on its
     * caster (SpellAuraRestrictions 1073, read by Spell::CheckCast), and Hot Streak's aura 332 names 92315 for the
     * spells of class mask C 0x1000, which Pyroblast 11366 carries and 92315 does not: the CAST_SPELL handler casts
     * 92315 when he sends 11366 under it (SpellHandlers::HandleCastSpell). Hot Streak is the scenario's caster aura, put
     * on him before each cast step that does not take it off. Steps, every cast one that must not crit:
     *  1. Precision (13843, +6 spell hit) cast at himself, so no cast misses the level-85 Camel;
     *  2. Pyroblast! with Hot Streak up, through the handler's calls: accepted and instant, its SMSG_SPELL_START with
     *     cast time 0 and its SMSG_SPELL_GO in the step's own window, its cost 0, its periodic holder on the Camel at
     *     the read;
     *  3. Pyroblast! with Hot Streak taken off: refused, SMSG_CAST_FAILED with SPELL_FAILED_CASTER_AURASTATE, no spell
     *     start and no spell go;
     *  4. Pyroblast sent as the client sends it, with Hot Streak up: the handler swaps it, so the spell start (cast time
     *     0) and the spell go of the step's cast count name 92315 in the step's own window; Hot Streak on him at the read
     *     is stated, the cast having used it up or not;
     *  5. Pyroblast sent as the client sends it, with Hot Streak taken off: no swap, the spell start of 11366 with its
     *     3500 ms cast time, its spell go after the step's own window.
     * Each hit of Pyroblast! and of Pyroblast: (1238..1572 + int(1197 x 1.545) = 1849) x 1.2875 = 3974..4404.
     *
     * `pyroblast`: `instant=<step 2's spell go>/<its spell start's cast time>,refused=<step 3's refusal>,
     * swapped=<step 4's spell go>,hotStreak=<gone or kept at step 4's read>,plain=<step 5's spell start>/<its cast
     * time>`; OK when they are 92315/0 in the step's own window with the cost 0 and the holder on the Camel,
     * CASTER_AURASTATE without a start or a go, 92315 started with cast time 0 in the step's own window, and
     * 11366/3500 with its go after the step's own window. Hot Streak is stated, not judged, and so are the hits
     * against their band.
     */
    class MageFirePyroblastPath : public MageFireProofScenario
    {
    public:
        MageFirePyroblastPath() : MageFireProofScenario("mage-fire-pyroblast-path", 989, "pyroblast") {}

    protected:
        std::vector<uint32> Spells() const override { return { kPyroblastInstant }; }
        uint32 CasterAura() const override { return kHotStreak; }
        uint32 Watched() const override { return kHotStreak; }

        std::vector<Step> Steps() const override
        {
            Step refused = Cast(kPyroblastInstant, false);
            refused.noCasterAura = true;
            refused.refusal = true;
            Step swapped = Cast(kPyroblast, false);
            swapped.asClient = true;
            Step plain = Cast(kPyroblast, false);
            plain.asClient = true;
            plain.noCasterAura = true;
            plain.everyMs = kPlainEveryMs;
            return { SelfAura(kPrecision), Cast(kPyroblastInstant, false), refused, swapped, plain };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return ProofPrints({
                // 92315: 49 fields, fnv 7ef90b4a
                { 92315, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 140 }, { "eff0.EffectBonusCoefficient", 1069925007 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 47 }, { "eff0.EffectRealPointsPerLevel", 1072902963 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 3 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectBasePoints", 14 }, { "eff1.EffectBonusCoefficient", 1043878380 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 11366: 49 fields, fnv 7ef90b4a
                { 11366, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 140 }, { "eff0.EffectBonusCoefficient", 1069925007 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 47 }, { "eff0.EffectRealPointsPerLevel", 1072902963 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 3 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectBasePoints", 14 }, { "eff1.EffectBonusCoefficient", 1043878380 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 48108: 26 fields, fnv 28b4e817
                { 48108, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 332 }, { "eff0.EffectBasePoints", 92315 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags2", 4096 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
        }

        void ReadOwn(St& st, uint32 k, bool atRead, Player* /*p*/, Creature* target) override
        {
            if (atRead && k == kInstantStep)
            {
                st.seen[k].reads["dot"] = target->Auras().GetSpellAuraHolder(kPyroblastInstant) ? 1 : 0;
                m_rec.Note("92315 on the Camel: " + HolderOf(target, kPyroblastInstant));
            }
        }

        std::string Own(St const& st) const override
        {
            const CastPath instant = CastPathOf(kInstantStep);
            const CastPath refused = CastPathOf(kRefusedStep);
            const CastPath swapped = CastPathOf(kSwappedStep);
            const CastPath plain = CastPathOf(kPlainStep);
            Seen const& instantSeen = st.seen[kInstantStep];
            Seen const& swappedSeen = st.seen[kSwappedStep];
            const std::string hotStreak = !swappedSeen.read ? "unread" : swappedSeen.holder == "none" ? "gone" : "kept";
            const std::string value = "instant=" + U(instant.go) + "/" + U(instant.castTime) + ",refused=" + CastResultName(refused.result) +
                                      ",swapped=" + U(swapped.go) + ",hotStreak=" + hotStreak + ",plain=" + U(plain.start) + "/" +
                                      U(plain.castTime);

            const bool instantOk = instant.start == kPyroblastInstant && instant.castTime == 0 && instant.startWindow == 0 &&
                                   instant.go == kPyroblastInstant && instant.goWindow == 0 && !instant.failed &&
                                   instantSeen.cost == 0 && Kept(st, kInstantStep, "dot") == 1;
            const bool refusedOk = refused.failed == kPyroblastInstant && refused.result == SPELL_FAILED_CASTER_AURASTATE && !refused.start &&
                                   !refused.go;
            const bool swappedOk = swapped.start == kPyroblastInstant && swapped.castTime == 0 && swapped.startWindow == 0 &&
                                   swapped.go == kPyroblastInstant && swapped.goWindow == 0 && !swapped.failed;
            const bool plainOk = plain.start == kPyroblast && plain.castTime == kPlainCastTime && plain.startWindow == 0 &&
                                 plain.go == kPyroblast && plain.goWindow > 0 && !plain.failed;

            std::string hits;
            const uint32 hitSteps[] = { kInstantStep, kSwappedStep, kPlainStep };
            for (const uint32 k : hitSteps)
            {
                Seen const& seen = st.seen[k];
                hits += (hits.empty() ? "" : ", ") + std::string("step ") + U(k + 1) + " " +
                        (!seen.logRead ? std::string("none") : U(seen.amount) + (seen.crit ? " crit" : "") +
                         (InBand(seen.amount, kHitLow, kHitHigh) ? " in" : " outside") + " the band");
            }
            const std::string detail =
                "step 2 " + PathText(instant) + ", cost " + U(instantSeen.cost) + ", 92315 on the Camel at the read " +
                (Kept(st, kInstantStep, "dot") == 1 ? "yes" : "no") + ", 48108 on him at the read " +
                (instantSeen.holder.empty() ? std::string("unread") : instantSeen.holder) + "; step 3 " + PathText(refused) +
                "; step 4, 11366 sent, " + PathText(swapped) + ", 48108 on him at the read " +
                (swappedSeen.holder.empty() ? std::string("unread") : swappedSeen.holder) +
                "; step 5, 11366 sent, " + PathText(plain) + "; the hits against " + U(kHitLow) + ".." + U(kHitHigh) + ": " + hits + ")";
            return value + (instantOk && refusedOk && swappedOk && plainOk ? "(OK: " : "(BUG: ") + detail;
        }

    private:
        static constexpr uint32 kPyroblast = 11366;
        static constexpr uint32 kPyroblastInstant = 92315;
        static constexpr uint32 kHotStreak = 48108;
        static constexpr uint32 kPlainCastTime = 3500;
        static constexpr uint32 kPlainEveryMs = 6000;
        static constexpr uint32 kHitLow = 3974;
        static constexpr uint32 kHitHigh = 4404;
        static constexpr uint32 kInstantStep = 1;
        static constexpr uint32 kRefusedStep = 2;
        static constexpr uint32 kSwappedStep = 3;
        static constexpr uint32 kPlainStep = 4;

        /// What a step's packets of its cast count held, as text.
        static std::string PathText(CastPath const& path)
        {
            return "start " + (path.start ? U(path.start) + " cast time " + U(path.castTime) + " in window " + std::to_string(path.startWindow)
                                          : std::string("none")) +
                   ", go " + (path.go ? U(path.go) + " in window " + std::to_string(path.goWindow) : std::string("none")) +
                   ", refusal " + (path.failed ? U(path.failed) + " " + CastResultName(path.result) : std::string("none"));
        }
    };

    void RegisterMagePyroblastScenarios(Runner& r)
    {
        r.Register(new MageFirePyroblastHaste());
        r.Register(new MageFirePyroblastRefresh());
        r.Register(new MageFirePyroblastPath());
    }
}
