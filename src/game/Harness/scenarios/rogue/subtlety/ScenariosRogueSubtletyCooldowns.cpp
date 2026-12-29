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

#include "Harness/scenarios/rogue/RogueScenarioHelpers.h"
#include "Harness/StagedWarriorScenario.h"
#include "entities/creature/TemporarySummon.h"
#include "entities/unit/UnitCasting.h"

#include <algorithm>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosRogueSubtletyCooldowns.cpp
 * @brief The scenarios of Preparation (2936), Premeditation (2937) and Cheat Death (2938).
 */

namespace Harness
{
    namespace
    {
        /**
         * S2936 `rogue-preparation`: a level 85 orc rogue of the Subtlety tree with Preparation and a Camel 3 yards
         * ahead. Sprint 2983, Vanish 1856, Evasion 5277, Cold Blood 14177, Shadowstep 36554, Kick 1766, Dismantle 51722
         * and Smoke Bomb 76577 are put on cooldown by call; Preparation; those that are ready, by id (`bare`). The same
         * again with Glyph of Preparation 56819 (`glyph`). Then he casts Kick and Vanish (`cast`: whether each cast
         * goes through).
         *
         * OK at `bare=1856.2983.36554,glyph=1766.1856.2983.36554.51722.76577,cast=yes/yes`; BUG
         * `bare=1856.2983.5277.14177.36554,glyph=1856.2983.5277.14177.36554,cast=no/yes`.
         */
        class RoguePreparation : public RogueProofScenario
        {
        public:
            RoguePreparation() : RogueProofScenario("rogue-preparation", 2936, "roguePreparation") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kSubtlety, { kPreparation });
            }

            std::vector<Step> Steps() const override
            {
                return std::vector<Step>(kSteps, WaitRead(2500, 1000));
            }

            std::vector<uint32> KitSpells() const override
            {
                return { kSprint, kVanish, kEvasion, kColdBlood, kShadowstep, kKick, kDismantle, kSmokeBomb };
            }

