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
 * @file ScenariosMageOrb.cpp
 * @brief Scenarios mirroring `spells/classes/mage/fire/Orb.cpp`: MageFireFlameOrb (971), MageFireFlameOrbSkips (973),
 * MageFireFlameOrbDescends (974), MageFireFlameOrbDownhill (975), MageFireFlameOrbClimbs (976),
 * MageFireFlameOrbOwnerHit (944), MageFrostFrostfireOrb (1017), MageFrostFrostfireOrbProcs (1120),
 * MageFrostFrostfireOrbPins (1477).
 */

namespace Harness
{
    /**
     * S971 `mage-fire-flame-orb`: Flame Orb (82731) on a staged Fire mage with Fire Power 3 (54734, whose proc
     * chance, 100, is the orb's chance to explode). Staged: Burning Soul 3, Improved Fire Blast 2 and Fire Power 3;
     * Flame Orb learned. The Camel stands ten yards in front of him and casts Hit Me (100446, +20% spell hit
     * for whoever casts at it) on itself at its spawn: the orb's hit and its explosion are the orb's own rolls, at his
     * level (96% against a level-85 Camel), which the Camel's aura caps at 100%; an aura on him would not reach them.
     * One step: Flame Orb, an aura cast under the crit aura at +100, so every hit and the explosion crit; kStepMs to
     * the end. His 82731 casts the summon 84765, which puts the orb 44214 at his point for 18 s, flying ahead at
     * 10 yards a second; the orb's aura 82690 casts its scan 82734 every 500 ms, which snares the orb (82736) on its
     * first enemy within 10 yards and casts the orb's hit 82739 at the closest enemy once a second while the snare
     * holds; when the snare runs out the orb casts Fire Power's explosion 83619 and goes.
     *
     * The scan is centred on the orb's placement, which the engine writes from its spline every 400 ms of flight
     * (Unit::UpdateSplineMovement). The orb's flight starts 100 ms after the cast and the placement is written at
     * 200 ms (1 yard out), 600 ms (5), 1000 ms (9), and so on; the scans come at 500 ms, 1000 ms, 1500 ms. So the
     * first scan is centred 1 yard out while the orb itself is 4 yards out, and each later scan is centred a few
     * yards behind the orb the same way. A Camel 10 yards out, about 0.9 yards off the orb's line, is 9.05
     * yards from the first scan's centre: the orb finds it there, 7 yards ahead, slows to 1 yard a second from
     * its fourth yard, makes its fifteenth hit 14 s later from about 18 yards out (8 from the Camel) and explodes
     * a second after that from about 19 (9 from the Camel), both within the 10 yards of the hit's scan and the
     * explosion. The early reads note the placement and the spline position around the first two scans.
     *
     * His orb is the one creature 44214 within kOrbSearchRange of him: kEarlyReadsMs after the cast its placement, its
     * spline position, the Camel's distance and its snare are noted; at the step's read its holders of 82690 and 82736
     * and its run speed rate are read; kLateReadMs after the cast, between its last hit and the snare's end, its
     * position is noted; and at the end it is looked for again.
     *
     * `orb`: `hits=<82739 damage logs on the Camel> explosion=<83619 damage logs on the Camel> snared=<yes when the
     * orb held 82736 at the read> hover=<yes when its movement flags carried MOVEFLAG_HOVER at the read>
     * height=<its UNIT_FIELD_HOVERHEIGHT at the read> lift=<its z over the ground under it kLiftReadMs after the
     * cast, in its first tick, where the placement is still the lifted spawn>`; OK when there are kOrbHits hits,
     * each his and a crit of kHitLow..kHitHigh, one explosion, his and a crit of kBlastLow..kBlastHigh, the orb at
     * the read holds 82690 and 82736 at a run speed rate of its template's SpeedRun times kSnareRate, it hovers at a
     * height of 1.0, its lift is a hover height, 1.00 within kLiftTolerance, and no orb is left at the end.
     *
     * The bands, at kSpellPower staged (fire spell power 1197 with his intellect): the base damage is the orb's, at
     * the level it takes from its owner, and the mage supplies the spell power, the done mods and the crit. A hit is
     * (228..292, the hit's scaling 0.278 of the level-85 value 937.33 with a quarter of variance, + int(1197 x 0.134)
     * = 160) x 1.25 (Fire Specialization) x 1.03
     * (Fire Power), truncated, 499..581, then the crit: half again and 33% of that, 994..1158. The explosion is
     * (1134..1336, 1.318 of the same value with 0.164 of variance, + int(1197 x 0.193) = 231) x 1.2875, 1757..2017,
     * then the crit, 3504..4023.
     */
    class MageFireFlameOrb : public MageProcScenario
    {
    public:
        MageFireFlameOrb() : MageFireFlameOrb("mage-fire-flame-orb", 971, "orb") {}

        void Prepare() override
        {
            m_read = OrbRead();
            m_orbShare = Combat::OwnerHitShare();
            m_lift = 0.0f;
            m_liftRead = false;
            m_player = ObjectGuid();
            m_camel = ObjectGuid();
            MageProcScenario::Prepare();
        }

    protected:
        MageFireFlameOrb(char const* name, int order, char const* category) : MageProcScenario(name, order, category) {}

        std::vector<std::pair<uint32, uint32> > Talents() const override
        {
            return { { 10531, 2 }, { 10523, 1 }, { 11434, 2 } };
        }
        std::vector<uint32> Spells() const override { return { kFlameOrb }; }
        int32 SpellPower() const override { return kSpellPower; }
        uint32 TargetAura() const override { return kHitMe; }

