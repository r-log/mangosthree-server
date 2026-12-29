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

#include "Harness/scenarios/warrior/WarriorScenarioHelpers.h"
#include "data/dbc/DBCStores.h"
#include "WorldPacket.h"
#include "session/WorldSession.h"
#include "session/handlers/spells/SpellHandlers.h"
#include "session/packets/spells/CastTargetsPacket.h"
#include "Utilities/WorldClock.h"

#include <ctime>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarriorFuryCooldowns.cpp
 * @brief The scenario of the tier 4 and 5 cooldown talents (1935): Intensify Rage's cut of Berserker Rage,
 * Recklessness and Death Wish, and Skirmisher's cut of Intercept and Heroic Leap.
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of Intensify Rage (46909), Skirmisher (29889), Death Wish (12292), Berserker Rage (18499),
        /// Recklessness (1719), Intercept (20252) and its stun (20253), Heroic Leap (6544), its damage (52174) and the
        /// aura its script puts on him (79636), as prints.py writes them from the client data, besides the Fury path's
        /// (FuryPathPrints, which holds the first three: printed once).
        std::vector<SpellPrint> const& FuryCooldownsPrints()
        {
            static std::vector<SpellPrint> const prints = FuryPathPrints(
            {
// 46909: 26 fields, fnv 698885c5
{ 46909, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -20 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectMiscValue_1", 1 }, { "eff0.EffectSpellClassMask.Flags", 269484048 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 29889: 49 fields, fnv 70218526
{ 29889, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -10000 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 1073741824 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -20000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 11 }, { "eff1.EffectSpellClassMask.Flags", 2305843009213693952 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 12292: 49 fields, fnv f59de45c
{ 12292, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 87 }, { "eff2.EffectBasePoints", 5 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 18499: 72 fields, fnv 567c54a1
{ 18499, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 77 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 14 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 77 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 30 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 1719: 72 fields, fnv 143c83cc
{ 1719, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 6935797710467368132 }, { "eff0.EffectSpellClassMask.Flags2", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 87 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 77 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 5 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 20252: 49 fields, fnv 473bb6be
{ 20252, { { "eff0.present", 1 }, { "eff0.Effect", 96 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 20253 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 20253: 49 fields, fnv 783ac60a
{ 20253, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 12 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 6544: 72 fields, fnv 25747d12
{ 6544, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 47319 }, { "eff0.EffectMiscValue_1", 1881 }, { "eff0.ImplicitTarget_0", 87 }, { "eff1.present", 1 }, { "eff1.Effect", 42 }, { "eff1.EffectAmplitude", 1082130432 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 25 }, { "eff1.EffectMiscValue_1", 100 }, { "eff1.ImplicitTarget_0", 87 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 32 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 52174 }, { "eff2.ImplicitTarget_0", 87 }, { "eff2.EffectIndex", 2 } } },
// 52174: 26 fields, fnv 88a73a1b
{ 52174, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.ImplicitTarget_0", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 79636: 26 fields, fnv cbe461e1
{ 79636, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1935 `warrior-fury-cooldowns`: a level 85 human warrior in Berserker Stance staged as a Fury warrior
         * (FuryPath(), which holds Intensify Rage's second rank, 46909, and Skirmisher's, 29889), Berserker Rage,
         * Recklessness, Intercept and Heroic Leap in his kit, a level 81 Camel kCamelYards yards ahead (as 1816 stages
         * it). Five steps after the first, each a wait whose act is one cast by the cast handler, the spell's cooldown
         * and its category's taken off first (ReadyAgain), his rage set where the spell costs rage, the cooldown it
         * stores read from the stored entry against the clock read before and after the cast:
         *  1. Berserker Rage: 30000 ms, Intensify Rage's op 11 percent -20 on it (mask 0x10100010): 24000;
         *  2. Recklessness: 300000 ms and a 12000 ms category (1330), the same cut on both: 240000 for its own entry;
         *     the entry its category stores for another spell of it is read as the engine holds it, in whole seconds,
         *     printed;
         *  3. Death Wish (cost 10 rage): 180000 ms, the same cut: 144000;
         *  4. Heroic Leap at the point kLeapYards yards ahead, as 1818 casts it (the client's cast packet with the
         *     point, handed to the cast handler; the landing area planned): 60000 ms, Skirmisher's second effect, op 11
         *     flat -20000 on [0, 0x20000000]: 40000;
         *  5. Intercept at the Camel, kCamelYards less the leap yards ahead of him (rage at its maximum, the landing
         *     planned): the category 1158's 30000 ms with Skirmisher's first effect, op 11 flat -10000 on [0x40000000]:
         *     20000.
         *
         * `furyCooldowns`: `rage=<ms>,recklessness=<ms>,wish=<ms>,leap=<ms>,intercept=<ms>,category=<ms>`, the last the
         * entry Recklessness's category stores for another of its spells, in whole seconds (the cut 9600 ms is stored
         * as 9 s), which is printed and not judged. OK at
         * `rage=24000,recklessness=240000,wish=144000,leap=40000,intercept=20000` on both trees (the cuts are the
         * talents' spell modifiers, which no class row touches).
         */
        class WarriorFuryCooldowns : public WarriorFuryScenario
        {
        public:
            WarriorFuryCooldowns() : WarriorFuryScenario("warrior-fury-cooldowns", 1935, "furyCooldowns") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kBerserkerRage, kRecklessness, kIntercept, kHeroicLeap }; }
            float TargetDistance() const override { return kCamelYards; }
            uint32 TargetLevel() const override { return kCamelLevel; }

            void AfterStage(Player& p) override
            {
                EnterStance(p, kBerserkerStance);
                SetRage(p, 0);
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps(kSteps);
                steps[kStage] = Wait(kShortMs);
                for (uint32 k = kRage; k < kSteps; ++k)
                {
                    steps[k] = Wait(kStepMs);
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return FuryCooldownsPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                switch (k)
                {
                    case kStage:
                        reads["intensify"] = p->HasSpell(kIntensifyRage) ? 1 : 0;
                        reads["skirmisher"] = p->HasSpell(kSkirmisher) ? 1 : 0;
                        reads["level"] = int64(camel->getLevel());
                        break;
                    case kRage:
                        CastAndRead(st, *p, camel, k, kBerserkerRage, kRageSeconds, reads);
                        break;
                    case kReckless:
                        CastAndRead(st, *p, camel, k, kRecklessness, kRecklessSeconds, reads);
                        reads["category"] = CategoryMsOf(*p, kRecklessness, reads["before"], reads["after"], kCategorySeconds);
                        m_rec.Note("the entry Recklessness's category stores for another spell of it: " + std::to_string(reads["category"]) + " ms");
                        break;
                    case kWish:
                        CastAndRead(st, *p, camel, k, kDeathWish, kWishSeconds, reads);
                        break;
                    case kLeap:
                        CastAndRead(st, *p, camel, k, kHeroicLeap, kLeapSeconds, reads);
                        break;
                    default:
                        CastAndRead(st, *p, camel, k, kIntercept, kInterceptSeconds, reads);
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                auto read = [&st](uint32 k, char const* name) { return Kept(st, k, name); };
                std::string const value = "rage=" + std::to_string(read(kRage, "ms")) + ",recklessness=" + std::to_string(read(kReckless, "ms")) +
                                          ",wish=" + std::to_string(read(kWish, "ms")) + ",leap=" + std::to_string(read(kLeap, "ms")) +
                                          ",intercept=" + std::to_string(read(kIntercepts, "ms")) + ",category=" +
                                          std::to_string(read(kReckless, "category"));
                bool const staged = read(kStage, "intensify") == 1 && read(kStage, "skirmisher") == 1 && read(kStage, "level") == kCamelLevel &&
                                    read(kRage, "refused") < 0 && read(kReckless, "refused") < 0 && read(kWish, "refused") < 0 &&
                                    read(kLeap, "refused") < 0 && read(kIntercepts, "refused") < 0 &&
                                    read(kRage, "cast") == kBerserkerRage && read(kReckless, "cast") == kRecklessness &&
                                    read(kWish, "cast") == kDeathWish && read(kIntercepts, "cast") == kIntercept;
                if (!staged)
                {
                    return "INVALID(a rank was not known, the Camel was not at the level the scenario needs, or a cast was refused: " + value + ")";
                }
                std::string const want = "rage=" + std::to_string(kRageSeconds * 1000) + ",recklessness=" + std::to_string(kRecklessSeconds * 1000) +
                                         ",wish=" + std::to_string(kWishSeconds * 1000) + ",leap=" + std::to_string(kLeapSeconds * 1000) +
                                         ",intercept=" + std::to_string(kInterceptSeconds * 1000) + ",category=";
                bool const ok = value.compare(0, want.size(), want) == 0;
                std::string const detail =
                    "Intensify Rage rank 2 cuts Berserker Rage 30 s to 24 s, Recklessness 300 s to 240 s and Death Wish 180 s to 144 s, "
                    "Skirmisher rank 2 cuts Intercept 30 s to 20 s and Heroic Leap 60 s to 40 s";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The steps, in order.
            enum : uint32
            {
                kStage, kRage, kReckless, kWish, kLeap, kIntercepts,
                kSteps
            };
            /// The last step is Intercept's: the name the cast steps go by (kIntercepts) and the spell's own
            /// (kIntercept).
            static constexpr uint32 kIntercept = 20252;
            static constexpr uint32 kBerserkerRage = 18499;
            static constexpr uint32 kRecklessness = 1719;
            static constexpr uint32 kDeathWish = 12292;
            static constexpr uint32 kHeroicLeap = 6544;
            /// The two ranks the path holds, whose cuts are read (Talent.dbc tab 815).
            static constexpr uint32 kIntensifyRage = 46909;
            static constexpr uint32 kSkirmisher = 29889;
            /// Each cooldown the talents leave, in whole seconds, as the stored entry holds it (its end is whole
            /// seconds): Berserker Rage 30 less 20 percent, Recklessness 300 less 20 percent, its category 12 less 20
            /// percent (9.6, held as 9), Death Wish 180 less 20 percent, Intercept's category 30 less 10 seconds,
            /// Heroic Leap 60 less 20 seconds.
            static constexpr int64 kRageSeconds = 24;
            static constexpr int64 kRecklessSeconds = 240;
            static constexpr int64 kCategorySeconds = 9;
            static constexpr int64 kWishSeconds = 144;
            static constexpr int64 kInterceptSeconds = 20;
            static constexpr int64 kLeapSeconds = 40;
            /// The Camel stands at 1816's Intercept distance ahead of him plus the leap, so that
            /// after the leap Intercept's range (8 to 25 yards) holds; four levels below him, so that Intercept's stun
            /// cannot miss.
            static constexpr float kLeapYards = 15.0f;
            static constexpr float kCamelYards = 35.0f;
            static constexpr uint32 kCamelLevel = 81;
            static constexpr uint32 kMaxRage = 1000;
            static constexpr uint32 kShortMs = 500;
            static constexpr uint32 kStepMs = 2500;

            /// The stored cooldown, in ms, of the first spell other than `spell` in `spell`'s category that the store
            /// holds an entry of, read as StoredCooldownMsOf reads one; -1 for none.
            static int64 CategoryMsOf(Player& p, uint32 spell, int64 before, int64 after, int64 wantSeconds)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                uint32 const category = info ? info->GetCategory() : 0;
                SpellCategoryStore::const_iterator found = sSpellCategoryStore.find(category);
                if (!category || found == sSpellCategoryStore.end())
                {
                    return -1;
                }
                for (uint32 other : found->second)
                {
                    int64 const ms = other == spell ? -1 : StoredCooldownMsOf(p, other, before, after, wantSeconds);
                    if (ms >= 0)
                    {
                        return ms;
                    }
                }
                return -1;
            }

            /// His cast of `spell` in the act of step k, as the class comment says: Heroic Leap at the point kLeapYards
            /// ahead, every other spell at himself or at the Camel. Kept in `reads`: `cast`, `refused` (the cast's
            /// refusal, -1 for none), `ms` (the stored cooldown), `before` and `after` (the clock around the cast, for
            /// the category's read: a clock read is never printed).
            void CastAndRead(St& st, Player& p, Creature* camel, uint32 k, uint32 spell, int64 wantSeconds, std::map<std::string, int64>& reads)
            {
                HoldInCombat(p, *camel);
                SetRage(p, kMaxRage);
                ReadyAgain(p, spell);
                int64 const before = WorldClock::NowUnixMs();
                if (spell == kHeroicLeap)
                {
                    float const x = p.Where().X() + kLeapYards;
                    float const y = p.Where().Y();
                    Load(x, y);
                    float const z = Ground(x, y, p.Where().Z());
                    PlanExploration(st, x, y, z);
                    reads["cast"] = int64(CastAtPoint(&p, spell, x, y, z, uint8(k + 1)));
                }
                else
                {
                    if (spell == kIntercept)
                    {
                        PlanExploration(st, camel->Where().X(), camel->Where().Y(), camel->Where().Z());
                    }
                    reads["cast"] = int64(CastAsHandler(&p, spell, spell == kIntercept ? static_cast<Unit*>(camel) : static_cast<Unit*>(&p),
                                                        uint8(k + 1)));
                }
                int64 const after = WorldClock::NowUnixMs();
                reads["before"] = int64(before);
                reads["after"] = int64(after);
                reads["ms"] = StoredCooldownMsOf(p, spell, before, after, wantSeconds);
                reads["refused"] = int64(CastFailedResult(k, spell));
                m_rec.Note("his " + U(spell) + ": cast " + std::to_string(reads["cast"]) + ", refused " + std::to_string(reads["refused"]) +
                           ", cooldown stored " + std::to_string(reads["ms"]) + " ms");
            }

            /// His cast of `spell` at the point (x, y, z) as the 4.3.4 client sends it (as 1818 sends Heroic Leap's):
            /// the cast count (uint8), the spell id (uint32), the glyph index (uint32, 0), the cast flags (uint8, 0),
            /// then the targets as WriteCastTargets writes them, here TARGET_FLAG_DEST_LOCATION with no transport and
            /// the point, handed to the cast handler itself. Returns the spell id sent.
            uint32 CastAtPoint(Player* p, uint32 spell, float x, float y, float z, uint8 castCount)
            {
                SpellCastTargets targets;
                targets.setDestination(x, y, z);
                WorldPacket packet(CMSG_CAST_SPELL, 1 + 4 + 4 + 1 + 4 + 1 + 4 * 3);
                packet << uint8(castCount);
                packet << uint32(spell);
                packet << uint32(0);
                packet << uint8(0);
                WriteCastTargets(packet, targets);
                float const dx = x - p->Where().X();
                float const dy = y - p->Where().Y();
                char text[256];
                snprintf(text, sizeof(text), "the client's cast packet: cast count %u, spell %u, glyph index 0, cast flags 0, the point "
                         "(%.1f, %.1f, %.1f), %.1f yd from him; handed to the cast handler", uint32(castCount), spell, x, y, z,
                         std::sqrt(dx * dx + dy * dy));
                m_rec.Note(text);
                SpellHandlers::HandleCastSpell(*SessionOf(*p), packet);
                return spell;
            }
        };
    }

    void RegisterWarriorFuryCooldownsScenarios(Runner& r)
    {
        r.Register(new WarriorFuryCooldowns());
    }
}
