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
#include "combat/ThreatManager.h"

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
 * @file ScenariosMageInvisibility.cpp
 * @brief Scenarios mirroring `spells/classes/mage/arcane/Invisibility.cpp`: MageArcanePrismaticCloak (1108),
 * MageInvisibilityGlyphSpeed (1121), MageFireInvisibilityFade (990).
 */

namespace Harness
{
    /**
     * S1108 `mage-arcane-prismatic-cloak`: Prismatic Cloak (54354, rank 3 of 3) on a staged Arcane mage: its -3000 ms
     * on Invisibility's fade (66, 3 s) takes the fade to nothing, so Invisibility makes him invisible at once
     * ("Instantly makes the caster invisible"): the fade's holder, with no time to run, expires at his next update and
     * casts Invisibility (32612). Without the talent the fade runs its 3 s first. Either way 32612 ends when he casts a
     * spell. Staged with Improved Counterspell (11255, rank 1 of 2, an Arcane talent that touches none of these
     * spells), so the stage learns the Arcane tree's spells; Invisibility and Fire Blast (2136) learned through
     * Player::learnSpell, as the stage learns its spells. Once staged, his Offensive State (79684) and Mana Adept
     * (76547) are taken off. Before each cast at the Camel he takes Precision (13843, +6% spell hit), so nothing
     * misses, and the crit aura at -100, so nothing crits. Steps, kEveryMs apart unless named:
     *  1. the fade, cast by him at himself, kFadeEveryMs before the next step, read kReadMs after it;
     *  2. a wait, read after the fade has run out;
     *  3. Fire Blast at the Camel, its cooldown taken off by call first;
     *  4. a wait: right after it, he learns Prismatic Cloak 3 through Player::learnSpell;
     *  5. the fade again, its cooldown taken off by call first;
     *  6. Fire Blast at the Camel, its cooldown taken off by call first.
     * Right after each step acts and at its read, the scenario keeps whether he holds 66 and 32612, and right after it
     * acts the full duration of his 66.
     *
     * `cloak`: `plain=<66><32612> at step 1's read/<66><32612> at step 2's read,acted=<32612 at step 3's read>,
     * cloak=<66><32612> at step 5's read,acted=<32612 at step 6's read>,length=<66's full duration right after step
     * 1>/<right after step 5>`, each digit 1 for held. OK at plain=10/01,acted=0,cloak=01,acted=0,length=3000/0.
     */
    class MageArcanePrismaticCloak : public MageProcScenario
    {
    public:
        MageArcanePrismaticCloak() : MageProcScenario("mage-arcane-prismatic-cloak", 1108, "cloak") {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override { return { { 9166, 0 } }; }
        std::vector<uint32> Spells() const override { return { kFade, kFireBlast }; }
        std::vector<uint32> SpellsLearnedLater() const override { return { kPrismaticCloak }; }
        uint32 CasterAura() const override { return kPrecision; }
        int32 NonCritAuraPoints() const override { return -100; }
        uint32 CastEveryMs() const override { return kEveryMs; }
        uint32 CastReadMs() const override { return kReadMs; }
        uint32 Watched() const override { return kInvisible; }

        void AfterStage(Player& p) override
        {
            for (uint32 spell : { kOffensiveState, kManaAdept })
            {
                const bool held = p.Auras().HasAura(spell);
                p.Auras().RemoveAurasDueToSpell(spell);
                m_rec.Note("his " + U(spell) + (held ? " taken off" : " was not on him"));
            }
            m_rec.Note("his " + U(kPrismaticCloak) + (p.Auras().HasAura(kPrismaticCloak) ? " on him" : " not on him"));
        }

        std::vector<Step> Steps() const override
        {
            Step blast = Cast(kFireBlast, false);
            blast.clearCooldown = true;
            Step fadeAgain = SelfAura(kFade);
            fadeAgain.clearCooldown = true;
            return { SelfAura(kFade, kFadeEveryMs), Wait(kEveryMs), blast, Wait(kEveryMs), fadeAgain, blast };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return {
                // 66: 49 fields, fnv a17ad32c
                { 66, { { "eff0.present", 0 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 23 }, { "eff1.EffectAuraPeriod", 1000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 35009 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 100 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
                { 35009, { { "absent", 1 } } },
                // 32612: 72 fields, fnv c904b48b
                { 32612, { { "eff0.present", 1 }, { "eff0.Effect", 176 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 18 }, { "eff1.EffectBasePoints", 340 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1084227584 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 335 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 54354: 49 fields, fnv c0d8ce3e
                { 54354, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -6 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectSpellClassMask.Flags", 538972160 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -3000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectSpellClassMask.Flags", 1125899906842624 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 2136: 26 fields, fnv 30ec504c
                { 2136, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 23 }, { "eff0.EffectBonusCoefficient", 1054582243 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 9 }, { "eff0.EffectRealPointsPerLevel", 1058642330 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 79684: 26 fields, fnv 8068d7f8
                { 79684, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 79683 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 79683: 26 fields, fnv 0d0f7f9c
                { 79683, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 79808: 26 fields, fnv 0d0f7f9c
                { 79808, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 71761: 26 fields, fnv 6b2bec1a
                { 71761, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 71757 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 71757: 26 fields, fnv 73f2d232
                { 71757, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1468 }, { "eff0.EffectBonusCoefficient", 1073985094 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 273 }, { "eff0.EffectRealPointsPerLevel", 1110704128 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 11255: 26 fields, fnv cb63d629
                { 11255, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 18469 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 18469: 26 fields, fnv 3204750c
                { 18469, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 27 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 13843: 49 fields, fnv c66a1548
                { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 23434: 26 fields, fnv 6bb46cc2
                { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
        }

        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*target*/) override
        {
            if (!atRead && k == kLearnStep)
            {
                p->learnSpell(kPrismaticCloak, false);
                m_rec.Note("he learns " + U(kPrismaticCloak) + (p->HasSpell(kPrismaticCloak) ? " (known, " : " (unknown, ") +
                           (p->Auras().HasAura(kPrismaticCloak) ? "its aura on him)" : "no aura)"));
            }
            std::map<std::string, int64>& reads = st.seen[k].reads;
            const std::string at = atRead ? "" : "act.";
            reads[at + "fade"] = p->Auras().HasAura(kFade) ? 1 : 0;
            reads[at + "invisible"] = p->Auras().HasAura(kInvisible) ? 1 : 0;
            if (!atRead)
            {
                reads["length"] = HolderDuration(p, kFade);
            }
            m_rec.Note(std::string(atRead ? "at the read" : "right after the step acts") + ": " + U(kFade) + " " + HolderOf(p, kFade) +
                       (atRead ? std::string() : ", its full duration " + std::to_string(reads["length"])) + "; " + U(kInvisible) +
                       " " + HolderOf(p, kInvisible));
        }

        std::string Own(St const& st) const override
        {
            if (st.steps.size() != kSteps)
            {
                return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
            }
            const std::string plain = Held(st, kFadeStep) + "/" + Held(st, kAfterFadeStep);
            const std::string actedPlain = Num(Kept(st, kFirstBlast, "invisible"));
            const std::string cloak = Held(st, kCloakStep);
            const std::string actedCloak = Num(Kept(st, kSecondBlast, "invisible"));
            const std::string length = Num(Kept(st, kFadeStep, "length")) + "/" + Num(Kept(st, kCloakStep, "length"));
            const std::string value = "plain=" + plain + ",acted=" + actedPlain + ",cloak=" + cloak + ",acted=" + actedCloak +
                                      ",length=" + length;
            const bool ok = plain == "10/01" && actedPlain == "0" && cloak == "01" && actedCloak == "0" && length == "3000/0";
            return (ok ? "OK(" : "BUG(") + value + "; whether he holds 66 and 32612 at the reads of steps 1, 2 and 5, " +
                   "32612 at the reads of the Fire Blasts, and 66's full duration right after steps 1 and 5; right after " +
                   "step 5: 66 " + Num(Kept(st, kCloakStep, "act.fade")) + ", 32612 " + Num(Kept(st, kCloakStep, "act.invisible")) + ")";
        }

    private:
        static constexpr uint32 kFade = 66;
        static constexpr uint32 kInvisible = 32612;
        static constexpr uint32 kFireBlast = 2136;
        static constexpr uint32 kPrismaticCloak = 54354;
        static constexpr uint32 kPrecision = 13843;
        static constexpr uint32 kOffensiveState = 79684;
        static constexpr uint32 kManaAdept = 76547;
        static constexpr uint32 kEveryMs = 1500;
        static constexpr uint32 kReadMs = 400;
        static constexpr uint32 kFadeEveryMs = 3200;
        static constexpr uint32 kFadeStep = 0;
        static constexpr uint32 kAfterFadeStep = 1;
        static constexpr uint32 kFirstBlast = 2;
        static constexpr uint32 kLearnStep = 3;
        static constexpr uint32 kCloakStep = 4;
        static constexpr uint32 kSecondBlast = 5;
        static constexpr size_t kSteps = 6;

        /// A read ReadOwn kept for step k; -1 when it kept none of that name.
        static int64 Kept(St const& st, uint32 k, char const* name)
        {
            std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
            return i == st.seen[k].reads.end() ? -1 : i->second;
        }

        static std::string Num(int64 v)
        {
            return std::to_string(v);
        }

        /// Whether he held 66 and whether he held 32612 at step k's read, as two digits.
        static std::string Held(St const& st, uint32 k)
        {
            return Num(Kept(st, k, "fade")) + Num(Kept(st, k, "invisible"));
        }
    };

    /**
     * S1121 `mage-invisibility-glyph-speed`: Glyph of Invisibility (56366, GlyphProperties 325) on a staged Arcane
     * mage. The glyph's aura adds 40 through SPELLMOD_EFFECT3 to Invisibility (32612), whose third effect,
     * SEE_WHILE_INVISIBLE, is 0 in the client's data; the client's texts name the speed that amount stands for as
     * Invisibility Speed's (87833: MOD_INCREASE_SPEED at its effect 0 value of 40, with no duration, its restrictions
     * row excluding its caster on the Run Speed Marker, 96223). Staged as 1108 stages him: Improved Counterspell
     * (11255, rank 1 of 2, an Arcane talent that touches none of these spells), so the stage learns the Arcane tree's
     * spells; Invisibility (66) learned, the glyph in a major slot. Once staged, his Offensive State (79684) and Mana
     * Adept (76547) are taken off. Steps (F the time of step 1):
     *  1. Invisibility's fade (66), cast by him at himself, triggered, at F, read at F+3.5 s: its expiry at F+3 s casts
     *     32612 on him;
     *  2. a wait at F+4 s, read kSwingReadMs after it;
     *  3. his 32612 cancelled as the client's right-click does, at F+6 s, read kSwingReadMs after it.
     * Right after each step acts and at its read, the scenario keeps whether he holds 66, 32612 and 87833 and his run
     * speed in hundredths of the base, and notes 32612's effect 2 amount, 87833's effect 0 amount and whether he holds
     * the marker, which no category judges.
     *
     * `invisSpeed`: `up=<32612>,<87833>,<speed>,down=<87833>,<speed>`, each holder 1 when he holds it and 0 when not,
     * the speed his run speed in hundredths of the base: up at step 1's read, down at step 3's. OK at
     * `up=1,1,<100 + B>,down=0,100`, B 87833's effect 0 base points in the spell store (40).
     */
    class MageInvisibilityGlyphSpeed : public MageProcScenario
    {
    public:
        MageInvisibilityGlyphSpeed() : MageProcScenario("mage-invisibility-glyph-speed", 1121, "invisSpeed") {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override { return { { 9166, 0 } }; }
        std::vector<uint32> Spells() const override { return { kFade }; }
        std::vector<uint32> Glyphs() const override { return { kGlyphOfInvisibilitySlot }; }
        uint32 CastReadMs() const override { return kFadeReadMs; }
        uint32 Watched() const override { return kInvisibilitySpeed; }

        void AfterStage(Player& p) override
        {
            for (uint32 spell : { kOffensiveState, kManaAdept })
            {
                const bool held = p.Auras().HasAura(spell);
                p.Auras().RemoveAurasDueToSpell(spell);
                m_rec.Note("his " + U(spell) + (held ? " taken off" : " was not on him"));
            }
            m_rec.Note("his " + U(kGlyphOfInvisibility) + (p.Auras().HasAura(kGlyphOfInvisibility) ? " on him" : " not on him") +
                       "; " + U(kFade) + (p.HasSpell(kFade) ? " known" : " unknown"));
        }

        std::vector<Step> Steps() const override
        {
            return { SelfAura(kFade, kFadeToWaitMs), Wait(kWaitToCancelMs), SelfRemoval(kInvisibility, kEndMs) };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return {
                // 66: 49 fields, fnv a17ad32c
                { 66, { { "eff0.present", 0 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 23 }, { "eff1.EffectAuraPeriod", 1000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 35009 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 100 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
                { 35009, { { "absent", 1 } } },
                // 32612: 72 fields, fnv c904b48b
                { 32612, { { "eff0.present", 1 }, { "eff0.Effect", 176 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 18 }, { "eff1.EffectBasePoints", 340 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1084227584 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 335 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 56366: 26 fields, fnv 5b1b742c
                { 56366, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 23 }, { "eff0.EffectSpellClassMask.Flags", 18014398509481984 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 87833: 26 fields, fnv 8adc3189
                { 87833, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 31 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 96223: 26 fields, fnv ba87eed9
                { 96223, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 79684: 26 fields, fnv 8068d7f8
                { 79684, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 79683 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 79683: 26 fields, fnv 0d0f7f9c
                { 79683, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 79808: 26 fields, fnv 0d0f7f9c
                { 79808, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 71761: 26 fields, fnv 6b2bec1a
                { 71761, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 71757 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 71757: 26 fields, fnv 73f2d232
                { 71757, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1468 }, { "eff0.EffectBonusCoefficient", 1073985094 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 273 }, { "eff0.EffectRealPointsPerLevel", 1110704128 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 11255: 26 fields, fnv cb63d629
                { 11255, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 18469 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 18469: 26 fields, fnv 3204750c
                { 18469, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 27 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 23434: 26 fields, fnv 6bb46cc2
                { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
        }

        /// Right after each step acts (`atRead` false) and at its read: whether he holds 66, 32612 and 87833 and his
        /// run speed in hundredths of the base, kept in Seen::reads under `a_` for the act; noted with 32612's effect 2
        /// amount, 87833's effect 0 amount and the marker's holder.
        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*target*/) override
        {
            const std::string prefix = atRead ? "" : "a_";
            std::map<std::string, int64>& reads = st.seen[k].reads;
            reads[prefix + "fade"] = p->Auras().HasAura(kFade) ? 1 : 0;
            reads[prefix + "invisible"] = p->Auras().HasAura(kInvisibility) ? 1 : 0;
            reads[prefix + "speed"] = p->Auras().HasAura(kInvisibilitySpeed) ? 1 : 0;
            reads[prefix + "run"] = int64(std::lround(p->GetSpeedRate(MOVE_RUN) * 100.0f));
            Aura const* switchAura = p->Auras().GetAura(kInvisibility, EFFECT_INDEX_2);
            Aura const* speedAura = p->Auras().GetAura(kInvisibilitySpeed, EFFECT_INDEX_0);
            char run[64];
            snprintf(run, sizeof(run), "his run speed %.4f of the base", p->GetSpeedRate(MOVE_RUN));
            const std::string switchAmount = switchAura ? std::to_string(switchAura->GetModifier()->m_amount) : "none";
            const std::string speedAmount = speedAura ? std::to_string(speedAura->GetModifier()->m_amount) : "none";
            m_rec.Note(std::string(atRead ? "at the read" : "right after the step acts") + ": " + U(kFade) + " " +
                       HolderOf(p, kFade) + "; " + U(kInvisibility) + " " + HolderOf(p, kInvisibility) +
                       ", its effect 2 at " + switchAmount + "; " + U(kInvisibilitySpeed) + " " +
                       HolderOf(p, kInvisibilitySpeed) + ", its effect 0 at " + speedAmount + "; " + run +
                       "; the marker " + U(kMarker) + " " + HolderOf(p, kMarker) + " (noted, not judged)");
        }

        std::string Own(St const& st) const override
        {
            if (st.steps.size() != kSteps)
            {
                return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
            }
            SpellEntry const* speed = sSpellStore.LookupEntry(kInvisibilitySpeed);
            SpellEffectEntry const* speedEffect = speed ? speed->GetSpellEffect(EFFECT_INDEX_0) : NULL;
            const int64 bonus = speedEffect ? int64(speedEffect->EffectBasePoints) : -1;
            const std::string up = Num(Kept(st, kFadeStep, "invisible")) + "," + Num(Kept(st, kFadeStep, "speed")) +
                                   "," + Num(Kept(st, kFadeStep, "run"));
            const std::string down = Num(Kept(st, kCancelStep, "speed")) + "," + Num(Kept(st, kCancelStep, "run"));
            const std::string value = "up=" + up + ",down=" + down;
            const bool ok = bonus > 0 && up == "1,1," + Num(100 + bonus) && down == "0,100";
            return (ok ? "OK(" : "BUG(") + value + "; whether he holds 32612 and 87833 and his run speed in " +
                   "hundredths of the base at the read after the fade, then whether he holds 87833 and his run speed " +
                   "at the read after 32612 is cancelled; 87833's effect 0 base points in the spell store " +
                   Num(bonus) + ")";
        }

    private:
        static constexpr uint32 kFade = 66;
        static constexpr uint32 kInvisibility = 32612;
        static constexpr uint32 kInvisibilitySpeed = 87833;
        static constexpr uint32 kMarker = 96223;
        static constexpr uint32 kGlyphOfInvisibility = 56366;
        static constexpr uint32 kGlyphOfInvisibilitySlot = 325;
        static constexpr uint32 kOffensiveState = 79684;
        static constexpr uint32 kManaAdept = 76547;
        static constexpr uint32 kFadeReadMs = 3500;         ///< the fade to its read, after its 3 s
        static constexpr uint32 kFadeToWaitMs = 4000;       ///< the fade to the wait
        static constexpr uint32 kWaitToCancelMs = 2000;     ///< the wait to the cancel
        static constexpr uint32 kEndMs = 1000;              ///< the cancel to the end of the record
        static constexpr size_t kSteps = 3;
        static constexpr uint32 kFadeStep = 0;
        static constexpr uint32 kCancelStep = 2;

        /// A read ReadOwn kept for step k; -1 when it kept none of that name.
        static int64 Kept(St const& st, uint32 k, char const* name)
        {
            if (k >= st.seen.size())
            {
                return -1;
            }
            std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
            return i == st.seen[k].reads.end() ? -1 : i->second;
        }

        static std::string Num(int64 v)
        {
            return std::to_string(v);
        }
    };

    /**
     * S990 `mage-fire-invisibility-fade`: Invisibility's fade (66) on a staged Fire mage who has Fire Blast at the Camel
     * on the Camel's threat list. 66 ticks every second for three seconds, each tick taking a tenth of the mage's
     * threat from every list that holds the mage; its expiry casts Invisibility (32612), whose sanctuary effect takes
     * the mage off every list and out of combat. Staged as 983 stages him (Precision before each cast, the crit aura at
     * -100). Steps (T the time of step 2):
     *  1. Fire Blast at the Camel: the mage enters its list;
     *  2. the fade, cast by him at himself, its ticks at T+1, T+2 and T+3 s and its expiry at T+3 s;
     *  3. a wait read at T+1.5 s and 4. a wait read at T+2.5 s, between ticks;
     *  5. a wait read at T+3.5 s, after the expiry, four seconds long so the Camel's evade ends before step 6;
     *  6. Fire Blast again: it removes 32612 and lands, so the mage is on the list once more;
     *  7. the fade again, 8. a wait read at T'+1.5 s, 9. a wait read at T'+2.5 s, 10. the fade cancelled at T'+2.7 s,
     *     before its third tick.
     * At each step's act and read the scenario keeps the mage's threat on the Camel, whether the Camel's list is
     * empty, whether he is in combat and whether he holds 66 and 32612; for each step it also keeps the last
     * SMSG_THREAT_UPDATE value the client was sent for the mage in the step's windows.
     *
     * `fade`: `fade=<t0>,<t1>,<t2>,end=<e>,<empty>,<combat>,<invis>,
     * cancel=<u0>,<u1>,<u2>,<u3>,<fade>,<invis>,<combat>,sent=<s1>,<s2>`;
     * OK when t1 is int(t0 x 0.9) and t2 int(t1 x 0.9), one point either side, e is 0 with the list empty, he out of
     * combat and holding 32612; u1 and u2 follow u0 the same way, u3 (the second fade's own read, after the cancel)
     * equals u2, 66 and 32612 are gone, and he is in combat with the list not empty; the last threat update the client
     * was sent through the first fade's second wait is above 0 and at most t1 + 1, and the last of the whole record is above
     * 0 and at most u1 + 1.
     */
    class MageFireInvisibilityFade : public MageProcScenario
    {
    public:
        MageFireInvisibilityFade() : MageProcScenario("mage-fire-invisibility-fade", 990, "fade") {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override
        {
            return { { 10531, 2 }, { 10523, 1 }, { 10555, 1 } };
        }
        std::vector<uint32> Spells() const override { return { kFade, kFireBlast }; }
        uint32 CasterAura() const override { return kPrecision; }
        int32 NonCritAuraPoints() const override { return -100; }
        uint32 Watched() const override { return kFade; }
        bool ReadsPeriodic() const override { return true; }

        std::vector<Step> Steps() const override
        {
            Step first = Cast(kFireBlast, false);
            first.clearCooldown = true;
            Step second = Cast(kFireBlast, false);
            second.clearCooldown = true;
            Step fade = SelfAura(kFade, 1500);
            Step fadeAgain = SelfAura(kFade, 1500);
            fadeAgain.clearCooldown = true;
            return { first, fade, Wait(1000), Wait(1000), Wait(4000), second, fadeAgain, Wait(1000), Wait(200),
                     SelfRemoval(kFade, kCastEveryMs) };
        }

        /// At each act (`atRead` false) and read: the mage's threat on the Camel (rounded), whether the Camel's list is
        /// empty, whether he is in combat and whether he holds 32612 and 66; kept in Seen::reads under `a_` for the act.
        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
        {
            const std::string prefix = atRead ? "" : "a_";
            std::map<std::string, int64>& reads = st.seen[k].reads;
            reads[prefix + "threat"] = int64(target->Combat().GetThreatManager().getThreat(p) + 0.5f);
            reads[prefix + "empty"] = target->Combat().GetThreatManager().isThreatListEmpty() ? 1 : 0;
            reads[prefix + "combat"] = p->IsInCombat() ? 1 : 0;
            reads[prefix + "invis"] = HolderOf(p, kInvisible) != "none" ? 1 : 0;
            reads[prefix + "fade"] = HolderOf(p, kFade) != "none" ? 1 : 0;
            m_rec.Note(std::string(atRead ? "at the read" : "at the act") + ": his threat on the Camel " + U(reads[prefix + "threat"]) +
                       ", its list " + (reads[prefix + "empty"] ? "empty" : "not empty") + ", he " + (reads[prefix + "combat"] ? "in" : "out of") +
                       " combat, 32612 " + HolderOf(p, kInvisible) + ", 66 " + HolderOf(p, kFade));
        }

        /// What ReadOwn kept under `key` for step k; -1 when unread.
        static int64 Kept(St const& st, uint32 k, char const* key)
        {
            if (k >= st.seen.size())
            {
                return -1;
            }
            std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(key);
            return i == st.seen[k].reads.end() ? -1 : i->second;
        }

        /// Whether `value` is within one point of `expected`.
        static bool Near(int64 value, int64 expected)
        {
            return value >= 0 && value + 1 >= expected && value <= expected + 1;
        }

        std::vector<SpellPrint> Prints() const override
        {
            return {
                // 2136: 26 fields, fnv 30ec504c
                { 2136, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 23 }, { "eff0.EffectBonusCoefficient", 1054582243 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 9 }, { "eff0.EffectRealPointsPerLevel", 1058642330 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 66: 49 fields, fnv a17ad32c
                { 66, { { "eff0.present", 0 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 23 }, { "eff1.EffectAuraPeriod", 1000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 35009 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 100 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
                { 35009, { { "absent", 1 } } },
                // 32612: 72 fields, fnv c904b48b
                { 32612, { { "eff0.present", 1 }, { "eff0.Effect", 176 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 18 }, { "eff1.EffectBasePoints", 340 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1084227584 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 335 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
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
                // 13843: 49 fields, fnv c66a1548
                { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 23434: 26 fields, fnv 6bb46cc2
                { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
        }

        std::string Own(St const& st) const override
        {
            if (st.steps.size() != 10)
            {
                return "BUG(steps)";
            }
            const int64 t0 = Kept(st, kFadeStep, "a_threat");
            const int64 t1 = Kept(st, kFirstWait, "a_threat");
            const int64 t2 = Kept(st, kSecondWait, "a_threat");
            const int64 e = Kept(st, kEndStep, "threat");
            const int64 endEmpty = Kept(st, kEndStep, "empty");
            const int64 endCombat = Kept(st, kEndStep, "combat");
            const int64 endInvis = Kept(st, kEndStep, "invis");
            const int64 u0 = Kept(st, kSecondHit, "threat");
            const int64 u1 = Kept(st, kCancelFirstWait, "a_threat");
            const int64 u2 = Kept(st, kCancelSecondWait, "a_threat");
            const int64 u3 = Kept(st, kFadeAgainStep, "threat");
            const int64 cancelFade = Kept(st, kCancelStep, "fade");
            const int64 cancelInvis = Kept(st, kCancelStep, "invis");
            const int64 cancelCombat = Kept(st, kCancelStep, "combat");
            const int64 cancelEmpty = Kept(st, kCancelStep, "empty");

            int64 sent1 = -1, sent2 = -1;
            for (uint32 k = 0; k <= kSecondWait; ++k)
            {
                sent1 = st.seen[k].threatUpdate >= 0 ? st.seen[k].threatUpdate : sent1;
            }
            for (uint32 k = 0; k < st.seen.size(); ++k)
            {
                sent2 = st.seen[k].threatUpdate >= 0 ? st.seen[k].threatUpdate : sent2;
            }

            const bool fadeOk = t0 > 0 && Near(t1, int64(t0 * 0.9) ) && Near(t2, int64(t1 * 0.9));
            const bool endOk = e == 0 && endEmpty == 1 && endCombat == 0 && endInvis == 1;
            const bool cancelOk = u0 > 0 && Near(u1, int64(u0 * 0.9)) && Near(u2, int64(u1 * 0.9)) && u3 == u2 && cancelFade == 0 &&
                                  cancelInvis == 0 && cancelCombat == 1 && cancelEmpty == 0;
            const bool sentOk = sent1 > 0 && sent1 <= t1 + 1 && sent2 > 0 && sent2 <= u1 + 1;

            Seen const& hit = st.seen[0];
            const std::string value = "fade=" + U(uint64(t0 < 0 ? 0 : t0)) + "," + U(uint64(t1 < 0 ? 0 : t1)) + "," + U(uint64(t2 < 0 ? 0 : t2)) +
                                      ",end=" + U(uint64(e < 0 ? 0 : e)) + "," + U(uint64(endEmpty < 0 ? 0 : endEmpty)) + "," +
                                      U(uint64(endCombat < 0 ? 0 : endCombat)) + "," + U(uint64(endInvis < 0 ? 0 : endInvis)) + ",cancel=" +
                                      U(uint64(u0 < 0 ? 0 : u0)) + "," + U(uint64(u1 < 0 ? 0 : u1)) + "," + U(uint64(u2 < 0 ? 0 : u2)) + "," +
                                      U(uint64(u3 < 0 ? 0 : u3)) + "," + U(uint64(cancelFade < 0 ? 0 : cancelFade)) + "," +
                                      U(uint64(cancelInvis < 0 ? 0 : cancelInvis)) + "," + U(uint64(cancelCombat < 0 ? 0 : cancelCombat)) +
                                      ",sent=" + U(uint64(sent1 < 0 ? 0 : sent1)) + "," + U(uint64(sent2 < 0 ? 0 : sent2));
            char buf[1280];
            snprintf(buf, sizeof(buf),
                     "Fire Blast's hit %s %u and his threat after it %lld; each tick keeps 90%% of what the list held, one point either side "
                     "(fade %s: int(%lld x 0.9) = %lld wanted at the first wait, int(%lld x 0.9) = %lld at the second); after the expiry %lld "
                     "with the list %s, he %s and 32612 %s (%s); the cancelled fade: int(%lld x 0.9) = %lld wanted at the first wait, "
                     "int(%lld x 0.9) = %lld at the second, %lld at the read of the fade it cancels, 66 %s, 32612 %s, he %s, "
                     "the list %s (%s); the last SMSG_THREAT_UPDATE the client was sent by "
                     "the second wait of the first fade carries %lld, wanted at most %lld (%s), "
                     "and by the end of the record %lld, wanted at most %lld (%s)",
                     hit.logRead ? "of" : "unread", hit.amount, (long long)t0, fadeOk ? "OK" : "BUG", (long long)t0, (long long)int64(t0 * 0.9),
                     (long long)t1, (long long)int64(t1 * 0.9), (long long)e, endEmpty == 1 ? "empty" : "not empty",
                     endCombat == 1 ? "in combat" : "out of combat", endInvis == 1 ? "held" : "gone", endOk ? "OK" : "BUG",
                     (long long)u0, (long long)int64(u0 * 0.9), (long long)u1, (long long)int64(u1 * 0.9), (long long)u3,
                     cancelFade == 1 ? "held" : "gone", cancelInvis == 1 ? "held" : "gone", cancelCombat == 1 ? "in combat" : "out of combat",
                     cancelEmpty == 1 ? "empty" : "not empty", cancelOk ? "OK" : "BUG",
                     (long long)sent1, (long long)t1 + 1, (sent1 > 0 && sent1 <= t1 + 1) ? "OK" : "BUG", (long long)sent2, (long long)u1 + 1,
                     (sent2 > 0 && sent2 <= u1 + 1) ? "OK" : "BUG");
            return value + ((fadeOk && endOk && cancelOk && sentOk) ? "(OK: " : "(BUG: ") + buf + ")";
        }

    private:
        static constexpr uint32 kFade = 66;
        static constexpr uint32 kInvisible = 32612;
        static constexpr uint32 kFireBlast = 2136;
        static constexpr uint32 kPrecision = 13843;
        static constexpr uint32 kFadeStep = 1;
        static constexpr uint32 kFirstWait = 2;
        static constexpr uint32 kSecondWait = 3;
        static constexpr uint32 kEndStep = 4;
        static constexpr uint32 kSecondHit = 5;
        static constexpr uint32 kFadeAgainStep = 6;
        static constexpr uint32 kCancelFirstWait = 7;
        static constexpr uint32 kCancelSecondWait = 8;
        static constexpr uint32 kCancelStep = 9;
    };

    void RegisterMageInvisibilityScenarios(Runner& r)
    {
        r.Register(new MageArcanePrismaticCloak());
        r.Register(new MageInvisibilityGlyphSpeed());
        r.Register(new MageFireInvisibilityFade());
    }
}
