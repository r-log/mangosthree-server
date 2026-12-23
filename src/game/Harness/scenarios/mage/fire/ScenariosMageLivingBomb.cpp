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
 * @file ScenariosMageLivingBomb.cpp
 * @brief Scenarios mirroring `spells/classes/mage/fire/LivingBomb.cpp`: MageFireLivingBomb (956), MageFireLivingBombLimit
 * (965), MageFireLivingBombRules (970).
 */

namespace Harness
{
    /**
     * S956 `mage-fire-living-bomb`: Living Bomb (44457) on the Camel, cast by a staged mage who learned the talent's
     * spell (which takes its one point), with Glyph of Living Bomb (928) and kHasteRating haste rating, as a level-85
     * Fire mage has them. Its dummy aura (effect 1) holds the explosion's spell, 44461, which the Camel casts for the
     * mage when the aura runs out, and not when it is removed otherwise. Steps: Living Bomb, left to run out its 12 s;
     * Living Bomb, then dispelled; Living Bomb, then removed by the plain call.
     *
     * `explosion`: the steps after which 44461 was cast, with its damage logs; OK when they are the expiry's (1) and
     * no other.
     */
    class MageFireLivingBomb : public MageProcScenario
    {
    public:
        MageFireLivingBomb() : MageProcScenario("mage-fire-living-bomb", 956, "explosion") {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override { return std::vector<std::pair<uint32, uint32> >(); }
        std::vector<uint32> Spells() const override { return { 44457 }; }
        std::vector<uint32> Glyphs() const override { return { 928 }; }
        int32 HasteRating() const override { return kHasteRating; }
        bool TakesDamage() const override { return true; }

        std::vector<Step> Steps() const override
        {
            return { AuraCast(44457, kExpiryEveryMs), AuraCast(44457, 0), Removal(44457, AURA_REMOVE_BY_DISPEL, 0), AuraCast(44457, 0),
                     Removal(44457, AURA_REMOVE_BY_DEFAULT, 0) };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return {
                // 44457: 49 fields, fnv 87d07253
                { 44457, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 153 }, { "eff0.EffectBonusCoefficient", 1048844435 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 12582935 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 44461 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 44461: 26 fields, fnv f40ea43f
                { 44461, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 306 }, { "eff0.EffectBonusCoefficient", 1057216266 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.EffectSpellClassMask.Flags", 12582935 }, { "eff0.ImplicitTarget_0", 53 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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

        uint32 Watched() const override { return 44457; }
        bool WatchedOnTarget() const override { return true; }
        bool NotesBeforeStep() const override { return true; }

        std::string Own(St const& st) const override
        {
            Trace::Roles const& roles = m_rec.Roles();
            std::string logs;
            for (uint32 k = 0; k < st.steps.size(); ++k)
            {
                const char* suffixes[] = { "", "+tick", "-read", "-read+tick" };
                for (const char* suffix : suffixes)
                {
                    std::vector<Recorder::Seen const*> seen = m_rec.SeenIn("step" + U(k + 1) + suffix, SMSG_SPELLNONMELEEDAMAGELOG);
                    for (size_t i = 0; i < seen.size(); ++i)
                    {
                        if (seen[i]->payload.empty())
                        {
                            continue;
                        }
                        std::vector<std::string> fields = Trace::CombatLogFields(SMSG_SPELLNONMELEEDAMAGELOG, &seen[i]->payload[0],
                                                                                 seen[i]->payload.size(), roles);
                        for (size_t f = 0; f < fields.size(); ++f)
                        {
                            if (fields[f].find(".hit.44461=") != std::string::npos)
                            {
                                logs += (logs.empty() ? "" : "; ") + U(k + 1) + " " + fields[f];
                            }
                        }
                    }
                }
            }
            const std::string casts = StepsWhere(st, [&st](uint32 k) { return Triggered(st.seen[k], 44461); });
            const std::string detail = "44461 cast after steps " + casts + "; its damage logs: " + (logs.empty() ? std::string("none") : logs) + ")";
            return casts == "1" ? casts + "(OK: " + detail : "BUG(" + casts + ": " + detail;
        }

    private:
        static constexpr int32 kHasteRating = 1500;
        static constexpr uint32 kExpiryEveryMs = 14000;
    };

    /**
     * S965 `mage-fire-living-bomb-limit`: Living Bomb (44457) on four Camels, cast by a staged mage as 956's (the spell
     * learned, Glyph of Living Bomb 928) but without haste rating, so a bomb lasts its 12 s. Its text ends "Limit 3
     * targets.": a caster keeps his Living Bomb on three targets at most, and a fourth takes it off the oldest, which
     * does not explode. The Camels stand kTargetSpacing apart, beyond the explosion's 10 yards from one another. Before
     * the first cast he takes Precision (13843, +6% spell hit), so no cast can miss a level-85 Camel. Steps, one Living
     * Bomb each, read kReadMs after its cast: at Camels 1, 2, 3 and 4, 2 s apart, the fourth 3 s before the next; then
     * at Camel 2 again, 9 s after the first, between that bomb's ticks at 8 and 11 s, and the 16 s after it cover every
     * bomb's end.
     *
     * `limit`: `limited=<each Camel a cast took his bomb off, with its remove mode>,alive=<how many Camels hold a bomb
     * at the last read>,explosions=<the casts of 44461>`; OK when the fourth cast took Camel 1's bomb with
     * AURA_REMOVE_BY_TARGET_LIMIT and no cast took another, Camels 2, 3 and 4 hold one at the last read, and each of
     * them, never Camel 1, cast 44461 once and took its one damage log.
     */
    class MageFireLivingBombLimit : public MageProcScenario
    {
    public:
        MageFireLivingBombLimit() : MageProcScenario("mage-fire-living-bomb-limit", 965, "limit") {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override { return std::vector<std::pair<uint32, uint32> >(); }
        std::vector<uint32> Spells() const override { return { kLivingBomb }; }
        std::vector<uint32> Glyphs() const override { return { 928 }; }
        bool TakesDamage() const override { return true; }
        uint32 TargetCount() const override { return 4; }
        uint32 CastReadMs() const override { return kReadMs; }
        uint32 CasterAura() const override { return kPrecision; }

        std::vector<Step> Steps() const override
        {
            return { AuraCastAt(kLivingBomb, 0, 2000), AuraCastAt(kLivingBomb, 1, 2000), AuraCastAt(kLivingBomb, 2, 2000),
                     AuraCastAt(kLivingBomb, 3, 3000), AuraCastAt(kLivingBomb, 1, 16000) };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return {
                // 44457: 49 fields, fnv 87d07253
                { 44457, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 153 }, { "eff0.EffectBonusCoefficient", 1048844435 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 12582935 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 44461 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 44461: 26 fields, fnv f40ea43f
                { 44461, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 306 }, { "eff0.EffectBonusCoefficient", 1057216266 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.EffectSpellClassMask.Flags", 12582935 }, { "eff0.ImplicitTarget_0", 53 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 13843: 49 fields, fnv c66a1548
                { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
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

        uint32 Watched() const override { return kLivingBomb; }
        bool WatchedOnTarget() const override { return true; }

        std::string Own(St const& st) const override
        {
            std::string limited, limitedText;
            for (uint32 k = 0; k < st.steps.size(); ++k)
            {
                if (!st.seen[k].removed.empty())
                {
                    limited += (limited.empty() ? "" : ";") + st.seen[k].removed;
                    limitedText += (limitedText.empty() ? "" : "; ") + std::string("step ") + U(k + 1) + " " + st.seen[k].removed;
                }
            }

            Seen const& last = st.seen.back();
            std::string alive;
            uint32 aliveCount = 0;
            for (uint32 camel = 0; camel < last.holders.size(); ++camel)
            {
                if (last.holders[camel] != "none")
                {
                    ++aliveCount;
                    alive += (alive.empty() ? "" : ",") + U(camel + 1);
                }
            }

            // each SPELL_GO of the explosion and each damage log of it, by the Camel its decode names `target`
            std::vector<uint32> casts(st.targets.size(), 0), logs(st.targets.size(), 0);
            const std::string spellField = " spell=" + U(kExplosion) + " ";
            for (uint32 k = 0; k < st.steps.size(); ++k)
            {
                const char* suffixes[] = { "", "+tick", "-read", "-read+tick" };
                for (const char* suffix : suffixes)
                {
                    const std::string window = "step" + U(k + 1) + suffix;
                    std::vector<Recorder::Seen const*> gos = m_rec.SeenIn(window, SMSG_SPELL_GO);
                    std::vector<Recorder::Seen const*> damage = m_rec.SeenIn(window, SMSG_SPELLNONMELEEDAMAGELOG);
                    for (uint32 camel = 0; camel < st.targets.size(); ++camel)
                    {
                        const Trace::Roles roles = RolesAt(st, camel);
                        for (size_t i = 0; i < gos.size(); ++i)
                        {
                            std::string go;
                            uint32 spell = 0;
                            if (!gos[i]->payload.empty() && Trace::DecodeSpellCast(true, &gos[i]->payload[0], gos[i]->payload.size(), roles, go) &&
                                sscanf(go.c_str(), "spell=%u", &spell) == 1 && spell == kExplosion && go.find(" caster=target ") != std::string::npos)
                            {
                                ++casts[camel];
                            }
                        }
                        for (size_t i = 0; i < damage.size(); ++i)
                        {
                            std::string log;
                            if (!damage[i]->payload.empty() &&
                                Trace::DecodeSpellDamageLog(&damage[i]->payload[0], damage[i]->payload.size(), roles, log) &&
                                log.compare(0, 14, "target=target ") == 0 && log.find(spellField) != std::string::npos)
                            {
                                ++logs[camel];
                            }
                        }
                    }
                }
            }

            uint32 explosions = 0;
            std::string castText, logText;
            bool ok = alive == "2,3,4";
            for (uint32 k = 0; k < st.steps.size(); ++k)
            {
                ok = ok && st.seen[k].removed == (k == kFourthStep ? std::string("1:targetLimit") : std::string());
            }
            for (uint32 camel = 0; camel < st.targets.size(); ++camel)
            {
                explosions += casts[camel];
                castText += (camel ? "," : "") + U(casts[camel]);
                logText += (camel ? "," : "") + U(logs[camel]);
                const uint32 wanted = camel ? 1 : 0;
                ok = ok && casts[camel] == wanted && logs[camel] == wanted;
            }
            const std::string value = "limited=" + (limited.empty() ? std::string("none") : limited) + ",alive=" + U(aliveCount) +
                                      ",explosions=" + U(explosions);
            const std::string detail = "the casts took his bomb off: " + (limitedText.empty() ? std::string("none") : limitedText) +
                                       "; at the last read a bomb on Camels " + (alive.empty() ? std::string("none") : alive) + "; " +
                                       U(kExplosion) + " cast at Camels 1-4 " + castText + " times, its damage logs " + logText + ")";
            return value + (ok ? "(OK: " : "(BUG: ") + detail;
        }

    private:
        static constexpr uint32 kLivingBomb = 44457;
        static constexpr uint32 kExplosion = 44461;
        static constexpr uint32 kPrecision = 13843;
        static constexpr uint32 kReadMs = 1000;
        static constexpr uint32 kFourthStep = 3;
    };

    /**
     * S970 `mage-fire-living-bomb-rules`: Living Bomb (44457) cast by a staged mage with no talents who learned the
     * spell, without haste rating, so a bomb lasts its 12 s. Once staged, his Offensive State (79684) is taken off and
     * put back at kOffensiveStatePoints, so the end of each harmful cast of his casts Arcane Missiles! (79683, 20 s) on
     * him; he knows no Hot Streak, so nothing refuses it. Before the first cast he takes Precision (13843, +6% spell
     * hit), so no cast can miss a level-85 Camel. The explosion (44461), which the Camel casts for him when the aura
     * runs out, is one of his hits and starts his procs at its hit, but the end of its cast is the Camel's, so it does
     * not cast 79683 on him again. A bomb whose Camel dies leaves with AURA_REMOVE_BY_DEATH and does not explode.
     * Steps: Living Bomb, left to run out its 12 s; 13 s after it, the Camel's swing at him, which is no spell of his;
     * Living Bomb again; 2 s later he deals the Camel its health as plain damage. A cast is read kReadMs after it; at
     * the swing's read the scenario notes the time 79683 has left on him.
     *
     * `rules`: `expiry=<the 44461 damage logs in the first step's windows> refreshed=<yes when 79683 has more than
     * kRefreshedAboveMs left on him at the swing's read> death=<the 44461 damage logs in the kill's windows, none for
     * none>`; OK at one, no and none, with 79683 on him at the swing's read and the Camel dead at the kill's read.
     * Cast at the first bomb's cast alone, 79683 has about 6.7 s left at that read; cast again at the explosion, 1.3 s
     * before it, it would have about 18.7 s.
     */
    class MageFireLivingBombRules : public MageProcScenario
    {
    public:
        MageFireLivingBombRules() : MageProcScenario("mage-fire-living-bomb-rules", 970, "rules") {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override { return std::vector<std::pair<uint32, uint32> >(); }
        std::vector<uint32> Spells() const override { return { kLivingBomb }; }
        bool TakesDamage() const override { return true; }
        uint32 CastReadMs() const override { return kReadMs; }
        uint32 CasterAura() const override { return kPrecision; }

        void AfterStage(Player& p) override
        {
            p.Auras().RemoveAurasDueToSpell(kOffensiveState);
            int32 points = kOffensiveStatePoints;
            p.CastCustomSpell(&p, kOffensiveState, &points, NULL, NULL, true);
            Aura const* offensiveState = p.Auras().GetAura(kOffensiveState, EFFECT_INDEX_0);
            m_rec.Note("his " + U(kOffensiveState) + " taken off and cast again at " + U(uint32(kOffensiveStatePoints)) + ": " +
                       (offensiveState ? "its effect 0 holds " + std::to_string(offensiveState->GetModifier()->m_amount)
                                       : std::string("not on him")));
        }

        std::vector<Step> Steps() const override
        {
            return { AuraCast(kLivingBomb, kExpiryEveryMs), Swing(), AuraCast(kLivingBomb, kKillEveryMs), Kill(kKillEveryMs) };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return {
                // 44457: 49 fields, fnv 87d07253
                { 44457, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 153 }, { "eff0.EffectBonusCoefficient", 1048844435 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 12582935 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 44461 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 44461: 26 fields, fnv f40ea43f
                { 44461, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 306 }, { "eff0.EffectBonusCoefficient", 1057216266 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.EffectSpellClassMask.Flags", 12582935 }, { "eff0.ImplicitTarget_0", 53 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 13843: 49 fields, fnv c66a1548
                { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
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

        uint32 Watched() const override { return kArcaneMissilesBuff; }

        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*target*/) override
        {
            if (!atRead || k != kSwingStep)
            {
                return;
            }
            SpellAuraHolder const* holder = p->Auras().GetSpellAuraHolder(kArcaneMissilesBuff);
            st.seen[k].reads["left"] = holder ? holder->GetAuraDuration() : -1;
            m_rec.Note(U(kArcaneMissilesBuff) + " on him: " + (holder ? std::to_string(holder->GetAuraDuration()) + " ms left of " +
                                                                  std::to_string(holder->GetAuraMaxDuration())
                                                                : std::string("none")));
        }

        std::string Own(St const& st) const override
        {
            if (st.steps.size() != kSteps)
            {
                return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
            }
            Trace::Roles const& roles = m_rec.Roles();
            std::vector<uint32> hits(st.steps.size(), 0);
            std::string logs;
            const std::string hit = ".hit." + U(kExplosion) + "=";
            for (uint32 k = 0; k < st.steps.size(); ++k)
            {
                for (std::string const& window : StepWindows(k))
                {
                    std::vector<Recorder::Seen const*> seen = m_rec.SeenIn(window, SMSG_SPELLNONMELEEDAMAGELOG);
                    for (size_t i = 0; i < seen.size(); ++i)
                    {
                        if (seen[i]->payload.empty())
                        {
                            continue;
                        }
                        std::vector<std::string> fields = Trace::CombatLogFields(SMSG_SPELLNONMELEEDAMAGELOG, &seen[i]->payload[0],
                                                                                 seen[i]->payload.size(), roles);
                        for (size_t f = 0; f < fields.size(); ++f)
                        {
                            if (fields[f].find(hit) != std::string::npos)
                            {
                                ++hits[k];
                                logs += (logs.empty() ? "" : "; ") + U(k + 1) + " " + fields[f];
                            }
                        }
                    }
                }
            }

            Seen const& swing = st.seen[kSwingStep];
            Seen const& kill = st.seen[kKillStep];
            std::map<std::string, int64>::const_iterator left = swing.reads.find("left");
            const int64 leftMs = left == swing.reads.end() ? -1 : left->second;
            const bool refreshed = swing.read && leftMs > kRefreshedAboveMs;
            const bool dead = kill.read && kill.healthAfter == 0;
            const std::string value = "expiry=" + U(hits[kExpiryStep]) + " refreshed=" + (refreshed ? "yes" : "no") + " death=" +
                                      (hits[kKillStep] ? U(hits[kKillStep]) : std::string("none"));
            const bool ok = hits[kExpiryStep] == 1 && swing.read && leftMs > 0 && !refreshed && hits[kKillStep] == 0 &&
                            dead;
            const std::string detail = U(kArcaneMissilesBuff) + " on him at the swing's read: " + swing.holder + ", " +
                                       std::to_string(leftMs) + " ms left; the Camel's health at the kill's read " +
                                       U(kill.healthAfter) + "; the " + U(kExplosion) + " damage logs by step: " +
                                       (logs.empty() ? std::string("none") : logs);
            return (ok ? "OK(" : "BUG(") + value + "; " + detail + ")";
        }

    private:
        static constexpr uint32 kLivingBomb = 44457;
        static constexpr uint32 kExplosion = 44461;
        static constexpr uint32 kPrecision = 13843;
        static constexpr uint32 kOffensiveState = 79684;
        static constexpr uint32 kArcaneMissilesBuff = 79683;
        static constexpr int32 kOffensiveStatePoints = 100;
        static constexpr uint32 kReadMs = 1000;
        static constexpr uint32 kExpiryEveryMs = 13000;
        static constexpr uint32 kKillEveryMs = 2000;
        static constexpr int64 kRefreshedAboveMs = 15000;
        static constexpr size_t kSteps = 4;
        static constexpr uint32 kExpiryStep = 0;
        static constexpr uint32 kSwingStep = 1;
        static constexpr uint32 kKillStep = 3;
    };

    void RegisterMageLivingBombScenarios(Runner& r)
    {
        r.Register(new MageFireLivingBomb());
        r.Register(new MageFireLivingBombLimit());
        r.Register(new MageFireLivingBombRules());
    }
}
