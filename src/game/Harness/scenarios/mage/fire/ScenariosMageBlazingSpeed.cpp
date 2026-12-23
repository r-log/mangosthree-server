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
 * @file ScenariosMageBlazingSpeed.cpp
 * @brief Scenarios mirroring `spells/classes/mage/fire/BlazingSpeed.cpp`: MageFireBlazingSpeed (954),
 * MageFireBlazingSpeedDispel (981), MageFireCastPassives (986).
 */

namespace Harness
{
    using namespace MageScenarios;

    /**
     * S954 `mage-fire-blazing-speed`: Blazing Speed (31642, rank 2 of 2) on a staged Fire mage. Its proc-trigger aura
     * procs on the melee and ranged hits he takes, at its 10%, and casts Blazing Speed (31643) on him; the trigger spell
     * its effect names (18350) is absent from the client's data. Staged: Burning Soul 3 and Improved Fire Blast 2 (the
     * five points the second tier asks), then Blazing Speed 2. The Camel swings at him kSwings times.
     *
     * `blazingSpeed`: the swings after which 31643 was cast; OK when each of them hit him and at least one did.
     */
    class MageFireBlazingSpeed : public MageProcScenario
    {
    public:
        MageFireBlazingSpeed() : MageProcScenario("mage-fire-blazing-speed", 954, "blazingSpeed") {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override { return { { 10531, 2 }, { 10523, 1 }, { 10555, 1 } }; }

        std::vector<Step> Steps() const override
        {
            return std::vector<Step>(kSwings, Swing());
        }

        std::vector<SpellPrint> Prints() const override
        {
            return {
                // 31642: 26 fields, fnv bac9b262
                { 31642, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 4194325 }, { "eff0.EffectTriggerSpell", 18350 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                { 18350, { { "absent", 1 } } },
                // 31643: 72 fields, fnv b499aeb8
                { 31643, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 31 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 4194325 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 108 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 7 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 108 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 11 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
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

        uint32 Watched() const override { return 31643; }

        std::string Own(St const& st) const override
        {
            const std::string casts = StepsWhere(st, [&st](uint32 k) { return Triggered(st.seen[k], 31643); });
            const std::string hits = StepsWhere(st, [&st](uint32 k) { return st.seen[k].healthAfter < st.seen[k].healthBefore; });
            bool ok = casts != "none";
            for (uint32 k = 0; k < st.steps.size(); ++k)
            {
                ok = ok && (!Triggered(st.seen[k], 31643) || st.seen[k].healthAfter < st.seen[k].healthBefore);
            }
            const std::string detail = "31643 cast after swings " + casts + "; the swings that hit: " + hits + ")";
            return ok ? casts + "(OK: " + detail : "BUG(" + casts + ": " + detail;
        }

    private:
        static constexpr uint32 kSwings = 30;
    };

    /**
     * S981 `mage-fire-blazing-speed-dispel`: Blazing Speed's snare dispel on a staged Fire mage without Molten Shields,
     * whose text gives the snare removal to the talent: "your Blazing Speed also removes any movement slowing effects
     * when triggered". Steps: his Frostfire Bolt at himself, whose slow he then holds; Blazing Speed at himself, whose
     * snare dispel holds 0.
     *
     * `dispel`: `snare=<kept when Frostfire Bolt's holder is on him at Blazing Speed's read, else gone>`; OK at kept,
     * with the holder on him at the first read and Blazing Speed on him at the second.
     */
    class MageFireBlazingSpeedDispel : public MageMoltenShieldsScenario
    {
    public:
        MageFireBlazingSpeedDispel() : MageMoltenShieldsScenario("mage-fire-blazing-speed-dispel", 981, "dispel") {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override { return FireTalents(); }

        std::vector<Step> Steps() const override
        {
            return { SelfAura(kFrostfireBolt), SelfAura(kBlazingSpeed) };
        }

        std::vector<SpellPrint> Prints() const override { return SharedPrints(std::vector<SpellPrint>()); }
        uint32 Watched() const override { return kFrostfireBolt; }

        std::string Own(St const& st) const override
        {
            if (st.steps.size() != kSteps)
            {
                return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
            }
            const bool slowed = ReadAt(st, kSlowStep, "slow") == 1;
            const bool kept = ReadAt(st, kDispelStep, "slow") == 1;
            const bool sped = ReadAt(st, kDispelStep, "speed") == 1;
            const std::string value = std::string("snare=") + (kept ? "kept" : "gone");
            const std::string detail = U(kFrostfireBolt) + " on him at the first read: " + st.seen[kSlowStep].holder +
                                       "; at " + U(kBlazingSpeed) + "'s read: " + st.seen[kDispelStep].holder + ", " +
                                       U(kBlazingSpeed) + (sped ? " on him" : " not on him") +
                                       "; no Molten Shields, so the snare dispel holds 0";
            return value + (slowed && kept && sped ? "(OK: " : "(BUG: ") + detail + ")";
        }

    private:
        static constexpr size_t kSteps = 2;
        static constexpr uint32 kSlowStep = 0;
        static constexpr uint32 kDispelStep = 1;
    };

    /**
     * S986 `mage-fire-cast-passives`: the Fire passives that change how a cast goes, on a Fire mage staged with
     * FireTalents() (25 points) and Glyph of Fireball (316) in a prime slot; Scorch (2948) and Fire Blast (2136)
     * learned. The stage read notes the glyph's modifier: Fireball's crit +5 from 0. Steps:
     *  1. Scorch: Improved Scorch 2 takes its cost to 0 (the cast's own cost right after it starts, Spell::GetPowerCost,
     *     which Spell::CalculatePowerCost gives with the caster's cost modifiers), and his mana at the read is his
     *     maximum;
     *  2. Scorch while his client's movement word says he moves forward: Firestarter (86914, aura 330 on Scorch) lets it
     *     go;
     *  3. Fireball while moving: refused with SPELL_FAILED_MOVING (Spell::CheckCast, aura 330's exception for Scorch
     *     alone);
     *  4. Fireball, 2.5 s, which the Camel's swing strikes 1.0 s in: Burning Soul 3 cuts the 500 ms pushback by 70% to
     *     150 (SMSG_SPELL_DELAYED);
     *  5. Dragon's Breath (31661): its confuse on the Camel has one proc charge;
     *  6. Fire Blast 1.5 s later: the confuse is on the Camel when the step runs and gone right after the hit;
     *  7.-16. ten swings of the Camel at him: Blazing Speed 2 casts 31643 on him at 10% of the swings that hit.
     *
     * `casts`: `fireballCrit=<the glyph's read>,scorchCost=<cost>,moving=<step 2's spell or none>/<step 3's>,
     * pushback=<the delays of step 4>,dragonsBreath=<gone|kept|absent>,blazingSpeed=<the swings after which 31643 was
     * cast>`; OK when the glyph's read is 5, the cost is 0 with his mana at its maximum, the moving Scorch went and the
     * moving Fireball was refused MOVING, the pushback is 150, the confuse is gone, and every 31643 follows a swing that
     * hit; BUG with the value in the detail otherwise.
     */
    class MageFireCastPassives : public MageFirePassiveScenario
    {
    public:
        MageFireCastPassives() : MageFirePassiveScenario("mage-fire-cast-passives", 986, "casts") {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override { return FireTalents(); }
        std::vector<uint32> Spells() const override { return { kScorch, kFireBlast }; }
        std::vector<uint32> Glyphs() const override { return { 316 }; }
        uint32 Watched() const override { return kDragonsBreath; }
        bool WatchedOnTarget() const override { return true; }

        std::vector<ModifierRead> Modifiers() const override { return { { kFireball, SPELLMOD_CRITICAL_CHANCE, 0.0f } }; }

        std::vector<Step> Steps() const override
        {
            Step movingFireball = MovingCast(kFireball);
            movingFireball.refusal = true;
            std::vector<Step> steps = { Cast(kScorch, false), MovingCast(kScorch), movingFireball, CastStruckAt(kFireball, kSwingAtMs),
                                        AuraCast(kDragonsBreath, kBreathEveryMs), Cast(kFireBlast, false) };
            steps.insert(steps.end(), kSwings, Swing());
            return steps;
        }

        std::vector<SpellPrint> Prints() const override
        {
            return PassivePrints({
                // 2948: 26 fields, fnv a00256b8
                { 2948, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 52 }, { "eff0.EffectBonusCoefficient", 1057165935 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 13 }, { "eff0.EffectRealPointsPerLevel", 1063675494 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 133: 26 fields, fnv 81dba6e7
                { 133, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 13 }, { "eff0.EffectBonusCoefficient", 1067332927 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 9 }, { "eff0.EffectRealPointsPerLevel", 1058642330 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 31661: 49 fields, fnv 00498b1e
                { 31661, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 369 }, { "eff0.EffectBonusCoefficient", 1044750795 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 61 }, { "eff0.EffectRadiusIndex_0", 32 }, { "eff0.EffectRealPointsPerLevel", 1069547520 }, { "eff0.ImplicitTarget_0", 104 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 2 }, { "eff1.EffectRadiusIndex_0", 32 }, { "eff1.ImplicitTarget_0", 104 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 2136: 26 fields, fnv 30ec504c
                { 2136, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 23 }, { "eff0.EffectBonusCoefficient", 1054582243 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 9 }, { "eff0.EffectRealPointsPerLevel", 1058642330 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
        }

        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
        {
            Step const& step = st.steps[k];
            Seen& seen = st.seen[k];
            if (!atRead && step.spell == kScorch && !step.moving)
            {
                Spell const* cast = p->Casting().GetCurrentSpell(CURRENT_GENERIC_SPELL);
                seen.reads["powerCost"] = cast && cast->m_spellInfo->ID == kScorch ? int64(cast->GetPowerCost()) : -1;
                m_rec.Note("the Scorch's own cost right after it starts: " + std::to_string(seen.reads["powerCost"]));
            }
            else if (atRead && step.spell == kScorch && !step.moving)
            {
                seen.reads["mana"] = p->GetPower(POWER_MANA);
                seen.reads["manaMax"] = p->GetMaxPower(POWER_MANA);
            }
            else if (!atRead && step.spell == kFireBlast)
            {
                seen.reads["confuseAfter"] = target->Auras().HasAura(kDragonsBreath) ? 1 : 0;
                m_rec.Note("31661 on the Camel right after the hit: " + HolderOf(target, kDragonsBreath));
            }
        }

        std::string Own(St const& st) const override
        {
            Seen const& scorch = st.seen[kScorchStep];
            const int64 scorchCost = Kept(st, kScorchStep, "powerCost");
            const bool manaKept = Kept(st, kScorchStep, "mana") >= 0 && Kept(st, kScorchStep, "mana") == Kept(st, kScorchStep, "manaMax");
            const std::string movingScorch = st.seen[kMovingScorchStep].logRead ? U(kScorch) : std::string("none");
            const std::string movingFireball = st.seen[kMovingFireballStep].logRead ? U(kFireball) : std::string("none");
            const int32 movingRefusal = CastFailedResult(kMovingFireballStep, kFireball);

            const std::vector<uint32> delays = CastDelays(kStruckStep);
            std::string pushback;
            for (size_t i = 0; i < delays.size(); ++i)
            {
                pushback += (i ? "+" : "") + U(delays[i]);
            }
            Seen const& struck = st.seen[kStruckStep];

            Seen const& fireBlast = st.seen[kFireBlastStep];
            const bool before = !fireBlast.watchedBefore.empty() && fireBlast.watchedBefore != "none";
            const int64 after = Kept(st, kFireBlastStep, "confuseAfter");
            const std::string breath = !before ? "absent" : after == 0 ? "gone" : "kept";

            bool speedOk = true;
            for (uint32 k = kFirstSwingStep; k < st.steps.size(); ++k)
            {
                speedOk = speedOk && (!Triggered(st.seen[k], kBlazingSpeed) || st.seen[k].healthAfter < st.seen[k].healthBefore);
            }
            std::string speed = StepsWhere(st, [&st](uint32 k) { return k >= kFirstSwingStep && Triggered(st.seen[k], kBlazingSpeed); });
            std::replace(speed.begin(), speed.end(), ',', '+');
            const std::string hits = StepsWhere(st, [&st](uint32 k)
            {
                return k >= kFirstSwingStep && st.seen[k].healthAfter < st.seen[k].healthBefore;
            });

            char glyph[32];
            snprintf(glyph, sizeof(glyph), "%.0f", st.modifiers.empty() ? -1.0f : st.modifiers[0]);
            const std::string value = std::string("fireballCrit=") + glyph + ",scorchCost=" + std::to_string(scorchCost) + ",moving=" +
                                      movingScorch + "/" + movingFireball + ",pushback=" + (pushback.empty() ? std::string("none") : pushback) +
                                      ",dragonsBreath=" + breath + ",blazingSpeed=" + speed;
            const bool ok = st.modifiers.size() == 1 && std::fabs(st.modifiers[0] - 5.0f) < 0.01f && scorchCost == 0 && manaKept &&
                            movingScorch == U(kScorch) && movingFireball == "none" && movingRefusal == SPELL_FAILED_MOVING &&
                            pushback == "150" && breath == "gone" && speedOk;
            const std::string detail =
                "Scorch's cost " + std::to_string(scorchCost) + " (" + U(scorch.cost) + " without the cost modifiers), his mana at its read " +
                std::to_string(Kept(st, kScorchStep, "mana")) + "/" +
                std::to_string(Kept(st, kScorchStep, "manaMax")) + "; the moving Fireball's refusal " + CastResultName(movingRefusal) +
                "; the swing during the Fireball took his health " + U(struck.swingHealthBefore) + "->" + U(struck.swingHealthAfter) +
                ", the Fireball " + AmountText(st, kStruckStep) + "; 31661 on the Camel before the Fire Blast: " +
                (fireBlast.watchedBefore.empty() ? std::string("none") : fireBlast.watchedBefore) + "; 31643 after swings " + speed +
                ", the swings that hit " + hits + ")";
            return ok ? value + "(OK: " + detail : "BUG(" + value + ": " + detail;
        }

    private:
        static constexpr uint32 kScorch = 2948;
        static constexpr uint32 kFireball = 133;
        static constexpr uint32 kDragonsBreath = 31661;
        static constexpr uint32 kBlazingSpeed = 31643;
        static constexpr uint32 kSwingAtMs = 1000;
        static constexpr uint32 kBreathEveryMs = 1500;
        static constexpr uint32 kSwings = 10;
        static constexpr uint32 kScorchStep = 0;
        static constexpr uint32 kMovingScorchStep = 1;
        static constexpr uint32 kMovingFireballStep = 2;
        static constexpr uint32 kStruckStep = 3;
        static constexpr uint32 kFireBlastStep = 5;
        static constexpr uint32 kFirstSwingStep = 6;
    };

    void RegisterMageBlazingSpeedScenarios(Runner& r)
    {
        r.Register(new MageFireBlazingSpeed());
        r.Register(new MageFireBlazingSpeedDispel());
        r.Register(new MageFireCastPassives());
    }
}
