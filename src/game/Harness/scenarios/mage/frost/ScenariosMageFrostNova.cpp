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
 * @file ScenariosMageFrostNova.cpp
 * @brief Scenarios for Frost Nova (122). No mechanic file mirrors it: MageThresholdPreventedDamage (1026).
 */

namespace Harness
{
    using namespace MageScenarios;


    /**
     * S1026 `mage-threshold-prevented`: a root (Frost Nova, 122), a fear (Fear, 5782) and Hex's pacify-silence (51514)
     * on the Camel break on a hit by a chance that grows with the damage, and they count the damage a shield absorbed
     * and the damage the Camel's damage-reduction effects took off the hit. A Fire mage staged as MageFireProofScenario
     * stages him, with Fireball (133) learned and Precision on him before each cast; no cast crits. A hit breaks one of
     * them by a chance of its counted damage over 8% of the Camel's maximum health, and none in the holder's first
     * half second (the retail 4.3.4 sniff, build 15595); the age each aura holds at its Fireball's cast is read and
     * printed, and the Camel's maximum health is set by call for each step so that the chance is certain or known:
     * kTinyHealth for the three absorbed Fireballs (8% of it is under any Fireball), four times the first Fireball's
     * damage for the reduced one (8% of it is a third of that damage, and the reduced hit takes 0.36 of it, so the
     * Camel lives), and the Camel's own maximum for the proc calls. Frost Nova, Fear and Hex are put on the
     * Camel as PutReadyAura puts them with him as their caster, and so are Power Word: Shield (17) at kShieldAmount,
     * Shield Wall (871, -40% damage taken) and Pain Suppression (33206, -40% damage taken), with the Camel as theirs.
     * Steps:
     *  1. a wait; the Camel takes him as its victim, so a fear that ends sends it after him and not home; Frost Nova
     *     and the shield put on the Camel;
     *  2. a Fireball, which the shield takes whole;
     *  3.-4. Fear put on the Camel, and Frost Nova put back on when it does not hold it, so the fear cannot run it out
     *     of range; a Fireball, which the shield takes whole;
     *  5.-6. Fear and Frost Nova taken off the Camel and Hex put on; a Fireball, which the shield takes whole;
     *  7.-8. Hex and the shield taken off the Camel, and Frost Nova, Shield Wall and Pain Suppression put on; a
     *     Fireball, which the two effects reduce to 0.36 of itself;
     *  9. kProcHits times: Frost Nova put on the Camel when it does not hold it, then the Camel's side of the proc call
     *     a Fireball hit (half of 8% of the Camel's maximum health, read at the act) makes
     *     (Spell::DoAllEffectOnTarget: UnitAuras::ProcDamageAndSpell with the taken-negative-spell and damage-taken
     *     flags), still under the two effects, Frost Nova's age set to kAgeMs by call (the holder's duration cut, its
     *     maximum kept) before each call;
     *  10. Shield Wall and Pain Suppression taken off the Camel; the same kProcHits proc calls.
     *
     * `thresholdDamage`: `absorbed=<122 after its Fireball>/<5782 after its>/<51514 after its>,reducedHit=<122 after
     * the reduced Fireball>,reduced=<calls that took Frost Nova off under the effects>/<calls>,plain=<calls that took
     * it off without them>/<calls>`, 1 for held and 0 for gone. OK when each aura landed, the values read
     * `absorbed=0/0/0,reducedHit=0,reduced=<calls>/<calls>`, the shield fell by each absorbed Fireball while the
     * Camel's health did not fall, the reduced Fireball took at most half of what the shield took of the first one,
     * and plain went on at least one call and stayed on at least one (a chance of one in two a call; twenty calls
     * all one way twice in a million; the reduced calls count the hit / 0.36, over 8% of the maximum health, so
     * they break for certain). Master breaks every call over 25 x 85 - 150 = 1975 at once: plain breaks on every
     * call and the line reads BUG.
     */
    class MageThresholdPreventedDamage : public MageFireProofScenario
    {
    public:
        MageThresholdPreventedDamage() : MageFireProofScenario("mage-threshold-prevented", 1026, "thresholdDamage") {}

    protected:
        std::vector<uint32> Spells() const override { return { kFireball }; }
        uint32 CasterAura() const override { return kPrecision; }
        uint32 Watched() const override { return kFrostNova; }
        bool WatchedOnTarget() const override { return true; }
        bool NotesBeforeStep() const override { return true; }