            /// The Camel he kicks swings at him.
            bool TakesDamage() const override { return true; }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(kSubtlety, {
// 14185: 26 fields, fnv dfc5dbec
{ 14185, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 56819: 26 fields, fnv c98ba2ab
{ 56819, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 17592186044416 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 2983: 26 fields, fnv 017eb7d4
{ 2983, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 31 }, { "eff0.EffectBasePoints", 70 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1856: 72 fields, fnv 715488a6
{ 1856, { { "eff0.present", 1 }, { "eff0.Effect", 176 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 12 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 18461 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 11327 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 18461: not in Spell.dbc
{ 18461, { { "absent", 1 } } },
// 36554: 49 fields, fnv be3c56fc
{ 36554, { { "eff0.present", 1 }, { "eff0.Effect", 64 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 36563 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 31 }, { "eff1.EffectBasePoints", 70 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 8589935364 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 36563: 72 fields, fnv e8e40191
{ 36563, { { "eff0.present", 1 }, { "eff0.Effect", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 7 }, { "eff0.ImplicitTarget_0", 1 }, { "eff0.ImplicitTarget_1", 65 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 512 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", 30 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 22 }, { "eff2.EffectSpellClassMask.Flags", 256 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 1766: 26 fields, fnv 4daf6710
{ 1766, { { "eff0.present", 1 }, { "eff0.Effect", 68 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 26 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 51722: 72 fields, fnv d1906b0b
{ 51722, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 278 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 254 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 67 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 76577: 49 fields, fnv 88b56b51
{ 76577, { { "eff0.present", 1 }, { "eff0.Effect", 27 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.EffectRadiusIndex_1", 14 }, { "eff0.ImplicitTarget_0", 18 }, { "eff0.ImplicitTarget_1", 88 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 226 }, { "eff1.EffectAuraPeriod", 500 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 5277: 49 fields, fnv 3fe45d2f
{ 5277, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 49 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 185 }, { "eff1.EffectBasePoints", -25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 14177: 49 fields, fnv a8cec49d
{ 14177, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 1127063876665870 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 30 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 3 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 31211: 49 fields, fnv 1ac895a9
{ 31211, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 229 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 1000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectSpellClassMask.Flags", 134217728 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 11327: 72 fields, fnv 82124cb3
{ 11327, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 30 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 16 }, { "eff1.EffectBasePoints", 1000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 129 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 1784: 72 fields, fnv 675dbb43
{ 1784, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 30 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 16 }, { "eff1.EffectBasePoints", 40 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1084227584 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 129 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 98877: 26 fields, fnv fcb99c41
{ 98877, { { "eff0.present", 1 }, { "eff0.Effect", 176 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || !p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (k < 2 && !atRead)
                {
                    if (k == 1)
                    {
                        p->CastSpell(p, kGlyph, true);
                    }
                    reads["cooled"] = CoolAll(*p);
                    ReadyAgain(*p, kPreparation);
                    reads["cast"] = Strike(*p, *p, kPreparation);
                }
                else if (k < 2)
                {
                    (k ? m_glyphed : m_bare) = Ready(*p);
                    reads["glyph"] = Holds(p, kGlyph);
                    m_rec.Note("step " + U(k + 1) + ": Preparation " + RefusalName(int32(Kept(st, k, "cast"))) +
                               ", ready " + (k ? m_glyphed : m_bare));
                }
                else if (!atRead)
                {
                    SetEnergy(*p, 100);
                    SpellCastResult const kick = Strike(*p, *camel, kKick);
                    SpellCastResult const vanish = Strike(*p, *p, kVanish);
                    m_cast = std::string(Word(kick == SPELL_CAST_OK)) + "/" + Word(vanish == SPELL_CAST_OK);
                    m_rec.Note("Kick: " + RefusalName(int32(kick)) + ", Vanish: " + RefusalName(int32(vanish)));
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                if (Kept(st, 0, "cooled") != 8 || Kept(st, 1, "cooled") != 8 || Kept(st, 0, "glyph") != 0 ||
                    Kept(st, 1, "glyph") != 1)
                {
                    return Invalid("the cooldowns or the glyph were not staged");
                }
                if (Kept(st, 0, "cast") != SPELL_CAST_OK || Kept(st, 1, "cast") != SPELL_CAST_OK)
                {
                    return Invalid("Preparation was refused");
                }
                std::string const value = "bare=" + m_bare + ",glyph=" + m_glyphed + ",cast=" + m_cast;
                bool const ok = value == "bare=1856.2983.36554,glyph=1766.1856.2983.36554.51722.76577,cast=yes/yes";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Preparation readies Sprint, Vanish and Shadowstep, with its glyph also Kick, Dismantle and "
                       "Smoke Bomb, and neither Evasion nor Cold Blood)";
            }

        private:
            /// The eight spells, by id.
            static std::vector<uint32> const& Cooled()
            {
                static std::vector<uint32> const spells =
                    { kKick, kVanish, kSprint, kEvasion, kColdBlood, kShadowstep, kDismantle, kSmokeBomb };
                return spells;
            }

            /// Each of the eight spells given its own and its category's cooldown; how many then run.
            static uint32 CoolAll(Player& p)
            {
                for (uint32 spell : Cooled())
                {
                    if (SpellEntry const* info = sSpellStore.LookupEntry(spell))
                    {
                        p.Casting().AddSpellAndCategoryCooldowns(info, 0);
                    }
                }
                uint32 running = 0;
                for (uint32 spell : Cooled())
                {
                    running += p.HasSpellCooldown(spell) ? 1u : 0u;
                }
                return running;
            }

            /// Those of the eight without a cooldown, joined by `.`; `none` for none.
            static std::string Ready(Player const& p)
            {
                std::string ready;
                for (uint32 spell : Cooled())
                {
                    if (!p.HasSpellCooldown(spell))
                    {
                        ready += (ready.empty() ? "" : ".") + std::to_string(spell);
                    }
                }
                return ready.empty() ? "none" : ready;
            }

            static constexpr uint32 kPreparation = 14185;
            static constexpr uint32 kGlyph = 56819;
            static constexpr uint32 kSprint = 2983;
            static constexpr uint32 kEvasion = 5277;
            static constexpr uint32 kColdBlood = 14177;
            static constexpr uint32 kShadowstep = 36554;
            static constexpr uint32 kKick = 1766;
            static constexpr uint32 kDismantle = 51722;
            static constexpr uint32 kSmokeBomb = 76577;
            static constexpr size_t kSteps = 3;

            std::string m_bare;
            std::string m_glyphed;
            std::string m_cast;
        };

        /**
         * S2937 `rogue-premeditation`: a level 85 orc rogue of the Subtlety tree with Premeditation, Shadow Dance and
         * Hemorrhage, and two Camels. In each of four steps he holds no point, enters Shadow Dance and casts
         * Premeditation 14183; the points are read 21 s later. `used`: a Hemorrhage follows. `unused`: nothing follows.
         * `kept`: he has one point on the Camel first. `gone`: Premeditation on the second Camel, which dies and is
         * despawned.
         *
         * OK at `used=3,unused=0,kept=1,gone=0`; BUG `gone=2`.
         */
        class RoguePremeditation : public RogueProofScenario
        {
        public:
            RoguePremeditation() : RogueProofScenario("rogue-premeditation", 2937, "roguePremeditation") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kSubtlety, { kPremeditation, kShadowDance, kHemorrhage });
            }

            std::vector<Step> Steps() const override
            {
                return std::vector<Step>(kSteps, WaitRead(22000, 21000));
            }

            uint32 TargetCount() const override { return 2; }

            /// The Camel he strikes swings at him.
            bool TakesDamage() const override { return true; }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(kSubtlety, {
// 14183: 49 fields, fnv 5e98f00f
{ 14183, { { "eff0.present", 1 }, { "eff0.Effect", 80 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 148 }, { "eff1.EffectBasePoints", 2 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 51713: 49 fields, fnv cab65f78
{ 51713, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 275 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 35323958527872 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 36 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 13 }, { "eff2.EffectSpellClassMask.Flags", 1024 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 16511: 72 fields, fnv fce42816
{ 16511, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 97 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1066443735 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 255 }, { "eff2.EffectBasePoints", 30 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 15 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 31211: 49 fields, fnv 1ac895a9
{ 31211, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 229 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 1000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectSpellClassMask.Flags", 134217728 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps || st.targets.size() < TargetCount() || !Mark(st, k, atRead) || !p)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    reads["points"] = p->GetComboPoints();
                    m_rec.Note("step " + U(k + 1) + ": he held " + U(uint32(Kept(st, k, "given"))) +
                               " combo points, 21 s later " + U(uint32(reads["points"])));
                    return;
                }
                Creature* target = Get(st.targets[k == 3 ? 1 : 0]);
                if (!target)
                {
                    return;
                }
                PlaceTarget(*p, *target, 3.0f);
                p->ClearComboPoints();
                if (k == 2)
                {
                    SetCombo(*p, *target, 1);
                }
                ReadyAgain(*p, kShadowDance);
                reads["dance"] = Strike(*p, *p, kShadowDance);
                ReadyAgain(*p, kPremeditation);
                reads["cast"] = Strike(*p, *target, kPremeditation);
                reads["given"] = p->GetComboPoints();
                if (k == 0)
                {
                    ReadyAgain(*p, kHemorrhage);
                    ArmStrike(*p, Combat::ForcedOutcome::Hit);
                    reads["strike"] = Strike(*p, *target, kHemorrhage);
                    p->Combat().AttackStop();
                }
                else if (k == 3)
                {
                    target->SetHealth(0);
                    target->SetDeathState(JUST_DIED);
                    static_cast<TemporarySummon*>(target)->UnSummon();      // every spawn of the harness is one
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    if (Kept(st, k, "dance") != SPELL_CAST_OK || Kept(st, k, "cast") != SPELL_CAST_OK ||
                        Kept(st, k, "given") != (k == 2 ? 3 : 2))
                    {
                        return Invalid("Shadow Dance or Premeditation was refused or gave no points");
                    }
                }
                if (Kept(st, 0, "strike") != SPELL_CAST_OK)
                {
                    return Invalid("Hemorrhage was refused");
                }
                std::string const value = "used=" + std::to_string(Kept(st, 0, "points")) +
                                          ",unused=" + std::to_string(Kept(st, 1, "points")) +
                                          ",kept=" + std::to_string(Kept(st, 2, "points")) +
                                          ",gone=" + std::to_string(Kept(st, 3, "points"));
                bool const ok = value == "used=3,unused=0,kept=1,gone=0";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "the two points of Premeditation are lost after 20 s unless a later point keeps them, also when "
                       "their target is gone)";
            }

        private:
            static constexpr uint32 kPremeditation = 14183;
            static constexpr uint32 kShadowDance = 51713;
            static constexpr uint32 kHemorrhage = 16511;
            static constexpr size_t kSteps = 4;
        };

        /**
         * S2938 `rogue-cheat-death` (a guard): a level 85 orc rogue of the Subtlety tree with Cheat Death rank 3, his
         * maximum health 100000, and a Camel whose blows are dealt by call, without armour or resilience. At half
         * health a blow of twice his health (`floor`: his health in percent; `shield`: the duration of 45182 in ms) and
         * a blow of 1000: what he loses of it (`taken`) and what Cheating Death absorbs (`absorbed`). After 45182 has ended, whether a
         * second deadly blow at half health would kill him (`again`: asked of the absorbs, not dealt). Then, the wait
         * between two saves cleared, the first deadly blow at 5% health (`low`: his health after it, in percent).
         *
         * OK at `floor=10,shield=3000,taken=200,absorbed=800,again=dead,low=5` on both trees.
         */
        class RogueCheatDeath : public RogueProofScenario
        {
        public:
            RogueCheatDeath() : RogueProofScenario("rogue-cheat-death", 2938, "rogueCheatDeath") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kSubtlety, { kCheatDeath });
            }

            std::vector<Step> Steps() const override
            {
                return { WaitRead(4500, 500), WaitRead(2500, 500) };
            }

            bool TakesDamage() const override { return true; }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(kSubtlety, {
// 31230: 26 fields, fnv 0fd9f2df
{ 31230, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 31231: 26 fields, fnv 1b2f1172
{ 31231, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 45182: 26 fields, fnv eebb7c5d
{ 45182, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", -80 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectSpellClassMask.Flags", 4194304 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 31211: 49 fields, fnv 1ac895a9
{ 31211, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 229 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 1000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectSpellClassMask.Flags", 134217728 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || !p || !camel || atRead)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["max"] = StageMaxHealth(*p, kMaxHealth);
                p->SetHealth(kMaxHealth / 2);
                if (k == 0)
                {
                    StagedWarriorScenario::BlowAt(*camel, *p, kMaxHealth, SPELL_SCHOOL_MASK_NORMAL, true);
                    reads["floor"] = int64(p->GetHealth()) * 100 / kMaxHealth;
                    SpellAuraHolder const* holder = p->Auras().GetSpellAuraHolder(kCheatingDeath);
                    reads["shield"] = holder ? holder->GetAuraMaxDuration() : 0;
                    uint32 const blow = p->Combat().MeleeDamageBonusTaken(camel, kSmallBlow, BASE_ATTACK);
                    StagedWarriorScenario::HitRead const struck =
                        StagedWarriorScenario::BlowAt(*camel, *p, blow, SPELL_SCHOOL_MASK_NORMAL, true);
                    reads["taken"] = struck.lost;
                    reads["absorbed"] = struck.absorbed;
                    m_rec.Note("the deadly blow left " + std::to_string(reads["floor"]) + "%, Cheating Death " +
                               std::to_string(reads["shield"]) + " ms; of a blow of 1000 he lost " +
                               std::to_string(reads["taken"]));
                    return;
                }
                reads["up"] = Holds(p, kCheatingDeath);
                reads["waiting"] = p->HasSpellCooldown(kFollowUp) ? 1 : 0;
                uint32 absorb = 0;
                uint32 resist = 0;
                p->Combat().CalculateDamageAbsorbAndResist(camel, SPELL_SCHOOL_MASK_NORMAL, SPELL_DIRECT_DAMAGE,
                                                           kMaxHealth, &absorb, &resist);
                reads["dead"] = kMaxHealth - absorb - resist >= p->GetHealth() ? 1 : 0;
                p->Casting().RemoveSpellCooldown(kFollowUp, true);
                p->SetHealth(kMaxHealth / 20);
                StagedWarriorScenario::BlowAt(*camel, *p, kMaxHealth, SPELL_SCHOOL_MASK_NORMAL, true);
                reads["low"] = int64(p->GetHealth()) * 100 / kMaxHealth;
                m_rec.Note(std::string("a second deadly blow would ") + (reads["dead"] ? "kill him" : "not kill him") +
                           "; the first one at 5% left " + std::to_string(reads["low"]) + "%");
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 2))
                {
                    return "BUG(a step did not run)";
                }
                if (Kept(st, 0, "max") != kMaxHealth || Kept(st, 1, "max") != kMaxHealth || Kept(st, 1, "up") != 0 ||
                    Kept(st, 1, "waiting") != 1)
                {
                    return Invalid("his health, the end of Cheating Death or the wait of the save did not hold");
                }
                std::string const value = "floor=" + std::to_string(Kept(st, 0, "floor")) +
                                          ",shield=" + std::to_string(Kept(st, 0, "shield")) +
                                          ",taken=" + std::to_string(Kept(st, 0, "taken")) +
                                          ",absorbed=" + std::to_string(Kept(st, 0, "absorbed")) +
                                          ",again=" + (Kept(st, 1, "dead") == 1 ? "dead" : "saved") +
                                          ",low=" + std::to_string(Kept(st, 1, "low"));
                bool const ok = value == "floor=10,shield=3000,taken=200,absorbed=800,again=dead,low=5";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "a deadly blow leaves him 10 percent and 3 s of 80 percent less damage, once in 90 s; below 10 "
                       "percent he keeps what he has)";
            }

        private:
            static constexpr uint32 kCheatDeath = 31230;
            static constexpr uint32 kFollowUp = 31231;
            static constexpr uint32 kCheatingDeath = 45182;
            static constexpr uint32 kMaxHealth = 100000;
            static constexpr uint32 kSmallBlow = 1000;
        };
    }

    void RegisterRogueSubtletyCooldownsScenarios(Runner& r)
    {
        r.Register(new RoguePreparation());
        r.Register(new RoguePremeditation());
        r.Register(new RogueCheatDeath());
    }
}
