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
 * @file ScenariosMagePermafrost.cpp
 * @brief Scenarios mirroring `spells/classes/mage/frost/Permafrost.cpp`: MageFrostPermafrost (1013).
 */

namespace Harness
{
    /**
     * S1013 `mage-frost-permafrost`: Permafrost's heal (91394) on the Water Elemental, for a staged Frost mage:
     * Piercing Ice 3 and Shatter 2, then Permafrost 3 (12571); Frostbolt (116), Cone of Cold (120), Ice Lance (30455),
     * Fire Blast (2136) and Frost Nova (122) learned, kSpellPower spell power; a Water Elemental (510) built for him
     * after he is staged, at half its health from the first step's act. Steps, each read kCastReadMs after it, none
     * of which may crit: Frostbolt, Cone of Cold, Ice Lance, Fire Blast and Frost Nova (their cooldowns taken off
     * first) at the Camel; an Ice Lance at the Camel under a Power Word: Shield (17, put on by call at the previous
     * step's read, its absorb set to kShieldAmount); the Camel's health set to kLowestPct percent of its maximum, and
     * an Ice Lance that kills it.
     *
     * `permafrost`: `heals=<the 91394 heals logged at his pet in each step's windows>,wanted=<each step's wanted
     * heal>`. The wanted heal of a hit is 15% of the damage that reached the Camel's health (the logged damage, which
     * leaves out the absorbed part, capped at the health the Camel had before the hit: no overkill), rounded to the
     * nearest point. OK when each cast step's heals are exactly that one heal: the five direct hits (Ice Lance, Fire
     * Blast and Frost Nova are outside the old mask of Frostbolt, Cone of Cold and Chilled, and the retail 4.3.4
     * sniff shows them healing too), the shielded hit's unabsorbed part and the killing hit's health before it. The
     * step that sets the Camel's health prints `-`.
     */
    class MageFrostPermafrost : public MageProcScenario
    {
    public:
        MageFrostPermafrost() : MageProcScenario("mage-frost-permafrost", 1013, "permafrost") {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override
        {
            return { { 11157, 2 }, { 11158, 1 }, { 9854, 2 } };
        }
        std::vector<uint32> Spells() const override
        {
            return { kFrostbolt, kConeOfCold, kIceLance, kFireBlast, kFrostNova };
        }
        int32 SpellPower() const override { return kSpellPower; }
        uint32 PetEntry() const override { return kWaterElemental; }
        bool Heals() const override { return true; }
        uint32 CastEveryMs() const override { return kCastEveryMs; }
        uint32 CastReadMs() const override { return kCastReadMs; }
        int32 NonCritAuraPoints() const override { return -100; }

        std::vector<Step> Steps() const override
        {
            Step fireBlast = Cast(kFireBlast, false);
            fireBlast.clearCooldown = true;
            Step frostNova = Cast(kFrostNova, false);
            frostNova.clearCooldown = true;
            return { Cast(kFrostbolt, false), Cast(kConeOfCold, false), Cast(kIceLance, false), fireBlast, frostNova,
                     Cast(kIceLance, false), TargetHealth(kLowestPct, kHealthEveryMs), KillingCast(kIceLance, false) };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return {
                // 116: 72 fields, fnv e7ba11a7
                { 116, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 17 }, { "eff1.EffectBonusCoefficient", 1064396915 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 3 }, { "eff1.EffectRealPointsPerLevel", 1056964608 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 118 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                // 120: 72 fields, fnv 491702bc
                { 120, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -60 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.EffectRadiusIndex_0", 32 }, { "eff0.ImplicitTarget_0", 104 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 97 }, { "eff1.EffectBonusCoefficient", 1046160081 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 11 }, { "eff1.EffectRadiusIndex_0", 32 }, { "eff1.EffectRealPointsPerLevel", 1061997773 }, { "eff1.ImplicitTarget_0", 104 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 118 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.EffectRadiusIndex_0", 32 }, { "eff2.ImplicitTarget_0", 104 }, { "eff2.EffectIndex", 2 } } },
                // 30455: 49 fields, fnv c88f610e
                { 30455, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 160 }, { "eff0.EffectBonusCoefficient", 1052870967 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 27 }, { "eff0.EffectRealPointsPerLevel", 1078774989 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 2136: 26 fields, fnv 30ec504c
                { 2136, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 23 }, { "eff0.EffectBonusCoefficient", 1054582243 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 9 }, { "eff0.EffectRealPointsPerLevel", 1058642330 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 122: 49 fields, fnv 2ec0d9e1
                { 122, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 18 }, { "eff0.EffectBonusCoefficient", 1044750795 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.EffectRadiusIndex_1", 32 }, { "eff0.EffectRealPointsPerLevel", 1056964608 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 26 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 7 }, { "eff1.EffectRadiusIndex_1", 32 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 17: 26 fields, fnv bff13de9
                { 17, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 12571: 72 fields, fnv 72a29738
                { 12571, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 17592187093536 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 3 }, { "eff1.EffectSpellClassMask.Flags", 17592187093536 }, { "eff1.EffectSpellClassMask.Flags2", 24576 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 107 }, { "eff2.EffectBasePoints", -10 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 23 }, { "eff2.EffectSpellClassMask.Flags", 1049120 }, { "eff2.EffectSpellClassMask.Flags2", 24592 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 91394: 26 fields, fnv 4d0666bf
                { 91394, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 5 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 23434: 26 fields, fnv 6bb46cc2
                { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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

        /// The first step's act: his pet's guid kept, and its health set to half its maximum. The read of the step
        /// before the shielded Ice Lance: Power Word: Shield put on the Camel by call, its absorb set to kShieldAmount.
        void ReadOwn(St& /*st*/, uint32 k, bool atRead, Player* p, Creature* target) override
        {
            if (atRead && k + 1 == kShieldedStep && target)
            {
                PutReadyAura(target, kShield, kShieldMs, p);
                if (Aura* shield = target->Auras().GetAura(kShield, EFFECT_INDEX_0))
                {
                    shield->GetModifier()->m_amount = kShieldAmount;
                }
                m_rec.Note(U(kShield) + " put on the Camel by call: " + HolderOf(target, kShield) + ", absorb set to " +
                           U(kShieldAmount));
                return;
            }
            if (atRead || k != 0)
            {
                return;
            }
            Pet* pet = p->GetPet();
            if (!pet)
            {
                m_rec.Note("he has no pet");
                return;
            }
            m_pet = pet->GetObjectGuid().GetRawValue();
            pet->SetHealth(pet->GetMaxHealth() / 2);
            m_rec.Note("his pet's health set to " + U(pet->GetHealth()) + " of " + U(pet->GetMaxHealth()));
        }

        std::string Own(St const& st) const override
        {
            if (st.steps.size() != kStepCount || st.seen.size() != kStepCount)
            {
                return "BUG(the steps did not run)";
            }
            std::string heals, wanted;
            bool ok = m_pet != 0;
            for (uint32 k = 0; k < st.steps.size(); ++k)
            {
                Seen const& seen = st.seen[k];
                if (k == kHealthStep)
                {
                    heals += "/-";
                    wanted += "/-";
                    continue;
                }
                Hit hit;
                const bool read = HitOf(st, k, hit);
                const std::vector<uint32> logged = PetHeals(k);
                std::string want = "unread";
                if (read)
                {
                    // 15% of what reached the Camel's health: the logged damage (the absorbed part is not in it),
                    // capped at the health it had before the hit, rounded to the nearest point
                    const uint64 base = std::min<uint64>(hit.damage, seen.healthBefore);
                    const uint64 heal = (base * kPercent + 50) / 100;
                    want = U(heal);
                    ok = ok && logged.size() == 1 && logged[0] == heal && heal > 0;
                    if (k == kShieldedStep)
                    {
                        ok = ok && hit.absorb > 0 && hit.damage > 0;
                    }
                    if (k == kKillStep)
                    {
                        ok = ok && hit.damage > seen.healthBefore;
                    }
                }
                else
                {
                    ok = false;
                }
                ok = ok && seen.logRead && seen.crit == st.steps[k].crit;
                std::string got;
                for (size_t i = 0; i < logged.size(); ++i)
                {
                    got += (i ? "+" : "") + U(logged[i]);
                }
                heals += (k ? "/" : "") + (got.empty() ? std::string("none") : got);
                wanted += (k ? "/" : "") + want;
            }
            const std::string value = "heals=" + heals + ",wanted=" + wanted;
            const std::string detail = "wanted one 91394 heal at his pet of 15% of the damage that reached the Camel's "
                                       "health, rounded to the nearest point, for each Frostbolt, Cone of Cold, Ice "
                                       "Lance, Fire Blast and Frost Nova, for an Ice Lance under a shield (the "
                                       "absorbed part left out) and for one that kills (the overkill left out)";
            return ok ? value + "(OK: " + detail + ")" : "BUG(" + value + ": " + detail + ")";
        }

    private:
        static constexpr uint32 kFrostbolt = 116;
        static constexpr uint32 kConeOfCold = 120;
        static constexpr uint32 kIceLance = 30455;
        static constexpr uint32 kFireBlast = 2136;
        static constexpr uint32 kFrostNova = 122;
        static constexpr uint32 kShield = 17;
        static constexpr uint32 kShieldedStep = 5;
        static constexpr uint32 kHealthStep = 6;
        static constexpr uint32 kKillStep = 7;
        static constexpr uint32 kStepCount = 8;
        static constexpr uint32 kLowestPct = 1;
        static constexpr uint32 kHealthEveryMs = 400;
        static constexpr uint32 kShieldAmount = 300;
        static constexpr int32 kShieldMs = 15000;
        static constexpr uint32 kPetHeal = 91394;
        static constexpr uint32 kWaterElemental = 510;
        static constexpr uint64 kPercent = 15;
        static constexpr int32 kSpellPower = 1000;
        static constexpr uint32 kCastEveryMs = 3500;
        static constexpr uint32 kCastReadMs = 3000;

        uint64 m_pet = 0;

        /// What the damage log of a step's own spell at the Camel held.
        struct Hit
        {
            uint32 damage = 0, absorb = 0, overkill = 0;
        };

        /// The damage log of step k's spell at the Camel in its windows, when exactly one is there.
        bool HitOf(St const& st, uint32 k, Hit& hit) const
        {
            uint32 count = 0;
            const std::vector<std::string> windows = StepWindows(k);
            for (size_t w = 0; w < windows.size(); ++w)
            {
                std::vector<Recorder::Seen const*> logs = m_rec.SeenIn(windows[w], SMSG_SPELLNONMELEEDAMAGELOG);
                for (size_t i = 0; i < logs.size(); ++i)
                {
                    Trace::SpellDamageLog log;
                    if (!logs[i]->payload.empty() &&
                        Trace::ReadSpellDamageLog(&logs[i]->payload[0], logs[i]->payload.size(), log) &&
                        log.spell == st.steps[k].spell && log.target == st.target.GetRawValue())
                    {
                        hit.damage = log.damage;
                        hit.absorb = log.absorb;
                        hit.overkill = log.overkill;
                        ++count;
                    }
                }
            }
            return count == 1;
        }

        /// The amounts of the 91394 heal logs at his pet in step k's windows, in order.
        std::vector<uint32> PetHeals(uint32 k) const
        {
            std::vector<uint32> amounts;
            const std::vector<std::string> windows = StepWindows(k);
            for (size_t w = 0; w < windows.size(); ++w)
            {
                std::vector<Recorder::Seen const*> logs = m_rec.SeenIn(windows[w], SMSG_SPELLHEALLOG);
                for (size_t i = 0; i < logs.size(); ++i)
                {
                    Trace::SpellHealLog log;
                    if (!logs[i]->payload.empty() &&
                        Trace::ReadSpellHealLog(&logs[i]->payload[0], logs[i]->payload.size(), log) &&
                        log.spell == kPetHeal && log.target == m_pet)
                    {
                        amounts.push_back(log.heal);
                    }
                }
            }
            return amounts;
        }
    };

    void RegisterMagePermafrostScenarios(Runner& r)
    {
        r.Register(new MageFrostPermafrost());
    }
}