        std::vector<Step> Steps() const override
        {
            return { Wait(kSwingEveryMs), Cast(kFireball, false),
                     Wait(kSwingEveryMs), Cast(kFireball, false),
                     Wait(kSwingEveryMs), Cast(kFireball, false),
                     Wait(kSwingEveryMs), Cast(kFireball, false),
                     Wait(kSwingEveryMs), Wait(kSwingEveryMs) };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return ProofPrints({
                // 133: 26 fields, fnv 81dba6e7
                { 133, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 13 }, { "eff0.EffectBonusCoefficient", 1067332927 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 9 }, { "eff0.EffectRealPointsPerLevel", 1058642330 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 122: 49 fields, fnv 2ec0d9e1
                { 122, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 18 }, { "eff0.EffectBonusCoefficient", 1044750795 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.EffectRadiusIndex_1", 32 }, { "eff0.EffectRealPointsPerLevel", 1056964608 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 26 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 7 }, { "eff1.EffectRadiusIndex_1", 32 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 5782: 72 fields, fnv 0a17642c
                { 5782, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 7 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 31 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 26 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                // 51514: 72 fields, fnv e2d49f1b
                { 51514, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 56 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 13321 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 60 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 260 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 754 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                // 17: 26 fields, fnv bff13de9
                { 17, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 871: 26 fields, fnv 97c2b77b
                { 871, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 33206: 49 fields, fnv 5f4b6a7c
                { 33206, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectSpellClassMask.Flags", 1 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 235 }, { "eff1.EffectBasePoints", 65 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 24502834282863 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
        }

        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
        {
            Seen& seen = st.seen[k];
            if (atRead)
            {
                seen.reads["nova"] = target->Auras().HasAura(kFrostNova) ? 1 : 0;
                seen.reads["fear"] = target->Auras().HasAura(kFear) ? 1 : 0;
                seen.reads["hex"] = target->Auras().HasAura(kHex) ? 1 : 0;
                seen.reads["shield"] = ShieldLeft(target);
                seen.reads["health"] = target->GetHealth();
                return;
            }
            seen.reads["healthBefore"] = target->GetHealth();
            seen.reads["shieldBefore"] = ShieldLeft(target);
            if (k == kNovaHit || k == kFearHit || k == kHexHit || k == kReducedHit)
            {
                // the age of the aura the Fireball is about to hit, as of the cast's start: the hit is later still
                const uint32 held = k == kFearHit ? kFear : k == kHexHit ? kHex : kFrostNova;
                SpellAuraHolder* holder = target->Auras().GetSpellAuraHolder(held);
                const int64 age = holder ? int64(holder->GetAuraMaxDuration() - holder->GetAuraDuration()) : -1;
                seen.reads["age"] = age;
                m_rec.Note("the Fireball's cast starts " + std::to_string(age) + " ms after " + U(held) + " was put on");
            }
            if (k == kNovaStep)
            {
                // a creature with no victim runs home when its fear ends, and evades every spell on the way; the
                // silenced Camel takes the mage as its victim, as a creature fighting him has him
                m_fullHealth = target->GetMaxHealth();
                target->SetMaxHealth(kTinyHealth);
                target->SetHealth(kTinyHealth);
                const bool attacking = target->Combat().Attack(p, false);
                PutReadyAura(target, kFrostNova, kAuraMs, p);
                PutReadyAura(target, kShield, kAuraMs);
                if (Aura* shield = target->Auras().GetAura(kShield, EFFECT_INDEX_0))
                {
                    shield->GetModifier()->m_amount = kShieldAmount;
                }
                seen.reads["put"] = target->Auras().HasAura(kFrostNova) ? 1 : 0;
                m_rec.Note(std::string("the Camel takes him as its victim: ") + (attacking ? "it does" : "refused") +
                           "; " + U(kFrostNova) + " put on it: " + HolderOf(target, kFrostNova) + "; " + U(kShield) +
                           " put on it, absorbing " + std::to_string(ShieldLeft(target)));
            }
            else if (k == kFearStep)
            {
                if (!target->Auras().HasAura(kFrostNova))
                {
                    PutReadyAura(target, kFrostNova, kAuraMs, p);
                }
                PutReadyAura(target, kFear, kAuraMs, p);
                seen.reads["put"] = target->Auras().HasAura(kFear) && target->Auras().HasAura(kFrostNova) ? 1 : 0;
                m_rec.Note(U(kFear) + " put on the Camel: " + HolderOf(target, kFear) + "; " + U(kFrostNova) +
                           " on it: " + HolderOf(target, kFrostNova) + "; the shield absorbing " +
                           std::to_string(ShieldLeft(target)));
            }
            else if (k == kHexStep)
            {
                target->Auras().RemoveAurasDueToSpell(kFear);
                target->Auras().RemoveAurasDueToSpell(kFrostNova);
                PutReadyAura(target, kHex, kAuraMs, p);
                seen.reads["put"] = target->Auras().HasAura(kHex) ? 1 : 0;
                m_rec.Note(U(kFear) + " and " + U(kFrostNova) + " taken off the Camel; " + U(kHex) + " put on it: " +
                           HolderOf(target, kHex) + "; the shield absorbing " + std::to_string(ShieldLeft(target)));
            }
            else if (k == kReduceStep)
            {
                // four times the first Fireball's damage (what the shield took of it): 8% of that is a third of it
                const int64 first = Kept(st, kNovaHit, "shieldBefore") - Kept(st, kNovaHit, "shield");
                const uint32 reducedMax = first > 0 ? uint32(first) * 4 : kTinyHealth;
                target->SetMaxHealth(reducedMax);
                target->SetHealth(reducedMax);
                m_rec.Note("the first Fireball's damage " + std::to_string(first) + "; the Camel's maximum health set to " +
                           U(target->GetMaxHealth()));
                target->Auras().RemoveAurasDueToSpell(kHex);
                target->Auras().RemoveAurasDueToSpell(kShield);
                PutReadyAura(target, kFrostNova, kAuraMs, p);
                PutReadyAura(target, kShieldWall, kAuraMs);
                PutReadyAura(target, kPainSuppression, kAuraMs);
                seen.reads["put"] = target->Auras().HasAura(kFrostNova) && target->Auras().HasAura(kShieldWall) &&
                                    target->Auras().HasAura(kPainSuppression) ? 1 : 0;
                m_rec.Note(U(kHex) + " and " + U(kShield) + " taken off the Camel; " + U(kFrostNova) + ", " +
                           U(kShieldWall) + " and " + U(kPainSuppression) + " put on it: " +
                           HolderOf(target, kFrostNova) + "; " + HolderOf(target, kShieldWall) + "; " +
                           HolderOf(target, kPainSuppression));
            }
            else if (k == kReducedProcStep || k == kPlainProcStep)
            {
                if (k == kPlainProcStep)
                {
                    target->Auras().RemoveAurasDueToSpell(kShieldWall);
                    target->Auras().RemoveAurasDueToSpell(kPainSuppression);
                }
                SpellEntry const* fireball = sSpellStore.LookupEntry(kFireball);
                target->SetMaxHealth(m_fullHealth);
                target->SetHealth(m_fullHealth);
                const uint32 hitDamage = m_fullHealth * 8 / 100 / 2;
                uint32 broke = 0;
                for (uint32 i = 0; i < kProcHits; ++i)
                {
                    if (!target->Auras().HasAura(kFrostNova))
                    {
                        PutReadyAura(target, kFrostNova, kAuraMs, p);
                    }
                    if (SpellAuraHolder* nova = target->Auras().GetSpellAuraHolder(kFrostNova))
                    {
                        nova->SetAuraDuration(nova->GetAuraMaxDuration() - kAgeMs);
                    }
                    p->Auras().ProcDamageAndSpell(target, PROC_FLAG_NONE,
                                          PROC_FLAG_TAKEN_NEGATIVE_SPELL_HIT | PROC_FLAG_TAKEN_ANY_DAMAGE,
                                          PROC_EX_NORMAL_HIT, hitDamage, BASE_ATTACK, fireball);
                    broke += target->Auras().HasAura(kFrostNova) ? 0 : 1;
                }
                seen.reads["broke"] = broke;
                m_rec.Note(U(kProcHits) + " Fireball hit procs of " + U(hitDamage) + " (the Camel's maximum health " +
                           U(m_fullHealth) + ", Frost Nova aged " + std::to_string(kAgeMs) + " ms, a break chance of " +
                           std::to_string(int(100.0f * float(hitDamage) / (0.08f * float(m_fullHealth)) + 0.5f)) +
                           "% a call before any reduction) at the Camel under " +
                           U(kFrostNova) + (k == kReducedProcStep ? ", " + U(kShieldWall) + " and " +
                           U(kPainSuppression) : std::string(" alone")) + ": they took it off " + U(broke));
            }
        }

        std::string Own(St const& st) const override
        {
            const bool landed = Kept(st, kNovaStep, "put") == 1 && Kept(st, kFearStep, "put") == 1 &&
                                Kept(st, kHexStep, "put") == 1 && Kept(st, kReduceStep, "put") == 1;
            const int64 nova = Kept(st, kNovaHit, "nova");
            const int64 fear = Kept(st, kFearHit, "fear");
            const int64 hex = Kept(st, kHexHit, "hex");
            const int64 reducedHit = Kept(st, kReducedHit, "nova");
            const int64 reduced = Kept(st, kReducedProcStep, "broke");
            const int64 plain = Kept(st, kPlainProcStep, "broke");

            bool shieldTook = true;
            std::string shieldReads;
            const uint32 absorbedHits[] = { kNovaHit, kFearHit, kHexHit };
            for (uint32 k : absorbedHits)
            {
                const int64 before = Kept(st, k, "shieldBefore");
                const int64 after = Kept(st, k, "shield");
                shieldTook = shieldTook && after >= 0 && after < before &&
                             Kept(st, k, "health") >= Kept(st, k, "healthBefore");
                shieldReads += (shieldReads.empty() ? "" : ", ") + std::to_string(before) + " to " +
                               std::to_string(after);
            }
            const int64 firstTake = Kept(st, kNovaHit, "shieldBefore") - Kept(st, kNovaHit, "shield");
            const int64 reducedTake = Kept(st, kReducedHit, "healthBefore") - Kept(st, kReducedHit, "health");
            const bool effectsTook = reducedTake > 0 && reducedTake * 2 <= firstTake;

            const bool ok = landed && nova == 0 && fear == 0 && hex == 0 && shieldTook && reducedHit == 0 &&
                            effectsTook && reduced == int64(kProcHits) && plain >= 1 && plain < int64(kProcHits);
            const std::string value = "absorbed=" + std::to_string(nova) + "/" + std::to_string(fear) + "/" +
                                      std::to_string(hex) + ",reducedHit=" + std::to_string(reducedHit) +
                                      ",reduced=" + std::to_string(reduced) + "/" + U(kProcHits) +
                                      ",plain=" + std::to_string(plain) + "/" + U(kProcHits);
            const std::string detail =
                std::string("each aura ") + (landed ? "landed" : "did not all land") + "; the shield read " +
                shieldReads + " over the three absorbed Fireballs, the Camel's health not falling: " +
                (shieldTook ? "yes" : "no") + "; the reduced Fireball took " + std::to_string(reducedTake) +
                " of the Camel's health, the shield took " + std::to_string(firstTake) + " of the first; wanted " +
                "absorbed=0/0/0,reducedHit=0,reduced=" + U(kProcHits) + "/" + U(kProcHits) + ", the shield taking " +
                "each Fireball whole, the reduced one at most half the first, and plain both gone and kept";
            return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
        }

    private:
        uint32 m_fullHealth = 0;    ///< the Camel's maximum health before the steps set it
        static constexpr uint32 kFireball = 133;
        static constexpr uint32 kFrostNova = 122;
        static constexpr uint32 kFear = 5782;
        static constexpr uint32 kHex = 51514;
        static constexpr uint32 kShield = 17;
        static constexpr uint32 kShieldWall = 871;
        static constexpr uint32 kPainSuppression = 33206;
        static constexpr int32 kShieldAmount = 100000;
        static constexpr int32 kAuraMs = 60000;
        static constexpr uint32 kProcHits = 20;
        static constexpr uint32 kTinyHealth = 400;
        static constexpr int32 kAgeMs = 600;
        static constexpr uint32 kNovaStep = 0;
        static constexpr uint32 kNovaHit = 1;
        static constexpr uint32 kFearStep = 2;
        static constexpr uint32 kFearHit = 3;
        static constexpr uint32 kHexStep = 4;
        static constexpr uint32 kHexHit = 5;
        static constexpr uint32 kReduceStep = 6;
        static constexpr uint32 kReducedHit = 7;
        static constexpr uint32 kReducedProcStep = 8;
        static constexpr uint32 kPlainProcStep = 9;

        /// What the Camel's Power Word: Shield has left to absorb; -1 when it holds none.
        static int64 ShieldLeft(Unit* unit)
        {
            Aura* shield = unit->Auras().GetAura(kShield, EFFECT_INDEX_0);
            return shield ? int64(shield->GetModifier()->m_amount) : -1;
        }
    };

    void RegisterMageFrostNovaScenarios(Runner& r)
    {
        r.Register(new MageThresholdPreventedDamage());
    }
}
