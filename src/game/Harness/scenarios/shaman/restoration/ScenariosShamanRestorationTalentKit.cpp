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

#include "Harness/scenarios/shaman/ShamanScenarioHelpers.h"
#include "data/world/ObjectMgr.h"
#include "entities/player/PlayerRegistry.h"
#include "spells/pipeline/Spell.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iterator>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanRestorationTalentKit.cpp
 * @brief The Restoration talent kit (1750): Tidal Focus, Spark of Life, Nature's Swiftness, Purification under haste, Meditation,
 * Earth Shield's single holder, Soothing Rains on Healing Rain, and Cleansing Waters' cost, each judged against the client's numbers by
 * the logs of his casts, the packets that tell their casting times and the engine's own reckoning of what he holds.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of what the talent kit stages, casts and triggers, as prints.py writes them from the client data: Tidal Focus
        /// rank 3 (16215), Spark of Life rank 3 (84848), Nature's Swiftness (16188), Improved Cleanse Spirit (77130), Cleansing Waters
        /// rank 2 (86962) with the heal it casts (86958), Healing Wave (331), Healing Surge (8004), Greater Healing Wave (77472), Riptide
        /// (61295), Healing Rain (73920) with its heal (73921), Earth Shield (974) with its heal (379) and Cleanse Spirit (51886). Soothing
        /// Rains rank 2 (16205), Healing Stream Totem (5394) and its three come from the totem table, the stage's holders from the base.
        std::vector<SpellPrint> const& RestorationKitPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 16215: 26 fields, fnv eea12311
                { 16215, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 4398046511552 }, { "eff0.EffectSpellClassMask.Flags2", 1114128 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 84848: 49 fields, fnv 03fb1a31
                { 84848, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 118 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 136 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 8 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 16188: 26 fields, fnv 12c6ceaa
                { 16188, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 140737488357827 }, { "eff0.EffectSpellClassMask.Flags2", 1114240 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 77130: 26 fields, fnv 218baab6
                { 77130, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 12 }, { "eff0.EffectSpellClassMask.Flags", 34359738368 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 86962: 49 fields, fnv 5a0ddb6c
                { 86962, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 479 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 41 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", -40 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 14 }, { "eff1.EffectSpellClassMask.Flags", 34359738368 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 86958: 26 fields, fnv 78c0d0d1
                { 86958, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 479 }, { "eff0.EffectBonusCoefficient", 1049649742 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 41 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 331: 26 fields, fnv aa4b5bdb
                { 331, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 33 }, { "eff0.EffectBonusCoefficient", 1050320830 }, { "eff0.EffectChainAmplitude", 1045220557 }, { "eff0.EffectDieSides", 11 }, { "eff0.EffectRealPointsPerLevel", 1060320051 }, { "eff0.ImplicitTarget_0", 45 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 8004: 26 fields, fnv a93c29ef
                { 8004, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 161 }, { "eff0.EffectBonusCoefficient", 1056394183 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 25 }, { "eff0.EffectRealPointsPerLevel", 1071225242 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 77472: 26 fields, fnv 15b43baa
                { 77472, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 33 }, { "eff0.EffectBonusCoefficient", 1064799568 }, { "eff0.EffectChainAmplitude", 1045220557 }, { "eff0.EffectDieSides", 11 }, { "eff0.EffectRealPointsPerLevel", 1060320051 }, { "eff0.ImplicitTarget_0", 45 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 61295: 72 fields, fnv 2851010d
                { 61295, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 638 }, { "eff0.EffectBonusCoefficient", 1047770694 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 53 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 8 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectBasePoints", 133 }, { "eff1.EffectBonusCoefficient", 1038509670 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 25 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
                // 73920: 49 fields, fnv 351054fa
                { 73920, { { "eff0.present", 1 }, { "eff0.Effect", 27 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.ImplicitTarget_0", 87 }, { "eff0.ImplicitTarget_1", 88 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 226 }, { "eff1.EffectAuraPeriod", 2000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 73921: 26 fields, fnv 3ff05ca7
                { 73921, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 1826 }, { "eff0.EffectBonusCoefficient", 1033610723 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 347 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.ImplicitTarget_0", 87 }, { "eff0.ImplicitTarget_1", 31 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 974: 49 fields, fnv cc4e5d79
                { 974, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 150 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 149 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.EffectMiscValue_1", 15 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 379: 26 fields, fnv 9f4b84ba
                { 379, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 51886: 49 fields, fnv 92d0af8b
                { 51886, { { "eff0.present", 1 }, { "eff0.Effect", 38 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 38 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1750 `shaman-restoration-talent-kit`: the Restoration stage at 3000 spell power with a haste rating of 432 (3.373 percent at
         * 128.057 rating a percent at level 85) and the stage's mastery rating, with two talents taught: Tidal Focus rank 3 (593, first, so
         * the tree is his primary one: it teaches the mastery 77226 and the primary spells 974, 16213 and 95862) and Spark of Life rank 3
         * (11177), six points, all of the tree's first tier. The four talents past the first tiers are put on by call, as Player::LearnTalent
         * asks the tree for five points a tier for the tier above (PlayerTalent.cpp:164): Nature's Swiftness (591, learned as the spell
         * 16188), Soothing Rains rank 2 (588: 16205), Improved Cleanse Spirit (2084: 77130) and Cleansing Waters rank 2 (11435: 86962),
         * the three passives put on him with PutAura as their caster and printed. A level 85 human mage friend A stands 39 yards from him on
         * his +y side and a second one B 20 yards, both in his group, each at half health before every act, except that he and A are at full health in the
         * three acts whose bands are judged (Healing Wave at himself, Healing Wave at A, Healing Rain at A): Deep Healing then reads 1 both
         * when the band is read and when the heal lands, and regeneration cannot move a full unit (these are direct heals, Effect 10: Spell::
         * EffectHeal has no full-health return, and the area picks an ally at full health as any other). Eleven steps, each acting at its start; a cast lands in its step's wait and is read there (the heal logs of
         * its step's windows, the packets that tell its casting time), what an act made is read at the step's read or in the act after it:
         *  0. the stage (1.5 s): the costs, Meditation's two fields, the holders and his cast speed read;
         *  1. Healing Wave at himself (3.3 s);
         *  2. Healing Wave at A (3.3 s);
         *  3. Healing Surge at A (2.5 s);
         *  4. Nature's Swiftness cast at himself, the casting time of Greater Healing Wave read before it (1.2 s);
         *  5. the casting time read again, Greater Healing Wave at A (3.3 s);
         *  6. Earth Shield at A (2.5 s);
         *  7. Earth Shield at B (2.5 s);
         *  8. Healing Rain cast at a point 45 yards from him (2.5 s);
         *  9. Healing Rain cast at A's place, 39 yards from him, the heal's band read with Soothing Rains and without it (6.5 s: the
         *     cast takes 1.9 s, and the rain's first heal comes with it);
         * 10. the group left (1 s).
         *
         * He is out of combat in every step (nothing strikes him and every heal is on a friend or on himself), so no step changes his
         * combat state, and Meditation's two fields are read together in one act. Every cast is made as the cast handler makes it. Every
         * amount is the engine's own reckoning at the target, as 1738 reads it (UnitCombat::SpellHealingBonusDone through BandOf, then
         * UnitCombat::SpellHealingBonusTaken at the target for a heal on himself) and a talent's share of it is proved apart: the band is read
         * again with the talent's aura off him, which is put back before the cast, and the two bands are compared by the client's
         * percent. A heal is in its band within three points and a third of a percent (WithinBand). A cost is the engine's, with his cost
         * modifiers (CostEngineOf), against the spell's percent of his base mana through the client's talent percent.
         *
         * Eight keys (`restorationTalentKit=<ok|off>,keys=<n>/8,off=<the keys that failed joined by +, or ->`; OK when all hold):
         *  tidalFocus: Healing Wave's cost reads 9 percent of his base mana raised by Tidal Focus's -6: x 0.94 (16215), and not the
         *    unmodified 9 percent;
         *  spark: Healing Wave on himself is one non-critical log in the band the engine gives with the heal taken at himself, which is
         *    the plain band x 1.06 (84848's done percent, misc 8) x 1.15 (its taken percent, misc 127); on A one log in the band x 1.06;
         *  swiftness: Nature's Swiftness (16188) leaves one charge, Greater Healing Wave's casting time reads the hasted 2500 before it
         *    and 0 after it, and the cast Greater Healing Wave tells casttime 0 in its start packet (16188: -100 on the casting time);
         *  purification: Healing Surge tells casttime 1500 / 1.03373 = 1451 ms in its start packet, and Healing Wave 2500 / 1.03373 = 2418
         *    (Purification's -500 on it, then the haste: 432 rating at 128.057 a percent), his cast speed field reading 1 / 1.03373;
         *  meditation: the interrupted mana regeneration field (UNIT_FIELD_POWER_REGEN_INTERRUPTED_FLAT_MODIFIER) reads half of the Spirit
         *    part of the regeneration field (e0 MOD_MANA_REGEN_INTERRUPT 50 of 95862), within 0.002: the Spirit part is the regeneration
         *    field less its 0.001 and less the interrupted field with Meditation off him;
         *  earthShield: Earth Shield (974) at A leaves its holder with 9 charges and 600 000 ms on A, and at B takes it off A and puts it on
         *    B with 9 charges: one target at a time (the attribute 0x20 of its fifth word);
         *  rain: Healing Rain at a point 39 yards away is cast and its first heal on A lies in the band the engine gives with Soothing
         *    Rains' +30 on 73921 (16205, effect 1): the heal's modifiers add, Purification's 25 (its mask names 73921) and the 30, so the
         *    band is the plain one x 155 / 125, and at a point 45 yards away it is refused as out of range (range 40);
         *  cleansing: Cleanse Spirit's cost reads 14 percent of his base mana x 0.60 (86962's -40 on 51886), and not the unmodified 14.
         *
         * Keys that read a cost (tidalFocus and cleansing) read it under a cost modifier: the helper applies his cost modifiers once,
         * and this file applies none of its own. No key reads an Earth Shield amount under Improved Shields.
         */
        class ShamanRestorationTalentKit : public RestorationProofScenario
        {
        public:
            ShamanRestorationTalentKit() : RestorationProofScenario("shaman-restoration-talent-kit", 1750, "restorationTalentKit") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return { { kTidalFocusTalent, 2 }, { kSparkOfLifeTalent, 2 } };
            }

            std::vector<uint32> Spells() const override
            {
                return { kHealingWave, kHealingSurge, kGreaterHealingWave, kRiptide, kHealingRainSpell, kCleanseSpirit, kEarthShield, kHealingStreamTotemSpell,
                         kNaturesSwiftness };
            }

            int32 HasteRating() const override { return kHasteRatingStaged; }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = RestorationPrintsFor({ kHealingStreamTotemSpell, kHealingStream, 52041, kHealingStreamHeal, kSoothingRainsRankTwo });
                prints.insert(prints.end(), RestorationKitPrints().begin(), RestorationKitPrints().end());
                return prints;
            }

            /// A 39 yards and B 20 yards from him on his +y side, both in his group (half health at the stage), and the three talents past the
            /// first tiers put on him as their caster.
            void AfterStage(Player& p) override
            {
                RestorationProofScenario::AfterStage(p);
                Load(P0.x, P0.y + kFarYards);
                bool const first = StageFriend(p, kFarYards);
                Load(P0.x, P0.y + kNearYards);
                Player* second = first ? StageSecondFriend(kNearYards) : NULL;
                m_second = second ? second->GetObjectGuid() : ObjectGuid();
                m_staged = first && second;
                PutAura(&p, kSoothingRainsRankTwo, &p);
                PutAura(&p, kImprovedCleanseSpirit, &p);
                PutAura(&p, kCleansingWatersRankTwo, &p);
                m_rec.Note(std::string("A (39 yards) and B (20 yards), in his group, ") + (m_staged ? "spawned" : "NOT both spawned") +
                           "; put on him by call: Soothing Rains rank 2 " + (p.Auras().HasAura(kSoothingRainsRankTwo) ? "held" : "not held") + ", Improved Cleanse Spirit " +
                           (p.Auras().HasAura(kImprovedCleanseSpirit) ? "held" : "not held") + ", Cleansing Waters rank 2 " + (p.Auras().HasAura(kCleansingWatersRankTwo) ? "held" : "not held"));
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < std::size(kStepMs); ++k)
                {
                    steps.push_back(Wait(kStepMs[k]));
                }
                return steps;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                Player* a = Friend();
                Player* b = Second();
                if (atRead)
                {
                    reads["read"] = 1;
                    if (k == kSwiftCast)
                    {
                        reads["nsHeld"] = Holds(p, kNaturesSwiftness);
                        reads["nsCharges"] = ChargesOfHolder(p, kNaturesSwiftness);
                    }
                    if (k == kShieldA || k == kShieldB)
                    {
                        KeepShield(reads, *p, a, "a");
                        KeepShield(reads, *p, b, "b");
                    }
                    if (k == kSteps - 1)
                    {
                        if (b)
                        {
                            b->SetGroup(NULL);
                        }
                        LeaveTheGroup(p);
                    }
                    return;
                }
                reads["ran"] = 1;
                bool const here = m_staged && a && b && p->GetGroup() == m_group.get() && a->GetGroup() == m_group.get() && b->GetGroup() == m_group.get();
                reads["staged"] = here ? 1 : 0;
                if (!here)
                {
                    m_rec.Note("A and B were not staged as wanted");
                    return;
                }
                // every act starts with his mana full and the two friends at half health, but for the acts whose bands are judged (below)
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                HalveHealth(a);
                HalveHealth(b);
                if (k == kSparkSelf || k == kSparkFriend || k == kRainNear)
                {
                    // Deep Healing reads 1 at a full unit, at the band read and at the landing alike, and no regeneration moves it
                    a->SetHealth(a->GetMaxHealth());
                }
                switch (k)
                {
                    case kStageStep:
                        ReadStage(*p, reads);
                        break;
                    case kSparkSelf:
                        p->SetHealth(p->GetMaxHealth());
                        HealingWaveAct(*p, *p, k, true, reads);
                        break;
                    case kSparkFriend:
                        HealingWaveAct(*p, *a, k, false, reads);
                        break;
                    case kSurge:
                        reads["castRule"] = CastTimeOf(*p, kHealingSurge);
                        p->Casting().RemoveSpellCooldown(kHealingSurge, true);
                        reads["cast"] = int64(CastAsHandler(p, kHealingSurge, a, uint8(k + 1)));
                        m_rec.Note("Healing Surge at A, cast as the handler makes it: " + std::to_string(reads["cast"]) + "; the casting time to come by the engine " +
                                   std::to_string(reads["castRule"]));
                        break;
                    case kSwiftCast:
                        reads["ghwBefore"] = CastTimeOf(*p, kGreaterHealingWave);
                        p->Casting().RemoveSpellCooldown(kNaturesSwiftness, true);
                        reads["cast"] = int64(CastAsHandler(p, kNaturesSwiftness, p, uint8(k + 1)));
                        m_rec.Note("Nature's Swiftness cast at himself, as the handler makes it: " + std::to_string(reads["cast"]) + "; Greater Healing Wave's casting time before it " +
                                   std::to_string(reads["ghwBefore"]));
                        break;
                    case kSwiftGhw:
                        reads["ghwAfter"] = CastTimeOf(*p, kGreaterHealingWave);
                        reads["nsHeldNow"] = Holds(p, kNaturesSwiftness);
                        p->Casting().RemoveSpellCooldown(kGreaterHealingWave, true);
                        reads["cast"] = int64(CastAsHandler(p, kGreaterHealingWave, a, uint8(k + 1)));
                        m_rec.Note("Greater Healing Wave at A, cast as the handler makes it: " + std::to_string(reads["cast"]) + "; its casting time to come " +
                                   std::to_string(reads["ghwAfter"]) + " with Nature's Swiftness " + (Kept(st, k, "nsHeldNow") ? "held" : "gone"));
                        break;
                    case kShieldA:
                        p->Casting().RemoveSpellCooldown(kEarthShield, true);
                        reads["cast"] = int64(CastAsHandler(p, kEarthShield, a, uint8(k + 1)));
                        m_rec.Note("Earth Shield at A, cast as the handler makes it: " + std::to_string(reads["cast"]));
                        break;
                    case kShieldB:
                        p->Casting().RemoveSpellCooldown(kEarthShield, true);
                        reads["cast"] = int64(CastAsHandler(p, kEarthShield, b, uint8(k + 1)));
                        m_rec.Note("Earth Shield at B, cast as the handler makes it: " + std::to_string(reads["cast"]));
                        break;
                    case kRainFar:
                    {
                        float const x = P0.x;
                        float const y = P0.y + kRainRefusedYards;
                        Load(x, y);
                        p->Casting().RemoveSpellCooldown(kHealingRainSpell, true);
                        reads["cast"] = CastAtPoint(*p, kHealingRainSpell, x, y, Ground(x, y, P0.z), uint8(k + 1)) ? int64(kHealingRainSpell) : 0;
                        m_rec.Note("Healing Rain cast at a point " + std::to_string(int64(kRainRefusedYards)) + " yards from him: " + std::to_string(reads["cast"]));
                        break;
                    }
                    case kRainNear:
                        RainAct(*p, *a, k, reads);
                        break;
                    default:
                        m_rec.Note("the group left");
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps) || Kept(st, kStageStep, "staged") != 1 || Kept(st, kStageStep, "ok") != 1)
                {
                    return "BUG(staging: the steps did not all run, the friends, his talents, his haste, the three passives put on him or the client numbers were not staged as wanted)";
                }
                Player* a = Friend();
                Player* b = Second();
                if (!a || !b)
                {
                    return "BUG(staging: a friend is gone)";
                }
                std::vector<std::pair<std::string, bool> > keys;
                std::string detail;
                keys.push_back(std::make_pair("tidalFocus", CostKey(st, "tw", 94, "Healing Wave", detail)));
                keys.push_back(std::make_pair("spark", SparkKey(st, st.player, a->GetObjectGuid(), detail)));
                keys.push_back(std::make_pair("swiftness", SwiftnessKey(st, a->GetObjectGuid(), detail)));
                keys.push_back(std::make_pair("purification", PurificationKey(st, detail)));
                keys.push_back(std::make_pair("meditation", MeditationKey(st, detail)));
                keys.push_back(std::make_pair("earthShield", EarthShieldKey(st, detail)));
                keys.push_back(std::make_pair("rain", RainKey(st, a->GetObjectGuid(), detail)));
                keys.push_back(std::make_pair("cleansing", CostKey(st, "cw", 60, "Cleanse Spirit", detail)));
                return KitLine("restorationTalentKit", keys, "the Restoration talent kit by the client's numbers: " + detail);
            }

        private:
            static constexpr uint32 kSparkOfLifeTalent = 11177;        ///< rank spells 84846, 84847, 84848
            static constexpr uint32 kSparkOfLifeRankThree = 84848;     ///< e0: +15 healing taken (misc 127), e1: +6 healing done (misc 8)
            static constexpr uint32 kNaturesSwiftness = 16188;         ///< -100 on the casting time, 1 charge, 120 s
            static constexpr uint32 kImprovedCleanseSpirit = 77130;
            static constexpr uint32 kCleansingWatersRankTwo = 86962;   ///< e1: -40 on the cost of 51886
            static constexpr uint32 kTidalFocusRankThree = 16215;      ///< -6 on the cost of the heals
            static constexpr uint32 kPurification = 16213;             ///< -500 on the casting time of Healing Wave and Greater Healing Wave
            static constexpr uint32 kMeditation = 95862;               ///< e0 MOD_MANA_REGEN_INTERRUPT 50
            static constexpr uint32 kHealingStreamTotemSpell = 5394;
            static constexpr uint32 kHealingRainSpell = 73920;
            static constexpr uint32 kHealingRainHeal = 73921;
            static constexpr uint32 kCleanseSpirit = 51886;
            static constexpr int32 kHasteRatingStaged = 432;           ///< 3.373 percent at 128.057 rating a percent, level 85
            static constexpr double kRatingPerPercent = 128.057;
            static constexpr float kFarYards = 39.0f;
            static constexpr float kNearYards = 20.0f;
            static constexpr float kRainRefusedYards = 45.0f;
            static constexpr uint32 kSteps = 11;
            static constexpr uint32 kStageStep = 0;
            static constexpr uint32 kSparkSelf = 1;
            static constexpr uint32 kSparkFriend = 2;
            static constexpr uint32 kSurge = 3;
            static constexpr uint32 kSwiftCast = 4;
            static constexpr uint32 kSwiftGhw = 5;
            static constexpr uint32 kShieldA = 6;
            static constexpr uint32 kShieldB = 7;
            static constexpr uint32 kRainFar = 8;
            static constexpr uint32 kRainNear = 9;
            /// How long each step lasts: room for its cast's time and its margin.
            static constexpr uint32 kStepMs[kSteps] = { 1500, 3300, 3300, 2500, 1200, 3300, 2500, 2500, 2500, 6500, 1000 };

            bool m_staged = false;
            ObjectGuid m_second;        ///< B, 20 yards ahead, in his group

            Player* Second() const { return m_second ? sPlayerRegistry.Find(m_second) : NULL; }

            /// The casting time the client's rule gives for `ms` of base casting time under the staged haste rating: the time over one and
            /// the percent the rating gives, truncated.
            static int64 HastedMs(int64 ms)
            {
                return int64(double(ms) / (1.0 + double(kHasteRatingStaged) / kRatingPerPercent / 100.0));
            }

            /// Whether `a` is within three points and a third of a percent of `b` (the room a float truncation leaves).
            static bool Near(int64 a, int64 b)
            {
                return std::llabs(a - b) <= 3 + std::llabs(b) / 300;
            }

            /// The amount of a heal of `spell` after it is taken at `target` (UnitCombat::SpellHealingBonusTaken).
            static int64 TakenOf(Player& p, Unit& target, uint32 spell, int64 amount)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                return info ? int64(target.Combat().SpellHealingBonusTaken(&p, info, int32(amount), HEAL)) : -1;
            }

            /// Keeps in `reads` whether `unit` holds Earth Shield of his, with its charges and its full duration, under `name`.
            static void KeepShield(std::map<std::string, int64>& reads, Player& p, Player* unit, std::string const& name)
            {
                SpellAuraHolder* holder = unit ? unit->Auras().GetSpellAuraHolder(kEarthShield, p.GetObjectGuid()) : NULL;
                reads[name + "Shield"] = holder ? 1 : 0;
                reads[name + "Charges"] = holder ? int64(holder->GetAuraCharges()) : 0;
                reads[name + "Duration"] = holder ? int64(holder->GetAuraMaxDuration()) : 0;
            }

            /// Keeps in `reads` the client numbers the kit is built from and whether they are as wanted (`ok`): the talents' spells held, the
            /// costs read through the engine and by the client's rule, his cast speed, and Meditation's two fields with and without it.
            void ReadStage(Player& p, std::map<std::string, int64>& reads)
            {
                reads["createMana"] = int64(p.GetCreateMana());
                reads["twRule"] = CostRuleOf(p, kHealingWave);
                reads["twEngine"] = CostEngineOf(p, kHealingWave);
                reads["cwRule"] = CostRuleOf(p, kCleanseSpirit);
                reads["cwEngine"] = CostEngineOf(p, kCleanseSpirit);
                reads["tidal"] = Holds(&p, kTidalFocusRankThree);
                reads["spark"] = Holds(&p, kSparkOfLifeRankThree);
                reads["rains"] = Holds(&p, kSoothingRainsRankTwo);
                reads["improved"] = Holds(&p, kImprovedCleanseSpirit);
                reads["waters"] = Holds(&p, kCleansingWatersRankTwo);
                reads["purification"] = Holds(&p, kPurification);
                reads["swiftnessKnown"] = p.HasSpell(kNaturesSwiftness) ? 1 : 0;
                reads["speed"] = int64(std::lround(p.GetFloatValue(UNIT_MOD_CAST_SPEED) * 1000000.0f));

                // Meditation: the two fields with it, then with it off him (the interrupted field then holds no Spirit part), then back
                float const flat = p.GetFloatValue(UNIT_FIELD_POWER_REGEN_FLAT_MODIFIER);
                float const with = p.GetFloatValue(UNIT_FIELD_POWER_REGEN_INTERRUPTED_FLAT_MODIFIER);
                reads["medPoints"] = AmountOf(&p, kMeditation, EFFECT_INDEX_0);
                p.Auras().RemoveAurasDueToSpell(kMeditation);
                p.UpdateManaRegen();
                float const without = p.GetFloatValue(UNIT_FIELD_POWER_REGEN_INTERRUPTED_FLAT_MODIFIER);
                float const flatOff = p.GetFloatValue(UNIT_FIELD_POWER_REGEN_FLAT_MODIFIER);
                PutAura(&p, kMeditation, &p);
                p.UpdateManaRegen();
                float const withBack = p.GetFloatValue(UNIT_FIELD_POWER_REGEN_INTERRUPTED_FLAT_MODIFIER);
                float const flatBack = p.GetFloatValue(UNIT_FIELD_POWER_REGEN_FLAT_MODIFIER);
                reads["medFlat"] = int64(std::lround(flat * 1000000.0f));
                reads["medWith"] = int64(std::lround(with * 1000000.0f));
                reads["medWithout"] = int64(std::lround(without * 1000000.0f));
                reads["medFlatOff"] = int64(std::lround(flatOff * 1000000.0f));
                reads["medWithBack"] = int64(std::lround(withBack * 1000000.0f));
                reads["medFlatBack"] = int64(std::lround(flatBack * 1000000.0f));
                reads["medBack"] = Holds(&p, kMeditation);
                reads["ok"] = reads["tidal"] == 1 && reads["spark"] == 1 && reads["rains"] == 1 && reads["improved"] == 1 && reads["waters"] == 1 &&
                              reads["purification"] == 1 && reads["swiftnessKnown"] == 1 && reads["medPoints"] == 50 && reads["medBack"] == 1 &&
                              reads["createMana"] > 0 && reads["twRule"] > 0 && reads["cwRule"] > 0 ? 1 : 0;
                m_rec.Note("his base mana " + std::to_string(reads["createMana"]) + ", the costs: Healing Wave " + std::to_string(reads["twEngine"]) + " by the engine against " +
                           std::to_string(reads["twRule"]) + " unmodified, Cleanse Spirit " + std::to_string(reads["cwEngine"]) + " against " + std::to_string(reads["cwRule"]) +
                           "; his cast speed " + std::to_string(reads["speed"]) + " millionths; Meditation (" + std::to_string(reads["medPoints"]) + "): the fields in millionths, regeneration " +
                           std::to_string(reads["medFlat"]) + ", interrupted " + std::to_string(reads["medWith"]) + ", with Meditation off him: interrupted " +
                           std::to_string(reads["medWithout"]) + ", regeneration " + std::to_string(reads["medFlatOff"]) + "; put back: interrupted " + std::to_string(reads["medWithBack"]) +
                           ", regeneration " + std::to_string(reads["medFlatBack"]));
            }

            /// Keeps in `reads` the band `prefix`Lo to `prefix`Hi of a heal of `spell` at `target` as the engine gives it, the done part by
            /// BandOf and then taken at the target, as the cast takes it.
            void KeepBand(Player& p, Unit& target, uint32 spell, std::string const& prefix, std::map<std::string, int64>& reads)
            {
                HealBand const done = BandOf(p, target, spell);
                reads[prefix + "DoneLo"] = done.known ? done.low : 0;
                reads[prefix + "DoneHi"] = done.known ? done.high : 0;
                reads[prefix + "Lo"] = done.known ? TakenOf(p, target, spell, done.low) : 0;
                reads[prefix + "Hi"] = done.known ? TakenOf(p, target, spell, done.high) : 0;
            }

            /// Healing Wave at `target` (himself or A) as the cast handler makes it, with the engine's band at the target read first; for
            /// the cast at himself the band is read again with Spark of Life off him, which is put back before the cast.
            void HealingWaveAct(Player& p, Player& target, uint32 k, bool self, std::map<std::string, int64>& reads)
            {
                KeepBand(p, target, kHealingWave, "", reads);
                if (self)
                {
                    p.Auras().RemoveAurasDueToSpell(kSparkOfLifeRankThree);
                    KeepBand(p, target, kHealingWave, "plain", reads);
                    PutAura(&p, kSparkOfLifeRankThree, &p);
                    reads["sparkBack"] = Holds(&p, kSparkOfLifeRankThree);
                    m_rec.Note("the band read again with Spark of Life off him, then put back: " + std::string(reads["sparkBack"] ? "held" : "NOT held"));
                }
                reads["castRule"] = CastTimeOf(p, kHealingWave);
                p.Casting().RemoveSpellCooldown(kHealingWave, true);
                reads["cast"] = int64(CastAsHandler(&p, kHealingWave, &target, uint8(k + 1)));
                m_rec.Note(std::string("Healing Wave at ") + (self ? "himself" : "A") + ", cast as the handler makes it: " + std::to_string(reads["cast"]) + "; the band " +
                           std::to_string(reads["Lo"]) + " to " + std::to_string(reads["Hi"]) + " (done " + std::to_string(reads["DoneLo"]) + " to " + std::to_string(reads["DoneHi"]) +
                           (self ? ", the plain done band " + std::to_string(reads["plainDoneLo"]) + " to " + std::to_string(reads["plainDoneHi"]) : std::string()) +
                           "); the casting time to come by the engine " + std::to_string(reads["castRule"]));
            }

            /// His cast of `spellId` at the point (x, y, z) as the cast handler starts a ground cast: the spellbook check, then a spell whose
            /// targets hold the point alone, started. Answers whether the spell was started.
            bool CastAtPoint(Player& p, uint32 spellId, float x, float y, float z, uint8 castCount)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spellId);
                if (!info || !p.HasActiveSpell(spellId))
                {
                    m_rec.Note("his spellbook refuses " + U(spellId));
                    return false;
                }
                SpellCastTargets targets;
                targets.setDestination(x, y, z);
                Spell* spell = new Spell(&p, info, false, p.GetObjectGuid(), NULL);
                spell->m_cast_count = castCount;
                spell->m_glyphIndex = 0;
                spell->SpellStart(&targets, NULL);
                return true;
            }

            /// Healing Rain at A's place, with the band of its heal on A read with Soothing Rains and with it off him (put back before the cast).
            void RainAct(Player& p, Player& target, uint32 k, std::map<std::string, int64>& reads)
            {
                KeepBand(p, target, kHealingRainHeal, "", reads);
                reads["pct"] = ModifiedPercent(p, kHealingRainHeal, SPELLMOD_DAMAGE);
                p.Auras().RemoveAurasDueToSpell(kSoothingRainsRankTwo);
                KeepBand(p, target, kHealingRainHeal, "plain", reads);
                reads["plainPct"] = ModifiedPercent(p, kHealingRainHeal, SPELLMOD_DAMAGE);
                PutAura(&p, kSoothingRainsRankTwo, &p);
                reads["rainsBack"] = Holds(&p, kSoothingRainsRankTwo);
                p.Casting().RemoveSpellCooldown(kHealingRainSpell, true);
                Geometry::Placement const place = target.Where();
                float const dx = p.Where().X() - place.X();
                float const dy = p.Where().Y() - place.Y();
                float const dz = p.Where().Z() - place.Z();
                reads["yards"] = int64(std::lround(std::sqrt(dx * dx + dy * dy + dz * dz)));
                reads["cast"] = CastAtPoint(p, kHealingRainSpell, place.X(), place.Y(), place.Z(), uint8(k + 1)) ? int64(kHealingRainSpell) : 0;
                m_rec.Note("Healing Rain cast at A's place, " + std::to_string(reads["yards"]) + " yards from him: " + std::to_string(reads["cast"]) + "; Soothing Rains put back: " +
                           std::string(reads["rainsBack"] ? "held" : "NOT held") + "; the heal's band on A " + std::to_string(reads["Lo"]) + " to " + std::to_string(reads["Hi"]) +
                           ", without Soothing Rains " + std::to_string(reads["plainLo"]) + " to " + std::to_string(reads["plainHi"]));
            }

            /// Key of a cost: the engine's cost (with his cost modifiers) is the unmodified percent of his base mana times `percent` over
            /// 100 within one point, and is not the unmodified cost. `prefix` names the reads (`tw` or `cw`).
            bool CostKey(St const& st, char const* prefix, int64 percent, char const* name, std::string& detail) const
            {
                std::string const key = prefix;
                int64 const rule = Kept(st, kStageStep, (key + "Rule").c_str());
                int64 const engine = Kept(st, kStageStep, (key + "Engine").c_str());
                int64 const want = rule * percent / 100;
                bool const ok = rule > 0 && std::llabs(engine - want) <= 1 && engine != rule;
                detail += std::string(detail.empty() ? "" : "; ") + name + "'s cost " + std::to_string(engine) + " by the engine under his cost modifiers against " + std::to_string(want) +
                          " (" + std::to_string(percent) + " percent of the unmodified " + std::to_string(rule) + ")";
                return ok;
            }

            /// Key of Spark of Life: the logs of Healing Wave on himself and on A in their bands, and the bands' ratios by the client's percents.
            bool SparkKey(St const& st, ObjectGuid const& self, ObjectGuid const& friendGuid, std::string& detail) const
            {
                std::vector<HealLog> const own = HealLogsOf(kSparkSelf, kHealingWave, self);
                std::vector<HealLog> const other = HealLogsOf(kSparkFriend, kHealingWave, friendGuid);
                int64 const lo = Kept(st, kSparkSelf, "Lo");
                int64 const hi = Kept(st, kSparkSelf, "Hi");
                int64 const doneLo = Kept(st, kSparkSelf, "DoneLo");
                int64 const doneHi = Kept(st, kSparkSelf, "DoneHi");
                int64 const plainLo = Kept(st, kSparkSelf, "plainDoneLo");
                int64 const plainHi = Kept(st, kSparkSelf, "plainDoneHi");
                int64 const friendLo = Kept(st, kSparkFriend, "Lo");
                int64 const friendHi = Kept(st, kSparkFriend, "Hi");
                bool const oneOwn = own.size() == 1 && !own[0].crit;
                bool const oneOther = other.size() == 1 && !other[0].crit;
                bool const ownBand = oneOwn && WithinBand(int64(own[0].heal), lo, hi);
                bool const otherBand = oneOther && WithinBand(int64(other[0].heal), friendLo, friendHi);
                // the done percent 1.06 over the plain band, the taken percent 1.15 over the done band at himself, none at A
                bool const doneRatio = plainLo > 0 && Near(doneLo, plainLo * 106 / 100) && Near(doneHi, plainHi * 106 / 100);
                bool const takenRatio = doneLo > 0 && Near(lo, doneLo * 115 / 100) && Near(hi, doneHi * 115 / 100);
                bool const friendRatio = doneLo > 0 && Near(friendLo, doneLo) && Near(friendHi, doneHi);
                bool const back = Kept(st, kSparkSelf, "sparkBack") == 1;
                detail += "; spark: on himself " + (oneOwn ? std::to_string(own[0].heal) : std::string("no single log")) + " against " + std::to_string(lo) + " to " + std::to_string(hi) +
                          " (the done band " + std::to_string(doneLo) + " to " + std::to_string(doneHi) + " over the plain " + std::to_string(plainLo) + " to " + std::to_string(plainHi) +
                          "), on A " + (oneOther ? std::to_string(other[0].heal) : std::string("no single log")) + " against " + std::to_string(friendLo) + " to " + std::to_string(friendHi);
                return back && ownBand && otherBand && doneRatio && takenRatio && friendRatio;
            }

            /// Key of Nature's Swiftness: one charge after the cast, the casting time of Greater Healing Wave the hasted 2500 before it and 0
            /// after it, and its start packet telling casttime 0.
            bool SwiftnessKey(St const& st, ObjectGuid const& /*friendGuid*/, std::string& detail) const
            {
                int64 const before = Kept(st, kSwiftCast, "ghwBefore");
                int64 const after = Kept(st, kSwiftGhw, "ghwAfter");
                CastPath const path = CastPathOf(kSwiftGhw);
                CastPath const ns = CastPathOf(kSwiftCast);
                bool const held = Kept(st, kSwiftCast, "nsHeld") == 1 && Kept(st, kSwiftCast, "nsCharges") == 1 && ns.start == kNaturesSwiftness && ns.go == kNaturesSwiftness;
                bool const hasted = std::llabs(before - HastedMs(2500)) <= 1;
                bool const cast = path.start == kGreaterHealingWave && path.go == kGreaterHealingWave && path.castTime == 0 && after == 0;
                detail += "; swiftness: the charge held " + std::to_string(Kept(st, kSwiftCast, "nsHeld")) + " with " + std::to_string(Kept(st, kSwiftCast, "nsCharges")) +
                          " charge, Greater Healing Wave's casting time " + std::to_string(before) + " before (wanted " + std::to_string(HastedMs(2500)) + ") and " + std::to_string(after) +
                          " after, told " + std::to_string(path.castTime) + " ms";
                return held && hasted && cast;
            }

            /// Key of Purification under haste: the start packets of Healing Surge and Healing Wave tell the hasted 1500 and 2500 (the flat
            /// -500 is Purification's, on Healing Wave only), and his cast speed field is one over the haste.
            bool PurificationKey(St const& st, std::string& detail) const
            {
                CastPath const surge = CastPathOf(kSurge);
                CastPath const wave = CastPathOf(kSparkFriend);
                int64 const speedWant = int64(std::lround(1000000.0 / (1.0 + double(kHasteRatingStaged) / kRatingPerPercent / 100.0)));
                bool const speed = std::llabs(Kept(st, kStageStep, "speed") - speedWant) <= 50;
                bool const surgeOk = surge.start == kHealingSurge && surge.go == kHealingSurge && std::llabs(int64(surge.castTime) - HastedMs(1500)) <= 1 &&
                                     std::llabs(Kept(st, kSurge, "castRule") - HastedMs(1500)) <= 1;
                bool const waveOk = wave.start == kHealingWave && wave.go == kHealingWave && std::llabs(int64(wave.castTime) - HastedMs(2500)) <= 1 &&
                                    std::llabs(Kept(st, kSparkFriend, "castRule") - HastedMs(2500)) <= 1;
                detail += "; purification: Healing Surge told " + std::to_string(surge.castTime) + " ms (wanted " + std::to_string(HastedMs(1500)) + "), Healing Wave told " +
                          std::to_string(wave.castTime) + " ms (wanted " + std::to_string(HastedMs(2500)) + "), his cast speed " + std::to_string(Kept(st, kStageStep, "speed")) +
                          " millionths (wanted " + std::to_string(speedWant) + ")";
                return speed && surgeOk && waveOk;
            }

            /// Key of Meditation: the interrupted field less its value with Meditation off him is half of the Spirit part of the regeneration
            /// field (the field less its 0.001 and less the interrupted field with Meditation off), within 0.002; both fields are back after. The floor of
            /// one mana a second only proves the stage gives a Spirit part at all (the stage's is 6.22: 12 x 155 x 0.003345), so that 0 is never half of 0.
            bool MeditationKey(St const& st, std::string& detail) const
            {
                int64 const flat = Kept(st, kStageStep, "medFlat");
                int64 const with = Kept(st, kStageStep, "medWith");
                int64 const without = Kept(st, kStageStep, "medWithout");
                int64 const spirit = flat - 1000 - without;
                int64 const gain = with - without;
                bool const half = spirit > 1000000 && std::llabs(gain - spirit / 2) <= 2000;
                bool const restored = std::llabs(Kept(st, kStageStep, "medWithBack") - with) <= 100 && std::llabs(Kept(st, kStageStep, "medFlatBack") - flat) <= 100 &&
                                      std::llabs(Kept(st, kStageStep, "medFlatOff") - flat) <= 100;
                detail += "; meditation: the Spirit part " + std::to_string(spirit) + " millionths, the gain of the interrupted field " + std::to_string(gain) + " (half is " + std::to_string(spirit / 2) + ")";
                return half && restored && gain > 0;
            }

            /// Key of Earth Shield: 9 charges and 600 000 ms on A after the first cast and on B after the second, A free of it then.
            bool EarthShieldKey(St const& st, std::string& detail) const
            {
                bool const first = Kept(st, kShieldA, "aShield") == 1 && Kept(st, kShieldA, "aCharges") == 9 && Kept(st, kShieldA, "aDuration") == 600000 && Kept(st, kShieldA, "bShield") == 0;
                bool const second = Kept(st, kShieldB, "bShield") == 1 && Kept(st, kShieldB, "bCharges") == 9 && Kept(st, kShieldB, "bDuration") == 600000 && Kept(st, kShieldB, "aShield") == 0;
                bool const cast = Kept(st, kShieldA, "cast") == int64(kEarthShield) && Kept(st, kShieldB, "cast") == int64(kEarthShield);
                detail += "; earthShield: after the cast at A it holds " + std::to_string(Kept(st, kShieldA, "aCharges")) + " charges, " + std::to_string(Kept(st, kShieldA, "aDuration")) +
                          " ms (B " + std::to_string(Kept(st, kShieldA, "bShield")) + "), after the cast at B it holds " + std::to_string(Kept(st, kShieldB, "bCharges")) + " charges (A " +
                          std::to_string(Kept(st, kShieldB, "aShield")) + ")";
                return first && second && cast;
            }

            /// Key of Healing Rain: the refusal at 45 yards (out of range, no start, no go), the cast at 39 yards, and the first heal of the
            /// rain on A in the band with Soothing Rains, which is the plain band x 155 / 125.
            bool RainKey(St const& st, ObjectGuid const& friendGuid, std::string& detail) const
            {
                CastPath const refused = CastPathOf(kRainFar);
                CastPath const landed = CastPathOf(kRainNear);
                std::vector<HealLog> const heals = HealLogsOf(kRainNear, kHealingRainHeal, friendGuid);
                int64 const lo = Kept(st, kRainNear, "Lo");
                int64 const hi = Kept(st, kRainNear, "Hi");
                int64 const plainLo = Kept(st, kRainNear, "plainLo");
                int64 const plainHi = Kept(st, kRainNear, "plainHi");
                bool const out = Kept(st, kRainFar, "cast") == int64(kHealingRainSpell) && refused.failed == kHealingRainSpell && refused.result == int32(SPELL_FAILED_OUT_OF_RANGE) &&
                                 refused.start == 0 && refused.go == 0;
                bool const in = Kept(st, kRainNear, "cast") == int64(kHealingRainSpell) && Kept(st, kRainNear, "yards") >= 38 && Kept(st, kRainNear, "yards") <= 40 &&
                                landed.failed == 0 && landed.go == kHealingRainSpell;
                bool const first = !heals.empty() && !heals[0].crit && WithinBand(int64(heals[0].heal), lo, hi);
                // the modifiers add: Purification's 25 reaches 73921 as well (its mask names it), so the percent of 100 the heal reads is 125
                // without Soothing Rains and 155 with it, the 30 of 16205's second effect between them, and the bands stand as those percents
                int64 const pct = Kept(st, kRainNear, "pct");
                int64 const plainPct = Kept(st, kRainNear, "plainPct");
                bool const ratio = plainLo > 0 && pct - plainPct == 30 && plainPct > 0 && Near(lo, plainLo * pct / plainPct) && Near(hi, plainHi * pct / plainPct) &&
                                   Kept(st, kRainNear, "rainsBack") == 1;
                detail += "; rain: at 45 yards failed " + std::to_string(refused.failed) + " with result " + std::to_string(refused.result) + " (OUT_OF_RANGE is " +
                          U(uint32(SPELL_FAILED_OUT_OF_RANGE)) + "), at " + std::to_string(Kept(st, kRainNear, "yards")) + " yards go " + std::to_string(landed.go) + ", the first heal on A " +
                          (heals.empty() ? std::string("none") : std::to_string(heals[0].heal)) + " of " + U(uint32(heals.size())) + " against " + std::to_string(lo) + " to " + std::to_string(hi) +
                          " over the plain " + std::to_string(plainLo) + " to " + std::to_string(plainHi) + " (the modifiers read " + std::to_string(pct) + " against " + std::to_string(plainPct) + ")";
                return out && in && first && ratio;
            }
        };
    }

    void RegisterShamanRestorationTalentKitScenarios(Runner& r)
    {
        r.Register(new ShamanRestorationTalentKit());
    }
}