        std::vector<Step> Steps() const override
        {
            Step cast = AuraCast(kFlameOrb, kStepMs);
            cast.crit = true;
            return { cast };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return {
                // 82731: 26 fields, fnv 53501c97
                { 82731, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 84765: 26 fields, fnv 83712bbf
                { 84765, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 44214 }, { "eff0.EffectMiscValue_1", 3019 }, { "eff0.EffectRadiusIndex_0", 36 }, { "eff0.ImplicitTarget_0", 47 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 82690: 49 fields, fnv 738c6c61
                { 82690, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 23 }, { "eff0.EffectAuraPeriod", 500 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 82734 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 104 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 82734: 26 fields, fnv af0731ee
                { 82734, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 1000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.ImplicitTarget_0", 18 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 82736: 26 fields, fnv 63cfd739
                { 82736, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -90 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 82739: 26 fields, fnv 47d44820
                { 82739, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 174 }, { "eff0.EffectBonusCoefficient", 1040791372 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 22 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 83619: 26 fields, fnv dea68555
                { 83619, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1000 }, { "eff0.EffectBonusCoefficient", 1044750795 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.EffectSpellClassMask.Flags", 4194325 }, { "eff0.ImplicitTarget_0", 87 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 54734: 26 fields, fnv 601fb247
                { 54734, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 4 }, { "eff0.EffectSpellClassMask.Flags", 17592186177537 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 100446: 72 fields, fnv d831e1e8
                { 100446, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 49 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 184 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 186 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 23434: 26 fields, fnv 6bb46cc2
                { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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

        void ReadOwn(St& st, uint32 k, bool atRead, Player* /*p*/, Creature* /*target*/) override
        {
            if (k != 0)
            {
                return;
            }
            m_player = st.player;
            m_camel = st.target;
            if (!atRead)
            {
                At(kLiftReadMs, [this]() { ReadLift(); });
                for (uint32 ms : kEarlyReadsMs)
                {
                    At(ms, [this, ms]() { ReadEarly(ms); });
                }
                return;
            }
            m_read = OrbRead();
            m_read.done = true;
            Creature* orb = LiveOrb(m_read.alive);
            if (orb && m_read.alive == 1)
            {
                m_read.scan = orb->Auras().HasAura(kOrbAura);
                m_read.snared = orb->Auras().HasAura(kSnare);
                m_read.runRate = orb->GetSpeedRate(MOVE_RUN);
                m_read.hover = (orb->WireFlags() & MOVEFLAG_HOVER) != 0;
                m_read.height = orb->GetFloatValue(UNIT_FIELD_HOVERHEIGHT);
                m_orbShare = Combat::OwnerShareOf(*orb);
            }
            At(kLateReadMs - CastReadMs(), [this]() { ReadLate(); });

            char buf[320];
            if (!orb)
            {
                snprintf(buf, sizeof(buf), "no creature %u within %.0f yd of him", kOrb, kOrbSearchRange);
                m_rec.Note(buf);
                return;
            }
            Geometry::Placement const& spawn = orb->Spawn();
            snprintf(buf, sizeof(buf),
                     "%u creature(s) %u within %.0f yd of him; the orb spawned at (%.2f, %.2f, %.2f) facing %.4f, now at (%.2f, %.2f, %.2f), "
                     "%.2f yd from the Camel; %u %s, %u %s, run speed rate %.6f",
                     m_read.alive, kOrb, kOrbSearchRange, spawn.X(), spawn.Y(), spawn.Z(), spawn.Facing(), orb->Where().X(),
                     orb->Where().Y(), orb->Where().Z(), CamelDistance(*orb), kOrbAura, m_read.scan ? "held" : "not held", kSnare,
                     m_read.snared ? "held" : "not held", m_read.runRate);
            m_rec.Note(buf);
        }

        std::string Own(St const& st) const override
        {
            const uint64 camel = st.target.GetRawValue();
            const uint64 mage = st.player.GetRawValue();
            std::vector<Hit> hits, blasts;
            uint32 elsewhere = 0;
            const char* suffixes[] = { "", "+tick", "-read", "-read+tick" };
            for (uint32 k = 0; k < st.steps.size(); ++k)
            {
                for (const char* suffix : suffixes)
                {
                    std::vector<Recorder::Seen const*> logs = m_rec.SeenIn("step" + U(k + 1) + suffix, SMSG_SPELLNONMELEEDAMAGELOG);
                    for (size_t i = 0; i < logs.size(); ++i)
                    {
                        Trace::SpellDamageLog log;
                        if (logs[i]->payload.empty() || !Trace::ReadSpellDamageLog(&logs[i]->payload[0], logs[i]->payload.size(), log) ||
                            (log.spell != kHit && log.spell != kBlast))
                        {
                            continue;
                        }
                        if (log.target != camel)
                        {
                            ++elsewhere;
                            continue;
                        }
                        const Hit hit = { log.damage, (log.hitInfo & 0x2) != 0, log.attacker == mage };
                        (log.spell == kHit ? hits : blasts).push_back(hit);
                    }
                }
            }

            uint32 left = 0;
            const std::vector<Creature*> orbs = Orbs(st.player);
            left = uint32(orbs.size());
            CreatureInfo const* info = ObjectMgr::GetCreatureTemplate(kOrb);
            const float wantedRate = info ? info->SpeedRun * kSnareRate : 0.0f;

            bool ok = hits.size() == kOrbHits && blasts.size() == 1 && elsewhere == 0 && left == 0 && m_read.done &&
                      m_read.alive == 1 && m_read.scan && m_read.snared && info && std::fabs(m_read.runRate - wantedRate) < kRateTolerance &&
                      m_read.hover && std::fabs(m_read.height - 1.0f) < kHeightTolerance && m_liftRead &&
                      std::fabs(m_lift - kLift) < kLiftTolerance;
            std::string hitText;
            for (size_t i = 0; i < hits.size(); ++i)
            {
                ok = ok && hits[i].crit && hits[i].his && hits[i].amount >= kHitLow && hits[i].amount <= kHitHigh;
                hitText += (i ? "/" : "") + U(hits[i].amount) + (hits[i].crit ? "c" : "") + (hits[i].his ? "" : "!");
            }
            std::string blastText;
            for (size_t i = 0; i < blasts.size(); ++i)
            {
                ok = ok && blasts[i].crit && blasts[i].his && blasts[i].amount >= kBlastLow && blasts[i].amount <= kBlastHigh;
                blastText += (i ? "/" : "") + U(blasts[i].amount) + (blasts[i].crit ? "c" : "") + (blasts[i].his ? "" : "!");
            }

            char hoverText[64];
            snprintf(hoverText, sizeof(hoverText), " hover=%s height=%.2f lift=%.2f", m_read.hover ? "yes" : "no", m_read.height, m_lift);
            const std::string value = "hits=" + U(uint32(hits.size())) + " explosion=" + U(uint32(blasts.size())) + " snared=" +
                                      (m_read.snared ? "yes" : "no") + hoverText;
            char buf[256];
            snprintf(buf, sizeof(buf), "; at the read %u orb(s), %u %s, %u %s, run speed rate %.6f against %.6f; %u orb(s) at the end",
                     m_read.alive, kOrbAura, m_read.scan ? "held" : "not held", kSnare, m_read.snared ? "held" : "not held",
                     m_read.runRate, wantedRate, left);
            const std::string detail = "the hits " + (hitText.empty() ? std::string("none") : hitText) + " (" + U(kHitLow) + ".." +
                                       U(kHitHigh) + "); the explosion " + (blastText.empty() ? std::string("none") : blastText) + " (" +
                                       U(kBlastLow) + ".." + U(kBlastHigh) + "); " + U(elsewhere) + " on other units" + buf;
            return (ok ? "OK(" : "BUG(") + value + "; " + detail + ")";
        }

        /// The share the orb held at the step's read.
        Combat::OwnerHitShare m_orbShare;

    private:
        /// What the step's read found of his orb.
        struct OrbRead
        {
            bool done = false;
            uint32 alive = 0;                           ///< the live creatures 44214 within kOrbSearchRange of him
            bool scan = false;                          ///< the orb held 82690
            bool snared = false;                        ///< the orb held 82736
            float runRate = 0.0f;                       ///< the orb's run speed rate
            bool hover = false;                         ///< the orb's movement flags carried MOVEFLAG_HOVER
            float height = 0.0f;                        ///< the orb's UNIT_FIELD_HOVERHEIGHT
        };

        /// One damage log of the orb's hit or explosion on the Camel.
        struct Hit
        {
            uint32 amount;
            bool crit;
            bool his;                                   ///< the log names him as the attacker
        };

        /// Every creature 44214 within kOrbSearchRange of the player `player`, found through his map's grid.
        std::vector<Creature*> Orbs(ObjectGuid const& player) const
        {
            std::vector<Creature*> out;
            Player* p = sPlayerRegistry.Find(player);
            if (!p || !p->IsInWorld())
            {
                return out;
            }
            std::list<Creature*> found;
            MaNGOS::AllCreaturesOfEntryInRangeCheck check(p, kOrb, kOrbSearchRange);
            MaNGOS::CreatureListSearcher<MaNGOS::AllCreaturesOfEntryInRangeCheck> searcher(found, check);
            Cell::VisitGridObjects(p, searcher, kOrbSearchRange);
            out.assign(found.begin(), found.end());
            return out;
        }

        /// The first live creature 44214 within kOrbSearchRange of him, and in `alive` how many there are; NULL for none.
        Creature* LiveOrb(uint32& alive) const
        {
            Creature* orb = NULL;
            alive = 0;
            const std::vector<Creature*> orbs = Orbs(m_player);
            for (Creature* found : orbs)
            {
                if (found->IsAlive())
                {
                    ++alive;
                    orb = orb ? orb : found;
                }
            }
            return orb;
        }

        /// The Camel's distance from the orb's placement, which the orb's scan and its explosion are centred on; -1
        /// when the Camel is gone.
        float CamelDistance(Creature const& orb) const
        {
            Creature* camel = Get(m_camel);
            return camel ? orb.Where().DistanceTo(camel->Where()) : -1.0f;
        }

        /// kLiftReadMs after the cast, in the orb's first tick: its z over the ground under it.
        void ReadLift()
        {
            uint32 alive = 0;
            Creature* orb = LiveOrb(alive);
            if (orb && sPlayerRegistry.Find(m_player))
            {
                m_lift = orb->Where().Z() - Ground(orb->Where().X(), orb->Where().Y(), orb->Where().Z());
                m_liftRead = true;
            }
        }

        /// `ms` after the cast, around the orb's first scans: the orb's placement, where its spline has it, the Camel's
        /// distance from the placement, and whether the orb holds its snare.
        void ReadEarly(uint32 ms)
        {
            uint32 alive = 0;
            Creature* orb = LiveOrb(alive);
            char buf[320];
            if (!orb)
            {
                snprintf(buf, sizeof(buf), "%u ms after the cast: no creature %u within %.0f yd of him", ms, kOrb, kOrbSearchRange);
                m_rec.Note(buf);
                return;
            }
            float sx = orb->Where().X();
            float sy = orb->Where().Y();
            float sz = orb->Where().Z();
            if (orb->movespline && !orb->movespline->Finalized())
            {
                Movement::Location const live = orb->movespline->ComputePosition();
                sx = live.x;
                sy = live.y;
                sz = live.z;
            }
            snprintf(buf, sizeof(buf),
                     "%u ms after the cast: the orb's placement (%.2f, %.2f, %.2f), %.2f yd from the Camel; its spline at (%.2f, %.2f, %.2f); %u %s",
                     ms, orb->Where().X(), orb->Where().Y(), orb->Where().Z(), CamelDistance(*orb), sx, sy, sz, kSnare,
                     orb->Auras().HasAura(kSnare) ? "held" : "not held");
            m_rec.Note(buf);
        }

        /// kLateReadMs after the cast, between the orb's last hit and the end of its snare: where the orb is.
        void ReadLate()
        {
            uint32 alive = 0;
            Creature* orb = LiveOrb(alive);
            char buf[256];
            if (orb)
            {
                snprintf(buf, sizeof(buf), "%u ms after the cast: %u orb(s); the orb at (%.2f, %.2f, %.2f), %.2f yd from the Camel, %u %s",
                         kLateReadMs, alive, orb->Where().X(), orb->Where().Y(), orb->Where().Z(), CamelDistance(*orb), kSnare,
                         orb->Auras().HasAura(kSnare) ? "held" : "not held");
            }
            else
            {
                snprintf(buf, sizeof(buf), "%u ms after the cast: no creature %u within %.0f yd of him", kLateReadMs, kOrb, kOrbSearchRange);
            }
            m_rec.Note(buf);
        }

        static constexpr uint32 kFlameOrb = 82731;
        static constexpr uint32 kOrb = 44214;
        static constexpr uint32 kOrbAura = 82690;
        static constexpr uint32 kSnare = 82736;
        static constexpr uint32 kHit = 82739;
        static constexpr uint32 kBlast = 83619;
        static constexpr uint32 kHitMe = 100446;
        static constexpr int32 kSpellPower = 1000;
        static constexpr float kOrbSearchRange = 40.0f;
        static constexpr uint32 kStepMs = 20000;
        static constexpr uint32 kEarlyReadsMs[4] = { 400, 500, 900, 1000 };
        static constexpr uint32 kLateReadMs = 15500;
        static constexpr size_t kOrbHits = 15;
        static constexpr uint32 kHitLow = 994;
        static constexpr uint32 kHitHigh = 1158;
        static constexpr uint32 kBlastLow = 3504;
        static constexpr uint32 kBlastHigh = 4023;
        static constexpr float kSnareRate = 0.1f;
        static constexpr float kRateTolerance = 0.0001f;
        static constexpr float kHeightTolerance = 0.001f;
        static constexpr uint32 kLiftReadMs = 10;
        static constexpr float kLift = 1.0f;
        static constexpr float kLiftTolerance = 0.01f;

        OrbRead m_read;
        float m_lift = 0.0f;                            ///< the orb's z over the ground under it, in its first tick
        bool m_liftRead = false;                        ///< the first-tick read found the orb
        ObjectGuid m_player;
        ObjectGuid m_camel;
    };

    /**
     * S973 `mage-fire-flame-orb-skips`: Flame Orb's two target rules. A staged Fire mage without Fire Power (Burning
     * Soul 3 alone, so the orb never explodes) casts Polymorph (118) on a second Camel and then Flame Orb. Beside the
     * first Camel, ten yards out with Hit Me (100446) on it as in 971, stand the second Camel six yards out and a
     * Chicken (621, a critter, hostile to him) three yards out, both nearer the orb's line than the first Camel: the
     * second Camel 5 yards from the first scan's centre (1 yard out) and the Chicken 2, the first Camel 9.2. The orb's
     * scan skips the critter and the polymorphed Camel and finds the first Camel, and its hits go to the first Camel
     * alone.
     *
     * `skips`: `hits=<82739 damage logs on the first Camel> sheep=<up when the second Camel holds 118 at the end>
     * critter=<unhurt when the Chicken is alive at its full health at the end> elsewhere=<82739 and 83619 damage logs
     * on any other unit>`; OK when there are kOrbHits hits, the second Camel holds 118, the Chicken is unhurt,
     * nothing elsewhere, no 83619 log on the first Camel and no orb is left at the end.
     */
    class MageFireFlameOrbSkips : public MageProcScenario
    {
    public:
        MageFireFlameOrbSkips() : MageProcScenario("mage-fire-flame-orb-skips", 973, "skips") {}

        void Prepare() override
        {
            m_chicken = ObjectGuid();
            MageProcScenario::Prepare();
            // The base schedules its steps by time, so none has run when it returns.
            Creature* chicken = Spawn(kChicken, P0.x + 3.0f, P0.y, Ground(P0.x + 3.0f, P0.y, P0.z), 3.14159f);
            if (chicken)
            {
                chicken->SetDefaultMovementType(CREATURE_MOVEMENT_IDLE);
                chicken->GetMotionMaster()->Initialize();
                Silence(chicken);
                m_chicken = chicken->GetObjectGuid();
            }
        }

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override
        {
            return { { 10531, 2 } };
        }
        std::vector<uint32> Spells() const override { return { kFlameOrb, kPolymorph }; }
        int32 SpellPower() const override { return kSpellPower; }
        uint32 TargetAura() const override { return kHitMe; }
        std::vector<std::pair<float, float> > ExtraTargets() const override
        {
            return { { -4.0f, 0.0f } };
        }

        std::vector<Step> Steps() const override
        {
            Step orb = AuraCast(kFlameOrb, kStepMs);
            orb.crit = true;
            return { AuraCastAt(kPolymorph, 1, kPolymorphEveryMs), orb };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return {
                // 82731: 26 fields, fnv 53501c97
                { 82731, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 84765: 26 fields, fnv 83712bbf
                { 84765, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 44214 }, { "eff0.EffectMiscValue_1", 3019 }, { "eff0.EffectRadiusIndex_0", 36 }, { "eff0.ImplicitTarget_0", 47 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 82690: 49 fields, fnv 738c6c61
                { 82690, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 23 }, { "eff0.EffectAuraPeriod", 500 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 82734 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 104 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 82734: 26 fields, fnv af0731ee
                { 82734, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 1000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.ImplicitTarget_0", 18 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 82736: 26 fields, fnv 63cfd739
                { 82736, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -90 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 82739: 26 fields, fnv 47d44820
                { 82739, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 174 }, { "eff0.EffectBonusCoefficient", 1040791372 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 22 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 118: 49 fields, fnv ffbe2272
                { 118, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 56 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 16372 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 100446: 72 fields, fnv d831e1e8
                { 100446, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 49 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 184 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 186 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 23434: 26 fields, fnv 6bb46cc2
                { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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

        std::string Own(St const& st) const override
        {
            const uint64 first = st.targets.empty() ? 0 : st.targets[0].GetRawValue();
            uint32 hits = 0, blasts = 0, elsewhere = 0;
            const char* suffixes[] = { "", "+tick", "-read", "-read+tick" };
            for (uint32 k = 0; k < st.steps.size(); ++k)
            {
                for (const char* suffix : suffixes)
                {
                    std::vector<Recorder::Seen const*> logs = m_rec.SeenIn("step" + U(k + 1) + suffix, SMSG_SPELLNONMELEEDAMAGELOG);
                    for (size_t i = 0; i < logs.size(); ++i)
                    {
                        Trace::SpellDamageLog log;
                        if (logs[i]->payload.empty() || !Trace::ReadSpellDamageLog(&logs[i]->payload[0], logs[i]->payload.size(), log) ||
                            (log.spell != kHit && log.spell != kBlast))
                        {
                            continue;
                        }
                        if (log.target != first)
                        {
                            ++elsewhere;
                        }
                        else if (log.spell == kHit)
                        {
                            ++hits;
                        }
                        else
                        {
                            ++blasts;
                        }
                    }
                }
            }

            Creature* sheep = st.targets.size() > 1 ? Get(st.targets[1]) : NULL;
            const bool sheepUp = sheep && sheep->Auras().HasAura(kPolymorph);
            Creature* chicken = Get(m_chicken);
            const bool unhurt = chicken && chicken->IsAlive() && chicken->GetHealth() == chicken->GetMaxHealth();
            uint32 left = 0;
            if (Player* p = sPlayerRegistry.Find(st.player))
            {
                std::list<Creature*> found;
                MaNGOS::AllCreaturesOfEntryInRangeCheck check(p, kOrb, kOrbSearchRange);
                MaNGOS::CreatureListSearcher<MaNGOS::AllCreaturesOfEntryInRangeCheck> searcher(found, check);
                Cell::VisitGridObjects(p, searcher, kOrbSearchRange);
                left = uint32(found.size());
            }

            const bool ok = hits == kOrbHits && blasts == 0 && elsewhere == 0 && sheepUp && unhurt && left == 0;
            const std::string value = "hits=" + U(hits) + " sheep=" + (sheepUp ? "up" : "down") + " critter=" + (unhurt ? "unhurt" : "hurt") +
                                      " elsewhere=" + U(elsewhere);
            return (ok ? "OK(" : "BUG(") + value + "; " + U(blasts) + " explosion log(s) on the first Camel; " + U(left) + " orb(s) at the end)";
        }

    private:
        static constexpr uint32 kFlameOrb = 82731;
        static constexpr uint32 kPolymorph = 118;
        static constexpr uint32 kOrb = 44214;
        static constexpr uint32 kHit = 82739;
        static constexpr uint32 kBlast = 83619;
        static constexpr uint32 kHitMe = 100446;
        static constexpr uint32 kChicken = 621;
        static constexpr int32 kSpellPower = 1000;
        static constexpr float kOrbSearchRange = 40.0f;
        static constexpr uint32 kStepMs = 20000;
        static constexpr uint32 kPolymorphEveryMs = 2000;
        static constexpr size_t kOrbHits = 15;

        ObjectGuid m_chicken;
    };

    /**
     * S974 `mage-fire-flame-orb-descends`: Flame Orb cast from a height. The mage of 971 (same talents, spells, spell
     * power and Camel) stands kPlayerLift yards above the ground (PlayerLift) and casts Flame Orb once. The summon puts
     * the orb at his exact point; the orb glides forward at its flight speed while it sinks on the slow-fall curve to
     * one hover height above the ground, then flies level from there on the same line. Reads at kEarlyReadsMs after the
     * cast and at the step's read: the orb's spline and placement, their distance ahead of the orb's spawn in the plane,
     * their z, and the orb's z over the ground under it.
     *
     * `descent`: `spawn=<the orb's placement z over the ground under it kStartReadMs after the cast, in the tick of
     * the orb's first update: after the glide is launched, before the placement moves, within 0.01 of kPlayerLift>
     * ahead400=<the spline's distance ahead of the spawn at the first read, kAheadLow..kAheadHigh>
     * sunk400=<the spline's z below the spawn's at the first read, kSunkLow..kSunkHigh>
     * ahead500=<the same distance at 500 ms, kAhead500Low..kAhead500High: a fall without the slow flag would be done
     * sooner and ahead of it> landed=<the orb's z over the ground under it at the last early read, 1.00 within 0.01,
     * with the orb kLandedAhead yards or more ahead> flew=<yes when at the step's read the spline's z is within
     * kBandLow..kBandHigh over the ground under it (the orb a hover height over it, as the ground rises and falls
     * along the line), the placement is on the spawn's line within 0.01 and farther ahead than at the last early
     * read>`; OK when all hold. The orb's hits and explosion are counted in the detail, not pinned. The glide is
     * launched with the orb's first update, 100 ms after the cast, at 10 yd/s: at the first read it has run 0.3 s,
     * 3.00 yd ahead and 0.87 yd down the slow-fall curve.
     */
    class MageFireFlameOrbDescends : public MageProcScenario
    {
    public:
        MageFireFlameOrbDescends() : MageFireFlameOrbDescends("mage-fire-flame-orb-descends", 974, "descent") {}

        void Prepare() override
        {
            for (OrbSample& sample : m_early)
            {
                sample = OrbSample();
            }
            m_final = OrbSample();
            m_start = OrbSample();
            m_player = ObjectGuid();
            MageProcScenario::Prepare();
        }

    protected:
        MageFireFlameOrbDescends(char const* name, int order, char const* category) : MageProcScenario(name, order, category) {}

        float PlayerLift() const override { return kPlayerLift; }
        std::vector<std::pair<uint32, uint32> > Talents() const override
        {
            return { { 10531, 2 }, { 10523, 1 }, { 11434, 2 } };
        }
        std::vector<uint32> Spells() const override { return { kFlameOrb }; }
        int32 SpellPower() const override { return kSpellPower; }
        uint32 TargetAura() const override { return kHitMe; }

        std::vector<Step> Steps() const override
        {
            Step cast = AuraCast(kFlameOrb, kStepMs);
            cast.crit = true;
            return { cast };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return {
                // 82731: 26 fields, fnv 53501c97
                { 82731, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 84765: 26 fields, fnv 83712bbf
                { 84765, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 44214 }, { "eff0.EffectMiscValue_1", 3019 }, { "eff0.EffectRadiusIndex_0", 36 }, { "eff0.ImplicitTarget_0", 47 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 82690: 49 fields, fnv 738c6c61
                { 82690, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 23 }, { "eff0.EffectAuraPeriod", 500 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 82734 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 104 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 82734: 26 fields, fnv af0731ee
                { 82734, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 1000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.ImplicitTarget_0", 18 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 82736: 26 fields, fnv 63cfd739
                { 82736, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -90 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 82739: 26 fields, fnv 47d44820
                { 82739, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 174 }, { "eff0.EffectBonusCoefficient", 1040791372 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 22 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 83619: 26 fields, fnv dea68555
                { 83619, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1000 }, { "eff0.EffectBonusCoefficient", 1044750795 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.EffectSpellClassMask.Flags", 4194325 }, { "eff0.ImplicitTarget_0", 87 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 54734: 26 fields, fnv 601fb247
                { 54734, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 4 }, { "eff0.EffectSpellClassMask.Flags", 17592186177537 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 100446: 72 fields, fnv d831e1e8
                { 100446, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 49 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 184 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 186 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 23434: 26 fields, fnv 6bb46cc2
                { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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

        void ReadOwn(St& st, uint32 k, bool atRead, Player* /*p*/, Creature* /*target*/) override
        {
            if (k != 0)
            {
                return;
            }
            m_player = st.player;
            if (atRead)
            {
                Sample(m_final, "at the step's read");
                return;
            }
            At(kStartReadMs, [this]() { Sample(m_start, "at the start"); });
            for (size_t i = 0; i < kEarlyCount; ++i)
            {
                At(kEarlyReadsMs[i], [this, i]() { Sample(m_early[i], std::to_string(kEarlyReadsMs[i]) + " ms after the cast"); });
            }
        }

        std::string Own(St const& st) const override
        {
            uint32 hits = 0, blasts = 0;
            const uint64 camel = st.target.GetRawValue();
            const char* suffixes[] = { "", "+tick", "-read", "-read+tick" };
            for (uint32 k = 0; k < st.steps.size(); ++k)
            {
                for (const char* suffix : suffixes)
                {
                    std::vector<Recorder::Seen const*> logs = m_rec.SeenIn("step" + U(k + 1) + suffix, SMSG_SPELLNONMELEEDAMAGELOG);
                    for (size_t i = 0; i < logs.size(); ++i)
                    {
                        Trace::SpellDamageLog log;
                        if (logs[i]->payload.empty() || !Trace::ReadSpellDamageLog(&logs[i]->payload[0], logs[i]->payload.size(), log) ||
                            log.target != camel)
                        {
                            continue;
                        }
                        hits += log.spell == kHit ? 1 : 0;
                        blasts += log.spell == kBlast ? 1 : 0;
                    }
                }
            }

            const OrbSample& first = m_early[0];
            const OrbSample& last = m_early[kEarlyCount - 1];
            const OrbSample& second = m_early[1];
            const bool spawnOk = m_start.found && std::fabs(m_start.placeRise - kPlayerLift) < kTolerance;
            const bool ahead500Ok = second.found && second.splineAhead >= kAhead500Low && second.splineAhead <= kAhead500High;
            const bool aheadOk = first.found && first.splineAhead >= kAheadLow && first.splineAhead <= kAheadHigh;
            const bool sunkOk = first.found && first.splineSunk >= kSunkLow && first.splineSunk <= kSunkHigh;
            const bool landedOk = last.found && std::fabs(last.placeRise - 1.0f) < kTolerance && last.placeAhead >= kLandedAhead;
            const bool heightOk = m_final.splineRise >= kBandLow && m_final.splineRise <= kBandHigh;
            const bool flewOk = last.found && m_final.found && heightOk && std::fabs(m_final.placeSide) < kTolerance &&
                                m_final.placeAhead > last.placeAhead;

            char value[160];
            snprintf(value, sizeof(value), "spawn=%.2f ahead400=%.2f sunk400=%.2f ahead500=%.2f landed=%.2f flew=%s", m_start.placeRise,
                     first.splineAhead, first.splineSunk, second.splineAhead, last.placeRise, flewOk ? "yes" : "no");
            std::string reads;
            for (size_t i = 0; i < kEarlyCount; ++i)
            {
                reads += (i ? ", " : "") + std::to_string(kEarlyReadsMs[i]) + " ms: " + Describe(m_early[i]);
            }
            reads += ", at the step's read: " + Describe(m_final);
            return (spawnOk && aheadOk && sunkOk && ahead500Ok && landedOk && flewOk ? "OK(" : "BUG(") + std::string(value) + "; the reads: " + reads + "; " + U(hits) + " hit(s) and " + U(blasts) + " explosion(s) on the Camel)";
        }

    protected:
        /// What one read of the orb found.
        struct OrbSample
        {
            bool found = false;
            float spawnRise = 0.0f;                     ///< the orb's spawn z less the ground under its spawn
            float placeAhead = 0.0f;                    ///< its placement's distance from its spawn in the plane
            float placeZ = 0.0f;                        ///< its placement's z
            float placeRise = 0.0f;                     ///< its placement's z less the ground under it
            float placeSide = 0.0f;                     ///< its placement's distance from the line its spawn faces
            float splineAhead = 0.0f;                   ///< its spline's distance from its spawn in the plane
            float splineSunk = 0.0f;                    ///< its spawn's z less its spline's
            float splineRise = 0.0f;                    ///< its spline's z over the ground under the spline
            float spawnGround = 0.0f;                   ///< the ground under its spawn
            float placeGround = 0.0f;                   ///< the ground under its placement
            bool moving = false;                        ///< its spline was still running at the read
        };

        static std::string Describe(OrbSample const& s)
        {
            char buf[128];
            if (!s.found)
            {
                return "no orb";
            }
            snprintf(buf, sizeof(buf), "placement %.2f ahead at %.2f (%.2f over the ground), spline %.2f ahead and %.2f below the spawn", s.placeAhead,
                     s.placeZ, s.placeRise, s.splineAhead, s.splineSunk);
            return buf;
        }

        /// How far from him the orb is looked for, in yards.
        virtual float SearchRange() const { return kOrbSearchRange; }

        /// The first live creature 44214 within SearchRange of him, or NULL.
        Creature* FindOrb() const
        {
            Player* p = sPlayerRegistry.Find(m_player);
            if (!p || !p->IsInWorld())
            {
                return NULL;
            }
            std::list<Creature*> found;
            MaNGOS::AllCreaturesOfEntryInRangeCheck check(p, kOrb, SearchRange());
            MaNGOS::CreatureListSearcher<MaNGOS::AllCreaturesOfEntryInRangeCheck> searcher(found, check);
            Cell::VisitGridObjects(p, searcher, SearchRange());
            for (Creature* orb : found)
            {
                if (orb->IsAlive())
                {
                    return orb;
                }
            }
            return NULL;
        }

        /// Notes and keeps what the orb's placement and spline show against its spawn.
        void Sample(OrbSample& out, std::string const& when)
        {
            Creature* orb = FindOrb();
            if (!orb)
            {
                m_rec.Note(when + ": no creature " + U(kOrb) + " within " + U(uint32(SearchRange())) + " yd of him");
                return;
            }
            Geometry::Placement const& spawn = orb->Spawn();
            float sx = orb->Where().X();
            float sy = orb->Where().Y();
            float sz = orb->Where().Z();
            if (orb->movespline && !orb->movespline->Finalized())
            {
                Movement::Location const live = orb->movespline->ComputePosition();
                sx = live.x;
                sy = live.y;
                sz = live.z;
            }
            out.found = true;
            out.moving = orb->movespline && !orb->movespline->Finalized();
            out.spawnGround = Ground(spawn.X(), spawn.Y(), spawn.Z());
            out.spawnRise = spawn.Z() - out.spawnGround;
            out.placeAhead = std::hypot(orb->Where().X() - spawn.X(), orb->Where().Y() - spawn.Y());
            out.placeZ = orb->Where().Z();
            out.placeGround = Ground(orb->Where().X(), orb->Where().Y(), orb->Where().Z());
            out.placeRise = orb->Where().Z() - out.placeGround;
            out.placeSide = (orb->Where().Y() - spawn.Y()) * std::cos(spawn.Facing()) -
                            (orb->Where().X() - spawn.X()) * std::sin(spawn.Facing());
            out.splineAhead = std::hypot(sx - spawn.X(), sy - spawn.Y());
            out.splineSunk = spawn.Z() - sz;
            out.splineRise = sz - Ground(sx, sy, sz);
            m_rec.Note(when + ": " + Describe(out) + "; its spawn is " + std::to_string(out.spawnRise) + " over the ground");
        }

        static constexpr uint32 kFlameOrb = 82731;
        static constexpr uint32 kOrb = 44214;
        static constexpr uint32 kHit = 82739;
        static constexpr uint32 kBlast = 83619;
        static constexpr uint32 kHitMe = 100446;
        static constexpr int32 kSpellPower = 1000;
        static constexpr float kOrbSearchRange = 40.0f;
        static constexpr uint32 kStepMs = 20000;
        static constexpr float kPlayerLift = 5.0f;
        static constexpr float kTolerance = 0.01f;
        static constexpr float kAheadLow = 2.5f;
        static constexpr float kAheadHigh = 3.5f;
        static constexpr float kSunkLow = 0.6f;
        static constexpr float kSunkHigh = 1.1f;
        static constexpr float kLandedAhead = 5.0f;
        static constexpr float kBandLow = 0.75f;
        static constexpr float kBandHigh = 2.5f;
        static constexpr float kAhead500Low = 3.75f;
        static constexpr float kAhead500High = 4.25f;
        static constexpr uint32 kStartReadMs = 10;
        static constexpr size_t kEarlyCount = 4;
        static constexpr uint32 kEarlyReadsMs[4] = { 400, 500, 900, 1000 };

        OrbSample m_early[4];
        OrbSample m_final;
        OrbSample m_start;                              ///< its placement in the first update's tick, before it moves
        ObjectGuid m_player;
    };

    /**
     * S975 `mage-fire-flame-orb-downhill`: the glide that starts in flight. The mage of 974 stands 1.5 yards over the
     * ground (PlayerLift), which is under two hover heights, facing 247.5 degrees (mostly toward -y, 22.5 degrees off it
     * toward -x), where the plain falls away about 0.8 yd over its first 10 yd and 1.2 yd over 20 (it rises on most
     * other bearings). He casts Flame Orb once. The orb spawns level with him, a hover height and a half over the
     * ground: it does not glide at its start. It flies level until the floor under it is two hover heights below its
     * line, then glides forward on the slow-fall curve to a hover height over the floor ahead and flies level again, and
     * so on down the slope. Reads every kReadMs from kReadMs after the cast, kReads of them (the last within the 40 yd the
     * orb is looked for and before the plain rises back over the orb's line): the orb's spline and
     * placement, their distance ahead of the orb's spawn in the plane, the spline's z below the spawn's, and the
     * spline's z over the ground under it.
     *
     * `glide`: `level=<the spline's z below the spawn's at the first read, 0.00 within 0.01: no glide at the start>
     * first=<the first read the spline is more than kDrop below the spawn's z: the glide began in flight> ahead=<the
     * orb's distance ahead gained between that read and the one before it, over kAheadGain: it kept flying forward while it
     * sank> over=<the lowest and the highest height of the spline over the ground under it at any read, within
     * kRiseLow..kRiseHigh (2.5: two hover heights, and half of one for the floor's fall in a tick): it never went
     * under its hover line, and the floor falling away did not leave it further over it> line=<yes when every read
     * has the placement on the spawn's line within 0.01>`, and the orb flies on after it lands: the read after
     * `first` has its spline farther ahead than `first`'s, and the last read has the placement farther ahead than at
     * the `first` read and at the same z within 0.01. OK when all hold. Hits are not read.
     */
    class MageFireFlameOrbDownhill : public MageFireFlameOrbDescends
    {
    public:
        MageFireFlameOrbDownhill() : MageFireFlameOrbDescends("mage-fire-flame-orb-downhill", 975, "glide") {}

        void Prepare() override
        {
            for (OrbSample& sample : m_samples)
            {
                sample = OrbSample();
            }
            MageFireFlameOrbDescends::Prepare();
        }

    protected:
        float PlayerLift() const override { return 1.5f; }
        float PlayerFacing() const override { return 4.31969f; }

        void ReadOwn(St& st, uint32 k, bool atRead, Player* /*p*/, Creature* /*target*/) override
        {
            if (k != 0 || atRead)
            {
                return;
            }
            m_player = st.player;
            for (size_t i = 0; i < kReads; ++i)
            {
                At(uint32(i + 1) * kReadMs, [this, i]() { Sample(m_samples[i], std::to_string((i + 1) * kReadMs) + " ms after the cast"); });
            }
        }

        std::string Own(St const& /*st*/) const override
        {
            const bool levelOk = m_samples[0].found && std::fabs(m_samples[0].splineSunk) < kTolerance;
            int first = -1;
            float lowest = 1000.0f;
            float highest = -1000.0f;
            bool lineOk = true;
            bool allFound = true;
            for (size_t i = 0; i < kReads; ++i)
            {
                OrbSample const& s = m_samples[i];
                if (!s.found)
                {
                    allFound = false;
                    continue;
                }
                if (first < 0 && s.splineSunk > kDrop)
                {
                    first = int(i);
                }
                lowest = std::min(lowest, s.splineRise);
                highest = std::max(highest, s.splineRise);
                lineOk = lineOk && std::fabs(s.placeSide) < kTolerance;
            }
            const float gained = first >= 1 ? m_samples[first].splineAhead - m_samples[first - 1].splineAhead : 0.0f;
            const bool glideOk = first >= 1 && gained >= kAheadGain;
            const bool overOk = allFound && lowest >= kRiseLow && highest <= kRiseHigh;
            const bool flewOk = first >= 0 && first + 1 < int(kReads) && m_samples[first].found &&
                                m_samples[first + 1].found && m_samples[kReads - 1].found &&
                                m_samples[first + 1].splineAhead > m_samples[first].splineAhead &&
                                std::fabs(m_samples[kReads - 1].placeZ - m_samples[first].placeZ) < kTolerance &&
                                m_samples[kReads - 1].placeAhead > m_samples[first].placeAhead;

            char value[200];
            snprintf(value, sizeof(value), "level=%.2f first=%d ahead=%.2f over=%.2f..%.2f line=%s", m_samples[0].splineSunk, first + 1, gained,
                     lowest, highest, lineOk ? "yes" : "no");
            std::string reads;
            for (size_t i = 0; i < kReads; ++i)
            {
                reads += (i ? ", " : "") + std::to_string((i + 1) * kReadMs) + " ms: " + Describe(m_samples[i]);
            }
            return (levelOk && glideOk && overOk && lineOk && flewOk ? "OK(" : "BUG(") + std::string(value) + "; the reads: " + reads + ")";
        }

    private:
        static constexpr size_t kReads = 6;
        static constexpr uint32 kReadMs = 400;
        static constexpr float kDrop = 0.1f;
        static constexpr float kAheadGain = 1.0f;
        static constexpr float kRiseLow = 0.99f;
        static constexpr float kRiseHigh = 2.5f;

        OrbSample m_samples[6];
    };

    /**
     * S976 `mage-fire-flame-orb-climbs`: the orb follows rising ground. The mage of 974 stands on the ground
     * (PlayerLift 0) facing 64 degrees (1.11701 rad), 26 degrees from +y toward +x, over a plain that rises 4.0 yd in
     * its first 30 yd and 6.5 by 50, falls back to 2.6 at 70, and rises again to 12.1 by 180, with no step over 1.8 yd
     * in 5 yd anywhere (a wall would stop a climb). His Camel stands kTargetDistance yd out on +x, 22 yd from the
     * line, so no scan of the orb finds it and the orb never snares. The orb is lifted to its hover line at its
     * spawn and flies its 18 s at 10 yd/s. It is read every kReadMs from kReadMs after the cast, kReads of them, the
     * first 98 yd of its flight for the first ten reads; the last two sit at about 107.7 yd, where the harness
     * stops updating the orb, so they read its last placement: the orb's spline and placement, their distance ahead
     * of the orb's spawn in the plane, the spline's z over the ground under it, whether the spline still ran, and the
     * placement's distance from the spawn's line.
     *
     * `climb`: `rise=<the ground under the orb at the last read less the ground under its spawn, kRiseMin or more:
     * the line rose> over=<the lowest and the highest height of the spline over the ground under it at any read,
     * within kBandLow..kBandHigh: a quarter hover height of sag under the hover line, and two hover heights over
     * it, with half of one for the floor's fall in a tick, where the glide takes over> pace=<the spline's distance
     * gained from the first read to the ninth, over their 8 s, kPaceMin or more: it keeps its pace on the slope>
     * standing=<the reads from the first to the ninth at which the spline had ended, 0: it never stood between
     * legs> line=<yes when every placement is on the spawn's line within 0.01>`; OK when every read found the orb
     * and all five hold. Hits are not read.
     */
    class MageFireFlameOrbClimbs : public MageFireFlameOrbDescends
    {
    public:
        MageFireFlameOrbClimbs() : MageFireFlameOrbDescends("mage-fire-flame-orb-climbs", 976, "climb") {}

        void Prepare() override
        {
            for (OrbSample& sample : m_samples)
            {
                sample = OrbSample();
            }
            MageFireFlameOrbDescends::Prepare();
        }

    protected:
        float PlayerLift() const override { return 0.0f; }
        float PlayerFacing() const override { return 1.11701f; }
        float TargetDistance() const override { return kTargetDistance; }
        float SearchRange() const override { return kSearchRange; }

        void ReadOwn(St& st, uint32 k, bool atRead, Player* /*p*/, Creature* /*target*/) override
        {
            if (k != 0 || atRead)
            {
                return;
            }
            m_player = st.player;
            for (size_t i = 0; i < kReads; ++i)
            {
                const std::string when = std::to_string((i + 1) * kReadMs) + " ms after the cast";
                At(uint32(i + 1) * kReadMs, [this, i, when]() { Sample(m_samples[i], when); });
            }
        }

        std::string Own(St const& /*st*/) const override
        {
            float lowest = 1000.0f;
            float highest = -1000.0f;
            bool lineOk = true;
            bool allFound = true;
            for (size_t i = 0; i < kReads; ++i)
            {
                OrbSample const& s = m_samples[i];
                if (!s.found)
                {
                    allFound = false;
                    continue;
                }
                lowest = std::min(lowest, s.splineRise);
                highest = std::max(highest, s.splineRise);
                lineOk = lineOk && std::fabs(s.placeSide) < kTolerance;
            }
            OrbSample const& last = m_samples[kReads - 1];
            const float rise = last.found ? last.placeGround - m_samples[0].spawnGround : 0.0f;
            const bool overOk = allFound && lowest >= kBandLow && highest <= kBandHigh;
            const bool riseOk = last.found && rise >= kRiseMin;
            const float pace = (m_samples[kPaceTo].splineAhead - m_samples[kPaceFrom].splineAhead) /
                               float((kPaceTo - kPaceFrom) * kReadMs / 1000);
            uint32 standing = 0;
            for (size_t i = kPaceFrom; i <= kPaceTo; ++i)
            {
                standing += m_samples[i].moving ? 0 : 1;
            }
            const bool paceOk = allFound && pace >= kPaceMin;

            char value[200];
            snprintf(value, sizeof(value), "rise=%.2f over=%.2f..%.2f pace=%.2f standing=%u line=%s", rise,
                     allFound ? lowest : 0.0f, allFound ? highest : 0.0f, pace, standing, lineOk ? "yes" : "no");
            std::string reads;
            for (size_t i = 0; i < kReads; ++i)
            {
                OrbSample const& s = m_samples[i];
                char buf[96];
                snprintf(buf, sizeof(buf), "%s%u ms: ", i ? ", " : "", uint32((i + 1) * kReadMs));
                reads += buf;
                snprintf(buf, sizeof(buf), "%.2f over the ground, %.2f ahead", s.splineRise, s.splineAhead);
                reads += s.found ? buf : "no orb";
            }
            const bool ok = allFound && overOk && lineOk && riseOk && paceOk && standing == 0;
            return (ok ? "OK(" : "BUG(") + std::string(value) + "; the reads: " + reads + ")";
        }

    private:
        static constexpr size_t kReads = 12;
        static constexpr uint32 kReadMs = 1000;
        static constexpr size_t kPaceFrom = 0;           ///< the read at 1000 ms
        static constexpr size_t kPaceTo = 8;             ///< the read at 9000 ms
        static constexpr float kPaceMin = 9.0f;          ///< the orb's 10 yd/s less the slope's cosine
        static constexpr float kTargetDistance = 25.0f;
        static constexpr float kSearchRange = 200.0f;
        static constexpr float kRiseMin = 3.0f;

        OrbSample m_samples[12];
    };

    /**
     * S944 `mage-fire-flame-orb-owner-hit`: 971's mage and orb with the Camel at level 88 holding no Hit Me and the mage
     * holding Don't Miss! (73411, +100 spell hit and +100 hit), so he is at his spell hit cap. One step: Flame Orb under
     * the crit aura, kStepMs to the end. S947 `mage-fire-flame-orb-owner-hit-uncapped` is the same without
     * Don't Miss! and with kHitRating (820) of spell hit rating put on him, so his hit is above 0 and under the cap.
     *
     * `orbHit`: `goes=<SPELL_GO of the orb's hit>,misses=<of them listing the Camel as missed>,hits=<its damage logs on
     * the Camel>,owner=<his spell hit field>,share=<the spell hit of Combat::OwnerShareOf(orb)>/<its expertise>`; OK
     * when there are kOrbHits goes and every one is a hit or a miss, the owner's field is 100 (S947: above 0 and under
     * the spell cap) and the share is the spell cap of 17 with 650 expertise and no hit missed (S947: the owner's hit
     * in proportion, and misses are allowed): the orb rolls with its summoner's hit as of its summon.
     */
    class MageFireFlameOrbOwnerHit : public MageFireFlameOrb
    {
    public:
        MageFireFlameOrbOwnerHit() : MageFireFlameOrbOwnerHit("mage-fire-flame-orb-owner-hit", 944, true) {}
        MageFireFlameOrbOwnerHit(char const* name, int order, bool capped) : MageFireFlameOrb(name, order, "orbHit"), m_capped(capped) {}

    protected:
        std::vector<Step> Steps() const override
        {
            std::vector<Step> steps;
            std::vector<Step> orb = MageFireFlameOrb::Steps();
            steps.insert(steps.end(), orb.begin(), orb.end());
            return steps;
        }

        std::vector<SpellPrint> Prints() const override
        {
            std::vector<SpellPrint> prints = MageFireFlameOrb::Prints();
            prints.push_back(
                { 73411, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } }
            );
            return prints;
        }

        uint32 TargetAura() const override { return 0; }
        uint32 TargetLevel() const override { return kTargetLevel; }
        uint32 CasterAura() const override { return m_capped ? kDontMiss : 0; }
        bool CasterAuraPut() const override { return true; }

        void AfterStage(Player& p) override
        {
            if (!m_capped)
            {
                p.ApplyRatingMod(CR_HIT_SPELL, kHitRating, true);
            }
        }

        std::string Own(St const& st) const override
        {
            Trace::Roles const& roles = m_rec.Roles();
            const uint64 camel = st.target.GetRawValue();
            uint32 goes = 0, missed = 0, hits = 0;
            const char* suffixes[] = { "", "+tick", "-read", "-read+tick" };
            for (uint32 k = 0; k < st.steps.size(); ++k)
            {
                for (const char* suffix : suffixes)
                {
                    const std::string window = "step" + U(k + 1) + suffix;
                    std::vector<Recorder::Seen const*> gos = m_rec.SeenIn(window, SMSG_SPELL_GO);
                    for (size_t i = 0; i < gos.size(); ++i)
                    {
                        std::string go;
                        uint32 spell = 0;
                        if (gos[i]->payload.empty() || !Trace::DecodeSpellCast(true, &gos[i]->payload[0], gos[i]->payload.size(), roles, go) ||
                            sscanf(go.c_str(), "spell=%u", &spell) != 1 || spell != kOrbHit)
                        {
                            continue;
                        }
                        ++goes;
                        missed += go.find(" hit=[] miss=[target:") != std::string::npos ? 1 : 0;
                    }
                    std::vector<Recorder::Seen const*> logs = m_rec.SeenIn(window, SMSG_SPELLNONMELEEDAMAGELOG);
                    for (size_t i = 0; i < logs.size(); ++i)
                    {
                        Trace::SpellDamageLog log;
                        if (!logs[i]->payload.empty() && Trace::ReadSpellDamageLog(&logs[i]->payload[0], logs[i]->payload.size(), log) &&
                            log.spell == kOrbHit && log.target == camel)
                        {
                            ++hits;
                        }
                    }
                }
            }
            Player* p = sPlayerRegistry.Find(st.player);
            const float owner = p ? p->Combat().m_modSpellHitChance : 0.0f;
            const Combat::HitCaps caps = Combat::BossHitCaps();
            const float wantShare = m_capped ? caps.spell : Combat::InheritedHit(owner, caps.spell, caps.spell);
            const int32 wantExpertise = m_capped ? 650 : Combat::InheritedExpertise(owner, caps.spell);
            char buf[160];
            snprintf(buf, sizeof(buf), "goes=%u,misses=%u,hits=%u,owner=%.0f,share=%.2f/%d", goes, missed, hits, owner, m_orbShare.spell,
                     m_orbShare.expertise);
            const bool ownerOk = m_capped ? owner == 100.0f : (owner > 0.0f && owner < caps.spell);
            const bool shareOk = std::fabs(m_orbShare.spell - wantShare) < 0.005f && m_orbShare.expertise == wantExpertise;
            const bool ok = goes == kOrbHits && (!m_capped || missed == 0) && hits + missed == kOrbHits && ownerOk && shareOk;
            return (ok ? "OK(" : "BUG(") + std::string(buf) + ")";
        }

    private:
        static constexpr uint32 kOrbHit = 82739;
        static constexpr uint32 kDontMiss = 73411;
        static constexpr uint32 kTargetLevel = 88;
        static constexpr int32 kHitRating = 820;
        static constexpr uint32 kOrbHits = 15;

        bool m_capped;
    };

    /**
     * S1017 `mage-frost-frostfire-orb`: Frostfire Orb (talent 11169: 84726 at rank 1, 84727 at rank 2) on a staged
     * Frost mage: Piercing Ice 1 (a Frost talent, so the stage teaches the Frost tree's spells), kSpellPower spell
     * power, Flame Orb (82731), Cold Snap (11958), Frostfire Orb's first rank, Ignite 3 (12846), Fingers of Frost 3
     * (83074) and Polymorph (118) learned. Each rank's aura 332 names 92283 for the spells of class mask C 0x800, which
     * Flame Orb carries, so the CAST_SPELL handler casts 92283 when he sends 82731 (SpellHandlers::HandleCastSpell).
     * 92283 casts the summon 84714, which puts the Frostfire Orb 45322 at his point; the world's addon row gives it
     * 84717, which casts its scan 84718 every 500 ms; the orb snares itself (82736) on its first enemy and hits the
     * closest enemy once a second for the snare's 15 s: 95969 for a mage who knows rank 1, 84721 (the hit and a 2 s
     * -40% slow) for one who knows rank 2. The orb casts each hit with him as its original caster, so the hit's procs
     * are his: each 84721 hit is a roll of Fingers of Frost, whose 44544 casts the `triggered` category lists, and
     * each 95969 hit none, the talent refusing it by id. Beside the Camel ten yards out stands a second Camel six
     * yards out, nearer the orb's line, as in 973; both cast Hit Me (100446) on themselves at their spawn, so no scan
     * or hit misses them. Steps:
     *  1. Polymorph at the second Camel;
     *  2. Flame Orb sent as the client sends it, under the crit aura at +100, so every hit crits;
     *  3. Cold Snap; 4. a wait, at which he unlearns the first rank (Player::removeSpell) and learns the second
     *     (Player::learnSpell);
     *  5. Flame Orb sent as the client sends it, under the crit aura.
     * kOrbReadMs after each Flame Orb step acts the scenario keeps the live creatures 45322 within kOrbSearchRange of
     * him, the slow (84721) on the first Camel, its amount and full duration, and whether the Camel holds Ignite's DoT
     * (12654); at step 2's read and at step 3's it keeps whether he holds 92283's cooldown; once staged, whether he
     * holds Ignite.
     *
     * `frostfireOrb`: `button=<the spell of the spell go of step 2's cast count>/<of step 5's> orbs=<the orbs at the
     * two reads> hits=<95969 damage logs on the first Camel>/<84721 ones> chill=<the slow at step 2's read>/<at step
     * 5's, amount:full duration> ignite=<held or missing>/<12654 ticks of his, and holders at the reads>
     * coldSnap=<92283 on cooldown at step 2's read>/<at step 3's> sheep=<up or down at the end>/<orb hits on the second
     * Camel>`. OK at `button=92283/92283 orbs=1/1 hits=15/15 chill=none/-40:2000 ignite=held/0 coldSnap=yes/no
     * sheep=up/0` with every hit his, a crit and of school mask 20, no orb hit on any other unit, and the second rank
     * held alone at step 4: the button casts the Frostfire Orb, its hits are frostfire and chill at rank 2 only, they
     * never ignite, Cold Snap makes the orb ready again, and the orb skips a polymorphed enemy. Each hit's amount is
     * noted, not judged: (228..292 + int(1197 x 0.134) = 160) x 1.25 (Frost Specialization), then x1.5 for the
     * crit and x1.33 for the mage's passive 85801 (+33% crit damage): about 966..1126.
     */
    class MageFrostFrostfireOrb : public MageProcScenario
    {
    public:
        MageFrostFrostfireOrb() : MageProcScenario("mage-frost-frostfire-orb", 1017, "frostfireOrb") {}

    protected:
        /// For the scenario that stages him as 1017 does (1477).
        MageFrostFrostfireOrb(char const* name, int order, char const* ownCategory)
            : MageProcScenario(name, order, ownCategory) {}

    public:
        void Prepare() override
        {
            m_player = ObjectGuid();
            m_camel = ObjectGuid();
            m_igniteHeld = false;
            m_rankTwoAlone = false;
            m_cooldownAtOrb = kUnread;
            m_cooldownAfterColdSnap = kUnread;
            for (uint32 orb = 0; orb < 2; ++orb)
            {
                m_orbRead[orb] = false;
                m_orbs[orb] = 0;
                m_chillAmount[orb] = 0;
                m_chillMax[orb] = -1;
                m_igniteHolder[orb] = 0;
            }
            MageProcScenario::Prepare();
        }

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override { return { { 11157, 0 } }; }
        std::vector<uint32> Spells() const override
        {
            return { kFlameOrb, kColdSnap, kRankOne, kIgnite, kFingersTalent, kPolymorph };
        }
        std::vector<uint32> SpellsLearnedLater() const override { return { kRankTwo }; }
        int32 SpellPower() const override { return kSpellPower; }
        uint32 TargetAura() const override { return kHitMe; }
        std::vector<std::pair<float, float> > ExtraTargets() const override { return { { -4.0f, 0.0f } }; }

        void AfterStage(Player& p) override
        {
            m_igniteHeld = p.Auras().HasAura(kIgnite);
        }

        std::vector<Step> Steps() const override
        {
            return { AuraCastAt(kPolymorph, 1, kPolymorphEveryMs), OrbCast(), AuraCast(kColdSnap, kColdSnapEveryMs),
                     Wait(kLearnEveryMs), OrbCast() };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return {
                // 82731: 26 fields, fnv 53501c97
                { 82731, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 92283: 26 fields, fnv 53501c97
                { 92283, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 84714: 26 fields, fnv 23d4b5dc
                { 84714, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 45322 }, { "eff0.EffectMiscValue_1", 3019 }, { "eff0.EffectRadiusIndex_0", 36 }, { "eff0.ImplicitTarget_0", 47 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 84717: 26 fields, fnv 2fdb2c88
                { 84717, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 23 }, { "eff0.EffectAuraPeriod", 500 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 84718 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 84718: 26 fields, fnv af0731ee
                { 84718, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 1000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.ImplicitTarget_0", 18 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 82736: 26 fields, fnv 63cfd739
                { 82736, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -90 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 95969: 26 fields, fnv 8b1f0ec8
                { 95969, { { "eff0.present", 0 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 174 }, { "eff1.EffectBonusCoefficient", 1040791372 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 22 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 84721: 72 fields, fnv d3ab6a45
                { 84721, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 174 }, { "eff1.EffectBonusCoefficient", 1040791372 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 22 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 118 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                // 11958: 26 fields, fnv 1b2f1172
                { 11958, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 118: 49 fields, fnv ffbe2272
                { 118, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 56 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 16372 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 12846: 26 fields, fnv 378f106d
                { 12846, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 12654: 49 fields, fnv ac3e5e56
                { 12654, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 100446: 72 fields, fnv d831e1e8
                { 100446, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 49 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 184 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 186 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 23434: 26 fields, fnv 6bb46cc2
                { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 79684: 26 fields, fnv 8068d7f8
                { 79684, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 79683 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 79683: 26 fields, fnv 0d0f7f9c
                { 79683, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 71761: 26 fields, fnv 6b2bec1a
                { 71761, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 71757 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 71757: 26 fields, fnv 73f2d232
                { 71757, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1468 }, { "eff0.EffectBonusCoefficient", 1073985094 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 273 }, { "eff0.EffectRealPointsPerLevel", 1110704128 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 76613: 49 fields, fnv a5f94991
                { 76613, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1075838976 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 911 }, { "eff0.EffectSpellClassMask.Flags", 4943714068337271 }, { "eff0.EffectSpellClassMask.Flags2", 32 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 250 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 83074: 26 fields, fnv ab3597ca
                { 83074, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 44544 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 44544: 26 fields, fnv 65bc81c5
                { 44544, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 262 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.EffectSpellClassMask.Flags", 4503599627370496 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
        }

        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*target*/) override
        {
            m_player = st.player;
            m_camel = st.targets.empty() ? ObjectGuid() : st.targets[0];
            if (k == kOrbOneStep || k == kOrbTwoStep)
            {
                const uint32 orb = k == kOrbOneStep ? 0 : 1;
                if (!atRead)
                {
                    At(kOrbReadMs, [this, orb]() { ReadOrb(orb); });
                }
                else if (orb == 0)
                {
                    m_cooldownAtOrb = p->HasSpellCooldown(kFrostfireOrb) ? 1 : 0;
                    m_rec.Note(U(kFrostfireOrb) + (m_cooldownAtOrb ? " on" : " off") + " cooldown; stored keys [" +
                               CooldownKeys(p) + "]");
                }
                return;
            }
            if (k == kColdSnapStep && atRead)
            {
                m_cooldownAfterColdSnap = p->HasSpellCooldown(kFrostfireOrb) ? 1 : 0;
                m_rec.Note(U(kFrostfireOrb) + (m_cooldownAfterColdSnap ? " on" : " off") +
                           " cooldown after Cold Snap; stored keys [" + CooldownKeys(p) + "]");
                return;
            }
            if (k == kLearnStep && !atRead)
            {
                p->removeSpell(kRankOne, false, false);
                p->learnSpell(kRankTwo, false);
                m_rankTwoAlone = p->Auras().HasAura(kRankTwo) && !p->Auras().HasAura(kRankOne);
                m_rec.Note("he unlearns " + U(kRankOne) + " and learns " + U(kRankTwo) + ": " + U(kRankOne) +
                           (p->Auras().HasAura(kRankOne) ? " held, " : " gone, ") + U(kRankTwo) +
                           (p->Auras().HasAura(kRankTwo) ? " held" : " gone"));
            }
        }

        std::string Own(St const& st) const override
        {
            const uint64 camel = st.targets.empty() ? 0 : st.targets[0].GetRawValue();
            const uint64 sheepGuid = st.targets.size() > 1 ? st.targets[1].GetRawValue() : 0;
            const uint64 mage = st.player.GetRawValue();
            uint32 counts[2] = { 0, 0 };
            uint32 elsewhere = 0, onSheep = 0, ticks = 0;
            bool hitsOk = true;
            std::string amounts[2];
            for (uint32 k = 0; k < st.steps.size(); ++k)
            {
                ticks += uint32(TickAmounts(k, kIgniteDot).size());
                const std::vector<std::string> windows = StepWindows(k);
                for (size_t w = 0; w < windows.size(); ++w)
                {
                    std::vector<Recorder::Seen const*> logs = m_rec.SeenIn(windows[w], SMSG_SPELLNONMELEEDAMAGELOG);
                    for (size_t i = 0; i < logs.size(); ++i)
                    {
                        Trace::SpellDamageLog log;
                        if (logs[i]->payload.empty() ||
                            !Trace::ReadSpellDamageLog(&logs[i]->payload[0], logs[i]->payload.size(), log) ||
                            (log.spell != kRankOneHit && log.spell != kRankTwoHit))
                        {
                            continue;
                        }
                        if (log.target != camel)
                        {
                            ++elsewhere;
                            onSheep += log.target == sheepGuid ? 1 : 0;
                            continue;
                        }
                        const uint32 rank = log.spell == kRankOneHit ? 0 : 1;
                        const bool crit = (log.hitInfo & 0x2) != 0;
                        const bool his = log.attacker == mage;
                        hitsOk = hitsOk && crit && his && log.school == kFrostfireSchool;
                        ++counts[rank];
                        amounts[rank] += (amounts[rank].empty() ? "" : "/") + U(log.damage) + (crit ? "c" : "") +
                                         (his ? "" : "!") + (log.school == kFrostfireSchool ? "" : "s" + U(log.school));
                    }
                }
            }

            const CastPath first = CastPathOf(kOrbOneStep);
            const CastPath second = CastPathOf(kOrbTwoStep);
            Creature* sheep = st.targets.size() > 1 ? Get(st.targets[1]) : NULL;
            const bool sheepUp = sheep && sheep->Auras().HasAura(kPolymorph);
            const uint32 holders = m_igniteHolder[0] + m_igniteHolder[1];

            const bool buttonOk = first.go == kFrostfireOrb && second.go == kFrostfireOrb;
            const bool orbsOk = m_orbRead[0] && m_orbRead[1] && m_orbs[0] == 1 && m_orbs[1] == 1;
            const bool hitsCountOk = counts[0] == kOrbHits && counts[1] == kOrbHits && hitsOk && elsewhere == 0;
            const bool chillOk = m_chillMax[0] < 0 && m_chillAmount[1] == kChillAmount && m_chillMax[1] == kChillMs;
            const bool igniteOk = m_igniteHeld && ticks == 0 && holders == 0;
            const bool coldSnapOk = m_cooldownAtOrb == 1 && m_cooldownAfterColdSnap == 0;
            const bool sheepOk = sheepUp && onSheep == 0;
            const bool ok = buttonOk && orbsOk && hitsCountOk && chillOk && igniteOk && coldSnapOk && sheepOk &&
                            m_rankTwoAlone;
            const std::string value = "button=" + GoText(first) + "/" + GoText(second) +
                                      " orbs=" + U(m_orbs[0]) + "/" + U(m_orbs[1]) +
                                      " hits=" + U(counts[0]) + "/" + U(counts[1]) +
                                      " chill=" + ChillText(0) + "/" + ChillText(1) +
                                      " ignite=" + (m_igniteHeld ? "held" : "missing") + "/" + U(ticks + holders) +
                                      " coldSnap=" + YesNo(m_cooldownAtOrb) + "/" + YesNo(m_cooldownAfterColdSnap) +
                                      " sheep=" + (sheepUp ? "up" : "down") + "/" + U(onSheep);
            const std::string none = "none";
            const std::string detail = "the rank 1 hits " + (amounts[0].empty() ? none : amounts[0]) +
                                       "; the rank 2 hits " + (amounts[1].empty() ? none : amounts[1]) + "; " +
                                       U(elsewhere) + " orb hit(s) on other units; " + U(ticks) + " Ignite tick(s), " +
                                       U(holders) + " Ignite holder(s) at the reads; the second rank " +
                                       (m_rankTwoAlone ? "held alone" : "not held alone") +
                                       " after step 4; step 5's refusal " +
                                       (second.failed ? CastResultName(second.result) : none);
            return (ok ? "OK(" : "BUG(") + value + "; " + detail + ")";
        }

    protected:
        static constexpr uint32 kFlameOrb = 82731;
        static constexpr uint32 kFrostfireOrb = 92283;
        static constexpr uint32 kOrb = 45322;
        static constexpr uint32 kRankOne = 84726;
        static constexpr uint32 kRankTwo = 84727;
        static constexpr uint32 kRankOneHit = 95969;
        static constexpr uint32 kRankTwoHit = 84721;
        static constexpr uint32 kColdSnap = 11958;
        static constexpr uint32 kPolymorph = 118;
        static constexpr uint32 kIgnite = 12846;
        static constexpr uint32 kIgniteDot = 12654;
        static constexpr uint32 kFingersTalent = 83074;
        static constexpr uint32 kHitMe = 100446;
        static constexpr int32 kSpellPower = 1000;
        static constexpr float kOrbSearchRange = 40.0f;
        static constexpr uint32 kPolymorphEveryMs = 2000;
        static constexpr uint32 kOrbEveryMs = 20000;
        static constexpr uint32 kColdSnapEveryMs = 4000;
        static constexpr uint32 kLearnEveryMs = 1000;
        static constexpr uint32 kOrbReadMs = 5000;
        static constexpr uint32 kOrbHits = 15;
        static constexpr uint8 kFrostfireSchool = uint8(SPELL_SCHOOL_MASK_FIRE | SPELL_SCHOOL_MASK_FROST);
        static constexpr int32 kChillAmount = -40;
        static constexpr int32 kChillMs = 2000;
        static constexpr int32 kUnread = -1;
        static constexpr uint32 kOrbOneStep = 1;
        static constexpr uint32 kColdSnapStep = 2;
        static constexpr uint32 kLearnStep = 3;
        static constexpr uint32 kOrbTwoStep = 4;

        /// Flame Orb sent as the client sends it, under the crit aura, kOrbEveryMs before the next step.
        static Step OrbCast()
        {
            Step orb = AuraCast(kFlameOrb, kOrbEveryMs);
            orb.crit = true;
            orb.asClient = true;
            return orb;
        }

        /// The live creatures 45322 within kOrbSearchRange of `p`, found through his map's grid.
        static uint32 CountOrbs(Player& p)
        {
            std::list<Creature*> found;
            MaNGOS::AllCreaturesOfEntryInRangeCheck check(&p, kOrb, kOrbSearchRange);
            MaNGOS::CreatureListSearcher<MaNGOS::AllCreaturesOfEntryInRangeCheck> searcher(found, check);
            Cell::VisitGridObjects(&p, searcher, kOrbSearchRange);
            uint32 alive = 0;
            for (Creature* orb : found)
            {
                alive += orb->IsAlive() ? 1 : 0;
            }
            return alive;
        }

        /// kOrbReadMs after Flame Orb step `orb` (0 or 1) acts: his live orbs, the slow on the first Camel with its
        /// amount and full duration, and whether the Camel holds Ignite's DoT.
        void ReadOrb(uint32 orb)
        {
            Player* p = sPlayerRegistry.Find(m_player);
            Creature* camel = Get(m_camel);
            m_orbRead[orb] = true;
            m_orbs[orb] = p && p->IsInWorld() ? CountOrbs(*p) : 0;
            SpellAuraHolder* chill = camel ? camel->Auras().GetSpellAuraHolder(kRankTwoHit) : NULL;
            Aura const* slow = camel ? camel->Auras().GetAura(kRankTwoHit, EFFECT_INDEX_0) : NULL;
            m_chillAmount[orb] = slow ? slow->GetModifier()->m_amount : 0;
            m_chillMax[orb] = chill ? chill->GetAuraMaxDuration() : -1;
            m_igniteHolder[orb] = camel && camel->Auras().GetSpellAuraHolder(kIgniteDot) ? 1 : 0;
            const std::string noCamel = "no Camel";
            m_rec.Note(U(kOrbReadMs) + " ms after Flame Orb " + U(orb + 1) + ": " + U(m_orbs[orb]) + " orb(s) " +
                       U(kOrb) + "; the Camel's " + U(kRankTwoHit) + ": " +
                       (camel ? HolderOf(camel, kRankTwoHit) : noCamel) +
                       ", amount " + std::to_string(m_chillAmount[orb]) + ", full duration " +
                       std::to_string(m_chillMax[orb]) + "; its " + U(kIgniteDot) + ": " +
                       (camel ? HolderOf(camel, kIgniteDot) : noCamel));
        }

        /// The spell of a step's spell go, or `none`.
        static std::string GoText(CastPath const& path)
        {
            return path.go ? U(path.go) : std::string("none");
        }

        /// The slow at Flame Orb `orb`'s read: `none`, or its amount and full duration; `unread` before the read.
        std::string ChillText(uint32 orb) const
        {
            if (!m_orbRead[orb])
            {
                return "unread";
            }
            if (m_chillMax[orb] < 0)
            {
                return "none";
            }
            return std::to_string(m_chillAmount[orb]) + ":" + std::to_string(m_chillMax[orb]);
        }

        /// `yes`, `no`, or `unread` for kUnread.
        static std::string YesNo(int32 value)
        {
            return value == kUnread ? "unread" : value ? "yes" : "no";
        }

        ObjectGuid m_player;
        ObjectGuid m_camel;
        bool m_igniteHeld = false;                  ///< he held Ignite once staged
        bool m_rankTwoAlone = false;                ///< he held the second rank and not the first after step 4
        int32 m_cooldownAtOrb = kUnread;            ///< 92283 on his cooldown at step 2's read
        int32 m_cooldownAfterColdSnap = kUnread;    ///< 92283 on his cooldown at step 3's read
        bool m_orbRead[2] = { false, false };       ///< each Flame Orb's read ran
        uint32 m_orbs[2] = { 0, 0 };                ///< his live orbs at each read
        int32 m_chillAmount[2] = { 0, 0 };          ///< the slow's amount on the first Camel at each read; 0 for none
        int32 m_chillMax[2] = { -1, -1 };           ///< the slow's full duration at each read; -1 for none
        uint32 m_igniteHolder[2] = { 0, 0 };        ///< 1 when the first Camel held Ignite's DoT at the read
    };

    /**
     * S1120 `mage-frost-frostfire-orb-procs`: Fingers of Frost and Brain Freeze from the Frostfire Orb's hits (talent
     * 11169: 84726 at rank 1, 84727 at rank 2) on a staged Frost mage, staged as 1017 stages him: Piercing Ice 1 (a
     * Frost talent, so the stage teaches the Frost tree's spells), kSpellPower spell power, Flame Orb (82731), Cold
     * Snap (11958) and the Frostfire Orb's first rank learned, with Fingers of Frost 3 (83074: a 20% roll at each hit
     * its row takes) and Brain Freeze 3 (44549: a 15% roll at each cast end its row takes). The Camel stands ten yards
     * in front of him and casts Hit Me (100446) on itself at its spawn, so no hit misses it. The orb casts each hit
     * with him as its original caster, so the hit's procs are his; the end of each hit's cast is his too when the
     * engine gives a summon's cast for its owner to the owner's cast-end procs. Both talents' rows name the
     * Frostfire Orb's hits, and both talents refuse the first rank's hit (95969) by id. Each Flame Orb is sent as the
     * client sends it, so the button casts 92283, under the crit aura at -100, so no hit crits. Steps:
     *  1. Flame Orb at rank 1, kOrbEveryMs to the next step: fifteen hits (95969);
     *  2. Cold Snap, which makes the orb ready again;
     *  3. a wait, at which he unlearns the first rank (Player::removeSpell) and learns the second (Player::learnSpell);
     *  4. Flame Orb at rank 2: fifteen hits (84721);
     *  5. Cold Snap, its own cooldown taken off him by call first;
     *  6. Flame Orb at rank 2: fifteen hits more.
     *
     * `orbProcs`: `rankOne=<44544 SPELL_GO in step 1's windows>/<57761 puts there>,rankTwo=<44544 SPELL_GO in steps 4
     * and 6's windows>/<57761 puts there>,hits=<his 95969 damage logs on the Camel in step 1's windows>/<his 84721 ones
     * in steps 4 and 6's>`. A 57761 put is an SMSG_AURA_UPDATE sent to him that puts 57761 in a slot that did not show
     * it already: Brain Freeze's buff has no spell visual, so its triggered cast sends no SMSG_SPELL_GO. OK when
     * `rankOne` is 0/0, `hits` is 15/30 and each `rankTwo` count is at most the 84721 hits, the Brain Freeze one above
     * 0: the first rank's hits and their cast ends roll neither talent, the second rank's hits roll Fingers of Frost
     * and their cast ends Brain Freeze. Brain Freeze's 15% over thirty cast ends leaves none 0.8% of the time; the
     * rolls are seeded, so two runs agree. The Flame Orb's own hit (82739) cannot be staged here, where the talent
     * turns the button into the Frostfire Orb; that its rows refuse it is a unit case.
     */
    class MageFrostFrostfireOrbProcs : public MageProcScenario
    {
    public:
        MageFrostFrostfireOrbProcs() : MageProcScenario("mage-frost-frostfire-orb-procs", 1120, "orbProcs") {}

        void Prepare() override
        {
            m_rankTwoAlone = false;
            MageProcScenario::Prepare();
        }

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override { return { { 11157, 0 } }; }
        std::vector<uint32> Spells() const override
        {
            return { kFlameOrb, kColdSnap, kRankOne, kFingersTalent, kBrainFreezeTalent };
        }
        std::vector<uint32> SpellsLearnedLater() const override { return { kRankTwo }; }
        int32 SpellPower() const override { return kSpellPower; }
        uint32 TargetAura() const override { return kHitMe; }
        int32 NonCritAuraPoints() const override { return -100; }

        std::vector<Step> Steps() const override
        {
            Step snap = AuraCast(kColdSnap, kColdSnapEveryMs);
            Step snapAgain = snap;
            snapAgain.clearCooldown = true;
            return { OrbCast(), snap, Wait(kLearnEveryMs), OrbCast(), snapAgain, OrbCast() };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return {
                // 82731: 26 fields, fnv 53501c97
                { 82731, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 92283: 26 fields, fnv 53501c97
                { 92283, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 84714: 26 fields, fnv 23d4b5dc
                { 84714, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 45322 }, { "eff0.EffectMiscValue_1", 3019 }, { "eff0.EffectRadiusIndex_0", 36 }, { "eff0.ImplicitTarget_0", 47 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 84717: 26 fields, fnv 2fdb2c88
                { 84717, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 23 }, { "eff0.EffectAuraPeriod", 500 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 84718 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 84718: 26 fields, fnv af0731ee
                { 84718, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 1000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.ImplicitTarget_0", 18 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 82736: 26 fields, fnv 63cfd739
                { 82736, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -90 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 95969: 26 fields, fnv 8b1f0ec8
                { 95969, { { "eff0.present", 0 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 174 }, { "eff1.EffectBonusCoefficient", 1040791372 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 22 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 84721: 72 fields, fnv d3ab6a45
                { 84721, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 174 }, { "eff1.EffectBonusCoefficient", 1040791372 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 22 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 118 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                // 11958: 26 fields, fnv 1b2f1172
                { 11958, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 100446: 72 fields, fnv d831e1e8
                { 100446, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 49 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 184 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 186 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 23434: 26 fields, fnv 6bb46cc2
                { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 79684: 26 fields, fnv 8068d7f8
                { 79684, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 79683 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 79683: 26 fields, fnv 0d0f7f9c
                { 79683, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 71761: 26 fields, fnv 6b2bec1a
                { 71761, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 71757 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 71757: 26 fields, fnv 73f2d232
                { 71757, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1468 }, { "eff0.EffectBonusCoefficient", 1073985094 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 273 }, { "eff0.EffectRealPointsPerLevel", 1110704128 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 76613: 49 fields, fnv a5f94991
                { 76613, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1075838976 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 911 }, { "eff0.EffectSpellClassMask.Flags", 4943714068337271 }, { "eff0.EffectSpellClassMask.Flags2", 32 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 250 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 83074: 26 fields, fnv ab3597ca
                { 83074, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 44544 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 44544: 26 fields, fnv 65bc81c5
                { 44544, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 262 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.EffectSpellClassMask.Flags", 4503599627370496 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 44549: 26 fields, fnv 1f60c47d
                { 44549, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 23 }, { "eff0.EffectSpellClassMask.Flags", 2199023255616 }, { "eff0.EffectTriggerSpell", 57761 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 57761: 49 fields, fnv 704e7b99
                { 57761, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -1000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 17592186044417 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", -100000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 10 }, { "eff1.EffectSpellClassMask.Flags", 17592186044417 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            };
        }

        /// Step 3's act: he unlearns the first rank and learns the second.
        void ReadOwn(St& /*st*/, uint32 k, bool atRead, Player* p, Creature* /*target*/) override
        {
            if (k == kLearnStep && !atRead)
            {
                p->removeSpell(kRankOne, false, false);
                p->learnSpell(kRankTwo, false);
                m_rankTwoAlone = p->Auras().HasAura(kRankTwo) && !p->Auras().HasAura(kRankOne);
                m_rec.Note("he unlearns " + U(kRankOne) + " and learns " + U(kRankTwo) + ": " + U(kRankOne) +
                           (p->Auras().HasAura(kRankOne) ? " held, " : " gone, ") + U(kRankTwo) +
                           (p->Auras().HasAura(kRankTwo) ? " held" : " gone"));
            }
        }

        std::string Own(St const& st) const override
        {
            if (st.steps.size() != kSteps || st.seen.size() != kSteps)
            {
                return "BUG(the steps did not run)";
            }
            const std::vector<uint32> freezePuts = AuraPuts(st, kBrainFreeze);
            const uint32 fingersOne = GoCount(st.seen[kOrbOneStep].triggered, kFingers);
            const uint32 freezeOne = freezePuts[kOrbOneStep];
            const uint32 fingersTwo = GoCount(st.seen[kOrbTwoStep].triggered, kFingers) +
                                      GoCount(st.seen[kOrbThreeStep].triggered, kFingers);
            const uint32 freezeTwo = freezePuts[kOrbTwoStep] + freezePuts[kOrbThreeStep];
            const uint32 hitsOne = HisHits(st, kOrbOneStep, kRankOneHit);
            const uint32 hitsTwo = HisHits(st, kOrbTwoStep, kRankTwoHit) + HisHits(st, kOrbThreeStep, kRankTwoHit);
            const bool ok = fingersOne == 0 && freezeOne == 0 && hitsOne == kOrbHits && hitsTwo == 2 * kOrbHits &&
                            fingersTwo <= hitsTwo && freezeTwo > 0 && freezeTwo <= hitsTwo;
            const std::string value = "rankOne=" + U(fingersOne) + "/" + U(freezeOne) + ",rankTwo=" + U(fingersTwo) +
                                      "/" + U(freezeTwo) + ",hits=" + U(hitsOne) + "/" + U(hitsTwo);
            const std::string detail = std::string("wanted neither talent from the first rank's hits, Brain Freeze "
                                                   "from the second rank's cast ends, and at most one of each for "
                                                   "each second-rank hit; the second rank ") +
                                       (m_rankTwoAlone ? "held alone" : "not held alone") + " after step 3)";
            return ok ? value + "(OK: " + detail : "BUG(" + value + ": " + detail;
        }

    private:
        static constexpr uint32 kFlameOrb = 82731;
        static constexpr uint32 kRankOne = 84726;
        static constexpr uint32 kRankTwo = 84727;
        static constexpr uint32 kRankOneHit = 95969;
        static constexpr uint32 kRankTwoHit = 84721;
        static constexpr uint32 kColdSnap = 11958;
        static constexpr uint32 kFingersTalent = 83074;
        static constexpr uint32 kBrainFreezeTalent = 44549;
        static constexpr uint32 kFingers = 44544;
        static constexpr uint32 kBrainFreeze = 57761;
        static constexpr uint32 kHitMe = 100446;
        static constexpr int32 kSpellPower = 1000;
        static constexpr uint32 kOrbEveryMs = 20000;
        static constexpr uint32 kColdSnapEveryMs = 4000;
        static constexpr uint32 kLearnEveryMs = 1000;
        static constexpr uint32 kOrbHits = 15;
        static constexpr uint32 kSteps = 6;
        static constexpr uint32 kOrbOneStep = 0;
        static constexpr uint32 kLearnStep = 2;
        static constexpr uint32 kOrbTwoStep = 3;
        static constexpr uint32 kOrbThreeStep = 5;

        /// Flame Orb sent as the client sends it, kOrbEveryMs before the next step.
        static Step OrbCast()
        {
            Step orb = AuraCast(kFlameOrb, kOrbEveryMs);
            orb.asClient = true;
            return orb;
        }

        /// How many of `spells` are `spellId`.
        static uint32 GoCount(std::vector<uint32> const& spells, uint32 spellId)
        {
            return uint32(std::count(spells.begin(), spells.end(), spellId));
        }

        /// By step, how many SMSG_AURA_UPDATE packets sent to him put `spellId` in a slot that did not show it already:
        /// each put is sent twice, and a refresh clears the slot before it puts the aura again.
        std::vector<uint32> AuraPuts(St const& st, uint32 spellId) const
        {
            Trace::Roles const& roles = m_rec.Roles();
            std::map<uint32, uint32> shown;         // slot -> the spell the last update put there, 0 for none
            std::vector<uint32> puts(st.steps.size(), 0);
            for (uint32 k = 0; k < st.steps.size(); ++k)
            {
                for (std::string const& window : StepWindows(k))
                {
                    std::vector<Recorder::Seen const*> updates = m_rec.SeenIn(window, SMSG_AURA_UPDATE);
                    for (size_t i = 0; i < updates.size(); ++i)
                    {
                        Recorder::Seen const& update = *updates[i];
                        std::string text;
                        uint32 slot = 0, spell = 0;
                        if (update.payload.empty() ||
                            !Trace::DecodeAuraUpdate(&update.payload[0], update.payload.size(), roles, text) ||
                            sscanf(text.c_str(), "target=self slot=%u spell=%u", &slot, &spell) != 2)
                        {
                            continue;
                        }
                        if (spell == spellId && shown[slot] != spellId)
                        {
                            ++puts[k];
                        }
                        shown[slot] = spell;
                    }
                }
            }
            return puts;
        }

        /// His damage logs of `spell` on the Camel in step k's windows.
        uint32 HisHits(St const& st, uint32 k, uint32 spell) const
        {
            const uint64 camel = st.target.GetRawValue();
            const uint64 mage = st.player.GetRawValue();
            uint32 hits = 0;
            for (std::string const& window : StepWindows(k))
            {
                std::vector<Recorder::Seen const*> logs = m_rec.SeenIn(window, SMSG_SPELLNONMELEEDAMAGELOG);
                for (size_t i = 0; i < logs.size(); ++i)
                {
                    Trace::SpellDamageLog log;
                    if (!logs[i]->payload.empty() &&
                        Trace::ReadSpellDamageLog(&logs[i]->payload[0], logs[i]->payload.size(), log) &&
                        log.spell == spell && log.target == camel && log.attacker == mage)
                    {
                        ++hits;
                    }
                }
            }
            return hits;
        }

        bool m_rankTwoAlone = false;                ///< he held the second rank and not the first after step 3
    };

    /**
     * S1477 `mage-frost-frostfire-orb-pins`: three pins of the Frostfire Orb, staged as 1017 stages him at the second
     * rank (84727, learned as a spell) and with Master of Elements 2 put on him by call (its aura 29075 by PutAura in
     * AfterStage: the Fire talent 10545 cannot be learned under a Frost primary tree, PlayerTalent.cpp:132-195; the
     * refund path checks no talent, MasterOfElements.cpp:53-72), one Camel (Hit Me on it), and the crit aura at +100 (971's way, as 1017's Flame
     * Orb step puts it), so every hit crits. The claim (frost-mage/pr14-review.md:117): "the orb cannot be selected
     * ...; it reuses the Flame Orb's self-slow ...; Master of Elements refunds its hits as on the Flame Orb". The
     * orb is a summon, so, as 1017 does, it is read kOrbReadMs after the cast, with the orb's snare (82736: aura
     * MOD_DECREASE_SPEED -90, 15 s) on it. The single step is Flame Orb sent as the client sends it; the hits (one a
     * second for the snare's 15 s) refund mana while the step runs on.
     *
     * `orbPins`: `select=<1 when the orb holds UNIT_FLAG_NOT_SELECTABLE>,slow=<1 when it holds 82736>/<its run speed
     * rate over its template's SpeedRun, in hundredths>,refund=<the 29077 energizes of the step's windows>/<the amount
     * of the first>/<the amount wanted>`. OK at `select=1,slow=1/10,refund=15/<w>/<w>`, every energize `<w>`: the
     * wanted amount `w` is int(int(cost / 15) x 30 / 100), the cost being 92283's `GetManaCost() +
     * GetManaCostPercentage() x GetCreateMana() / 100` (a local helper quoting Orb.cpp:629-647 for the 15 hits and
     * MasterOfElements.cpp:64-67 for the 30). `select` is a world-row pin (database #59, 1496's framing: the orb
     * template's flags); the slow is 971's `kSnareRate` of 0.1 (ORBS row, Orb.cpp:52). Without Master of Elements'
     * share of an orb hit the record reads `refund=0/0/<w>`.
     * On master there is no Frostfire Orb: the step finds no orb and the record reads `BUG(the orb was not read)` or
     * `select=0,slow=0/-1,refund=0/0/<w>` (from the code, not run).
     */
    class MageFrostFrostfireOrbPins : public MageFrostFrostfireOrb
    {
    public:
        MageFrostFrostfireOrbPins() : MageFrostFrostfireOrb("mage-frost-frostfire-orb-pins", 1477, "orbPins") {}

        void Prepare() override
        {
            m_pinsPlayer = ObjectGuid();
            m_pinsRead = false;
            m_orbFound = false;
            m_select = -1;
            m_slow = -1;
            m_rate = -1;
            MageFrostFrostfireOrb::Prepare();
        }

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override { return { { 11157, 0 } }; }
        void AfterStage(Player& p) override
        {
            MageFrostFrostfireOrb::AfterStage(p);
            PutAura(&p, kMasterOfElementsTwo, &p);
            m_rec.Note("Master of Elements 2 (" + U(kMasterOfElementsTwo) + ") put on him by call: " +
                       HolderOf(&p, kMasterOfElementsTwo));
        }
        std::vector<uint32> Spells() const override { return { kFlameOrb, kRankTwo }; }
        std::vector<uint32> SpellsLearnedLater() const override { return std::vector<uint32>(); }
        std::vector<std::pair<float, float> > ExtraTargets() const override
        {
            return std::vector<std::pair<float, float> >();
        }

        std::vector<Step> Steps() const override { return { OrbCast() }; }

        std::vector<SpellPrint> Prints() const override
        {
            std::vector<SpellPrint> prints = MageFrostFrostfireOrb::Prints();
            const std::vector<SpellPrint> own = {
// 29075: 26 fields, fnv d8954794
{ 29075, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 29077: 26 fields, fnv a4e31d4d
{ 29077, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
            prints.insert(prints.end(), own.begin(), own.end());
            return prints;
        }

        void ReadOwn(St& st, uint32 k, bool atRead, Player* /*p*/, Creature* /*target*/) override
        {
            if (k == 0 && !atRead)
            {
                m_pinsPlayer = st.player;
                At(kOrbReadMs, [this]() { ReadPins(); });
            }
        }

        std::string Own(St const& st) const override
        {
            if (st.steps.size() != 1 || !m_pinsRead)
            {
                return "BUG(the orb was not read)";
            }
            std::vector<uint32> amounts;
            const std::string joined = EnergizeAmounts(0, kMasterRefund);
            for (size_t at = 0; at < joined.size();)
            {
                const size_t plus = joined.find('+', at);
                amounts.push_back(uint32(std::stoul(joined.substr(at, plus == std::string::npos ? plus : plus - at))));
                at = plus == std::string::npos ? joined.size() : plus + 1;
            }
            const uint32 wanted = WantedRefund(st.player);
            bool allWanted = !amounts.empty();
            for (uint32 amount : amounts)
            {
                allWanted = allWanted && amount == wanted;
            }
            const std::string value = "select=" + std::to_string(m_select) + ",slow=" + std::to_string(m_slow) + "/" +
                                      std::to_string(m_rate) + ",refund=" + U(uint32(amounts.size())) + "/" +
                                      U(amounts.empty() ? 0 : amounts[0]) + "/" + U(wanted);
            const bool ok = m_orbFound && m_select == 1 && m_slow == 1 && m_rate == int64(kSnareRate * 100.0f + 0.5f) &&
                            amounts.size() == kRefundHits && allWanted && wanted > 0;
            const std::string detail = std::string("wanted the orb found, its not-selectable flag set, its 82736 held "
                                                   "at a run speed rate of 0.10 of its template's, and one 29077 of ") +
                                       U(wanted) + " for each of " + U(uint32(kRefundHits)) + " hits (the orb spell's cost "
                                       "over " + U(uint32(kRefundHits)) + ", times " + U(kRefundPercent) + "%); the amounts " +
                                       (joined.empty() ? std::string("none") : joined) + ")";
            return ok ? value + "(OK: " + detail : "BUG(" + value + ": " + detail;
        }

    private:
        static constexpr uint32 kSnareSpell = 82736;
        static constexpr uint32 kMasterOfElementsTwo = 29075;
        static constexpr uint32 kMasterRefund = 29077;
        static constexpr float kSnareRate = 0.1f;
        static constexpr size_t kRefundHits = 15;
        static constexpr uint32 kRefundPercent = 30;

        /// The first live creature 45322 within kOrbSearchRange of `p`.
        static Creature* FirstOrb(Player& p)
        {
            std::list<Creature*> found;
            MaNGOS::AllCreaturesOfEntryInRangeCheck check(&p, kOrb, kOrbSearchRange);
            MaNGOS::CreatureListSearcher<MaNGOS::AllCreaturesOfEntryInRangeCheck> searcher(found, check);
            Cell::VisitGridObjects(&p, searcher, kOrbSearchRange);
            for (Creature* orb : found)
            {
                if (orb->IsAlive())
                {
                    return orb;
                }
            }
            return NULL;
        }

        /// What one Frostfire Orb hit refunds through Master of Elements 2: 92283's cost over the orb's 15 hits
        /// (Orb.cpp:629-647), times the talent's 30 percent (MasterOfElements.cpp:64-67); 0 when the spell store lacks
        /// the spell or he is gone.
        uint32 WantedRefund(ObjectGuid player) const
        {
            Player* p = sPlayerRegistry.Find(player);
            SpellEntry const* cast = sSpellStore.LookupEntry(kFrostfireOrb);
            if (!p || !cast)
            {
                return 0;
            }
            const int32 cost = int32(cast->GetManaCost() + cast->GetManaCostPercentage() * p->GetCreateMana() / 100);
            const int32 share = cost / int32(kRefundHits);
            return uint32(share * int32(kRefundPercent) / 100);
        }

        /// kOrbReadMs after the Flame Orb step: whether the orb is not selectable, holds its snare, and its run speed
        /// rate over its template's SpeedRun, in hundredths.
        void ReadPins()
        {
            Player* p = sPlayerRegistry.Find(m_pinsPlayer);
            Creature* orb = p && p->IsInWorld() ? FirstOrb(*p) : NULL;
            CreatureInfo const* info = ObjectMgr::GetCreatureTemplate(kOrb);
            m_pinsRead = true;
            m_orbFound = orb != NULL;
            m_select = orb && orb->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE) ? 1 : 0;
            m_slow = orb && orb->Auras().HasAura(kSnareSpell) ? 1 : 0;
            m_rate = orb && info && info->SpeedRun > 0.0f
                         ? int64(std::lround(orb->GetSpeedRate(MOVE_RUN) / info->SpeedRun * 100.0f)) : -1;
            m_rec.Note(U(kOrbReadMs) + " ms after Flame Orb: " + (orb ? "the orb found" : "no orb found") +
                       ", not selectable " + std::to_string(m_select) + ", " + U(kSnareSpell) + " held " +
                       std::to_string(m_slow) + ", run speed rate " + std::to_string(m_rate) + " hundredths of its " +
                       "template's");
        }

        ObjectGuid m_pinsPlayer;
        bool m_pinsRead = false;                ///< the read ran
        bool m_orbFound = false;                ///< the read found his orb
        int64 m_select = -1;                    ///< 1 when the orb held UNIT_FLAG_NOT_SELECTABLE
        int64 m_slow = -1;                      ///< 1 when the orb held its snare
        int64 m_rate = -1;                      ///< the orb's run speed rate over its template's, in hundredths
    };

    void RegisterMageOrbScenarios(Runner& r)
    {
        r.Register(new MageFireFlameOrb());
        r.Register(new MageFireFlameOrbSkips());
        r.Register(new MageFireFlameOrbDescends());
        r.Register(new MageFireFlameOrbDownhill());
        r.Register(new MageFireFlameOrbClimbs());
        r.Register(new MageFireFlameOrbOwnerHit());
        r.Register(new MageFireFlameOrbOwnerHit("mage-fire-flame-orb-owner-hit-uncapped", 947, false));
        r.Register(new MageFrostFrostfireOrb());
        r.Register(new MageFrostFrostfireOrbProcs());
        r.Register(new MageFrostFrostfireOrbPins());
    }
}
