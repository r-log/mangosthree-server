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
 * @file ScenariosMagePiercingChill.cpp
 * @brief Scenarios mirroring `spells/classes/mage/frost/PiercingChill.cpp`: MageFrostPiercingChill (1012),
 * MageFrostPiercingChillKilled (1117).
 */

namespace Harness
{
    /**
     * S1012 `mage-frost-piercing-chill`: Piercing Chill's chill (83154) after a Frostbolt (116) crit, for a staged
     * Frost mage: Piercing Ice 3 and Shatter 2 (the five points the second tier asks), Piercing Chill 2 (83157) and Ice
     * Floes 3, Fingers of Frost 3 (83074) and Ice Shards 2, then Brain Freeze 3 (44549); Frostbolt learned. Camel 1
     * stands ten yards in front of him and four more around it (ExtraTargets): Camel 2 three yards to one side, Camel 3
     * nine yards to the other, Camel 4 nine and a half yards out on the first side, all inside the chill's ten yards
     * around Camel 1, and Camel 5 fourteen yards out, beyond them. Before the first cast he takes Precision (13843, +6%
     * spell hit), so no chill misses a level-85 Camel. Steps, each read kCastReadMs after it: Frostbolt at
     * Camel 1, which must crit; Frostbolt at Camel 1, which must not; a wait at whose act the scenario makes kCalls
     * pairs of procs of the chill on him by call, each pair with Fingers of Frost (44544) and Brain Freeze's buff
     * (57761) taken off him first: a hit's, as a chill that lands makes one (UnitAuras::ProcDamageAndSpell with the
     * harmful-spell flag and PROC_EX_NORMAL_HIT), the event Fingers of Frost's row takes, then a cast end's, as
     * Spell::cast makes one at a launch (PROC_EX_CAST_END), the event Brain Freeze's row takes.
     *
     * `chill`: `chilled=<the Camels holding his 83154 at the crit's read>,casts=<83154 SPELL_GO in the crit's
     * windows>/<in the non-crit's>,fingers=<by-call hit procs that left him holding 44544>/<kCalls>,
     * brainFreeze=<by-call cast-end procs that left him holding 57761>/<kCalls>`. OK at `chilled=1+2,casts=1/0` with
     * both by-call counts above 0: one chill cast, at the crit's target, chills the target itself and the Camel nearest
     * it, at three yards, and neither the Camel at nine yards, the one at nine and a half nor the one beyond; the
     * non-crit chills none; and each chill's hit is a roll of Fingers of Frost's row and its cast's end a roll of Brain
     * Freeze's.
     */
    class MageFrostPiercingChill : public MageProcScenario
    {
    public:
        MageFrostPiercingChill() : MageFrostPiercingChill("mage-frost-piercing-chill", 1012, "chill") {}
        MageFrostPiercingChill(char const* name, int order, char const* ownCategory)
            : MageProcScenario(name, order, ownCategory) {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override
        {
            return { { 11157, 2 }, { 11158, 1 }, { 11156, 1 }, { 9846, 2 }, { 9876, 2 }, { 9860, 1 }, { 9890, 2 } };
        }
        std::vector<uint32> Spells() const override { return { kFrostbolt }; }
        std::vector<std::pair<float, float> > ExtraTargets() const override
        {
            return { { 0.0f, 3.0f }, { 0.0f, -9.0f }, { 0.0f, 9.5f }, { 0.0f, -14.0f } };
        }
        uint32 CastEveryMs() const override { return kCastEveryMs; }
        uint32 CastReadMs() const override { return kCastReadMs; }
        int32 NonCritAuraPoints() const override { return -100; }

        std::vector<Step> Steps() const override
        {
            return { Cast(kFrostbolt, true), Cast(kFrostbolt, false), Wait(300) };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return {
                // 116: 72 fields, fnv e7ba11a7
                { 116, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 17 }, { "eff1.EffectBonusCoefficient", 1064396915 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 3 }, { "eff1.EffectRealPointsPerLevel", 1056964608 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 118 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                // 83154: 49 fields, fnv 8662bd20
                { 83154, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.ImplicitTarget_0", 53 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 118 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.EffectRadiusIndex_1", 13 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.ImplicitTarget_1", 16 }, { "eff2.EffectIndex", 2 } } },
                // 83157: 26 fields, fnv 70304e41
                { 83157, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 15 }, { "eff0.EffectSpellClassMask.Flags", 4521191813546720 }, { "eff0.EffectSpellClassMask.Flags2", 96 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 23434: 26 fields, fnv 6bb46cc2
                { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 83074: 26 fields, fnv ab3597ca
                { 83074, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 44544 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 44544: 26 fields, fnv 65bc81c5
                { 44544, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 262 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.EffectSpellClassMask.Flags", 4503599627370496 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 44549: 26 fields, fnv 1f60c47d
                { 44549, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 23 }, { "eff0.EffectSpellClassMask.Flags", 2199023255616 }, { "eff0.EffectTriggerSpell", 57761 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 57761: 49 fields, fnv 704e7b99
                { 57761, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -1000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 17592186044417 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", -100000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 10 }, { "eff1.EffectSpellClassMask.Flags", 17592186044417 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 12487: 49 fields, fnv 1f5c0d29
                { 12487, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 112 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 988 }, { "eff0.EffectSpellClassMask.Flags", 128 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 5 }, { "eff1.EffectSpellClassMask.Flags", 131072 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 12953: 26 fields, fnv 5ddaf0d2
                { 12953, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 17592186175520 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 12982: 49 fields, fnv 78c33ea5
                { 12982, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 112 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 911 }, { "eff0.EffectSpellClassMask.Flags", 5506664021758583 }, { "eff0.EffectSpellClassMask.Flags2", 160 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 55094: 26 fields, fnv 74d9d345
                { 55094, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -20 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 70939974828608 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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
                // 13843: 49 fields, fnv c66a1548
                { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            };
        }

        uint32 CasterAura() const override { return kPrecision; }

        /// The crit's read: the Camels holding his chill. The wait's act: kCalls hit procs and kCalls cast-end procs of
        /// the chill by call.
        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
        {
            Seen& seen = st.seen[k];
            if (atRead && k == kCritStep)
            {
                ReadChilled(st, seen);
            }
            else if (!atRead && st.steps[k].wait)
            {
                SpellEntry const* chill = sSpellStore.LookupEntry(kChill);
                int64 fingers = 0, brainFreeze = 0;
                for (uint32 call = 0; chill && call < kCalls; ++call)
                {
                    p->Auras().RemoveAurasDueToSpell(kFingersOfFrost);
                    p->Auras().RemoveAurasDueToSpell(kBrainFreeze);
                    p->Auras().ProcDamageAndSpell(target, PROC_FLAG_SUCCESSFUL_NEGATIVE_SPELL_HIT, PROC_FLAG_NONE,
                                          PROC_EX_NORMAL_HIT, 0, BASE_ATTACK, chill);
                    fingers += p->Auras().HasAura(kFingersOfFrost) ? 1 : 0;
                    p->Auras().ProcDamageAndSpell(target, PROC_FLAG_SUCCESSFUL_NEGATIVE_SPELL_HIT, PROC_FLAG_NONE,
                                          PROC_EX_CAST_END, 0, BASE_ATTACK, chill);
                    brainFreeze += p->Auras().HasAura(kBrainFreeze) ? 1 : 0;
                }
                p->Auras().RemoveAurasDueToSpell(kFingersOfFrost);
                p->Auras().RemoveAurasDueToSpell(kBrainFreeze);
                seen.reads["fingers"] = chill ? fingers : kNone;
                seen.reads["brainFreeze"] = chill ? brainFreeze : kNone;
                m_rec.Note("procs of 83154 by call, " + U(kCalls) + " of each kind: Fingers of Frost from the hits " +
                           U(uint64(fingers)) + ", Brain Freeze from the cast ends " + U(uint64(brainFreeze)));
            }
        }

        std::string Own(St const& st) const override
        {
            if (st.steps.size() != 3 || st.seen.size() != 3)
            {
                return "BUG(the steps did not run)";
            }
            const std::string chilled = ChilledText(Kept(st, kCritStep, "chilled"));
            const uint32 critCasts = Count(st.seen[kCritStep].triggered, kChill);
            const uint32 plainCasts = Count(st.seen[kPlainStep].triggered, kChill);
            const int64 fingers = Kept(st, 2, "fingers");
            const int64 brainFreeze = Kept(st, 2, "brainFreeze");
            const std::string value = "chilled=" + chilled + ",casts=" + U(critCasts) + "/" + U(plainCasts) +
                                      ",fingers=" + std::to_string(fingers) + "/" + U(kCalls) + ",brainFreeze=" +
                                      std::to_string(brainFreeze) + "/" + U(kCalls);
            Seen const& crit = st.seen[kCritStep];
            Seen const& plain = st.seen[kPlainStep];
            const bool ok = crit.logRead && crit.crit && plain.logRead && !plain.crit && chilled == "1+2" &&
                            critCasts == 1 && plainCasts == 0 && fingers > 0 && brainFreeze > 0;
            const std::string detail = "wanted the crit to chill Camels 1 and 2 alone, in one chill cast, the "
                                       "non-crit none, Fingers of Frost's row to take the chill's hit and Brain "
                                       "Freeze's its cast end)";
            return ok ? value + "(OK: " + detail : "BUG(" + value + ": " + detail;
        }

        static constexpr uint32 kFrostbolt = 116;
        static constexpr uint32 kChill = 83154;
        static constexpr uint32 kFingersOfFrost = 44544;
        static constexpr uint32 kBrainFreeze = 57761;
        static constexpr uint32 kPrecision = 13843;
        static constexpr uint32 kCritStep = 0;
        static constexpr uint32 kPlainStep = 1;
        static constexpr uint32 kCastEveryMs = 3500;
        static constexpr uint32 kCastReadMs = 3000;
        static constexpr uint32 kCalls = 40;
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

        /// How many of `spells` are `spellId`.
        static uint32 Count(std::vector<uint32> const& spells, uint32 spellId)
        {
            return uint32(std::count(spells.begin(), spells.end(), spellId));
        }

        /// Keeps in `seen` the Camels holding his chill, as a mask of their indexes in St::targets (`chilled`), and
        /// notes each Camel.
        void ReadChilled(St const& st, Seen& seen)
        {
            std::string text;
            int64 mask = 0;
            for (uint32 camel = 0; camel < st.targets.size(); ++camel)
            {
                Creature* unit = Get(st.targets[camel]);
                const bool held = unit && unit->Auras().GetSpellAuraHolder(kChill, st.player);
                mask |= held ? int64(1) << camel : 0;
                text += (camel ? "; " : "") + std::string("Camel ") + U(camel + 1) + (held ? " holds it" : " not");
            }
            seen.reads["chilled"] = mask;
            m_rec.Note("his 83154 on each Camel: " + text);
        }

        /// The Camels of a `chilled` mask, 1-based and joined by `+`: "none" for an empty mask, "unread" for kNone.
        static std::string ChilledText(int64 mask)
        {
            std::string chilled;
            for (uint32 camel = 0; mask > 0 && camel < 64; ++camel)
            {
                if (mask & (int64(1) << camel))
                {
                    chilled += (chilled.empty() ? "" : "+") + U(camel + 1);
                }
            }
            return mask == kNone ? std::string("unread") : chilled.empty() ? std::string("none") : chilled;
        }
    };

    /**
     * S1117 `mage-frost-piercing-chill-killed`: 1012's mage, Camels and prints (MageFrostPiercingChill), with a
     * Frostbolt crit that kills Camel 1. Steps: Frostbolt at Camel 1, which must not crit, so Camel 1 is in combat and
     * regains no health until the crit; Camel 1's health set to kLowestPct percent of its maximum (774 of 77490 at
     * level 85), below what a Frostbolt crit of his deals (about 2900); Frostbolt at Camel 1, which must crit and kills
     * it (KillingCast), read kCastReadMs after it.
     *
     * `chill`: `chilled=<the Camels holding his 83154 at the crit's read>,casts=<83154 SPELL_GO in the crit's
     * windows>`. OK at `chilled=2+3,casts=1` with Camel 1 dead at that read: one chill cast, at the Frostbolt's target,
     * chills the two Camels nearest where it lies, the second at nine yards, and neither Camel 1, which is dead, nor
     * the third Camel at nine and a half yards nor the one beyond.
     */
    class MageFrostPiercingChillKilled : public MageFrostPiercingChill
    {
    public:
        MageFrostPiercingChillKilled() : MageFrostPiercingChill("mage-frost-piercing-chill-killed", 1117, "chill") {}

    protected:
        std::vector<Step> Steps() const override
        {
            return { Cast(kFrostbolt, false), TargetHealth(kLowestPct, kHealthEveryMs), KillingCast(kFrostbolt, true) };
        }

        /// The crit's read: the Camels holding his chill, and whether Camel 1 is dead.
        void ReadOwn(St& st, uint32 k, bool atRead, Player* /*p*/, Creature* /*target*/) override
        {
            if (!atRead || k != kKillStep)
            {
                return;
            }
            Seen& seen = st.seen[k];
            ReadChilled(st, seen);
            Creature* first = st.targets.empty() ? NULL : Get(st.targets[0]);
            const bool dead = first && !first->IsAlive();
            seen.reads["dead"] = dead ? 1 : 0;
            m_rec.Note(std::string("Camel 1 ") + (dead ? "dead" : "alive") + " at the crit's read");
        }

        std::string Own(St const& st) const override
        {
            if (st.steps.size() != 3 || st.seen.size() != 3)
            {
                return "BUG(the steps did not run)";
            }
            const std::string chilled = ChilledText(Kept(st, kKillStep, "chilled"));
            const uint32 casts = Count(st.seen[kKillStep].triggered, kChill);
            const bool dead = Kept(st, kKillStep, "dead") == 1;
            const std::string value = "chilled=" + chilled + ",casts=" + U(casts);
            Seen const& crit = st.seen[kKillStep];
            const bool ok = crit.logRead && crit.crit && dead && chilled == "2+3" && casts == 1;
            const std::string detail = "wanted the crit to kill Camel 1 and one chill cast to chill Camels 2 and 3 "
                                       "alone)";
            return ok ? value + "(OK: " + detail : "BUG(" + value + (dead ? "" : ",Camel 1 alive") + ": " + detail;
        }

    private:
        static constexpr uint32 kLowestPct = 1;
        static constexpr uint32 kHealthEveryMs = 400;
        static constexpr uint32 kKillStep = 2;
    };

    void RegisterMagePiercingChillScenarios(Runner& r)
    {
        r.Register(new MageFrostPiercingChill());
        r.Register(new MageFrostPiercingChillKilled());
    }
}
