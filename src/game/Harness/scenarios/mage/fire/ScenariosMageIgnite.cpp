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
 * @file ScenariosMageIgnite.cpp
 * @brief Scenarios mirroring `spells/classes/mage/fire/Ignite.cpp`: MageFireIgniteMastery (964), MageFireIgnite (966),
 * MageFireShareBeforeTaken (941), MageFireIgniteMunching (1027).
 */

namespace Harness
{
    using namespace MageScenarios;

    /**
     * S964 `mage-fire-ignite-mastery`: Ignite (12846, rank 3 of 3) under Flashburn (76595) on a staged Fire mage.
     * Staged: Burning Soul 3 and Improved Fire Blast 2 (the five points the second tier asks; neither procs on his own
     * spells), then Ignite 3; the first talent makes Fire his primary tree, which teaches Flashburn. The Mastery passive
     * (86473) learned and kMasteryRating mastery rating, so his mastery is 8 points plus the rating's. Ignite's dummy
     * aura procs on each Fireball crit and casts 12654 on the Camel with the rank's 40% of the crit's damage as an
     * integer, over two ticks 2 s apart. 12654 takes no damage mods; Flashburn's DoT modifier names it in its class
     * mask. Four Fireball crits: the first three 4.1 s apart, so each Ignite ends before the next crit lands; the
     * fourth kRefreshEveryMs after the third, so it lands between the third Ignite's two ticks and re-applies it with
     * one tick left, which carries its remaining damage (SPELL_ATTR_EX4_STACK_DOT_MODIFIER). The fourth cast waits
     * kLastStepMs, so the re-applied Ignite ticks out before the verdict.
     *
     * `ignite`: per cast, the crit's amount and the 12654 ticks after it, `<crit>/<tick>/...`: two after each of the
     * first two, one after the third, and the re-applied Ignite's after the fourth. With Done(x) the tick x with
     * Flashburn's percent added the way the spell modifiers add a percent, x + x x (2.8 x mastery) / 100 in float,
     * truncated, and share(D) = int(D x 40 / 100) / 2: OK when every cast crit, each tick of the first three casts is
     * Done(share), and the re-applied Ignite's n ticks are all Done(x) for one x whose n ticks hold the bank, the new
     * two ticks of share(D4) and the one tick of share(D3) left, less at most the n - 1 an integer division over n
     * ticks drops. The bank is counted before the mastery step, so the carried tick takes Flashburn once.
     */
    class MageFireIgniteMastery : public MageProcScenario
    {
    public:
        MageFireIgniteMastery() : MageProcScenario("mage-fire-ignite-mastery", 964, "ignite") {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override
        {
            return { { 10531, 2 }, { 10523, 1 }, { 10529, 2 } };
        }
        std::vector<uint32> Spells() const override { return { 86473 }; }
        int32 MasteryRating() const override { return kMasteryRating; }

        std::vector<Step> Steps() const override
        {
            Step refreshed = Cast(133, true);
            refreshed.everyMs = kRefreshEveryMs;
            Step last = Cast(133, true);
            last.everyMs = kLastStepMs;
            return { Cast(133, true), Cast(133, true), refreshed, last };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return {
                // 133: 26 fields, fnv 81dba6e7
                { 133, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 13 }, { "eff0.EffectBonusCoefficient", 1067332927 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 9 }, { "eff0.EffectRealPointsPerLevel", 1058642330 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 12846: 26 fields, fnv 378f106d
                { 12846, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 12654: 49 fields, fnv ac3e5e56
                { 12654, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 76595: 49 fields, fnv ab04106a
                { 76595, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBonusCoefficient", 1077097267 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 22 }, { "eff0.EffectSpellClassMask.Flags", 580542277877760 }, { "eff0.EffectSpellClassMask.Flags2", 1024 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 280 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 86473: 26 fields, fnv d7de8265
                { 86473, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 318 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 79684: 26 fields, fnv 8068d7f8
                { 79684, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 79683 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 79683: 26 fields, fnv 0d0f7f9c
                { 79683, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 71761: 26 fields, fnv 6b2bec1a
                { 71761, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 71757 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 71757: 26 fields, fnv 73f2d232
                { 71757, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1468 }, { "eff0.EffectBonusCoefficient", 1073985094 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 273 }, { "eff0.EffectRealPointsPerLevel", 1110704128 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 23434: 26 fields, fnv 6bb46cc2
                { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
        }

        std::string Own(St const& st) const override
        {
            Trace::Roles const& roles = m_rec.Roles();
            std::vector<uint32> ticks;
            for (uint32 k = 0; k < st.steps.size(); ++k)
            {
                const char* suffixes[] = { "", "+tick", "-read", "-read+tick" };
                for (const char* suffix : suffixes)
                {
                    std::vector<Recorder::Seen const*> seen = m_rec.SeenIn("step" + U(k + 1) + suffix, SMSG_PERIODICAURALOG);
                    for (size_t i = 0; i < seen.size(); ++i)
                    {
                        if (seen[i]->payload.empty())
                        {
                            continue;
                        }
                        std::vector<std::string> fields = Trace::CombatLogFields(SMSG_PERIODICAURALOG, &seen[i]->payload[0],
                                                                                 seen[i]->payload.size(), roles);
                        for (size_t f = 0; f < fields.size(); ++f)
                        {
                            uint32 amount = 0;
                            if (sscanf(fields[f].c_str(), "tick self.tick.12654=%u/", &amount) == 1)
                            {
                                ticks.push_back(amount);
                            }
                        }
                    }
                }
            }

            float mastery = 0.0f;
            int32 flashburnAmount = 0;
            float dotPercent = 0.0f;
            if (Player* p = sPlayerRegistry.Find(st.player))
            {
                mastery = p->GetFloatValue(PLAYER_MASTERY);
                if (Aura const* flashburn = p->Auras().GetAura(76595, EFFECT_INDEX_0))
                {
                    flashburnAmount = flashburn->GetModifier()->m_amount;
                }
                if (SpellModMgr* mods = p->GetSpellMods())
                {
                    float probe = 100.0f;
                    mods->ApplySpellMod(12654, SPELLMOD_DOT, probe);
                    dotPercent = probe - 100.0f;
                }
            }
            SpellEntry const* flashburnSpell = sSpellStore.LookupEntry(76595);
            SpellEffectEntry const* flashburnEffect = flashburnSpell ? flashburnSpell->GetSpellEffect(EFFECT_INDEX_0) : NULL;
            const float percent = (flashburnEffect ? flashburnEffect->EffectBonusCoefficient : 0.0f) * mastery;
            auto done = [percent](int32 tick) -> uint32
            {
                const float tickValue = float(tick);
                const float withMastery = tickValue + tickValue * percent / 100.0f;
                return withMastery > 0 ? uint32(withMastery) : 0;
            };

            // the ticks each cast owns, in order: two, two, one before the re-application, the rest after it
            const size_t owned[] = { 2, 2, 1, ticks.size() > 5 ? ticks.size() - 5 : 0 };
            std::string value, text;
            bool ok = st.steps.size() == 4 && ticks.size() >= 7;
            char buf[320];
            size_t next = 0;
            int32 shares[4] = { 0, 0, 0, 0 };
            for (uint32 k = 0; k < st.steps.size() && k < 4; ++k)
            {
                Seen const& seen = st.seen[k];
                shares[k] = int32(uint64(seen.amount) * kIgnitePercent / 100) / 2;
                ok = ok && seen.logRead && seen.crit;
                const std::string amount = seen.logRead ? U(seen.amount) : std::string("none");
                std::string own = amount;
                std::string tickText;
                for (size_t i = 0; i < owned[k] && next < ticks.size(); ++i, ++next)
                {
                    own += "/" + U(ticks[next]);
                    tickText += (tickText.empty() ? "" : " ") + U(ticks[next]);
                    if (k < 3)
                    {
                        ok = ok && ticks[next] == done(shares[k]);
                    }
                }
                value += (value.empty() ? "" : ",") + own;
                const std::string want = k < 3 ? ", want " + U(done(shares[k])) : std::string();
                snprintf(buf, sizeof(buf), "cast %u: Fireball %s%s, Ignite's share %d a tick, ticks [%s]%s", k + 1, amount.c_str(),
                         seen.crit ? " crit" : "", shares[k], tickText.c_str(), want.c_str());
                text += (text.empty() ? "" : "; ") + std::string(buf);
            }

            // the re-applied Ignite: its ticks share one value Done(x), and its n ticks of x hold the bank
            const int32 n = int32(owned[3]);
            const int32 bank = 2 * shares[3] + shares[2];
            int32 found = -1;
            if (n >= 2)
            {
                const uint32 tick = ticks[5];
                bool same = true;
                for (size_t i = 5; i < ticks.size(); ++i)
                {
                    same = same && ticks[i] == tick;
                }
                for (int32 x = (bank - n + 1) / n; same && x <= bank / n + 1; ++x)
                {
                    if (n * x <= bank && n * x >= bank - n + 1 && done(x) == tick)
                    {
                        found = x;
                        break;
                    }
                }
            }
            ok = ok && found >= 0;
            const int32 twice = (2 * shares[3] + int32(done(shares[2]))) / (n ? n : 1);
            const std::string fits = found >= 0 ? U(uint32(found)) + ", so " + U(done(found)) : std::string("none fits");
            snprintf(buf, sizeof(buf),
                     "; the re-applied Ignite: %d ticks, bank 2 x %d + %d = %d before the mastery step, a tick %s; a carried tick stepped twice would give about %u",
                     n, shares[3], shares[2], bank, fits.c_str(), done(twice));
            text += buf;
            snprintf(buf, sizeof(buf),
                     "; %u 12654 ticks in all; mastery %.2f, Flashburn's aura amount %d, the DoT percent the spell modifiers give 12654 %.3f, Flashburn's percent from its coefficient %.3f",
                     uint32(ticks.size()), mastery, flashburnAmount, dotPercent, percent);
            text += buf;
            return ok ? value + "(OK: " + text + ")" : "BUG(" + value + ": " + text + ")";
        }

    private:
        static constexpr int32 kMasteryRating = 1000;
        static constexpr uint32 kIgnitePercent = 40;
        static constexpr uint32 kRefreshEveryMs = 3700;
        static constexpr uint32 kLastStepMs = 8000;
    };

    /**
     * S966 `mage-fire-ignite`: Ignite (12846, rank 3 of 3) banks two Fireball crits that overlap, on a staged Fire mage
     * with kSpellPower spell power and no mastery. Staged: Burning Soul 3 and Improved Fire Blast 2 (the five points
     * the second tier asks), then Ignite 3; the first talent makes Fire his primary tree, which teaches Flashburn, but
     * the Mastery passive is not learned, so his mastery is 0 and Flashburn adds nothing. Ignite's dummy aura procs on
     * each Fireball crit and casts 12654 on the Camel with the rank's 40% of the crit's damage as an integer, over the
     * DoT's two ticks, 2 s apart. Two Fireball crits kOverlapEveryMs apart: the second lands between the first Ignite's
     * two ticks and re-applies it with one tick left, so the refreshed Ignite keeps that tick's time, gains the full
     * duration on top and spreads the two banks over its three ticks (SPELL_ATTR_EX4_STACK_DOT_MODIFIER). The second
     * cast waits kLastStepMs, so the refreshed Ignite ticks out before the verdict.
     *
     * `ignite`: the 12654 ticks in every window, `ticks=<n>,sum=<total>,expected=<e>`. With tick(D) = int(D x 40 / 100)
     * / 2 for each recorded crit D and carried = (2 x tick(D2) + tick(D1)) / 3, its remainder r dropped by the integer
     * division: OK when both casts crit, the first tick is tick(D1), the three after the re-application are each
     * carried, and the sum is e = 2 x tick(D1) + 2 x tick(D2) - r, both banks less that remainder alone.
     */
    class MageFireIgnite : public MageProcScenario
    {
    public:
        MageFireIgnite() : MageProcScenario("mage-fire-ignite", 966, "ignite") {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override
        {
            return { { 10531, 2 }, { 10523, 1 }, { 10529, 2 } };
        }
        int32 SpellPower() const override { return kSpellPower; }

        std::vector<Step> Steps() const override
        {
            Step first = Cast(133, true);
            first.everyMs = kOverlapEveryMs;
            Step overlapping = Cast(133, true);
            overlapping.everyMs = kLastStepMs;
            return { first, overlapping };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return {
                // 133: 26 fields, fnv 81dba6e7
                { 133, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 13 }, { "eff0.EffectBonusCoefficient", 1067332927 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 9 }, { "eff0.EffectRealPointsPerLevel", 1058642330 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 84254: 26 fields, fnv 68c83b92
                { 84254, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 70 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 9 }, { "eff0.EffectSpellClassMask.Flags", 26389977761973 }, { "eff0.EffectSpellClassMask.Flags2", 192 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 11080: 49 fields, fnv ce553bfe
                { 11080, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 5 }, { "eff1.EffectSpellClassMask.Flags", 2 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 12846: 26 fields, fnv 378f106d
                { 12846, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 12654: 49 fields, fnv ac3e5e56
                { 12654, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 79684: 26 fields, fnv 8068d7f8
                { 79684, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 79683 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 79683: 26 fields, fnv 0d0f7f9c
                { 79683, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 71761: 26 fields, fnv 6b2bec1a
                { 71761, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 71757 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 71757: 26 fields, fnv 73f2d232
                { 71757, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1468 }, { "eff0.EffectBonusCoefficient", 1073985094 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 273 }, { "eff0.EffectRealPointsPerLevel", 1110704128 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 23434: 26 fields, fnv 6bb46cc2
                { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
        }

        uint32 Watched() const override { return 12654; }
        bool WatchedOnTarget() const override { return true; }
        bool ReadsPeriodic() const override { return true; }

        std::string Own(St const& st) const override
        {
            Trace::Roles const& roles = m_rec.Roles();
            std::vector<uint32> ticks;
            for (uint32 k = 0; k < st.steps.size(); ++k)
            {
                const char* suffixes[] = { "", "+tick", "-read", "-read+tick" };
                for (const char* suffix : suffixes)
                {
                    std::vector<Recorder::Seen const*> seen = m_rec.SeenIn("step" + U(k + 1) + suffix, SMSG_PERIODICAURALOG);
                    for (size_t i = 0; i < seen.size(); ++i)
                    {
                        if (seen[i]->payload.empty())
                        {
                            continue;
                        }
                        std::vector<std::string> fields = Trace::CombatLogFields(SMSG_PERIODICAURALOG, &seen[i]->payload[0],
                                                                                 seen[i]->payload.size(), roles);
                        for (size_t f = 0; f < fields.size(); ++f)
                        {
                            uint32 amount = 0;
                            if (sscanf(fields[f].c_str(), "tick self.tick.12654=%u/", &amount) == 1)
                            {
                                ticks.push_back(amount);
                            }
                        }
                    }
                }
            }

            // the DoT's tick count as the client's data gives it: its duration over its period
            SpellEntry const* dot = sSpellStore.LookupEntry(12654);
            SpellEffectEntry const* dotEffect = dot ? dot->GetSpellEffect(EFFECT_INDEX_0) : NULL;
            const int32 duration = GetSpellDuration(dot);
            const uint32 period = dotEffect ? dotEffect->EffectAuraPeriod : 0;
            const uint32 dotTicks = period && duration > 0 ? uint32(duration) / period : 0;
            int32 percent = 0;
            int32 spellPower = 0;
            if (Player* p = sPlayerRegistry.Find(st.player))
            {
                if (Aura const* ignite = p->Auras().GetAura(12846, EFFECT_INDEX_0))
                {
                    percent = ignite->GetModifier()->m_amount;
                }
                spellPower = p->Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_FIRE);
            }

            bool ok = st.steps.size() == 2 && dotTicks == 2;
            uint32 tick[2] = { 0, 0 };
            std::string crits;
            for (uint32 k = 0; k < st.steps.size() && k < 2; ++k)
            {
                Seen const& seen = st.seen[k];
                ok = ok && seen.logRead && seen.crit;
                tick[k] = dotTicks ? uint32(uint64(seen.amount) * kIgnitePercent / 100) / dotTicks : 0;
                crits += (crits.empty() ? "" : ", ") + (seen.logRead ? U(seen.amount) : std::string("none")) +
                         (seen.crit ? " crit" : "") + " (a tick of " + U(tick[k]) + ")";
            }
            const uint32 bank = 2 * tick[1] + tick[0];
            const uint32 carried = bank / 3;
            const uint32 dropped = bank % 3;
            const uint32 expected = 2 * tick[0] + 2 * tick[1] - dropped;
            uint32 sum = 0;
            std::string tickText;
            for (size_t i = 0; i < ticks.size(); ++i)
            {
                sum += ticks[i];
                tickText += (tickText.empty() ? "" : " ") + U(ticks[i]);
                ok = ok && ticks[i] == (i == 0 ? tick[0] : carried);
            }
            ok = ok && ticks.size() == 4 && sum == expected;

            const std::string value = "ticks=" + U(ticks.size()) + ",sum=" + U(sum) + ",expected=" + U(expected);
            char buf[512];
            snprintf(buf, sizeof(buf),
                     "Fireball %s; 12654 ticks [%s]: the first Ignite's first tick, then the re-applied Ignite's three of (2 x %u + %u) / 3 = %u, "
                     "%u dropped by the division; %u ticks to an Ignite (%d ms over a period of %u); Ignite's aura amount %d; fire spell power %d",
                     crits.c_str(), tickText.c_str(), tick[1], tick[0], carried, dropped, dotTicks, duration, period,
                     percent, spellPower);
            return ok ? value + "(OK: " + buf + ")" : "BUG(" + value + ": " + buf + ")";
        }

    private:
        static constexpr int32 kSpellPower = 1000;
        static constexpr uint32 kIgnitePercent = 40;
        static constexpr uint32 kOverlapEveryMs = 3700;
        static constexpr uint32 kLastStepMs = 9000;
    };

    /**
     * S941 `mage-fire-share-before-taken`: Ignite and Glyph of Frostfire's DoT take their share of a hit before the
     * target's damage-taken effects, which each tick then takes once. A Fire mage staged as in 966 (Burning Soul 3,
     * Improved Fire Blast 2, Ignite 3, kSpellPower spell power, no mastery) and 984 (Glyph of Frostfire, Frostfire Bolt
     * learned), with Precision on him before each cast. The Camel holds Curse of the Elements (1490) from its spawn:
     * its effect 1 is a damage-taken aura of +8% over the six schools. Steps: a Fireball that must crit, kFireballEveryMs
     * before a Frostfire Bolt that must not (the Ignite is out by then), then the curse taken off the Camel, then the
     * same Fireball and bolt again with no damage-taken aura on it. Each Fireball's crit puts Ignite on the Camel (two
     * ticks) and each bolt's glyph DoT ticks four times.
     *
     * `share`: `ignite=<the two Ignite ticks on the cursed Camel>+<the two on the bare one>,bolt=<the four glyph ticks
     * on the cursed Camel>+<the four on the bare one>`, each tick group `/`-joined. With t the Camel's damage-taken
     * factor (1.08 cursed, 1 bare), Ignite's tick is int(int(D / t + 0.5) x 40 / 100) / 2 x t and the glyph's is
     * int(int(h / t + 0.5) x <61205's effect 2> / 100) / <ticks> x t, each truncated as the engine truncates, for D the
     * Fireball's hit and h the bolt's hit dealt and absorbed. OK when both Fireballs crit, no bolt or tick crits, each
     * group has its tick count and every tick is that value. BUG with the values in the detail otherwise.
     */
    class MageFireShareBeforeTaken : public MageProcScenario
    {
    public:
        MageFireShareBeforeTaken() : MageProcScenario("mage-fire-share-before-taken", 941, "share") {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override
        {
            return { { 10531, 2 }, { 10523, 1 }, { 10529, 2 } };
        }
        std::vector<uint32> Spells() const override { return { kFrostfireBolt }; }
        std::vector<uint32> Glyphs() const override { return { kGlyphOfFrostfireSlot }; }
        int32 SpellPower() const override { return kSpellPower; }

        std::vector<Step> Steps() const override
        {
            Step fireball = Cast(133, true);
            fireball.everyMs = kFireballEveryMs;
            Step bolt = Cast(kFrostfireBolt, false);
            bolt.everyMs = kLastStepMs;
            return { fireball, bolt, Removal(kCurse, AURA_REMOVE_BY_DEFAULT, kRemovalEveryMs), fireball, bolt };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return {
                // 133: 26 fields, fnv 81dba6e7
                { 133, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 13 }, { "eff0.EffectBonusCoefficient", 1067332927 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 9 }, { "eff0.EffectRealPointsPerLevel", 1058642330 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 84254: 26 fields, fnv 68c83b92
                { 84254, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 70 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 9 }, { "eff0.EffectSpellClassMask.Flags", 26389977761973 }, { "eff0.EffectSpellClassMask.Flags2", 192 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 11080: 49 fields, fnv ce553bfe
                { 11080, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 5 }, { "eff1.EffectSpellClassMask.Flags", 2 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 12846: 26 fields, fnv 378f106d
                { 12846, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 12654: 49 fields, fnv ac3e5e56
                { 12654, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 79684: 26 fields, fnv 8068d7f8
                { 79684, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 79683 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 79683: 26 fields, fnv 0d0f7f9c
                { 79683, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 71761: 26 fields, fnv 6b2bec1a
                { 71761, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 71757 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 71757: 26 fields, fnv 73f2d232
                { 71757, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1468 }, { "eff0.EffectBonusCoefficient", 1073985094 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 273 }, { "eff0.EffectRealPointsPerLevel", 1110704128 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 23434: 26 fields, fnv 6bb46cc2
                { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 44614: 72 fields, fnv 0aade896
                { 44614, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 628 }, { "eff1.EffectBonusCoefficient", 1064967340 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 103 }, { "eff1.EffectRealPointsPerLevel", 1081711002 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 3 }, { "eff2.EffectAuraPeriod", 3000 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectBonusCoefficient", 1005596799 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                // 61205: 72 fields, fnv a41173db
                { 61205, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 17592186044416 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 3000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectSpellClassMask.Flags", 17592186044416 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 4 }, { "eff2.EffectBasePoints", 3 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 13843: 49 fields, fnv c66a1548
                { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 1490: 72 fields
                { 1490, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 22 }, { "eff0.EffectBasePoints", -45 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 87 }, { "eff1.EffectBasePoints", 8 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 226 }, { "eff2.EffectAuraPeriod", 2000 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
            };
        }

        uint32 Watched() const override { return kFrostfireBolt; }
        bool WatchedOnTarget() const override { return true; }
        bool ReadsPeriodic() const override { return true; }
        uint32 CasterAura() const override { return kPrecision; }
        uint32 TargetAura() const override { return kCurse; }
        int32 NonCritAuraPoints() const override { return -100; }
        uint32 CastReadMs() const override { return kBoltReadMs; }

        void ReadOwn(St& st, uint32 k, bool atRead, Player* /*p*/, Creature* target) override
        {
            if (!atRead)
            {
                return;
            }
            Aura const* curse = target->Auras().GetAura(kCurse, EFFECT_INDEX_1);
            st.seen[k].reads["curse"] = curse ? curse->GetModifier()->m_amount : kNone;
            m_rec.Note("1490 on the Camel: " + HolderOf(target, kCurse) + "; its damage-taken effect " +
                       (curse ? std::to_string(curse->GetModifier()->m_amount) : std::string("absent")));
        }

        std::string Own(St const& st) const override
        {
            // the Fireball hits and the Ignite ticks after each, the bolt hits and the glyph ticks after each, in the
            // order the record holds them
            Trace::Roles const& roles = m_rec.Roles();
            std::vector<uint32> fireballs;
            std::vector<uint32> bolts;
            std::vector<std::vector<uint32> > igniteTicks;
            std::vector<std::vector<uint32> > boltTicks;
            bool fireballCrit = true;
            bool boltCrit = false;
            bool tickCrit = false;
            std::vector<Recorder::Seen> const& packets = m_rec.Packets();
            for (size_t i = 0; i < packets.size(); ++i)
            {
                Recorder::Seen const& packet = packets[i];
                const bool hit = packet.opcode == SMSG_SPELLNONMELEEDAMAGELOG;
                if ((!hit && packet.opcode != SMSG_PERIODICAURALOG) || packet.payload.empty())
                {
                    continue;
                }
                const std::vector<std::string> fields = Trace::CombatLogFields(packet.opcode, &packet.payload[0], packet.payload.size(), roles);
                for (size_t f = 0; f < fields.size(); ++f)
                {
                    uint32 spell = 0, amount = 0, crit = 0, absorbed = 0, resisted = 0;
                    const int parsed = hit ? sscanf(fields[f].c_str(), "hit self.hit.%u=%u/%u/%u/%u", &spell, &amount, &crit, &absorbed, &resisted)
                                           : sscanf(fields[f].c_str(), "tick self.tick.%u=%u/%u/%u/%u", &spell, &amount, &crit, &absorbed, &resisted);
                    if (parsed != 5)
                    {
                        continue;
                    }
                    if (hit && spell == 133)
                    {
                        fireballs.push_back(amount + absorbed);
                        fireballCrit = fireballCrit && crit != 0;
                        igniteTicks.push_back(std::vector<uint32>());
                    }
                    else if (hit && spell == kFrostfireBolt)
                    {
                        bolts.push_back(amount + absorbed);
                        boltCrit = boltCrit || crit != 0;
                        boltTicks.push_back(std::vector<uint32>());
                    }
                    else if (!hit && spell == kIgniteDot && !igniteTicks.empty())
                    {
                        igniteTicks.back().push_back(amount);
                        tickCrit = tickCrit || crit != 0;
                    }
                    else if (!hit && spell == kFrostfireBolt && !boltTicks.empty())
                    {
                        boltTicks.back().push_back(amount);
                        tickCrit = tickCrit || crit != 0;
                    }
                }
            }

            // the glyph's percent from its row, Ignite's tick count from its row, and the glyph DoT's tick count over
            // its full duration at the bolts' reads
            SpellEntry const* glyph = sSpellStore.LookupEntry(kGlyphOfFrostfire);
            const int32 percent = glyph ? glyph->CalculateSimpleValue(EFFECT_INDEX_2) : 0;
            SpellEntry const* dot = sSpellStore.LookupEntry(kIgniteDot);
            SpellEffectEntry const* dotEffect = dot ? dot->GetSpellEffect(EFFECT_INDEX_0) : NULL;
            const int32 duration = GetSpellDuration(dot);
            const uint32 period = dotEffect ? dotEffect->EffectAuraPeriod : 0;
            const uint32 igniteCount = period && duration > 0 ? uint32(duration) / period : 0;
            const uint32 boltCount = BoltTicksAt(st, kFirstBolt);

            bool ok = fireballs.size() == 2 && bolts.size() == 2 && fireballCrit && !boltCrit && !tickCrit && percent > 0 &&
                      igniteCount > 0 && boltCount > 0 && BoltTicksAt(st, kSecondBolt) == boltCount;
            const int64 curse = Kept(st, kFirstFireball, "curse");
            ok = ok && curse > 0 && Kept(st, kRemoval, "curse") == kNone;

            const bool counted = fireballs.size() == 2 && bolts.size() == 2 && igniteTicks.size() == 2 && boltTicks.size() == 2;
            std::string igniteText, boltText, detail;
            for (uint32 phase = 0; phase < 2 && counted && igniteCount > 0 && boltCount > 0; ++phase)
            {
                const float taken = phase == 0 ? (100.0f + float(curse)) / 100.0f : 1.0f;
                const uint32 igniteBase = uint32(float(fireballs[phase]) / taken + 0.5f);
                const int32 igniteShare = int32(float(igniteBase) * kIgnitePercent / 100) / int32(igniteCount);
                const uint32 igniteWant = uint32(float(igniteShare) * taken);
                const uint32 boltBase = uint32(float(bolts[phase]) / taken + 0.5f);
                const int32 boltShare = int32(float(boltBase) * uint32(percent) / 100) / int32(boltCount);
                const uint32 boltWant = uint32(float(boltShare) * taken);
                ok = ok && igniteTicks[phase].size() == igniteCount && boltTicks[phase].size() == boltCount;
                igniteText += (phase ? "+" : "") + TickList(igniteTicks[phase]);
                boltText += (phase ? "+" : "") + TickList(boltTicks[phase]);
                for (uint32 tick : igniteTicks[phase])
                {
                    ok = ok && tick == igniteWant;
                }
                for (uint32 tick : boltTicks[phase])
                {
                    ok = ok && tick == boltWant;
                }
                detail += std::string(phase ? "; bare Camel: " : "cursed Camel: ") + "Fireball " + U(fireballs[phase]) + " (share base " +
                          U(igniteBase) + ", tick " + U(igniteWant) + " each), Frostfire Bolt " + U(bolts[phase]) + " (share base " +
                          U(boltBase) + ", tick " + U(boltWant) + " each)";
            }
            if (!ok && detail.empty())
            {
                detail = "fireballs " + U(fireballs.size()) + ", bolts " + U(bolts.size()) + ", curse " + std::to_string(curse) +
                         ", fireball crit " + (fireballCrit ? "yes" : "no") + ", bolt crit " + (boltCrit ? "yes" : "no") +
                         ", tick crit " + (tickCrit ? "yes" : "no") + ", ignite ticks per Ignite " + U(igniteCount) +
                         ", bolt ticks per DoT " + U(boltCount);
            }
            const std::string value = "ignite=" + (igniteText.empty() ? std::string("none") : igniteText) + ",bolt=" +
                                      (boltText.empty() ? std::string("none") : boltText);
            return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
        }

    private:
        static constexpr uint32 kFrostfireBolt = 44614;
        static constexpr uint32 kGlyphOfFrostfire = 61205;
        static constexpr uint32 kGlyphOfFrostfireSlot = 591;
        static constexpr uint32 kIgniteDot = 12654;
        static constexpr uint32 kCurse = 1490;
        static constexpr uint32 kPrecision = 13843;
        static constexpr uint32 kIgnitePercent = 40;
        static constexpr int32 kSpellPower = 1000;
        static constexpr uint32 kFireballEveryMs = 6000;
        static constexpr uint32 kRemovalEveryMs = 1000;
        static constexpr uint32 kLastStepMs = 15500;
        static constexpr uint32 kBoltReadMs = 3100;
        static constexpr uint32 kFirstFireball = 0;
        static constexpr uint32 kFirstBolt = 1;
        static constexpr uint32 kRemoval = 2;
        static constexpr uint32 kSecondBolt = 4;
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

        /// The tick count of the bolt's DoT at the read of step k: its full duration over its period; 0 for none.
        static uint32 BoltTicksAt(St const& st, uint32 k)
        {
            if (k >= st.seen.size())
            {
                return 0;
            }
            Seen const& seen = st.seen[k];
            return seen.periodicRead && seen.period > 0 ? uint32(seen.maxDuration / seen.period) : 0;
        }

        /// The amounts `/`-joined; `none` for none.
        static std::string TickList(std::vector<uint32> const& amounts)
        {
            std::string out;
            for (size_t i = 0; i < amounts.size(); ++i)
            {
                out += (i ? "/" : "") + U(amounts[i]);
            }
            return out.empty() ? std::string("none") : out;
        }
    };

    /**
     * S1027 `mage-fire-ignite-munching`: two Ignite crits that land in the same server update both feed Ignite, as
     * two that land a few updates apart do (the server does not copy retail's lost share of such a pair); a pair that
     * lands on a running Ignite rolls over what that Ignite had left and both shares; and Pyroblast! (92315) leaves
     * Clearcasting (12536) on. A Fire mage staged as MageFireProofScenario stages him, but with Burning Soul 3,
     * Improved Fire Blast 2 and Ignite 3 (12846), and Pyroblast! learned. The Mastery passive is not learned, so his
     * mastery is 0 and Flashburn adds nothing to Ignite. Each Fireball crit casts 12654 on the Camel with 40% of the
     * crit's damage, as an integer, over the DoT's two ticks; a crit before the next tick of his Ignite replaces it,
     * carries what it had left and keeps that tick's time, so the new Ignite deals three ticks. Steps:
     *  1. a wait: Precision (13843) and the crit aura at +100 cast on him, then two Fireballs (133) cast at the Camel
     *     by call, triggered, one after the other: both fly the same ten yards and land in one later update;
     *  2. a wait of kGapMs: one Fireball cast the same way;
     *  3. a wait: one more Fireball, which lands kGapMs after the one of step 2, before that one's Ignite ticks;
     *  4. a wait of kGapMs: one Fireball cast the same way;
     *  5. a wait: two more Fireballs cast as in step 1, which land in one update kGapMs after the one of step 4, before
     *     that one's Ignite ticks;
     *  6. Hot Streak (48108) cast at himself, then Precision again and the crit aura at -100, both before
     *     Clearcasting is on him;
     *  7. Clearcasting cast at himself: one charge;
     *  8. Pyroblast! through the handler's calls with Hot Streak and Clearcasting on him; it must not crit.
     * Steps 1, 3 and 5 wait kSettleMs, so each Ignite ticks out inside its step's windows.
     *
     * `munching`: `pair=<tick(D1)>+<tick(D2)>:<the 12654 ticks after them>,spaced=<tick(DA)>+<tick(DB)>:<the 12654
     * ticks after them>,over=<tick(DR)>+<tick(D3)>+<tick(D4)>:<the 12654 ticks after them>,clearcasting=<kept or
     * gone>`, with tick(D) = int(D x 40 / 100) / 2 for a crit of D, the crits in the order their damage logs came. OK
     * when every Fireball crit; the pair's Ignite ticks three times for (2 x tick(D2) + 2 x tick(D1)) / 3, both
     * shares (retail 4.3.4 lost the earlier one of a same-update pair to its delayed roll processing; the server's old
     * munch kept only the later share); the spaced crits' Ignite ticks three times for
     * (2 x tick(DB) + 2 x tick(DA)) / 3, both shares; the pair on the running Ignite of step 4 rolls the first crit
     * into it, t1 = (2 x tick(D3) + 2 x tick(DR)) / 3, then the second into that,
     * (2 x tick(D4) + 3 x t1) / 3, three ticks of the last, both shares and what the running Ignite had left; and
     * Clearcasting is on him when step 8 runs, right after the cast and at the read.
     */
    class MageFireIgniteMunching : public MageFireProofScenario
    {
    public:
        MageFireIgniteMunching() : MageFireProofScenario("mage-fire-ignite-munching", 1027, "munching") {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override
        {
            return { { 10531, 2 }, { 10523, 1 }, { 10529, 2 } };
        }
        std::vector<uint32> Spells() const override { return { kPyroblastInstant }; }
        uint32 Watched() const override { return kClearcasting; }

        std::vector<Step> Steps() const override
        {
            return { Wait(kSettleMs), Wait(kGapMs), Wait(kSettleMs), Wait(kGapMs), Wait(kSettleMs),
                     SelfAura(kHotStreak, kAuraEveryMs), SelfAura(kClearcasting, kAuraEveryMs),
                     Cast(kPyroblastInstant, false) };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return ProofPrints({
                // 133: 26 fields, fnv 81dba6e7
                { 133, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 13 }, { "eff0.EffectBonusCoefficient", 1067332927 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 9 }, { "eff0.EffectRealPointsPerLevel", 1058642330 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 84254: 26 fields, fnv 68c83b92
                { 84254, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 70 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 9 }, { "eff0.EffectSpellClassMask.Flags", 26389977761973 }, { "eff0.EffectSpellClassMask.Flags2", 192 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 11080: 49 fields, fnv ce553bfe
                { 11080, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 5 }, { "eff1.EffectSpellClassMask.Flags", 2 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 12846: 26 fields, fnv 378f106d
                { 12846, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 12654: 49 fields, fnv ac3e5e56
                { 12654, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 92315: 49 fields, fnv 7ef90b4a
                { 92315, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 140 }, { "eff0.EffectBonusCoefficient", 1069925007 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 47 }, { "eff0.EffectRealPointsPerLevel", 1072902963 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 3 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectBasePoints", 14 }, { "eff1.EffectBonusCoefficient", 1043878380 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 48108: 26 fields, fnv 28b4e817
                { 48108, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 332 }, { "eff0.EffectBasePoints", 92315 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags2", 4096 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 12536: 26 fields, fnv 1683686a
                { 12536, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -1000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 721555055317751 }, { "eff0.EffectSpellClassMask.Flags2", 2048 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
        }

        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
        {
            if (atRead)
            {
                return;
            }
            if (k == kPairStep)
            {
                p->CastSpell(p, kPrecision, true);
                int32 points = kCritAuraPoints;
                p->CastCustomSpell(p, kCritAura, &points, NULL, NULL, true);
            }
            if (k == kPairStep || k == kSpacedStep || k == kSpacedStep + 1 || k == kOverStep || k == kOverStep + 1)
            {
                const uint32 casts = k == kPairStep || k == kOverStep + 1 ? 2 : 1;
                for (uint32 i = 0; i < casts; ++i)
                {
                    p->CastSpell(target, kFireball, true);
                }
                char buf[160];
                snprintf(buf, sizeof(buf), "spell crit %.2f%% (fire); Fireballs cast at the Camel by call: %u",
                         p->GetFloatValue(PLAYER_SPELL_CRIT_PERCENTAGE1 + SPELL_SCHOOL_FIRE), casts);
                m_rec.Note(buf);
            }
            else if (k == kHotStreakStep)
            {
                p->CastSpell(p, kPrecision, true);
                p->Auras().RemoveAurasDueToSpell(kCritAura);
                int32 points = NonCritAuraPoints();
                p->CastCustomSpell(p, kCritAura, &points, NULL, NULL, true);
                m_rec.Note("Precision cast at him again and the crit aura at " + std::to_string(points) +
                           "; 48108 on him: " + HolderOf(p, kHotStreak));
            }
            else if (k == kPyroblastStep)
            {
                st.seen[k].reads["clearcasting"] = p->Auras().GetSpellAuraHolder(kClearcasting) ? 1 : 0;
                m_rec.Note("12536 on him right after the cast: " + HolderOf(p, kClearcasting));
            }
        }

        std::string Own(St const& st) const override
        {
            const std::vector<std::pair<uint32, bool> > pair = Hits(kPairStep, kPairStep);
            const std::vector<std::pair<uint32, bool> > spaced = Hits(kSpacedStep, kSpacedStep + 1);
            const std::vector<uint32> pairTicks = IgniteTicks(kPairStep, kPairStep);
            const std::vector<uint32> spacedTicks = IgniteTicks(kSpacedStep, kSpacedStep + 1);

            const bool pairCrit = pair.size() == 2 && pair[0].second && pair[1].second;
            const bool spacedCrit = spaced.size() == 2 && spaced[0].second && spaced[1].second;
            const uint32 first = pair.size() == 2 ? Share(pair[0].first) : 0;
            const uint32 second = pair.size() == 2 ? Share(pair[1].first) : 0;
            const uint32 spacedFirst = spaced.size() == 2 ? Share(spaced[0].first) : 0;
            const uint32 spacedSecond = spaced.size() == 2 ? Share(spaced[1].first) : 0;
            const uint32 pairBoth = (2 * second + 2 * first) / kRefreshedTicks;
            const uint32 spacedBoth = (2 * spacedSecond + 2 * spacedFirst) / kRefreshedTicks;
            const bool pairOk = pairCrit && AllAre(pairTicks, pairBoth);
            const bool spacedOk = spacedCrit && AllAre(spacedTicks, spacedBoth);

            // the pair on a running Ignite: both shares and what the running one had left, spread over three ticks
            const std::vector<std::pair<uint32, bool> > over = Hits(kOverStep, kOverStep + 1);
            const std::vector<uint32> overTicks = IgniteTicks(kOverStep, kOverStep + 1);
            const bool overCrit = over.size() == 3 && over[0].second && over[1].second && over[2].second;
            const uint32 running = over.size() == 3 ? Share(over[0].first) : 0;
            const uint32 overFirst = over.size() == 3 ? Share(over[1].first) : 0;
            const uint32 overSecond = over.size() == 3 ? Share(over[2].first) : 0;
            // the running Ignite has both its ticks left; the first crit rolls into it, the second into the Ignite
            // that makes: both shares count
            const uint32 runningLeft = kShareTicks * running;
            const uint32 overMid = (kShareTicks * overFirst + runningLeft) / kRefreshedTicks;
            const uint32 overWanted = (kShareTicks * overSecond + kRefreshedTicks * overMid) / kRefreshedTicks;
            const bool overOk = overCrit && AllAre(overTicks, overWanted);

            Seen const& cast = st.seen[kPyroblastStep];
            const bool heldBefore = !cast.watchedBefore.empty() && cast.watchedBefore != "none";
            const bool keptAtCast = Kept(st, kPyroblastStep, "clearcasting") == 1;
            const bool keptAtRead = cast.read && !cast.holder.empty() && cast.holder != "none";
            const bool clearcastingOk = heldBefore && keptAtCast && keptAtRead && cast.goSeen;
            const std::string clearcasting = !cast.ran ? "unread" : keptAtCast && keptAtRead ? "kept" : "gone";

            const std::string value = "pair=" + U(first) + "+" + U(second) + ":" + TickText(pairTicks) + ",spaced=" +
                                      U(spacedFirst) + "+" + U(spacedSecond) + ":" + TickText(spacedTicks) + ",over=" +
                                      U(running) + "+" + U(overFirst) + "+" + U(overSecond) + ":" +
                                      TickText(overTicks) + ",clearcasting=" + clearcasting;
            char buf[896];
            snprintf(buf, sizeof(buf),
                     "the pair: Fireball %s, its Ignite's ticks [%s], wanted three of (2 x %u + 2 x %u) / 3 = %u, "
                     "both shares (the later share alone would give %u); the spaced crits: Fireball %s, ticks [%s], "
                     "wanted three of (2 x %u + 2 x %u) / 3 = %u; the pair on a running Ignite: Fireball %s, ticks "
                     "[%s], wanted three of (2 x %u + 3 x %u) / 3 = %u, both shares and the first crit's roll into the "
                     "running "
                     "Ignite, which had %u left; 12536 on him "
                     "when the Pyroblast! step ran: %s, right after its cast: %s, at its read: %s; the Pyroblast! "
                     "spell go %s",
                     HitsText(pair).c_str(), TickText(pairTicks).c_str(), second, first, pairBoth,
                     2 * second / kRefreshedTicks,
                     HitsText(spaced).c_str(), TickText(spacedTicks).c_str(), spacedSecond, spacedFirst, spacedBoth,
                     HitsText(over).c_str(), TickText(overTicks).c_str(), overSecond, overMid, overWanted,
                     runningLeft, cast.watchedBefore.empty() ? "unread" : cast.watchedBefore.c_str(),
                     keptAtCast ? "held" : "gone", cast.holder.empty() ? "unread" : cast.holder.c_str(),
                     cast.goSeen ? "seen" : "not seen");
            const bool ok = pairOk && spacedOk && overOk && clearcastingOk;
            return ok ? value + "(OK: " + buf + ")" : "BUG(" + value + ": " + buf + ")";
        }

    private:
        static constexpr uint32 kFireball = 133;
        static constexpr uint32 kPyroblastInstant = 92315;
        static constexpr uint32 kHotStreak = 48108;
        static constexpr uint32 kClearcasting = 12536;
        static constexpr uint32 kIgnitePercent = 40;
        static constexpr uint32 kShareTicks = 2;
        static constexpr uint32 kRefreshedTicks = 3;
        static constexpr uint32 kSettleMs = 8000;
        static constexpr uint32 kGapMs = 350;
        static constexpr uint32 kAuraEveryMs = 500;
        static constexpr uint32 kPairStep = 0;
        static constexpr uint32 kSpacedStep = 1;
        static constexpr uint32 kOverStep = 3;
        static constexpr uint32 kHotStreakStep = 5;
        static constexpr uint32 kPyroblastStep = 7;

        /// Ignite's share a tick of a crit of `amount`: 40% of it as an integer, over the DoT's two ticks.
        static uint32 Share(uint32 amount)
        {
            return uint32(uint64(amount) * kIgnitePercent / 100) / kShareTicks;
        }

        /// Whether `ticks` holds three ticks, each `want`.
        static bool AllAre(std::vector<uint32> const& ticks, uint32 want)
        {
            if (ticks.size() != kRefreshedTicks)
            {
                return false;
            }
            for (size_t i = 0; i < ticks.size(); ++i)
            {
                if (ticks[i] != want)
                {
                    return false;
                }
            }
            return true;
        }

        /// The ticks as "a/b/c", or "none".
        static std::string TickText(std::vector<uint32> const& values)
        {
            std::string out;
            for (size_t i = 0; i < values.size(); ++i)
            {
                out += (i ? "/" : "") + U(values[i]);
            }
            return out.empty() ? std::string("none") : out;
        }

        /// The hits as "amount crit, amount", or "none".
        static std::string HitsText(std::vector<std::pair<uint32, bool> > const& hits)
        {
            std::string out;
            for (size_t i = 0; i < hits.size(); ++i)
            {
                out += (i ? ", " : "") + U(hits[i].first) + (hits[i].second ? " crit" : "");
            }
            return out.empty() ? std::string("none") : out;
        }

        /// His Fireball hits on the Camel in the windows of steps `from` to `to` (0-based), in order: the amount and
        /// whether it crit.
        std::vector<std::pair<uint32, bool> > Hits(uint32 from, uint32 to) const
        {
            Trace::Roles const& roles = m_rec.Roles();
            std::vector<std::pair<uint32, bool> > hits;
            for (uint32 k = from; k <= to; ++k)
            {
                const std::vector<std::string> windows = StepWindows(k);
                for (size_t w = 0; w < windows.size(); ++w)
                {
                    std::vector<Recorder::Seen const*> logs = m_rec.SeenIn(windows[w], SMSG_SPELLNONMELEEDAMAGELOG);
                    for (size_t i = 0; i < logs.size(); ++i)
                    {
                        if (logs[i]->payload.empty())
                        {
                            continue;
                        }
                        std::vector<std::string> fields = Trace::CombatLogFields(SMSG_SPELLNONMELEEDAMAGELOG,
                                                                                 &logs[i]->payload[0],
                                                                                 logs[i]->payload.size(), roles);
                        uint32 spell = 0, amount = 0, crit = 0, absorbed = 0, resisted = 0;
                        if (fields.size() == 1 &&
                            sscanf(fields[0].c_str(), "hit self.hit.%u=%u/%u/%u/%u", &spell, &amount, &crit,
                                   &absorbed, &resisted) == 5 &&
                            spell == kFireball)
                        {
                            hits.push_back(std::make_pair(amount, crit != 0));
                        }
                    }
                }
            }
            return hits;
        }

        /// The 12654 ticks the Camel took from him in the windows of steps `from` to `to` (0-based), in order.
        std::vector<uint32> IgniteTicks(uint32 from, uint32 to) const
        {
            Trace::Roles const& roles = m_rec.Roles();
            std::vector<uint32> ticks;
            for (uint32 k = from; k <= to; ++k)
            {
                const std::vector<std::string> windows = StepWindows(k);
                for (size_t w = 0; w < windows.size(); ++w)
                {
                    std::vector<Recorder::Seen const*> seen = m_rec.SeenIn(windows[w], SMSG_PERIODICAURALOG);
                    for (size_t i = 0; i < seen.size(); ++i)
                    {
                        if (seen[i]->payload.empty())
                        {
                            continue;
                        }
                        std::vector<std::string> fields = Trace::CombatLogFields(SMSG_PERIODICAURALOG,
                                                                                 &seen[i]->payload[0],
                                                                                 seen[i]->payload.size(), roles);
                        for (size_t f = 0; f < fields.size(); ++f)
                        {
                            uint32 amount = 0;
                            if (sscanf(fields[f].c_str(), "tick self.tick.12654=%u/", &amount) == 1)
                            {
                                ticks.push_back(amount);
                            }
                        }
                    }
                }
            }
            return ticks;
        }
    };

    void RegisterMageIgniteScenarios(Runner& r)
    {
        r.Register(new MageFireIgniteMastery());
        r.Register(new MageFireIgnite());
        r.Register(new MageFireShareBeforeTaken());
        r.Register(new MageFireIgniteMunching());
    }
}
