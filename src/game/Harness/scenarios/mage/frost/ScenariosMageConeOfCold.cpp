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
 * @file ScenariosMageConeOfCold.cpp
 * @brief Scenarios mirroring `spells/classes/mage/frost/ConeOfCold.cpp`: MageFrostImprovedConeOfCold (1014).
 */

namespace Harness
{
    /**
     * S1014 `mage-frost-improved-coc`: Improved Cone of Cold's freeze (83302), for a staged Frost mage: Piercing Ice
     * 3 and Shatter 2, then Improved Cone of Cold 2 (12489); Cone of Cold (120) and Ice Lance (30455) learned,
     * kSpellPower spell power; before each cast he takes Precision (13843, +6% spell hit), so no cast misses. Camel 1
     * stands ten yards in front of him and three more inside the cone (ExtraTargets): Camel 2 seven and Camel 3 five
     * yards ahead on the line to Camel 1, and Camel 4, a Lava Hound (1) (32553) at its template's level 82, eight
     * yards ahead and a yard aside: a creature of the world database that runs no AI, binds no script and whose
     * template is immune to roots (MechanicImmuneMask 0x268B3A5D holds 0x40) and not to snares. Steps, kCastEveryMs
     * apart, none of which may crit: Ice Lance at Camel 1; Cone of Cold; a wait at whose act a Fingers of Frost charge
     * (44544) is put on him as a cast leaves it; Ice Lance at Camel 1; two waits, the second past the freeze's four
     * seconds.
     *
     * `freeze`: `rooted=<the Camels holding his 83302 at Cone of Cold's act>,frozen=<the Camels in the frozen state
     * then>,immune=<the Camels named immune by an SMSG_SPELLLOGMISS of his 83302 in Cone of Cold's windows>,
     * duration=<Camel 1's 83302 full duration>,lance=<Camel 1's state when the second Ice Lance was cast: frozen,
     * fingers when he held 44544 and it was not frozen, else plain>,charge=<his 44544 after that Ice Lance>,
     * ratio=<that Ice Lance's damage over the first's, in hundredths>,after=<the Camels holding his 83302 at the last
     * wait's act>`. OK at `rooted=1+2+3,frozen=1+2+3,immune=4,duration=4000,lance=frozen,charge=none,after=none` with a
     * ratio above 200: each Camel the cone hits freezes itself for the caster for four seconds, but the one immune to
     * roots, which shows Immune instead, the freeze is the frozen state, and an Ice Lance with a charge at a frozen
     * Camel deals more than twice a plain one and spends the charge.
     */
    class MageFrostImprovedConeOfCold : public MageProcScenario
    {
    public:
        MageFrostImprovedConeOfCold() : MageProcScenario("mage-frost-improved-coc", 1014, "freeze") {}

    protected:
        MageFrostImprovedConeOfCold(char const* name, uint32 order) : MageProcScenario(name, order, "freeze") {}

        std::vector<std::pair<uint32, uint32> > Talents() const override
        {
            return { { 11157, 2 }, { 11158, 1 }, { 11325, 1 } };
        }
        std::vector<uint32> Spells() const override { return { kConeOfCold, kIceLance }; }
        int32 SpellPower() const override { return kSpellPower; }
        uint32 CasterAura() const override { return kPrecision; }
        std::vector<std::pair<float, float> > ExtraTargets() const override
        {
            return { { -3.0f, 0.5f }, { -5.0f, -0.5f }, { -2.0f, -1.0f } };
        }
        std::pair<uint32, uint32> ExtraTarget(size_t camel) const override
        {
            return camel == kHoundExtra ? std::make_pair(kLavaHound, kLavaHoundLevel) :
                   std::make_pair(TargetEntry(), TargetLevel());
        }
        uint32 CastEveryMs() const override { return kCastEveryMs; }
        uint32 CastReadMs() const override { return kCastReadMs; }
        int32 NonCritAuraPoints() const override { return -100; }
        uint32 Watched() const override { return kFingersOfFrost; }
        bool NotesBeforeStep() const override { return true; }

