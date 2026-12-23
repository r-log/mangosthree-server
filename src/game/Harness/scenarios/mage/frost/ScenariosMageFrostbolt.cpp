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
 * @file ScenariosMageFrostbolt.cpp
 * @brief Scenarios mirroring `spells/classes/mage/frost/Frostbolt.cpp`: MageFrostEarlyFrost (1011),
 * MageFrostEarlyFrostTriggered (1475).
 */

namespace Harness
{
    /**
     * S1011 `mage-frost-early-frost`: Early Frost (talent 9862: 83049 at rank 1, 83050 at rank 2), its lockouts (83162,
     * 83239) and Glyph of Icy Veins (56374) on a staged Frost mage: Early Frost 1, Frostbolt (116), Icy Veins (12472)
     * and the glyph, no haste rating; before his first cast he takes Precision (13843, +6% spell hit), so no Frostbolt
     * misses the level-85 Camel. A Frostbolt cast that begins casts on him the lockout of the rank he knows,
     * unless he holds one; for its 15 s its modifiers (+300 or +600 ms on Frostbolt's cast time and global cooldown)
     * cancel the talent's (-300 or -600). The global cooldown takes its modifiers first; the haste and the 1000..1500
     * ms hold apply only above 1000 ms. Steps, each acting first:
     *  1. Frostbolt, interrupted right after it starts (UnitCasting::InterruptNonMeleeSpells);
     *  2. Frostbolt under the first rank's lockout;
     *  3. a wait past the lockout's end, at which Power Infusion (10060, cast speed +20%) is put on him as PutReadyAura
     *     puts it;
     *  4. Frostbolt at the first rank, hasted;
     *  5. a wait past the lockout's end, at which he learns the talent's second rank (Player::LearnTalent);
     *  6. Frostbolt at the second rank, hasted; 7. Frostbolt under its lockout, hasted;
     *  8. a wait past the lockout's end, at which Power Infusion is taken off him (his cast speed is 1 again);
     *  9. Frostbolt at the second rank; 10. Frostbolt under its lockout;
     * 11. a wait, at which Mind Tremor (8272: a creature's cast slow, aura 65 at -20) and Icy Winds (56716: a
     *     creature's self-buff of +75% damage done that carries aura 65 at -50) with the Camel as their caster, Curse
     *     of Tongues (1714: a player's cast slow, aura 216 at -30) and Power Infusion (aura 65 at +20) are put on him
     *     as PutReadyAura puts them;
     * 12. Icy Veins cast at himself.
     * Right after each Frostbolt starts the scenario keeps his global cooldown of Frostbolt
     * (GlobalCooldownMgr::GetGlobalCooldown) and the lockout he holds, with its time left and its full duration; at the
     * first, again right after the interrupt. Right after step 11 acts and right after Icy Veins is cast it keeps which
     * of the four auras he holds. The cast time is the one SMSG_SPELL_START told the client.
     *
     * `earlyFrost`: `cast=<steps 1,2,4,6,7,9,10> gcd=<the same steps> lockout=<the same steps> interrupt=<the lockout
     * after the interrupt>/<his cast slot> glyph=<8272>/<56716>/<1714>/<10060> after Icy Veins`; a lockout `<id>+` when
     * the step's cast started it (its full time left), `<id>~` when it was there before, `-` for none; the cast slot
     * `empty` or `casting`; each aura `held` or `gone`. OK at `cast=1700,2000,1416,1166,1666,1400,2000
     * gcd=1200,1500,1000,900,1250,900,1500 lockout=83162+,83162~,83162+,83239+,83239~,83239+,83239~
     * interrupt=83162+/empty glyph=gone/gone/gone/held` with the four auras held before Icy Veins. The cast times are
     * 2000 ms less the rank's 300 or 600 (nothing under a lockout), times 100/120 with the haste, truncated; the global
     * cooldowns 1500 ms less the same, hasted and held to 1000..1500 only above 1000, so the second rank's 900 is
     * neither.
     */
    class MageFrostEarlyFrost : public MageProcScenario
    {
    public:
        MageFrostEarlyFrost() : MageProcScenario("mage-frost-early-frost", 1011, "earlyFrost") {}

    protected:
        /// For the scenario that stages him as 1011 does (1475).
        MageFrostEarlyFrost(char const* name, int order, char const* ownCategory)
            : MageProcScenario(name, order, ownCategory) {}

