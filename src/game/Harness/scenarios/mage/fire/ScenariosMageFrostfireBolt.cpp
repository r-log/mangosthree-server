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
 * @file ScenariosMageFrostfireBolt.cpp
 * @brief Scenarios mirroring `spells/classes/mage/fire/FrostfireBolt.cpp`: MageFireGlyphOfFrostfire (984),
 * MageFireFrostfireSnareImmune (977), MageFrostFrostfireTwoMages (998), MageFrostFrostfireOneUpdate (999).
 */

namespace Harness
{
    /**
     * S984 `mage-fire-glyph-of-frostfire`: Glyph of Frostfire (591, its aura 61205) on a staged Fire mage with
     * kSpellPower spell power, 1197 with his intellect's, and thirteen talent points: Burning Soul 3, which names the
     * Fire tree and so teaches Fire Specialization (+25% fire damage), Improved Fire Blast 2, Fire Power 3, Blazing
     * Speed 2, Blast Wave and Improved Scorch 2. He learns no Mastery passive, so his mastery adds nothing, and
     * Frostfire Bolt (44614) is learned. The glyph adds 15% to the bolt's hit and 3000 ms to its holder (12000 ms in
     * all); its effect 2 (3) is the percent of the hit the bolt's DoT deals over the holder's ticks, a further bolt
     * adds a stack up to the client data's three and a fourth keeps three and rewrites the DoT with its own hit, and
     * the bolt does not slow. Before each cast he takes Precision (13843, +6% spell hit), so no cast misses a level-85
     * Camel, and each cast puts Increased Critical Spell on him at -100, so no hit or tick crits. Steps: four bolts,
     * kBoltEveryMs apart, each read kBoltReadMs after its cast (its 2.5 s cast and its flight land it about 2.8 s after
     * the step, before its read and before the next cast); the fourth has kLastStepMs to the end, past the holder's
     * 12 s and the rest of the running tick. Each read notes the holder's slow (effect 0)
     * and periodic damage (effect 2).
     *
     * `frostfire`: `stacks=<s1>,<s2>,<s3>,<s4>,eff=<m1>/<m2>/<m3>/<m4>,slow=<the slow's amounts at the reads, or
     * absent>,hits=<h1>+<h2>+<h3>+<h4>,ticks=<after the first hit>/<after the second>/<after the third>/<after the
     * fourth>`, the masks those of the holder's effects that hold an aura, the hits each the damage dealt and absorbed,
     * each tick group its amounts with their count; OK when the holder reads stacks 1, 2, 3 and 3 with its periodic
     * damage and without its slow (0x4) and no slow, each hit is no crit and lies in (782..996 + int(1197 x 0.977) =
     * 1169) x 1.2875 x 1.15 = 2888..3205, no tick crits, and the ticks after hit n are each min(n, 3) x int(h_n x
     * <61205's effect 2> / 100) / <ticks>, where <ticks> is the holder's full duration over its period at the fourth
     * read (12000 / 3000 = 4): one after each of the first three hits and <ticks> + 1 after the fourth (the holder the
     * bolt renews lasts its 12 s and the rest of the running tick). BUG with the value
     * in the detail otherwise.
     */
    class MageFireGlyphOfFrostfire : public MageProcScenario
    {
    public:
        MageFireGlyphOfFrostfire() : MageProcScenario("mage-fire-glyph-of-frostfire", 984, "frostfire") {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override
        {
            return { { 10531, 2 }, { 10523, 1 }, { 11434, 2 }, { 10555, 1 }, { 10551, 0 }, { 10547, 1 } };
        }
        std::vector<uint32> Spells() const override { return { kFrostfireBolt }; }
        std::vector<uint32> Glyphs() const override { return { kGlyphOfFrostfireSlot }; }
        int32 SpellPower() const override { return kSpellPower; }

        std::vector<Step> Steps() const override
        {
            Step first = Cast(kFrostfireBolt, false);
            first.everyMs = kBoltEveryMs;
            Step second = first;
            Step third = first;
            Step fourth = first;
            fourth.everyMs = kLastStepMs;
            return { first, second, third, fourth };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return {
                // 44614: 72 fields, fnv 0aade896
                { 44614, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 628 }, { "eff1.EffectBonusCoefficient", 1064967340 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 103 }, { "eff1.EffectRealPointsPerLevel", 1081711002 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 3 }, { "eff2.EffectAuraPeriod", 3000 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectBonusCoefficient", 1005596799 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                // 61205: 72 fields, fnv a41173db
                { 61205, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 17592186044416 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 3000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectSpellClassMask.Flags", 17592186044416 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 4 }, { "eff2.EffectBasePoints", 3 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 31642: 26 fields, fnv bac9b262
                { 31642, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 4194325 }, { "eff0.EffectTriggerSpell", 18350 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                { 18350, { { "absent", 1 } } },
                // 79684: 26 fields, fnv 8068d7f8
                { 79684, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 79683 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 79683: 26 fields, fnv 0d0f7f9c
                { 79683, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 71761: 26 fields, fnv 6b2bec1a
                { 71761, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 71757 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 71757: 26 fields, fnv 73f2d232
                { 71757, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1468 }, { "eff0.EffectBonusCoefficient", 1073985094 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 273 }, { "eff0.EffectRealPointsPerLevel", 1110704128 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 11367: 26 fields, fnv 5d9994de
                { 11367, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 16 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 13843: 49 fields, fnv c66a1548
                { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 23434: 26 fields, fnv 6bb46cc2
                { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
        }

        uint32 Watched() const override { return kFrostfireBolt; }
        bool WatchedOnTarget() const override { return true; }
        bool ReadsPeriodic() const override { return true; }
        uint32 CasterAura() const override { return kPrecision; }
        int32 NonCritAuraPoints() const override { return -100; }
        uint32 CastReadMs() const override { return kBoltReadMs; }

        void ReadOwn(St& st, uint32 k, bool atRead, Player* /*p*/, Creature* target) override
        {
            if (!atRead)
            {
                return;
            }
            Seen& seen = st.seen[k];
            SpellAuraHolder* holder = target->Auras().GetSpellAuraHolder(kFrostfireBolt);
            uint32 mask = 0;
            for (uint32 e = 0; holder && e < MAX_EFFECT_INDEX; ++e)
            {
                mask |= holder->GetAuraByEffectIndex(SpellEffectIndex(e)) ? 1u << e : 0u;
            }
            Aura* slow = holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
            Aura* dot = holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_2) : NULL;
            seen.reads["mask"] = mask;
            seen.reads["stack"] = holder ? holder->GetStackAmount() : 0;
            if (slow)
            {
                seen.reads["slow"] = slow->GetModifier()->m_amount;
            }
            m_rec.Note("44614 on the Camel: " + HolderOf(target, kFrostfireBolt) + "; its effect 0 (the slow) " +
                       (slow ? std::to_string(slow->GetModifier()->m_amount) : std::string("absent")) +
                       "; its effect 2 (the periodic damage) " +
                       (dot ? std::to_string(dot->GetModifier()->m_amount) : std::string("absent")));
        }

        std::string Own(St const& st) const override
        {
            // the bolt's hits, each the damage dealt and absorbed, and the DoT's ticks, in the order the record holds
            // them; ticks[n] are the ticks after the nth hit
            Trace::Roles const& roles = m_rec.Roles();
            std::vector<uint32> hits;
            std::vector<std::vector<uint32> > ticks(1);
            bool hitCrit = false;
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
                    if (parsed != 5 || spell != kFrostfireBolt)
                    {
                        continue;
                    }
                    if (hit)
                    {
                        hits.push_back(amount + absorbed);
                        hitCrit = hitCrit || crit != 0;
                        ticks.push_back(std::vector<uint32>());
                    }
                    else
                    {
                        ticks.back().push_back(amount);
                        tickCrit = tickCrit || crit != 0;
                    }
                }
            }

            // the share's percent from the glyph's row, and the holder's tick count over its full duration at the
            // fourth read
            SpellEntry const* glyph = sSpellStore.LookupEntry(kGlyphOfFrostfire);
            const int32 percent = glyph ? glyph->CalculateSimpleValue(EFFECT_INDEX_2) : 0;
            Seen const& last = st.seen[kBolts - 1];
            const uint32 fullTicks = last.periodicRead && last.period > 0 ? uint32(last.maxDuration / last.period) : 0;

            std::string stacks, masks, slows, hitText, tickText, expectedText;
            bool ok = hits.size() == kBolts && !hitCrit && !tickCrit && ticks.size() == kBolts + 1 && ticks[0].empty() &&
                      percent > 0 && fullTicks > 0;
            for (uint32 k = 0; k < kBolts; ++k)
            {
                const int64 stack = Kept(st, k, "stack");
                const int64 mask = Kept(st, k, "mask");
                const int64 slow = Kept(st, k, "slow");
                stacks += (k ? "," : "") + std::to_string(stack);
                char maskText[20];
                snprintf(maskText, sizeof(maskText), "0x%llx", (unsigned long long)(mask < 0 ? 0 : mask));
                masks += (k ? "/" : "") + std::string(maskText);
                slows += (k ? "/" : "") + (slow == kNone ? std::string("absent") : std::to_string(slow));
                ok = ok && stack == int64(std::min(k + 1, kMaxStacks)) && mask == int64(1u << EFFECT_INDEX_2) && slow == kNone;
            }
            for (size_t n = 0; n < hits.size(); ++n)
            {
                hitText += (n ? "+" : "") + U(hits[n]);
                ok = ok && InBand(hits[n], kHitLow, kHitHigh);
            }
            for (size_t n = 1; n < ticks.size(); ++n)
            {
                const uint32 expected = percent > 0 && fullTicks ? std::min(uint32(n), kMaxStacks) *
                                                                       (hits[n - 1] * uint32(percent) / 100 / fullTicks) : 0;
                // the holder renewed at a bolt lasts the rest of the running tick longer, which holds one tick more
                const size_t wanted = n < kBolts ? 1 : fullTicks + 1;
                tickText += (n > 1 ? "/" : "") + TickGroup(ticks[n]);
                expectedText += (n > 1 ? "/" : "") + U(expected) + "x" + U(wanted);
                ok = ok && ticks[n].size() == wanted;
                for (size_t t = 0; t < ticks[n].size(); ++t)
                {
                    ok = ok && ticks[n][t] == expected;
                }
            }

            const std::string value = "stacks=" + stacks + ",eff=" + masks + ",slow=" + slows + ",hits=" +
                                      (hitText.empty() ? std::string("none") : hitText) + ",ticks=" +
                                      (tickText.empty() ? std::string("none") : tickText);
            const std::string detail = "each hit dealt and absorbed in " + U(kHitLow) + ".." + U(kHitHigh) + ", no crit; the ticks after hit n " +
                                       "min(n, 3) x int(h_n x " + std::to_string(percent) + " / 100) / " + U(fullTicks) + ": " +
                                       (expectedText.empty() ? std::string("none") : expectedText) + "; ticks before the first hit " +
                                       U(ticks[0].size()) + (tickCrit ? "; a tick crit" : "") + (hitCrit ? "; a hit crit" : "") +
                                       "; the holder at the fourth read " + last.holder + ", its periodic effect period " +
                                       std::to_string(last.period) + ", duration " + std::to_string(last.duration) + "/" +
                                       std::to_string(last.maxDuration) + ")";
            return ok ? value + "(OK: " + detail : "BUG(" + value + ": " + detail;
        }

    private:
        static constexpr uint32 kFrostfireBolt = 44614;
        static constexpr uint32 kGlyphOfFrostfire = 61205;
        static constexpr uint32 kGlyphOfFrostfireSlot = 591;
        static constexpr uint32 kPrecision = 13843;
        static constexpr int32 kSpellPower = 1000;
        static constexpr uint32 kBoltEveryMs = 3300;
        static constexpr uint32 kBoltReadMs = 3100;
        static constexpr uint32 kLastStepMs = 18000;
        static constexpr uint32 kBolts = 4;
        static constexpr uint32 kMaxStacks = 3;
        static constexpr uint32 kHitLow = 2888;
        static constexpr uint32 kHitHigh = 3205;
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

        /// Tick amounts as `<amount>x<count>` for each amount in the order it first came, `+`-joined; `none` for none.
        static std::string TickGroup(std::vector<uint32> const& amounts)
        {
            std::vector<std::pair<uint32, uint32> > counted;
            for (size_t i = 0; i < amounts.size(); ++i)
            {
                size_t j = 0;
                while (j < counted.size() && counted[j].first != amounts[i])
                {
                    ++j;
                }
                if (j == counted.size())
                {
                    counted.push_back(std::make_pair(amounts[i], 0u));
                }
                ++counted[j].second;
            }
            std::string out;
            for (size_t j = 0; j < counted.size(); ++j)
            {
                out += (j ? "+" : "") + U(counted[j].first) + "x" + U(counted[j].second);
            }
            return out.empty() ? std::string("none") : out;
        }
    };

    /**
     * S977 `mage-fire-frostfire-snare-immune`: 984's staging without Glyph of Frostfire, against a Camel that holds
     * Hand of Freedom (1044), whose second effect makes it immune to the snare mechanic. His Frostfire Bolt (44614)
     * hits it, but its slow never reaches the holder, and without the glyph the bolt has no DoT of its own: the holder
     * is left with the periodic damage alone and runs out at the unit's next update. One bolt; the read comes
     * kBoltReadMs after the cast, one update after the hit, and the step runs on past the time the first tick would
     * come.
     *
     * `snareimmune`: `immune=<1 when the Camel holds Hand of Freedom at the read>,held=<1 when it holds 44614 of his>,
     * hits=<the hit, dealt and absorbed>,ticks=<the count of the bolt's periodic damage in the record>`; OK when the
     * Camel is immune, holds no 44614 at the read, the hit is no crit and lies in (782..996 + int(1197 x 0.977) = 1169)
     * x 1.2875 x 1.0 = 2511..2787 (the glyph's +15% absent) and no tick came. BUG with the value in the detail
     * otherwise.
     */
    class MageFireFrostfireSnareImmune : public MageProcScenario
    {
    public:
        MageFireFrostfireSnareImmune() : MageProcScenario("mage-fire-frostfire-snare-immune", 977, "snareimmune") {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override
        {
            return { { 10531, 2 }, { 10523, 1 }, { 11434, 2 }, { 10555, 1 }, { 10551, 0 }, { 10547, 1 } };
        }
        std::vector<uint32> Spells() const override { return { kFrostfireBolt }; }
        int32 SpellPower() const override { return kSpellPower; }

        std::vector<Step> Steps() const override
        {
            Step bolt = Cast(kFrostfireBolt, false);
            bolt.everyMs = kEndMs;
            return { bolt };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return {
                // 44614: 72 fields, fnv 0aade896
                { 44614, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 628 }, { "eff1.EffectBonusCoefficient", 1064967340 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 103 }, { "eff1.EffectRealPointsPerLevel", 1081711002 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 3 }, { "eff2.EffectAuraPeriod", 3000 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectBonusCoefficient", 1005596799 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                // 1044: 49 fields, fnv 77cb6288
                { 1044, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 11 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 31642: 26 fields, fnv bac9b262
                { 31642, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 4194325 }, { "eff0.EffectTriggerSpell", 18350 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                { 18350, { { "absent", 1 } } },
                // 79684: 26 fields, fnv 8068d7f8
                { 79684, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 79683 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 79683: 26 fields, fnv 0d0f7f9c
                { 79683, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 71761: 26 fields, fnv 6b2bec1a
                { 71761, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 71757 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 71757: 26 fields, fnv 73f2d232
                { 71757, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1468 }, { "eff0.EffectBonusCoefficient", 1073985094 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 273 }, { "eff0.EffectRealPointsPerLevel", 1110704128 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 11367: 26 fields, fnv 5d9994de
                { 11367, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 16 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 13843: 49 fields, fnv c66a1548
                { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 23434: 26 fields, fnv 6bb46cc2
                { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
        }

        uint32 Watched() const override { return kFrostfireBolt; }
        bool WatchedOnTarget() const override { return true; }
        uint32 CasterAura() const override { return kPrecision; }
        int32 NonCritAuraPoints() const override { return -100; }
        uint32 CastReadMs() const override { return kBoltReadMs; }
        uint32 TargetAura() const override { return kHandOfFreedom; }

        void ReadOwn(St& st, uint32 k, bool atRead, Player* /*p*/, Creature* target) override
        {
            if (!atRead)
            {
                return;
            }
            Seen& seen = st.seen[k];
            seen.reads["immune"] = target->Auras().HasAura(kHandOfFreedom) ? 1 : 0;
            seen.reads["held"] = target->Auras().GetSpellAuraHolder(kFrostfireBolt) ? 1 : 0;
            m_rec.Note("44614 on the Camel: " + HolderOf(target, kFrostfireBolt) + "; Hand of Freedom (1044) " +
                       HolderOf(target, kHandOfFreedom));
        }

        std::string Own(St const& st) const override
        {
            Trace::Roles const& roles = m_rec.Roles();
            std::vector<uint32> hits;
            uint32 ticks = 0;
            bool hitCrit = false;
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
                    if (parsed != 5 || spell != kFrostfireBolt)
                    {
                        continue;
                    }
                    if (hit)
                    {
                        hits.push_back(amount + absorbed);
                        hitCrit = hitCrit || crit != 0;
                    }
                    else
                    {
                        ++ticks;
                    }
                }
            }

            const int64 immune = Kept(st, 0, "immune");
            const int64 held = Kept(st, 0, "held");
            const bool ok = hits.size() == 1 && !hitCrit && InBand(hits[0], kHitLow, kHitHigh) && ticks == 0 && immune == 1 && held == 0;
            const std::string value = "immune=" + std::to_string(immune) + ",held=" + std::to_string(held) + ",hits=" +
                                      (hits.empty() ? std::string("none") : U(hits[0])) + ",ticks=" + U(ticks);
            const std::string detail = "the hit dealt and absorbed in " + U(kHitLow) + ".." + U(kHitHigh) + ", no crit; " +
                                       std::to_string(hits.size()) + " hits" + (hitCrit ? "; a hit crit" : "") + ")";
            return ok ? value + "(OK: " + detail : "BUG(" + value + ": " + detail;
        }

    private:
        static constexpr uint32 kFrostfireBolt = 44614;
        static constexpr uint32 kHandOfFreedom = 1044;
        static constexpr uint32 kPrecision = 13843;
        static constexpr int32 kSpellPower = 1000;
        static constexpr uint32 kBoltReadMs = 3100;
        static constexpr uint32 kEndMs = 7000;
        static constexpr uint32 kHitLow = 2511;
        static constexpr uint32 kHitHigh = 2787;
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
     * The staging, the fingerprints and the reads 998 and 999 share: 977's Fire mage, with Frostfire Bolt (44614)
     * learned and no glyph, against a Camel that holds nothing. Before each cast step he takes Precision (13843), so
     * no cast misses a level-85 Camel, and the crit aura at -100, so no hit crits. His bolts are cast through the
     * handler's calls, kBoltEveryMs apart; a bolt's 2.5 s cast and its flight land it before its read, kBoltReadMs
     * after the step.
     */
    class MageFrostfireHolderScenario : public MageProcScenario
    {
    public:
        MageFrostfireHolderScenario(char const* name, int order, char const* ownCategory)
            : MageProcScenario(name, order, ownCategory) {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override
        {
            return { { 10531, 2 }, { 10523, 1 }, { 11434, 2 }, { 10555, 1 }, { 10551, 0 }, { 10547, 1 } };
        }
        std::vector<uint32> Spells() const override { return { kFrostfireBolt }; }
        int32 SpellPower() const override { return kSpellPower; }

        std::vector<SpellPrint> Prints() const override
        {
            return {
                // 44614: 72 fields, fnv 0aade896
                { 44614, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 628 }, { "eff1.EffectBonusCoefficient", 1064967340 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 103 }, { "eff1.EffectRealPointsPerLevel", 1081711002 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 3 }, { "eff2.EffectAuraPeriod", 3000 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectBonusCoefficient", 1005596799 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                // 61205: 72 fields, fnv a41173db
                { 61205, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 17592186044416 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 3000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectSpellClassMask.Flags", 17592186044416 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 4 }, { "eff2.EffectBasePoints", 3 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 31642: 26 fields, fnv bac9b262
                { 31642, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 4194325 }, { "eff0.EffectTriggerSpell", 18350 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                { 18350, { { "absent", 1 } } },
                // 79684: 26 fields, fnv 8068d7f8
                { 79684, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 79683 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 79683: 26 fields, fnv 0d0f7f9c
                { 79683, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 71761: 26 fields, fnv 6b2bec1a
                { 71761, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 71757 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 71757: 26 fields, fnv 73f2d232
                { 71757, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1468 }, { "eff0.EffectBonusCoefficient", 1073985094 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 273 }, { "eff0.EffectRealPointsPerLevel", 1110704128 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 11367: 26 fields, fnv 5d9994de
                { 11367, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 16 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 13843: 49 fields, fnv c66a1548
                { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 23434: 26 fields, fnv 6bb46cc2
                { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
        }

        uint32 Watched() const override { return kFrostfireBolt; }
        bool WatchedOnTarget() const override { return true; }
        uint32 CasterAura() const override { return kPrecision; }
        int32 NonCritAuraPoints() const override { return -100; }
        uint32 CastReadMs() const override { return kBoltReadMs; }

        static constexpr uint32 kFrostfireBolt = 44614;
        static constexpr uint32 kGlyphOfFrostfire = 61205;
        static constexpr uint32 kGlyphOfFrostfireSlot = 591;
        static constexpr uint32 kPrecision = 13843;
        static constexpr int32 kSpellPower = 1000;
        static constexpr uint32 kBoltEveryMs = 3300;
        static constexpr uint32 kBoltReadMs = 3100;
        static constexpr uint32 kEffectBits = 0x7;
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

        /// Which effects `holder` holds an aura at, as a mask of the effect indexes.
        static uint32 EffectMask(SpellAuraHolder const& holder)
        {
            uint32 mask = 0;
            for (uint32 e = 0; e < MAX_EFFECT_INDEX; ++e)
            {
                mask |= holder.GetAuraByEffectIndex(SpellEffectIndex(e)) ? 1u << e : 0u;
            }
            return mask;
        }

        /// `caster`'s 44614 holder on `unit` as "eff 0x<mask> stack <n> slow <amount or absent>", or "none".
        static std::string BoltOf(Unit* unit, ObjectGuid const& caster)
        {
            SpellAuraHolder* holder = NULL;
            if (unit && !caster.IsEmpty())
            {
                holder = unit->Auras().GetSpellAuraHolder(kFrostfireBolt, caster);
            }
            if (!holder)
            {
                return "none";
            }
            Aura* slow = holder->GetAuraByEffectIndex(EFFECT_INDEX_0);
            char buf[96];
            snprintf(buf, sizeof(buf), "eff 0x%x stack %u slow ", EffectMask(*holder),
                     uint32(holder->GetStackAmount()));
            return buf + (slow ? std::to_string(slow->GetModifier()->m_amount) : std::string("absent"));
        }

        /// The SMSG_AURA_UPDATE packets of 44614 on the Camel in step k's windows whose text holds `caster`
        /// (" caster=self" or " caster=other"), in order: each one's effect bits and its stack.
        std::vector<std::pair<uint32, uint32> > BoltUpdates(uint32 k, char const* caster) const
        {
            Trace::Roles const& roles = m_rec.Roles();
            std::vector<std::pair<uint32, uint32> > updates;
            for (std::string const& window : StepWindows(k))
            {
                std::vector<Recorder::Seen const*> seen = m_rec.SeenIn(window, SMSG_AURA_UPDATE);
                for (size_t i = 0; i < seen.size(); ++i)
                {
                    std::string text;
                    uint32 slot = 0, spell = 0, flags = 0, level = 0, stack = 0;
                    if (seen[i]->payload.empty() ||
                        !Trace::DecodeAuraUpdate(&seen[i]->payload[0], seen[i]->payload.size(), roles, text) ||
                        sscanf(text.c_str(), "target=target slot=%u spell=%u flags=0x%x level=%u stack=%u", &slot,
                               &spell, &flags, &level, &stack) != 5 ||
                        spell != kFrostfireBolt || text.find(caster) == std::string::npos)
                    {
                        continue;
                    }
                    updates.push_back(std::make_pair(flags & kEffectBits, stack));
                }
            }
            return updates;
        }
    };

    /**
     * S998 `mage-frost-frostfire-two-mages`: two mages' Frostfire Bolts (44614) on one Camel. Mage A is staged as
     * MageFrostfireHolderScenario stages him, without Glyph of Frostfire. Once he is staged, mage B is spawned
     * kSecondMageOffset yards to his side, facing as he does, and staged as a human mage of level 85 with Glyph of
     * Frostfire (591, its aura 61205) and 44614 learned (Scenario::StagePlayer). Steps:
     *  1. A's bolt at the Camel; it must not crit, and its slow lands;
     *  2. a wait of kSecondBoltMs: B takes Precision and the crit aura at -100, then casts his bolt at the Camel
     *     through the handler's calls; it lands while A's slow is on;
     *  3. a wait of kEndMs, read after B's bolt landed.
     * Step 1's read notes A's slow; step 3's read notes A's and B's holders of 44614 on the Camel, the Camel's
     * strongest slow (UnitAuras::GetMaxNegativeAuraModifier of SPELL_AURA_MOD_DECREASE_SPEED) and whether the stacking check
     * answers that 44614 does not stack with itself (SpellMgr::IsNoStackSpellDueToSpell).
     *
     * `twoMages`: `heldA=<1 when the Camel holds A's 44614 at step 3's read>,slowA=<its slow then, or absent>,
     * maskB=<the effects B's holder holds then, or none>,firstB=<the effect bits of the first SMSG_AURA_UPDATE of B's
     * 44614 in step 2's windows, or none>,slowed=<the Camel's strongest slow at step 3's read>,noStackSelf=<1 or 0>`;
     * OK when A's holder keeps the slow it had at step 1's read, B's holds only its periodic damage (0x4) and was sent
     * so from its first update, and the Camel is slowed by A's slow. BUG with the value otherwise.
     */
    class MageFrostFrostfireTwoMages : public MageFrostfireHolderScenario
    {
    public:
        MageFrostFrostfireTwoMages() : MageFrostfireHolderScenario("mage-frost-frostfire-two-mages", 998, "twoMages") {}

    protected:
        std::vector<Step> Steps() const override
        {
            Step bolt = Cast(kFrostfireBolt, false);
            bolt.everyMs = kBoltEveryMs;
            return { bolt, Wait(kSecondBoltMs), Wait(kEndMs) };
        }

        void AfterStage(Player& /*p*/) override
        {
            m_second = ObjectGuid();
            m_secondStaged = false;
            const float y = P0.y + kSecondMageOffset;
            Player* second = SpawnPlayer(P0.x, y, Ground(P0.x, y, P0.z) + PlayerLift(), PlayerFacing(), CLASS_MAGE);
            if (!second)
            {
                m_rec.Note("the second mage did not spawn");
                return;
            }
            m_second = second->GetObjectGuid();
            StagePlan plan;
            plan.level = kLevel;
            plan.glyphs = { kGlyphOfFrostfireSlot };
            plan.spells = { kFrostfireBolt };
            m_secondStaged = StagePlayer(*second, plan) && second->Auras().HasAura(kGlyphOfFrostfire);
            m_rec.Note(std::string("the second mage: level ") + U(second->getLevel()) + ", " + U(kGlyphOfFrostfire) +
                       (second->Auras().HasAura(kGlyphOfFrostfire) ? " on him" : " not on him") + ", 44614 " +
                       (second->HasSpell(kFrostfireBolt) ? "known" : "not known") +
                       (m_secondStaged ? "; staged" : "; not staged"));
        }

        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
        {
            Seen& seen = st.seen[k];
            if (k == kFirstStep && atRead)
            {
                SpellAuraHolder* own = target->Auras().GetSpellAuraHolder(kFrostfireBolt, p->GetObjectGuid());
                Aura* slow = own ? own->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
                if (slow)
                {
                    seen.reads["slowA"] = slow->GetModifier()->m_amount;
                }
                m_rec.Note("A's 44614 on the Camel: " + BoltOf(target, p->GetObjectGuid()));
            }
            else if (k == kSecondStep && !atRead)
            {
                Player* second = m_secondStaged ? sPlayerRegistry.Find(m_second) : NULL;
                if (!second)
                {
                    m_rec.Note("the second mage is not there; his bolt is not cast");
                    return;
                }
                second->CastSpell(second, kPrecision, true);
                int32 points = NonCritAuraPoints();
                second->CastCustomSpell(second, kCritAura, &points, NULL, NULL, true);
                second->SetPower(POWER_MANA, second->GetMaxPower(POWER_MANA));
                m_rec.Note("A's 44614 on the Camel before B's cast: " + BoltOf(target, p->GetObjectGuid()) +
                           "; B casts 44614 at the Camel");
                seen.reads["castB"] = CastAsHandler(second, kFrostfireBolt, target, uint8(k + 1));
            }
            else if (k == kReadStep && atRead)
            {
                SpellAuraHolder* own = target->Auras().GetSpellAuraHolder(kFrostfireBolt, p->GetObjectGuid());
                SpellAuraHolder* other = NULL;
                if (!m_second.IsEmpty())
                {
                    other = target->Auras().GetSpellAuraHolder(kFrostfireBolt, m_second);
                }
                Aura* slow = own ? own->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
                seen.reads["heldA"] = own ? 1 : 0;
                if (slow)
                {
                    seen.reads["slowA"] = slow->GetModifier()->m_amount;
                }
                if (other)
                {
                    seen.reads["maskB"] = EffectMask(*other);
                }
                seen.reads["slowed"] = target->Auras().GetMaxNegativeAuraModifier(SPELL_AURA_MOD_DECREASE_SPEED);
                seen.reads["noStackSelf"] = sSpellMgr.IsNoStackSpellDueToSpell(kFrostfireBolt, kFrostfireBolt) ? 1 : 0;
                m_rec.Note("44614 on the Camel: A's " + BoltOf(target, p->GetObjectGuid()) + "; B's " +
                           BoltOf(target, m_second) + "; the Camel's strongest slow " +
                           std::to_string(target->Auras().GetMaxNegativeAuraModifier(SPELL_AURA_MOD_DECREASE_SPEED)));
            }
        }

        std::string Own(St const& st) const override
        {
            const std::vector<std::pair<uint32, uint32> > updatesB = BoltUpdates(kSecondStep, " caster=other");
            const int64 firstB = updatesB.empty() ? kNone : int64(updatesB[0].first);
            const int64 slowBefore = Kept(st, kFirstStep, "slowA");
            const int64 heldA = Kept(st, kReadStep, "heldA");
            const int64 slowA = Kept(st, kReadStep, "slowA");
            const int64 maskB = Kept(st, kReadStep, "maskB");
            const int64 slowed = Kept(st, kReadStep, "slowed");
            const int64 noStackSelf = Kept(st, kReadStep, "noStackSelf");
            const int64 periodicOnly = int64(1u << EFFECT_INDEX_2);
            const bool ok = m_secondStaged && Kept(st, kSecondStep, "castB") == int64(kFrostfireBolt) &&
                            slowBefore != kNone && slowBefore < 0 && heldA == 1 && slowA == slowBefore &&
                            maskB == periodicOnly && firstB == periodicOnly && slowed == slowBefore;

            char maskText[20];
            snprintf(maskText, sizeof(maskText), "0x%llx", (unsigned long long)(maskB < 0 ? 0 : maskB));
            char firstText[20];
            snprintf(firstText, sizeof(firstText), "0x%llx", (unsigned long long)(firstB < 0 ? 0 : firstB));
            const std::string value = "heldA=" + std::to_string(heldA) + ",slowA=" +
                                      (slowA == kNone ? std::string("absent") : std::to_string(slowA)) + ",maskB=" +
                                      (maskB == kNone ? std::string("none") : std::string(maskText)) + ",firstB=" +
                                      (firstB == kNone ? std::string("none") : std::string(firstText)) + ",slowed=" +
                                      std::to_string(slowed) + ",noStackSelf=" + std::to_string(noStackSelf);
            const std::string detail = std::string("B ") + (m_secondStaged ? "staged" : "not staged") + ", his cast " +
                                       std::to_string(Kept(st, kSecondStep, "castB")) + "; A's slow at step 1's read " +
                                       (slowBefore == kNone ? std::string("absent") : std::to_string(slowBefore)) +
                                       "; B's updates in step 2's windows " + U(updatesB.size()) + ")";
            return ok ? value + "(OK: " + detail : "BUG(" + value + ": " + detail;
        }

    private:
        static constexpr uint32 kLevel = 85;
        static constexpr float kSecondMageOffset = 4.0f;
        static constexpr uint32 kSecondBoltMs = 3300;
        static constexpr uint32 kEndMs = 600;
        static constexpr uint32 kFirstStep = 0;
        static constexpr uint32 kSecondStep = 1;
        static constexpr uint32 kReadStep = 2;

        ObjectGuid m_second;
        bool m_secondStaged = false;
    };

    /**
     * S999 `mage-frost-frostfire-one-update`: one mage's two Frostfire Bolts (44614) on one Camel. He is staged as
     * MageFrostfireHolderScenario stages him, without Glyph of Frostfire; the second bolt lands while the first one's
     * slow is on the Camel. Each read notes his holder's stack and slow.
     *
     * `oneUpdate`: `updates=<the SMSG_AURA_UPDATE packets of his 44614 on the Camel in step 2's windows>,stacks=<the
     * stack each carried, joined by +, or none>,stack=<the holder's stack at step 2's read>,slow=<its slow then, or
     * absent>`; OK when one update came, at stack 1, and the holder is at stack 1 with the slow it had at step 1's
     * read. BUG with the value otherwise.
     */
    class MageFrostFrostfireOneUpdate : public MageFrostfireHolderScenario
    {
    public:
        MageFrostFrostfireOneUpdate()
            : MageFrostfireHolderScenario("mage-frost-frostfire-one-update", 999, "oneUpdate") {}

    protected:
        std::vector<Step> Steps() const override
        {
            Step bolt = Cast(kFrostfireBolt, false);
            bolt.everyMs = kBoltEveryMs;
            return { bolt, bolt };
        }

        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
        {
            if (!atRead)
            {
                return;
            }
            Seen& seen = st.seen[k];
            SpellAuraHolder* own = target->Auras().GetSpellAuraHolder(kFrostfireBolt, p->GetObjectGuid());
            Aura* slow = own ? own->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
            seen.reads["stack"] = own ? own->GetStackAmount() : 0;
            if (slow)
            {
                seen.reads["slow"] = slow->GetModifier()->m_amount;
            }
            m_rec.Note("his 44614 on the Camel: " + BoltOf(target, p->GetObjectGuid()));
        }

        std::string Own(St const& st) const override
        {
            const std::vector<std::pair<uint32, uint32> > updates = BoltUpdates(kSecondStep, " caster=self");
            std::string stacks;
            for (size_t i = 0; i < updates.size(); ++i)
            {
                stacks += (i ? "+" : "") + U(updates[i].second);
            }
            const int64 slowBefore = Kept(st, kFirstStep, "slow");
            const int64 stack = Kept(st, kSecondStep, "stack");
            const int64 slow = Kept(st, kSecondStep, "slow");
            const bool ok = updates.size() == 1 && updates[0].second == 1 && stack == 1 && slowBefore < 0 &&
                            slowBefore != kNone && slow == slowBefore && st.seen[kSecondStep].logRead;
            const std::string value = "updates=" + U(updates.size()) + ",stacks=" +
                                      (stacks.empty() ? std::string("none") : stacks) + ",stack=" +
                                      std::to_string(stack) + ",slow=" +
                                      (slow == kNone ? std::string("absent") : std::to_string(slow));
            const std::string detail = "his slow at step 1's read " +
                                       (slowBefore == kNone ? std::string("absent") : std::to_string(slowBefore)) +
                                       "; the second bolt's damage log " +
                                       (st.seen[kSecondStep].logRead ? "read" : "not read") + ")";
            return ok ? value + "(OK: " + detail : "BUG(" + value + ": " + detail;
        }

    private:
        static constexpr uint32 kFirstStep = 0;
        static constexpr uint32 kSecondStep = 1;
    };

    void RegisterMageFrostfireBoltScenarios(Runner& r)
    {
        r.Register(new MageFireGlyphOfFrostfire());
        r.Register(new MageFireFrostfireSnareImmune());
        r.Register(new MageFrostFrostfireTwoMages());
        r.Register(new MageFrostFrostfireOneUpdate());
    }
}