        std::vector<Step> Steps() const override
        {
            return { Cast(kIceLance, false), Cast(kConeOfCold, false), Wait(300), Cast(kIceLance, false), Wait(1500),
                     Wait(300) };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return {
                // 120: 72 fields, fnv 491702bc
                { 120, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -60 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.EffectRadiusIndex_0", 32 }, { "eff0.ImplicitTarget_0", 104 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 97 }, { "eff1.EffectBonusCoefficient", 1046160081 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 11 }, { "eff1.EffectRadiusIndex_0", 32 }, { "eff1.EffectRealPointsPerLevel", 1061997773 }, { "eff1.ImplicitTarget_0", 104 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 118 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.EffectRadiusIndex_0", 32 }, { "eff2.ImplicitTarget_0", 104 }, { "eff2.EffectIndex", 2 } } },
                // 30455: 49 fields, fnv c88f610e
                { 30455, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 160 }, { "eff0.EffectBonusCoefficient", 1052870967 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 27 }, { "eff0.EffectRealPointsPerLevel", 1078774989 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 12489: 26 fields, fnv 24d98121
                { 12489, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 512 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 83302: 26 fields, fnv c1d55c6d
                { 83302, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 26 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 44544: 26 fields, fnv 65bc81c5
                { 44544, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 262 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.EffectSpellClassMask.Flags", 4503599627370496 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 13843: 49 fields, fnv c66a1548
                { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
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

        /// Cone of Cold's act and the last wait's: the Camels holding his freeze, and at the first the Camels frozen
        /// and Camel 1's freeze's full duration. The first wait's act: a Fingers of Frost charge on him.
        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*target*/) override
        {
            if (atRead)
            {
                return;
            }
            Seen& seen = st.seen[k];
            if (k == kConeStep || k == kLastStep)
            {
                int64 rooted = 0, frozen = 0;
                std::string text;
                for (uint32 camel = 0; camel < st.targets.size(); ++camel)
                {
                    Creature* unit = Get(st.targets[camel]);
                    SpellAuraHolder* freeze = unit ? unit->Auras().GetSpellAuraHolder(kFreeze, st.player) : NULL;
                    rooted |= freeze ? int64(1) << camel : 0;
                    frozen |= unit && unit->Auras().IsFrozen() ? int64(1) << camel : 0;
                    if (camel == 0)
                    {
                        seen.reads["duration"] = freeze ? int64(freeze->GetAuraMaxDuration()) : 0;
                    }
                    text += (camel ? "; " : "") + std::string("Camel ") + U(camel + 1) +
                            (freeze ? " holds it" : " not") + (unit && unit->Auras().IsFrozen() ? ", frozen" : "");
                }
                seen.reads["rooted"] = rooted;
                seen.reads["frozen"] = frozen;
                m_rec.Note("his 83302 on each Camel: " + text);
            }
            else if (k == kChargeStep)
            {
                PutReadyAura(p, kFingersOfFrost, kChargeMs);
                m_rec.Note(std::string("a Fingers of Frost charge put on him: ") + HolderOf(p, kFingersOfFrost));
            }
        }

        std::string Own(St const& st) const override
        {
            if (st.steps.size() != 6 || st.seen.size() != 6)
            {
                return "BUG(the steps did not run)";
            }
            Seen const& plainLance = st.seen[0];
            Seen const& lance = st.seen[kLanceStep];
            const bool fingers = !lance.targetFrozen && lance.watchedBefore != "none" && !lance.watchedBefore.empty();
            const std::string state = lance.targetFrozen ? "frozen" : fingers ? "fingers" : "plain";
            const uint64 ratio = plainLance.logRead && lance.logRead && plainLance.amount ?
                                 uint64(lance.amount) * 100 / plainLance.amount : 0;
            const std::string immune = ImmuneShown(st, kConeStep);
            const std::string value = "rooted=" + Camels(Kept(st, kConeStep, "rooted")) + ",frozen=" +
                                      Camels(Kept(st, kConeStep, "frozen")) + ",immune=" + immune + ",duration=" +
                                      std::to_string(Kept(st, kConeStep, "duration")) + ",lance=" + state + ",charge=" +
                                      (lance.holder.empty() ? std::string("unread") : lance.holder) + ",ratio=" +
                                      U(ratio) + ",after=" + Camels(Kept(st, kLastStep, "rooted"));
            const bool ok = Camels(Kept(st, kConeStep, "rooted")) == "1+2+3" &&
                            Camels(Kept(st, kConeStep, "frozen")) == "1+2+3" && immune == "4" &&
                            Kept(st, kConeStep, "duration") == kFreezeMs && state == "frozen" &&
                            lance.holder == "none" && !plainLance.crit && !lance.crit && ratio > 200 &&
                            Camels(Kept(st, kLastStep, "rooted")) == "none";
            const std::string detail = "wanted each Camel the cone hits frozen by his 83302 for 4000 ms but the "
                                       "root-immune Camel 4, shown Immune once and not frozen, the Ice Lance with a "
                                       "charge at frozen Camel 1 above twice the plain one with the charge spent, and "
                                       "no freeze left past its time)";
            return ok ? value + "(OK: " + detail : "BUG(" + value + ": " + detail;
        }

    private:
        static constexpr uint32 kConeOfCold = 120;
        static constexpr uint32 kIceLance = 30455;
        static constexpr uint32 kFreeze = 83302;
        static constexpr uint32 kFingersOfFrost = 44544;
        static constexpr uint32 kPrecision = 13843;
        static constexpr uint32 kLavaHound = 32553;
        static constexpr uint32 kLavaHoundLevel = 82;
        static constexpr size_t kHoundExtra = 2;
        static constexpr int32 kSpellPower = 1000;
        static constexpr uint32 kCastEveryMs = 1600;
        static constexpr uint32 kCastReadMs = 1200;
        static constexpr int32 kChargeMs = 15000;
        static constexpr int64 kFreezeMs = 4000;
        static constexpr uint32 kConeStep = 1;
        static constexpr uint32 kChargeStep = 2;
        static constexpr uint32 kLanceStep = 3;
        static constexpr uint32 kLastStep = 5;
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

        /// The Camels of a read's mask, `+`-joined from 1; `none` for none, `unread` when the step kept none.
        static std::string Camels(int64 mask)
        {
            if (mask == kNone)
            {
                return "unread";
            }
            std::string out;
            for (uint32 camel = 0; camel < 64; ++camel)
            {
                if (mask & (int64(1) << camel))
                {
                    out += (out.empty() ? "" : "+") + U(camel + 1);
                }
            }
            return out.empty() ? std::string("none") : out;
        }

        /// The Camels named immune by the SMSG_SPELLLOGMISS packets of his 83302 in step k's windows, one per name in
        /// Camel order (the order in the packet says nothing), `+`-joined from 1; `none` for none. Each packet is read
        /// as BuildSpellMissPacket writes it: the spell, the caster's raw guid, a flag byte, the count, then each
        /// unit's raw guid and its miss condition.
        std::string ImmuneShown(St const& st, uint32 k) const
        {
            std::vector<uint32> named;
            const std::vector<std::string> windows = StepWindows(k);
            for (size_t w = 0; w < windows.size(); ++w)
            {
                std::vector<Recorder::Seen const*> misses = m_rec.SeenIn(windows[w], SMSG_SPELLLOGMISS);
                for (size_t i = 0; i < misses.size(); ++i)
                {
                    std::vector<uint8> const& bytes = misses[i]->payload;
                    if (bytes.size() < 17 || LittleEndian(bytes, 0, 4) != kFreeze ||
                        LittleEndian(bytes, 4, 8) != st.player.GetRawValue())
                    {
                        continue;
                    }
                    const uint64 count = LittleEndian(bytes, 13, 4);
                    for (uint64 n = 0; n < count && 17 + (n + 1) * 9 <= bytes.size(); ++n)
                    {
                        const uint64 unit = LittleEndian(bytes, size_t(17 + n * 9), 8);
                        const uint8 condition = bytes[size_t(17 + n * 9 + 8)];
                        for (uint32 camel = 0; camel < st.targets.size(); ++camel)
                        {
                            if (condition == uint8(SPELL_MISS_IMMUNE) && st.targets[camel].GetRawValue() == unit)
                            {
                                named.push_back(camel + 1);
                            }
                        }
                    }
                }
            }
            std::sort(named.begin(), named.end());
            std::string out;
            for (size_t i = 0; i < named.size(); ++i)
            {
                out += (out.empty() ? "" : "+") + U(named[i]);
            }
            return out.empty() ? std::string("none") : out;
        }

        /// `width` bytes of `bytes` from `at`, little-endian.
        static uint64 LittleEndian(std::vector<uint8> const& bytes, size_t at, size_t width)
        {
            uint64 value = 0;
            for (size_t i = 0; i < width; ++i)
            {
                value |= uint64(bytes[at + i]) << (8 * i);
            }
            return value;
        }
    };

    /**
     * S3384 `mage-frost-improved-coc-state-immune`: S1014 with Camel 2 immune to the root state (aura 26) as well as
     * Camel 4 to the root mechanic. OK at `rooted=1+3` and `immune=2+4`: Camel 2 shows Immune and holds no freeze.
     */
    class MageFrostImprovedConeOfColdStateImmune : public MageFrostImprovedConeOfCold
    {
    public:
        MageFrostImprovedConeOfColdStateImmune() : MageFrostImprovedConeOfCold("mage-frost-improved-coc-state-immune", 3384) {}

    protected:
        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
        {
            if (k == 0 && !atRead && st.targets.size() > 1)
            {
                if (Creature* camel = Get(st.targets[1]))
                {
                    camel->Auras().ApplySpellImmune(0, IMMUNITY_STATE, SPELL_AURA_MOD_ROOT, true);
                    m_rec.Note("Camel 2 made immune to the root state");
                }
            }
            MageFrostImprovedConeOfCold::ReadOwn(st, k, atRead, p, target);
        }

        std::string Own(St const& st) const override
        {
            // S1014 words its own reads `BUG(<value>: ...` here; the value alone is judged again.
            std::string value = MageFrostImprovedConeOfCold::Own(st);
            if (value.compare(0, 4, "BUG(") == 0)
            {
                value = value.substr(4, value.find(": ") - 4);
            }
            bool const ok = value.find("rooted=1+3,") != std::string::npos && value.find("immune=2+4,") != std::string::npos;
            return (ok ? "OK(" : "BUG(") + value + ")";
        }
    };

    void RegisterMageConeOfColdScenarios(Runner& r)
    {
        r.Register(new MageFrostImprovedConeOfCold());
        r.Register(new MageFrostImprovedConeOfColdStateImmune());
    }
}