        std::vector<std::pair<uint32, uint32> > Talents() const override { return { { kEarlyFrostTalent, 0 } }; }
        std::vector<uint32> Spells() const override { return { kFrostbolt, kIcyVeins }; }
        std::vector<uint32> SpellsLearnedLater() const override { return { kRankTwo }; }
        std::vector<uint32> Glyphs() const override { return { kGlyphOfIcyVeinsSlot }; }
        uint32 CasterAura() const override { return kPrecision; }

        std::vector<Step> Steps() const override
        {
            Step interrupted = Bolt();
            interrupted.refusal = true;
            return { interrupted, Bolt(), Wait(kPastLockoutMs), Bolt(), Wait(kLongPastLockoutMs), Bolt(), Bolt(),
                     Wait(kPastLockoutMs), Bolt(), Bolt(), Wait(kShortMs), SelfAura(kIcyVeins) };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return {
                // 116: 72 fields, fnv e7ba11a7
                { 116, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 17 }, { "eff1.EffectBonusCoefficient", 1064396915 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 3 }, { "eff1.EffectRealPointsPerLevel", 1056964608 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 118 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                // 83049: 49 fields, fnv bfb2309f
                { 83049, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -300 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 32 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -300 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 21 }, { "eff1.EffectSpellClassMask.Flags", 32 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 83050: 49 fields, fnv 59d245f9
                { 83050, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -600 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 32 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -600 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 21 }, { "eff1.EffectSpellClassMask.Flags", 32 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 83162: 49 fields, fnv d39552c1
                { 83162, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 300 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 32 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 300 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 21 }, { "eff1.EffectSpellClassMask.Flags", 32 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 83239: 49 fields, fnv 63988b55
                { 83239, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 600 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 32 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 600 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 21 }, { "eff1.EffectSpellClassMask.Flags", 32 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 12472: 49 fields, fnv 36653c44
                { 12472, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 65 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 9 }, { "eff1.EffectSpellClassMask.Flags", 2270493210052789 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 56374: 26 fields, fnv 93ec9d0f
                { 56374, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 8796093022208 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 10060: 49 fields, fnv 4b272597
                { 10060, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 65 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 72 }, { "eff1.EffectBasePoints", -20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.EffectMiscValue_1", 1 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 8272: 26 fields, fnv 0908fe30
                { 8272, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 65 }, { "eff0.EffectBasePoints", -20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 56716: 49 fields, fnv 17bca0f0
                { 56716, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 65 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 79 }, { "eff1.EffectBasePoints", 75 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 16 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 1714: 49 fields, fnv 8c2ef312
                { 1714, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 216 }, { "eff0.EffectBasePoints", -30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 75 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 8 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 13843: 49 fields, fnv c66a1548
                { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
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

        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
        {
            if (atRead)
            {
                return;
            }
            std::map<std::string, int64>& reads = st.seen[k].reads;
            if (st.steps[k].spell == kFrostbolt && IsCast(st.steps[k]))
            {
                ReadBolt(reads, "", p);
                if (k == kInterruptStep)
                {
                    p->Casting().InterruptNonMeleeSpells(false);
                    ReadLockout(reads, "after.", p);
                    reads["after.slot"] = p->Casting().GetCurrentSpell(CURRENT_GENERIC_SPELL) ? 1 : 0;
                    m_rec.Note("his cast interrupted: his cast slot " +
                               std::string(reads["after.slot"] ? "casting" : "empty") + "; " +
                               LockoutText(reads, "after."));
                }
            }
            else if (k == kHasteStep)
            {
                PutReadyAura(p, kPowerInfusion, kAuraMs);
                NoteSpeed(p, "Power Infusion put on him");
            }
            else if (k == kLearnStep)
            {
                const bool learnt = p->LearnTalent(kEarlyFrostTalent, 1);
                m_rec.Note(std::string("LearnTalent(") + U(kEarlyFrostTalent) + ", rank index 1) " +
                           (learnt ? "learnt" : "refused") + "; " + U(kRankOne) +
                           (p->Auras().HasAura(kRankOne) ? " on him, " : " not on him, ") + U(kRankTwo) +
                           (p->Auras().HasAura(kRankTwo) ? " on him" : " not on him"));
            }
            else if (k == kUnhasteStep)
            {
                p->Auras().RemoveAurasDueToSpell(kPowerInfusion);
                NoteSpeed(p, "Power Infusion taken off him");
            }
            else if (k == kSlowStep)
            {
                PutReadyAura(p, kMindTremor, kAuraMs, target);
                PutReadyAura(p, kIcyWinds, kAuraMs, target);
                PutReadyAura(p, kCurseOfTongues, kAuraMs, target);
                PutReadyAura(p, kPowerInfusion, kAuraMs);
                ReadSlows(reads, p);
            }
            else if (k == kIcyVeinsStep)
            {
                ReadSlows(reads, p);
                reads["icyVeins"] = p->Auras().HasAura(kIcyVeins) ? 1 : 0;
            }
        }

        std::string Own(St const& st) const override
        {
            if (st.steps.size() != kSteps)
            {
                return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
            }
            std::string cast, gcd, lockout;
            for (uint32 k = 0; k < kSteps; ++k)
            {
                if (st.steps[k].spell != kFrostbolt || !IsCast(st.steps[k]))
                {
                    continue;
                }
                const CastPath path = CastPathOf(k);
                const std::string sep = cast.empty() ? "" : ",";
                cast += sep + (path.start == kFrostbolt ? U(path.castTime) : std::string("?"));
                gcd += sep + std::to_string(Kept(st, k, "gcd"));
                lockout += sep + LockoutWord(st, k, "");
            }
            const int64 slot = Kept(st, kInterruptStep, "after.slot");
            const std::string interrupt = LockoutWord(st, kInterruptStep, "after.") + "/" +
                                          (slot == 0 ? "empty" : slot == 1 ? "casting" : "?");
            const std::string before = SlowsWord(st, kSlowStep);
            const std::string glyph = SlowsWord(st, kIcyVeinsStep);
            const bool ok = cast == "1700,2000,1416,1166,1666,1400,2000" && gcd == "1200,1500,1000,900,1250,900,1500" &&
                            lockout == "83162+,83162~,83162+,83239+,83239~,83239+,83239~" &&
                            interrupt == "83162+/empty" && before == "held/held/held/held" &&
                            glyph == "gone/gone/gone/held" && Kept(st, kIcyVeinsStep, "icyVeins") == 1;
            const std::string value = "cast=" + cast + " gcd=" + gcd + " lockout=" + lockout + " interrupt=" +
                                      interrupt + " glyph=" + glyph;
            const std::string detail = "Mind Tremor, Icy Winds, Curse of Tongues and Power Infusion before Icy Veins " +
                                       before + ", Icy Veins " + (Kept(st, kIcyVeinsStep, "icyVeins") == 1 ? "on him" :
                                       "not on him") + "; each Frostbolt's cast time as SMSG_SPELL_START told it, his "
                                       "global cooldown right after the start, and the lockout then";
            return (ok ? "OK(" : "BUG(") + value + "; " + detail + ")";
        }

    protected:
        static constexpr uint32 kEarlyFrostTalent = 9862;
        static constexpr uint32 kRankOne = 83049;
        static constexpr uint32 kRankTwo = 83050;
        static constexpr uint32 kLockoutOne = 83162;
        static constexpr uint32 kLockoutTwo = 83239;
        static constexpr uint32 kFrostbolt = 116;
        static constexpr uint32 kIcyVeins = 12472;
        static constexpr uint32 kGlyphOfIcyVeinsSlot = 323;
        static constexpr uint32 kPowerInfusion = 10060;
        static constexpr uint32 kMindTremor = 8272;
        static constexpr uint32 kIcyWinds = 56716;
        static constexpr uint32 kCurseOfTongues = 1714;
        static constexpr uint32 kPrecision = 13843;
        static constexpr int32 kAuraMs = 120000;
        static constexpr uint32 kPastLockoutMs = 7500;
        static constexpr uint32 kLongPastLockoutMs = 11500;
        static constexpr uint32 kShortMs = 1000;
        static constexpr uint32 kInterruptStep = 0;
        static constexpr uint32 kHasteStep = 2;
        static constexpr uint32 kLearnStep = 4;
        static constexpr uint32 kUnhasteStep = 7;
        static constexpr uint32 kSlowStep = 10;
        static constexpr uint32 kIcyVeinsStep = 11;
        static constexpr size_t kSteps = 12;

        /// A Frostbolt at the Camel whose crit plays no part in the record.
        static Step Bolt()
        {
            Step step = Cast(kFrostbolt, false);
            step.critAllowed = true;
            return step;
        }

        /// A read ReadOwn kept for step k; -1 when it kept none of that name.
        static int64 Kept(St const& st, uint32 k, std::string const& name)
        {
            std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
            return i == st.seen[k].reads.end() ? -1 : i->second;
        }

        /// The lockout he holds, under `at`: its id (0 for none), its time left and its full duration (-1 for none).
        static void ReadLockout(std::map<std::string, int64>& reads, std::string const& at, Player* p)
        {
            SpellAuraHolder const* one = p->Auras().GetSpellAuraHolder(kLockoutOne);
            SpellAuraHolder const* two = p->Auras().GetSpellAuraHolder(kLockoutTwo);
            SpellAuraHolder const* held = two ? two : one;
            reads[at + "lockout"] = held ? int64(held->GetId()) : 0;
            reads[at + "lockoutLeft"] = held ? int64(held->GetAuraDuration()) : -1;
            reads[at + "lockoutMax"] = held ? int64(held->GetAuraMaxDuration()) : -1;
        }

        /// The lockout kept under `at` as text: its id and time left of its full duration, or none.
        static std::string LockoutText(std::map<std::string, int64>& reads, std::string const& at)
        {
            return reads[at + "lockout"] ? "lockout " + std::to_string(reads[at + "lockout"]) + ", " +
                                               std::to_string(reads[at + "lockoutLeft"]) + " of " +
                                               std::to_string(reads[at + "lockoutMax"]) + " ms left"
                                         : std::string("no lockout");
        }

        /// Step k's lockout kept under `at`: `<id>+` with its full time left, `<id>~` with less, `-` for none.
        static std::string LockoutWord(St const& st, uint32 k, std::string const& at)
        {
            const int64 id = Kept(st, k, at + "lockout");
            if (id <= 0)
            {
                return id < 0 ? "?" : "-";
            }
            return std::to_string(id) + (Kept(st, k, at + "lockoutLeft") == Kept(st, k, at + "lockoutMax") ? "+" : "~");
        }

        /// Right after a Frostbolt starts: his global cooldown of Frostbolt, the cast time of the cast in his cast slot
        /// and the lockout he holds, under `at`.
        void ReadBolt(std::map<std::string, int64>& reads, std::string const& at, Player* p)
        {
            SpellEntry const* bolt = sSpellStore.LookupEntry(kFrostbolt);
            Spell const* cast = p->Casting().GetCurrentSpell(CURRENT_GENERIC_SPELL);
            reads[at + "gcd"] = bolt ? int64(p->GetGlobalCooldownMgr().GetGlobalCooldown(bolt)) : -1;
            reads[at + "castTime"] = cast ? int64(cast->GetCastTime()) : -1;
            ReadLockout(reads, at, p);
            char buf[160];
            snprintf(buf, sizeof(buf), "right after the start: his global cooldown %lld ms, the cast's time %lld ms, "
                     "cast-speed field %.6f, cast-haste field %.6f; ", (long long)reads[at + "gcd"],
                     (long long)reads[at + "castTime"], p->GetFloatValue(UNIT_MOD_CAST_SPEED),
                     p->GetFloatValue(UNIT_MOD_CAST_HASTE));
            m_rec.Note(buf + LockoutText(reads, at) + "; " + U(kRankOne) + (p->Auras().HasAura(kRankOne) ? " on him, " :
                       " not on him, ") + U(kRankTwo) + (p->Auras().HasAura(kRankTwo) ? " on him" : " not on him"));
        }

        /// Notes his two cast fields after `what`.
        void NoteSpeed(Player* p, char const* what)
        {
            char buf[160];
            snprintf(buf, sizeof(buf), "%s: cast-speed field %.6f, cast-haste field %.6f", what,
                     p->GetFloatValue(UNIT_MOD_CAST_SPEED), p->GetFloatValue(UNIT_MOD_CAST_HASTE));
            m_rec.Note(buf);
        }

        /// Which of Mind Tremor, Icy Winds, Curse of Tongues and Power Infusion he holds.
        void ReadSlows(std::map<std::string, int64>& reads, Player* p)
        {
            std::string text;
            for (uint32 spell : { kMindTremor, kIcyWinds, kCurseOfTongues, kPowerInfusion })
            {
                reads[U(spell)] = p->Auras().HasAura(spell) ? 1 : 0;
                text += (text.empty() ? "" : ", ") + U(spell) + (reads[U(spell)] ? " held" : " gone");
            }
            m_rec.Note(text);
        }

        /// Step k's four auras: `held` or `gone` each, in ReadSlows' order.
        static std::string SlowsWord(St const& st, uint32 k)
        {
            std::string word;
            for (uint32 spell : { kMindTremor, kIcyWinds, kCurseOfTongues, kPowerInfusion })
            {
                const int64 held = Kept(st, k, U(spell));
                word += (word.empty() ? "" : "/") + std::string(held < 0 ? "?" : held ? "held" : "gone");
            }
            return word;
        }
    };

    /**
     * S1475 `mage-frost-early-frost-triggered`: Early Frost's lockout on a triggered Frostbolt, staged as 1011 stages
     * him (Early Frost 1, Frostbolt learned, Precision on him before his cast). The claim (frost-mage/pr8-report.md:119):
     * "A triggered Frostbolt starts no lockout (none exists for players in 4.3.4): INFERRED (plan divergence 7)". The
     * cast-start hook that casts the lockout is dispatched inside `if (!m_IsTriggeredSpell)` (SpellCast.cpp:193-215,
     * the hook :204-208; Frostbolt.cpp:55-66), so a triggered cast never reaches it. Steps:
     *  1. a wait, at whose act he casts Frostbolt at the Camel, triggered (Unit::CastSpell with triggered true); right
     *     after it the scenario keeps the lockout he holds (1011's read);
     *  2. Frostbolt at the Camel as a player casts it; right after it starts the scenario keeps the lockout he holds.
     *
     * `earlyFrostTriggered`: `triggered=<the lockout after step 1>,cast=<the lockout after step 2>`, each `<id>+` when it
     * holds its full time, `<id>~` when it holds less, `-` for none. OK at `triggered=-,cast=83162+`: the triggered
     * Frostbolt starts no lockout and the cast that follows it starts the first rank's. A pin (the doc says INFERRED).
     * On master, without the Mage stack's Frostbolt hook, no lockout comes and the record reads `triggered=-,cast=-` (from
     * the code, not run).
     */
    class MageFrostEarlyFrostTriggered : public MageFrostEarlyFrost
    {
    public:
        MageFrostEarlyFrostTriggered()
            : MageFrostEarlyFrost("mage-frost-early-frost-triggered", 1475, "earlyFrostTriggered") {}

    protected:
        std::vector<uint32> Spells() const override { return { kFrostbolt }; }
        std::vector<uint32> SpellsLearnedLater() const override { return std::vector<uint32>(); }
        std::vector<uint32> Glyphs() const override { return std::vector<uint32>(); }

        std::vector<Step> Steps() const override
        {
            return { Wait(kShortMs), Bolt() };
        }

        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
        {
            if (atRead)
            {
                return;
            }
            std::map<std::string, int64>& reads = st.seen[k].reads;
            if (k == kTriggeredStep)
            {
                p->CastSpell(target, kFrostbolt, true);
                ReadLockout(reads, "", p);
                m_rec.Note("a Frostbolt cast at the Camel, triggered; " + LockoutText(reads, ""));
            }
            else
            {
                ReadBolt(reads, "", p);
            }
        }

        std::string Own(St const& st) const override
        {
            if (st.steps.size() != kTwoSteps || st.seen.size() != kTwoSteps)
            {
                return "BUG(the steps did not run)";
            }
            const std::string triggered = LockoutWord(st, kTriggeredStep, "");
            const std::string cast = LockoutWord(st, kCastStep, "");
            const std::string value = "triggered=" + triggered + ",cast=" + cast;
            const bool ok = triggered == "-" && cast == "83162+";
            const std::string detail = "wanted no lockout right after the triggered Frostbolt and the first rank's, "
                                       "with its full time, right after the cast that began as a player's)";
            return ok ? value + "(OK: " + detail : "BUG(" + value + ": " + detail;
        }

    private:
        static constexpr uint32 kTriggeredStep = 0;
        static constexpr uint32 kCastStep = 1;
        static constexpr size_t kTwoSteps = 2;
    };

    void RegisterMageFrostboltScenarios(Runner& r)
    {
        r.Register(new MageFrostEarlyFrost());
        r.Register(new MageFrostEarlyFrostTriggered());
    }
}
