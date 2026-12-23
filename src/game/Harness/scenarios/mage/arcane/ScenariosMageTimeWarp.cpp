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
 * @file ScenariosMageTimeWarp.cpp
 * @brief Scenarios for Time Warp (80353). No mechanic file mirrors it: MageTimeWarpLockout (1123).
 */

namespace Harness
{
    /**
     * S1123 `mage-time-warp-lockout`: Time Warp (80353) and Bloodlust (2825) and the lockouts the client's texts give
     * them, Temporal Displacement (80354) and Sated (57724), on a staged Frost mage and his Water Elemental (510):
     * Piercing Ice 3 and Shatter 2 name the Frost tree, Time Warp is learned, and the pet is built for him after he is
     * staged, kPetOffset yards to his side. Steps, a cast read kReadMs after it, any other kSwingReadMs after it:
     *  1. Time Warp at T;
     *  2. Time Warp again at T+2 s, its cooldown taken off first (the stepped clock never runs it out);
     *  3. his Time Warp and 4. his Temporal Displacement cancelled by call (UnitAuras::RemoveAurasDueToSpellByCancel); the
     *     pet keeps both;
     *  5. Sated cast by him at himself, triggered;
     *  6. Time Warp a third time at T+5 s, its cooldown taken off first;
     *  7. a wait at whose act Time Warp, Temporal Displacement, Sated, Exhaustion (57723) and Insanity (95809) are
     *     taken off him and his pet by call;
     *  8. Bloodlust cast by him at himself, triggered.
     * At the reads of steps 1, 2, 6 and 8 the scenario keeps, for him and for his pet, whether the step's haste (80353,
     * or 2825 at step 8) landed with the step's cast (its holder's full duration less its time left is under
     * kFreshMs), whether the step's lockout (80354, or 57724 at step 8) stands, and that lockout's full duration.
     *
     * `lockout`: `first=<his 80353>,<his 80354>,<pet 80353>,<pet 80354>,second=<his 80353>,<pet 80353>,sated=<his
     * 80353>,<pet 80353>,bloodlust=<his 2825>,<his 57724>,<pet 2825>,<pet 57724>`, at the reads of steps 1, 2, 6 and 8:
     * 1 for a haste that landed with the step's cast or a lockout that stands, 0 otherwise. OK at
     * `first=1,1,1,1,second=0,0,sated=0,0,bloodlust=1,1,1,1` with each lockout that stands at the full duration of its
     * SpellDuration row (600000): every unit Time Warp hastes, the pet and the caster included, gets Temporal
     * Displacement; Time Warp hastes no unit that holds it or Sated; Bloodlust hastes both and puts Sated on both.
     */
    class MageTimeWarpLockout : public MageProcScenario
    {
    public:
        MageTimeWarpLockout() : MageProcScenario("mage-time-warp-lockout", 1123, "lockout") {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override { return { { 11157, 2 }, { 11158, 1 } }; }
        std::vector<uint32> Spells() const override { return { kTimeWarp }; }
        uint32 PetEntry() const override { return kWaterElemental; }
        uint32 CastReadMs() const override { return kReadMs; }
        uint32 Watched() const override { return kTimeWarp; }
        bool NotesBeforeStep() const override { return true; }

        std::vector<Step> Steps() const override
        {
            Step again = AuraCast(kTimeWarp, kAgainToCancelMs);
            again.clearCooldown = true;
            Step lockedOut = AuraCast(kTimeWarp, kLockedOutToClearMs);
            lockedOut.clearCooldown = true;
            return { AuraCast(kTimeWarp, kFirstToAgainMs), again, SelfRemoval(kTimeWarp, kCancelEveryMs),
                     SelfRemoval(kTemporalDisplacement, kCancelEveryMs), SelfAura(kSated, kSatedToCastMs), lockedOut,
                     Wait(kClearToBloodlustMs), SelfAura(kBloodlust, kEndMs) };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return {
                // 80353: 72 fields, fnv 9585b365
                { 80353, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 192 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 61 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 12 }, { "eff1.ImplicitTarget_0", 56 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 65 }, { "eff2.EffectBasePoints", 30 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRadiusIndex_0", 12 }, { "eff2.ImplicitTarget_0", 56 }, { "eff2.EffectIndex", 2 } } },
                // 80354: 26 fields, fnv f73d524f
                { 80354, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 2825: 72 fields, fnv 9585b365
                { 2825, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 192 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 61 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 12 }, { "eff1.ImplicitTarget_0", 56 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 65 }, { "eff2.EffectBasePoints", 30 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRadiusIndex_0", 12 }, { "eff2.ImplicitTarget_0", 56 }, { "eff2.EffectIndex", 2 } } },
                // 57724: 26 fields, fnv f73d524f
                { 57724, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 12953: 26 fields, fnv 5ddaf0d2
                { 12953, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 17592186175520 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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

        /// At the act of the wait (step 7), Time Warp and the four lockouts taken off him and his pet by call; at every
        /// act, a note of what each holds. At the reads of steps 1, 2, 6 and 8, for him and his pet: whether the step's
        /// haste landed with its cast, whether its lockout stands, and that lockout's full duration (-1 for none).
        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*target*/) override
        {
            Pet* pet = p->GetPet();
            if (!atRead && k == kClearStep)
            {
                for (Unit* unit : { static_cast<Unit*>(p), static_cast<Unit*>(pet) })
                {
                    if (!unit)
                    {
                        continue;
                    }
                    for (uint32 spell : { kTimeWarp, kTemporalDisplacement, kSated, kExhaustion, kInsanity })
                    {
                        unit->Auras().RemoveAurasDueToSpell(spell);
                    }
                }
                m_rec.Note("Time Warp and the four lockouts taken off him and his pet by call");
            }
            const uint32 haste = k == kBloodlustStep ? kBloodlust : kTimeWarp;
            const uint32 lockout = k == kBloodlustStep ? kSated : kTemporalDisplacement;
            m_rec.Note(std::string(atRead ? "at the read" : "at the act") + ": him " + Held(p, haste, lockout) +
                       "; his pet " + (pet ? Held(pet, haste, lockout) : std::string("none")));
            if (!atRead || (k != kFirstStep && k != kAgainStep && k != kLockedOutStep && k != kBloodlustStep))
            {
                return;
            }
            std::map<std::string, int64>& reads = st.seen[k].reads;
            reads["self"] = Landed(p, haste);
            reads["selfLockout"] = p->Auras().GetSpellAuraHolder(lockout) ? 1 : 0;
            reads["selfLockoutLength"] = HolderDuration(p, lockout);
            if (pet)
            {
                reads["pet"] = Landed(pet, haste);
                reads["petLockout"] = pet->Auras().GetSpellAuraHolder(lockout) ? 1 : 0;
                reads["petLockoutLength"] = HolderDuration(pet, lockout);
            }
        }

        std::string Own(St const& st) const override
        {
            if (st.steps.size() != kSteps)
            {
                return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
            }
            const std::string first = ReadText(st, kFirstStep, "self") + "," +
                                      ReadText(st, kFirstStep, "selfLockout") + "," +
                                      ReadText(st, kFirstStep, "pet") + "," + ReadText(st, kFirstStep, "petLockout");
            const std::string second = ReadText(st, kAgainStep, "self") + "," + ReadText(st, kAgainStep, "pet");
            const std::string sated = ReadText(st, kLockedOutStep, "self") + "," + ReadText(st, kLockedOutStep, "pet");
            const std::string bloodlust = ReadText(st, kBloodlustStep, "self") + "," +
                                          ReadText(st, kBloodlustStep, "selfLockout") + "," +
                                          ReadText(st, kBloodlustStep, "pet") + "," +
                                          ReadText(st, kBloodlustStep, "petLockout");
            const std::string value = "first=" + first + ",second=" + second + ",sated=" + sated + ",bloodlust=" +
                                      bloodlust;

            SpellEntry const* displacement = sSpellStore.LookupEntry(kTemporalDisplacement);
            SpellEntry const* satedRow = sSpellStore.LookupEntry(kSated);
            const int32 displacementLength = displacement ? GetSpellMaxDuration(displacement) : -1;
            const int32 satedLength = satedRow ? GetSpellMaxDuration(satedRow) : -1;
            const bool lengthsOk = displacementLength > 0 && satedLength > 0 &&
                                   LengthsMatch(st, kFirstStep, displacementLength) &&
                                   LengthsMatch(st, kBloodlustStep, satedLength);
            const std::string lengths = "the full durations of " + U(kTemporalDisplacement) + " on him and his pet " +
                                        std::to_string(ReadOf(st, kFirstStep, "selfLockoutLength")) + "/" +
                                        std::to_string(ReadOf(st, kFirstStep, "petLockoutLength")) + " of its row's " +
                                        std::to_string(displacementLength) + " ms, of " + U(kSated) + " " +
                                        std::to_string(ReadOf(st, kBloodlustStep, "selfLockoutLength")) + "/" +
                                        std::to_string(ReadOf(st, kBloodlustStep, "petLockoutLength")) +
                                        " of its row's " + std::to_string(satedLength) + " ms";
            const bool ok = value == "first=1,1,1,1,second=0,0,sated=0,0,bloodlust=1,1,1,1" && lengthsOk;
            return (ok ? "OK(" : "BUG(") + value + "; " + lengths + "; a haste 1 when it landed with the step's " +
                   "cast, a lockout 1 when it stands; every unit Time Warp hastes gets Temporal Displacement, Time " +
                   "Warp hastes no unit that holds it or Sated, Bloodlust hastes both and puts Sated on both)";
        }

    private:
        static constexpr uint32 kTimeWarp = 80353;
        static constexpr uint32 kTemporalDisplacement = 80354;
        static constexpr uint32 kBloodlust = 2825;
        static constexpr uint32 kSated = 57724;
        static constexpr uint32 kExhaustion = 57723;
        static constexpr uint32 kInsanity = 95809;
        static constexpr uint32 kWaterElemental = 510;
        static constexpr uint32 kReadMs = 500;              ///< a cast to its read
        static constexpr int32 kFreshMs = 1000;             ///< a haste that has run less than this is the step's
        static constexpr uint32 kFirstToAgainMs = 2000;     ///< the first Time Warp to the second, past its GCD
        static constexpr uint32 kAgainToCancelMs = 1000;    ///< the second Time Warp to the first cancel
        static constexpr uint32 kCancelEveryMs = 500;       ///< a cancel to the next step
        static constexpr uint32 kSatedToCastMs = 1000;      ///< Sated to the third Time Warp, 3 s after the second
        static constexpr uint32 kLockedOutToClearMs = 1000; ///< the third Time Warp to the wait that takes them off
        static constexpr uint32 kClearToBloodlustMs = 500;  ///< that wait to Bloodlust
        static constexpr uint32 kEndMs = 1000;              ///< Bloodlust to the end of the record
        static constexpr size_t kSteps = 8;
        static constexpr uint32 kFirstStep = 0;
        static constexpr uint32 kAgainStep = 1;
        static constexpr uint32 kLockedOutStep = 5;
        static constexpr uint32 kClearStep = 6;
        static constexpr uint32 kBloodlustStep = 7;

        /// Whether `unit`'s holder of `spell` has run less than kFreshMs of its full duration: 1, else 0 (none counts
        /// as 0).
        static int64 Landed(Unit* unit, uint32 spell)
        {
            SpellAuraHolder* holder = unit ? unit->Auras().GetSpellAuraHolder(spell) : NULL;
            return holder && holder->GetAuraMaxDuration() - holder->GetAuraDuration() < kFreshMs ? 1 : 0;
        }

        /// `unit`'s holders of `haste` and `lockout`, each as HolderOf finds it, with its time left of its full
        /// duration.
        std::string Held(Unit* unit, uint32 haste, uint32 lockout)
        {
            std::string text;
            for (uint32 spell : { haste, lockout })
            {
                SpellAuraHolder* holder = unit->Auras().GetSpellAuraHolder(spell);
                text += (text.empty() ? "" : ", ") + U(spell) + " " + HolderOf(unit, spell) +
                        (holder ? " (" + std::to_string(holder->GetAuraDuration()) + " of " +
                                  std::to_string(holder->GetAuraMaxDuration()) + " ms)"
                                : std::string());
            }
            return text;
        }

        /// What ReadOwn kept under `key` for step k; -2 when unread.
        static int64 ReadOf(St const& st, uint32 k, char const* key)
        {
            if (k >= st.seen.size())
            {
                return -2;
            }
            std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(key);
            return i == st.seen[k].reads.end() ? -2 : i->second;
        }

        /// A kept 1 or 0 as written; `unread` for a step not read or a pet that was missing.
        static std::string ReadText(St const& st, uint32 k, char const* key)
        {
            const int64 value = ReadOf(st, k, key);
            return value == 1 ? "1" : value == 0 ? "0" : "unread";
        }

        /// Whether each lockout step k found standing on him and his pet holds the full duration `length`.
        static bool LengthsMatch(St const& st, uint32 k, int32 length)
        {
            for (char const* who : { "self", "pet" })
            {
                const std::string held = std::string(who) + "Lockout";
                if (ReadOf(st, k, held.c_str()) == 1 && ReadOf(st, k, (held + "Length").c_str()) != length)
                {
                    return false;
                }
            }
            return true;
        }
    };

    void RegisterMageTimeWarpScenarios(Runner& r)
    {
        r.Register(new MageTimeWarpLockout());
    }
}
