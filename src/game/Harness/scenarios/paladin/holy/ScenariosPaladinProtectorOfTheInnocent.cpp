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

#include "Harness/scenarios/paladin/holy/HolyScenarioHelpers.h"
#include "entities/player/Player.h"
#include "entities/player/PlayerRegistry.h"
#include "spells/SpellModMgr.h"
#include "spells/auras/SpellAuras.h"
#include "spells/pipeline/Spell.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPaladinProtectorOfTheInnocent.cpp
 * @brief The scenarios of Protector of the Innocent (2130 to 2132) and of the spell power and the crit of its heal and
 * of Enlightened Judgements' (2134). Each reads the heal logs of his casts and names no Paladin:: leaf, so each
 * builds and runs on a tree without the fix.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        constexpr uint32 kProtectorRank3 = 20140;       ///< Protector of the Innocent, rank 3
        constexpr uint32 kProtectorHeal = 94289;        ///< its heal, rank 3
        constexpr uint32 kEnlightenedRank1 = 53556;     ///< Enlightened Judgements, rank 1
        constexpr uint32 kEnlightenedHeal = 87188;      ///< its heal, rank 1
        constexpr uint32 kConvictionRank3 = 20057;      ///< Conviction, rank 3 (Holy, tier 4)
        constexpr uint32 kConvictionBuff = 20053;       ///< the bonus Conviction gives, up to three stacks
        constexpr uint32 kInfusionRank2 = 53576;        ///< Infusion of Light, rank 2 (the points Conviction asks for)
        constexpr uint32 kFlashOfLight = 19750;
        constexpr uint32 kHolyLight = 635;
        constexpr uint32 kDivineLight = 82326;
        constexpr uint32 kLayOnHands = 633;
        constexpr uint32 kHolyRadiance = 82327;
        constexpr uint32 kWordOfGlory = 85673;
        constexpr uint32 kLightOfDawn = 85222;
        constexpr uint32 kLongWordGlyph = 93466;        ///< Glyph of the Long Word: Word of Glory's heal over time
        constexpr uint32 kBeaconCopy = 53652;           ///< the heal Beacon of Light makes on its holder
        constexpr float kHalf = 50.0f;
        constexpr float kFriendYards = 8.0f;
        constexpr float kHolderYards = 20.0f;
        constexpr uint32 kReadBeforeEndMs = 500;
        /// Spell power put on him for the steps that want it: enough that its share of the heal (its coefficient times
        /// it) stands well clear of the roll of the heal's base.
        constexpr int32 kSpellPower = 20000;

        /// The fingerprints of the spells the Protector scenarios cast or read, beside HolyPrints' own: Protector's
        /// third rank and its heal, the heals he casts (Flash of Light, Holy Light, Divine Light, Lay on Hands, Holy
        /// Radiance with its pulse 86452, Word of Glory, Light of Dawn) and Glyph of the Long Word, as prints.py writes
        /// them from the client data.
        std::vector<SpellPrint> const& ProtectorPrints()
        {
            static std::vector<SpellPrint> const prints = HolyPrints(
            {
// 20140: 26 fields, fnv 9498ba1a
{ 20140, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 12 }, { "eff0.EffectSpellClassMask.Flags", 64 }, { "eff0.EffectTriggerSpell", 94289 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 94289: 26 fields, fnv 6d38068d
{ 94289, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBonusCoefficient", 1029490239 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 19750: 26 fields, fnv aa15475e
{ 19750, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 80 }, { "eff0.EffectBonusCoefficient", 1063054737 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 13 }, { "eff0.EffectRealPointsPerLevel", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 635: 26 fields, fnv 5cada969
{ 635, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 49 }, { "eff0.EffectBonusCoefficient", 1054682907 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 11 }, { "eff0.EffectRealPointsPerLevel", 1061997773 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 82326: 26 fields, fnv 6570111f
{ 82326, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 49 }, { "eff0.EffectBonusCoefficient", 1066636673 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 11 }, { "eff0.EffectRealPointsPerLevel", 1061997773 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 633: 26 fields, fnv 97926bf8
{ 633, { { "eff0.present", 1 }, { "eff0.Effect", 67 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 82327: 72 fields, fnv bdf01644
{ 82327, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 226 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 10 }, { "eff1.EffectBasePoints", 48 }, { "eff1.EffectBonusCoefficient", 1048877990 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 12 }, { "eff1.EffectRadiusIndex_1", 13 }, { "eff1.EffectRealPointsPerLevel", 1061997773 }, { "eff1.ImplicitTarget_0", 63 }, { "eff1.ImplicitTarget_1", 31 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 30 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 9 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 86452: 26 fields, fnv ac1a9d42
{ 86452, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectBonusCoefficient", 1027906470 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.ImplicitTarget_0", 63 }, { "eff0.ImplicitTarget_1", 31 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 85673: 49 fields, fnv f03171dd
{ 85673, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 49 }, { "eff0.EffectBonusCoefficient", 1045824537 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 11 }, { "eff0.EffectRealPointsPerLevel", 1061997773 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 8 }, { "eff1.EffectAuraPeriod", 2000 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1024363122 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 85222: 49 fields, fnv b70caf81
{ 85222, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1040657154 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 10 }, { "eff0.ImplicitTarget_0", 59 }, { "eff1.present", 1 }, { "eff1.Effect", 10 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1040657154 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 93466: 49 fields, fnv 5b82b610
{ 93466, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags2", 16384 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /// The fingerprints of the spells the self-heal scenario holds or reads, beside HolyPrints' own: Protector's
        /// third rank and its heal, Enlightened Judgements' first rank and its heal, Conviction's third rank and the
        /// bonus it gives.
        std::vector<SpellPrint> const& SelfHealPrints()
        {
            static std::vector<SpellPrint> const prints = HolyPrints(
            {
// 20140: 26 fields, fnv 9498ba1a
{ 20140, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 12 }, { "eff0.EffectSpellClassMask.Flags", 64 }, { "eff0.EffectTriggerSpell", 94289 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 94289: 26 fields, fnv 6d38068d
{ 94289, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBonusCoefficient", 1029490239 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53556: 72 fields, fnv 8f7767e1
{ 53556, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.EffectSpellClassMask.Flags", 8388608 }, { "eff0.EffectTriggerSpell", 87188 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 5 }, { "eff1.EffectSpellClassMask.Flags", 8388608 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 220 }, { "eff2.EffectBasePoints", 50 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 224 }, { "eff2.EffectMiscValue_1", 4 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 87188: 26 fields, fnv 74bc3f37
{ 87188, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBonusCoefficient", 1036966167 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 20057: 26 fields, fnv 357646bd
{ 20057, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 20053 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 20053: 49 fields, fnv 88c04646
{ 20053, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 136 }, { "eff1.EffectBasePoints", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * What the Protector scenarios share: a level 85 human paladin with the deep Holy path and Protector of the
         * Innocent at rank 3, the heals of the kit, a mage of his group 8 yards ahead at half its health (the friend),
         * and his casts as the cast handler makes them. A scenario names its step count and what each step does. His
         * heals and their ticks are declared (Heals).
         */
        class ProtectorBase : public PaladinHolyScenario
        {
        public:
            ProtectorBase(char const* name, int order, char const* category)
                : PaladinHolyScenario(name, order, category) {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return PaladinTalents(Appended(HolyDeepPath(), { kProtectorRank3 }));
            }

            std::vector<uint32> KitSpells() const override
            {
                return Appended(HolyMasteryKit(), { kFlashOfLight, kHolyLight, kDivineLight, kLayOnHands, kHolyRadiance,
                                                    kWordOfGlory, kLightOfDawn });
            }

            std::vector<SpellPrint> Prints() const override { return ProtectorPrints(); }

            /// The friend, and whatever the scenario's `Stage` adds.
            void AfterStage(Player& p) override
            {
                m_friend = ObjectGuid();
                m_others.clear();
                if (Player* mate = InjuredFriend(CLASS_MAGE, kFriendYards, 0.0f, kHalf))
                {
                    m_friend = mate->GetObjectGuid();
                }
                m_rec.Note(std::string("he holds Protector of the Innocent rank 3: ") +
                           (p.HasSpell(kProtectorRank3) ? "yes" : "no") + "; the friend " +
                           (m_friend ? "spawned" : "not spawned"));
                Stage(p);
            }

            /// What a scenario adds to the staging: more units, put in `m_others`.
            virtual void Stage(Player& /*p*/) {}

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < StepCount(); ++k)
                {
                    steps.push_back(WaitRead(StepMs(k), StepMs(k) - kReadBeforeEndMs));
                }
                return steps;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= StepCount())
                {
                    return;
                }
                Mark(st, k, atRead);
                Player* mate = m_friend ? sPlayerRegistry.Find(m_friend) : NULL;
                if (!p || !mate)
                {
                    return;
                }
                if (atRead)
                {
                    DropForced();
                    ReadAtEnd(st, k, *p, *mate);
                    if (k + 1 == StepCount())
                    {
                        GroupBreak(*p);
                    }
                    return;
                }
                DropForced();
                SetMana(*p, p->GetMaxPower(POWER_MANA));
                HealthTo(*mate, kHalf);
                Act(st, k, *p, *mate);
            }

            virtual uint32 StepCount() const = 0;
            virtual uint32 StepMs(uint32 /*k*/) const { return 5000; }
            /// What step `k` does at its start, the friend at half health and his mana full.
            virtual void Act(St& st, uint32 k, Player& p, Player& mate) = 0;
            /// What a scenario reads at the end of step `k`.
            virtual void ReadAtEnd(St& /*st*/, uint32 /*k*/, Player& /*p*/, Player& /*mate*/) {}

            /// `spell` cast by `caster` at `target` as the cast handler makes the cast, ready again; the spell cast is
            /// kept as "cast" (0 when the spellbook refused it).
            void CastBy(St& st, uint32 k, Player& caster, uint32 spell, Unit* target)
            {
                ReadyAgain(caster, spell);
                st.seen[k].reads["cast"] = int64(CastAsHandler(&caster, spell, target, uint8(k + 1)));
            }

            /// His cast of `spellId` with no unit target, as the client casts a spell of self range (the same start
            /// the cast handler makes after its spellbook check); the spell's id, 0 when the spellbook refuses it.
            uint32 CastAtNothing(Player& p, uint32 spellId, uint8 castCount)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spellId);
                if (!info || !p.HasActiveSpell(spellId) || IsPassiveSpell(info))
                {
                    m_rec.Note("the spellbook refuses " + U(spellId));
                    return 0;
                }
                SpellCastTargets targets;
                Spell* spell = new Spell(&p, info, false, p.GetObjectGuid(), NULL);
                spell->m_cast_count = castCount;
                spell->m_glyphIndex = 0;
                spell->SpellStart(&targets, NULL);
                return info->ID;
            }

            /// The step that did not run, or the refusal of a cast; empty when step `k` cast `spell`.
            std::string Refusal(St const& st, uint32 k, uint32 spell) const
            {
                if (Kept(st, k, "cast") != int64(spell))
                {
                    return "INVALID(step " + U(k) + ": the cast of " + U(spell) + " was refused by the spellbook)";
                }
                return std::string();
            }

            ObjectGuid m_friend;
            std::vector<ObjectGuid> m_others;
        };

        /**
         * S2130 `paladin-protector-of-the-innocent`: a level 85 human paladin with Protector of the Innocent at rank 3
         * and a mage of his group 8 yards ahead at half its health. Three steps of 5 s, each with his mana full:
         *  - 0: Flash of Light at the friend;
         *  - 1: he at half his health, Flash of Light at himself;
         *  - 2: his Holy Power 3 and Light of Dawn, which heals the friend in his cone.
         * Each cast's own heal is proved to have landed (one heal on its target in the step's packets), else INVALID.
         *
         * `protectorOfTheInnocent`: `protector: friend <n>, self <n>, dawn <n>`, the heals of 94289 on himself that his
         * own heals made in each step. OK at `protector: friend 1, self 0, dawn 0`: a targeted heal on another unit
         * heals him once, a heal on himself and Light of Dawn do not. On the base of the wave the talent's aura is
         * never entered by a heal: BUG at `protector: friend 0, self 0, dawn 0`.
         */
        class PaladinProtectorOfTheInnocent : public ProtectorBase
        {
        public:
            PaladinProtectorOfTheInnocent()
                : ProtectorBase("paladin-protector-of-the-innocent", 2130, "protectorOfTheInnocent") {}

        protected:
            uint32 StepCount() const override { return 3; }

            void Act(St& st, uint32 k, Player& p, Player& mate) override
            {
                if (k == 0)
                {
                    CastBy(st, k, p, kFlashOfLight, &mate);
                }
                else if (k == 1)
                {
                    HealthTo(p, kHalf);
                    CastBy(st, k, p, kFlashOfLight, &p);
                }
                else
                {
                    ReadyAgain(p, kLightOfDawn);
                    SetHolyPower(p, 3);
                    st.seen[k].reads["cast"] = int64(CastAtNothing(p, kLightOfDawn, uint8(k + 1)));
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 3))
                {
                    return "BUG(the steps did not all run, or " + U(uint32(st.steps.size())) + " steps came of 3)";
                }
                if (!m_friend)
                {
                    return "INVALID(the friend was not staged)";
                }
                uint32 const spells[3] = { kFlashOfLight, kFlashOfLight, kLightOfDawn };
                ObjectGuid const targets[3] = { m_friend, st.player, m_friend };
                for (uint32 k = 0; k < 3; ++k)
                {
                    std::string const refused = Refusal(st, k, spells[k]);
                    if (!refused.empty())
                    {
                        return refused;
                    }
                    if (HealsBy(k, st.player, targets[k], spells[k]).count == 0)
                    {
                        return "INVALID(step " + U(k) + ": the heal of " + U(spells[k]) + " did not land)";
                    }
                }
                uint32 const friendCount = HealsBy(0, st.player, st.player, kProtectorHeal).count;
                uint32 const selfCount = HealsBy(1, st.player, st.player, kProtectorHeal).count;
                uint32 const dawnCount = HealsBy(2, st.player, st.player, kProtectorHeal).count;
                std::string const value = "protector: friend " + U(friendCount) + ", self " + U(selfCount) + ", dawn " +
                                          U(dawnCount);
                bool const ok = friendCount == 1 && selfCount == 0 && dawnCount == 0;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "a targeted heal on another unit heals him once for Protector of the Innocent, a heal on himself "
                       "and Light of Dawn heal him for none)";
            }
        };

        /**
         * S2131 `paladin-protector-every-heal`: the paladin of 2130 and the friend with two more mages of his group
         * around it (8 yards ahead, 30 degrees either side). Six steps, each with his mana full and the cast made as the
         * cast handler makes it, the friend at half its health:
         *  - 0: Holy Light; 1: Divine Light; 2: Holy Shock (its heal 25914 is the heal on the friend);
         *  - 3: Word of Glory with three Holy Power and Glyph of the Long Word on him, the step long enough for its first
         *    tick (the tick is the same spell and must give none);
         *  - 4: Lay on Hands; 5: Holy Radiance at the friend, whose area heals the two mages too and whose pulses
         *    follow.
         * Each cast's heal on the friend is proved to have landed, Word of Glory's tick and the two mages' Holy
         * Radiance heals included, else INVALID.
         *
         * `protectorEveryHeal`: `per cast: <n>/<n>/<n>/<n>/<n>/<n>`, the heals of 94289 on himself in each step. OK at
         * `per cast: 1/1/1/1/1/1`: each targeted heal gives one, the tick and the pulses and the other two mages' heals
         * of Holy Radiance none. On the base of the wave: BUG at `per cast: 0/0/0/0/0/0`.
         */
        class PaladinProtectorEveryHeal : public ProtectorBase
        {
        public:
            PaladinProtectorEveryHeal()
                : ProtectorBase("paladin-protector-every-heal", 2131, "protectorEveryHeal") {}

        protected:
            uint32 StepCount() const override { return 6; }
            uint32 StepMs(uint32 k) const override { return (k == 3 || k == 5) ? 8000 : 5000; }

            void Stage(Player& /*p*/) override
            {
                for (float degrees : { 30.0f, -30.0f })
                {
                    if (Player* mate = InjuredFriend(CLASS_MAGE, kFriendYards, degrees, kHalf))
                    {
                        m_others.push_back(mate->GetObjectGuid());
                    }
                }
                m_rec.Note(U(uint32(m_others.size())) + " of 2 more mages spawned");
            }

            void Act(St& st, uint32 k, Player& p, Player& mate) override
            {
                p.Auras().RemoveAurasDueToSpell(kLongWordGlyph);
                for (ObjectGuid const& guid : m_others)
                {
                    if (Player* other = sPlayerRegistry.Find(guid))
                    {
                        HealthTo(*other, kHalf);
                    }
                }
                switch (k)
                {
                    case 0: CastBy(st, k, p, kHolyLight, &mate); break;
                    case 1: CastBy(st, k, p, kDivineLight, &mate); break;
                    case 2: CastBy(st, k, p, kHolyShockSpell, &mate); break;
                    case 3:
                        PutAura(&p, kLongWordGlyph, &p);
                        SetHolyPower(p, 3);
                        CastBy(st, k, p, kWordOfGlory, &mate);
                        break;
                    case 4: CastBy(st, k, p, kLayOnHands, &mate); break;
                    default: CastBy(st, k, p, kHolyRadiance, &mate); break;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 6))
                {
                    return "BUG(the steps did not all run, or " + U(uint32(st.steps.size())) + " steps came of 6)";
                }
                if (!m_friend || m_others.size() != 2)
                {
                    return "INVALID(the friend or the two more mages were not staged)";
                }
                uint32 const casts[6] = { kHolyLight, kDivineLight, kHolyShockSpell, kWordOfGlory, kLayOnHands,
                                          kHolyRadiance };
                uint32 const heals[6] = { kHolyLight, kDivineLight, kHolyShockHealSpell, kWordOfGlory, kLayOnHands,
                                          kHolyRadiance };
                for (uint32 k = 0; k < 6; ++k)
                {
                    std::string const refused = Refusal(st, k, casts[k]);
                    if (!refused.empty())
                    {
                        return refused;
                    }
                    if (HealsBy(k, st.player, m_friend, heals[k]).count == 0)
                    {
                        return "INVALID(step " + U(k) + ": the heal of " + U(heals[k]) + " on the friend did not land)";
                    }
                }
                if (HealTicksBy(3, st.player, m_friend, kWordOfGlory).count == 0)
                {
                    return "INVALID(step 3: Word of Glory's heal over time made no tick)";
                }
                for (ObjectGuid const& guid : m_others)
                {
                    if (HealsBy(5, st.player, guid, kHolyRadiance).count == 0)
                    {
                        return "INVALID(step 5: Holy Radiance did not heal the two more mages)";
                    }
                }
                std::vector<int64> counts;
                bool ok = true;
                for (uint32 k = 0; k < 6; ++k)
                {
                    uint32 const count = HealsBy(k, st.player, st.player, kProtectorHeal).count;
                    counts.push_back(int64(count));
                    ok = ok && count == 1;
                }
                return "per cast: " + Slashed(counts) + (ok ? "(OK: " : "(BUG: ") +
                       "each targeted heal on another unit heals him once, Word of Glory's tick, Holy Radiance's pulses "
                       "and its heals on the other two mages none)";
            }
        };

        /**
         * S2132 `paladin-protector-own-heal`: the paladin of 2130 with the mastery, his Beacon of Light on a second
         * friend (20 yards behind him), and the friend 8 yards ahead. Step 0 (2.5 s) puts the Beacon on the holder. Step
         * 1 (6 s): Flash of Light at the friend, which Protector of the Innocent answers with his own heal (94289).
         * That heal is proved to be nobody's else: Beacon of Light's heals on the holder (53652) number the one copy of
         * Flash of Light's and no more, and the mastery's absorb (86273) stands on no unit that is he himself.
         * Each cast and its Beacon copy and the friend's absorb are proved to have landed, else INVALID.
         *
         * `protectorOwnHeal`: `protector <n>, beacon copies of it <n>, absorbs from it <n>`: the heals of 94289 on
         * himself, the copies of the holder beyond the one of Flash of Light, the absorbs on himself. OK at
         * `protector 1, beacon copies of it 0, absorbs from it 0`. On the base of the wave: BUG at `protector 0, ...`.
         * The notes of the staging read the "can proc from procs" bit (0x04000000 of AttributesEx3) of the Beacon's
         * aura 53651, the mastery 76669 and Ancient Healer 86674: the client's data holds it on the first two.
         */
        class PaladinProtectorOwnHeal : public ProtectorBase
        {
        public:
            PaladinProtectorOwnHeal()
                : ProtectorBase("paladin-protector-own-heal", 2132, "protectorOwnHeal") {}

        protected:
            uint32 StepCount() const override { return 2; }
            uint32 StepMs(uint32 k) const override { return k == 0 ? 2500 : 6000; }

            void Stage(Player& /*p*/) override
            {
                m_others.clear();
                if (Player* holder = InjuredFriend(CLASS_MAGE, kHolderYards, 180.0f, kHalf))
                {
                    m_others.push_back(holder->GetObjectGuid());
                }
                m_rec.Note(std::string("the Beacon's holder ") + (m_others.empty() ? "not spawned" : "spawned"));
                for (uint32 aura : { 53651u, 76669u, 86674u })
                {
                    SpellEntry const* entry = sSpellStore.LookupEntry(aura);
                    m_rec.Note("AttributesEx3 bit 0x04000000 of " + U(aura) + ": " +
                               ((entry && entry->HasAttribute(SPELL_ATTR_EX3_CAN_PROC_FROM_PROCS)) ? "present" : "absent"));
                }
            }

            void Act(St& st, uint32 k, Player& p, Player& mate) override
            {
                Player* holder = m_others.empty() ? NULL : sPlayerRegistry.Find(m_others[0]);
                if (!holder)
                {
                    return;
                }
                HealthTo(*holder, kHalf);
                if (k == 0)
                {
                    st.seen[k].reads["beacon"] = BeaconOn(p, *holder) ? 1 : 0;
                    return;
                }
                CastBy(st, k, p, kFlashOfLight, &mate);
            }

            void ReadAtEnd(St& st, uint32 k, Player& p, Player& mate) override
            {
                if (k != 1)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["shields"] = int64(ShieldsOn(p));
                reads["friendShield"] = ShieldOf(mate, p.GetObjectGuid()).present ? 1 : 0;
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 2))
                {
                    return "BUG(the steps did not all run, or " + U(uint32(st.steps.size())) + " steps came of 2)";
                }
                if (!m_friend || m_others.empty())
                {
                    return "INVALID(the friend or the Beacon's holder was not staged)";
                }
                if (Kept(st, 0, "beacon") != 1)
                {
                    return "INVALID(the Beacon of Light did not stand on the holder)";
                }
                std::string const refused = Refusal(st, 1, kFlashOfLight);
                if (!refused.empty())
                {
                    return refused;
                }
                ObjectGuid const holder = m_others[0];
                if (HealsBy(1, st.player, m_friend, kFlashOfLight).count == 0)
                {
                    return "INVALID(step 1: Flash of Light did not heal the friend)";
                }
                uint32 const copies = HealsBy(1, st.player, holder, kBeaconCopy).count;
                if (copies == 0)
                {
                    return "INVALID(step 1: the Beacon of Light made no copy of Flash of Light's heal)";
                }
                if (Kept(st, 1, "friendShield") != 1)
                {
                    return "INVALID(step 1: the mastery left no absorb on the friend, so none could be read on him)";
                }
                uint32 const protector = HealsBy(1, st.player, st.player, kProtectorHeal).count;
                uint32 const extra = copies - 1;
                int64 const absorbs = Kept(st, 1, "shields");
                std::string const value = "protector " + U(protector) + ", beacon copies of it " + U(extra) +
                                          ", absorbs from it " + std::to_string(absorbs);
                bool const ok = protector == 1 && extra == 0 && absorbs == 0;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Protector of the Innocent's heal on himself is no heal of the Beacon's holder to copy and none "
                       "of the mastery's to shield; Flash of Light's shield and copy go to the friend and the Beacon's "
                       "holder)";
            }
        };

        /**
         * The stage of the self-heal scenario: a level 85 human paladin with the Holy path and Enlightened
         * Judgements (rank 1), Protector of the Innocent (rank 3), Infusion of Light (the points that Conviction asks
         * for) and Conviction (rank 3), at his full health but for the step's act.
         */
        class SelfHealBase : public PaladinHolyScenario
        {
        public:
            SelfHealBase(char const* name, int order, char const* category)
                : PaladinHolyScenario(name, order, category) {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return PaladinTalents(Appended(HolyPath(), { kEnlightenedRank1, kProtectorRank3, kInfusionRank2,
                                                             kConvictionRank3 }));
            }

            std::vector<SpellPrint> Prints() const override { return SelfHealPrints(); }

            void AfterStage(Player& p) override
            {
                m_rec.Note(std::string("he holds Conviction rank 3 ") + (p.HasSpell(kConvictionRank3) ? "yes" : "no") +
                           ", Protector rank 3 " + (p.HasSpell(kProtectorRank3) ? "yes" : "no") +
                           ", Enlightened Judgements rank 1 " + (p.HasSpell(kEnlightenedRank1) ? "yes" : "no"));
            }
        };

        /**
         * S2134 `paladin-self-heals`: the paladin of SelfHealBase, each of the two talents' heals (94289 by Protector
         * of the Innocent, 87188 by Enlightened Judgements) cast at himself as the talent's aura casts it (triggered,
         * with the talent's aura as the cause, his health at 30 percent), three steps of 3 s each:
         *  - plain: the heal's roll forced to no crit;
         *  - spell power: 20000 spell power put on him, the roll forced to no crit;
         *  - crit: the spell power still on, the roll forced to a crit, his Conviction (20053) taken off before the
         *    cast and read at the end.
         * Each heal is judged against the band of `(mid +- half) x done x modifiers` from the data (ScaledBaseOf), with
         * the share of the spell power, the coefficient of the effect times it, within 1.5 percent and 4 points.
         *
         * `selfHeals`: `<heal> <kind>/<kind>/<kind>, conviction <n>/<n>/<n>` for each heal, a kind `crit` for a heal
         * logged as a crit, `power` for an amount that holds the spell power share (and not without it), `base` for
         * one that holds the base alone, `none` for no heal or one out of both bands, and the stacks of Conviction
         * after each step. OK at `94289 base/power/crit, conviction 0/0/1; 87188 base/power/crit, conviction 0/0/1`: both
         * heals take his spell power, can crit, and a crit of either gives Conviction. The base of the wave does the
         * first two and casts the heal for no proc of Conviction's: BUG at `conviction 0/0/0` for each.
         */
        class PaladinSelfHeals : public SelfHealBase
        {
        public:
            PaladinSelfHeals() : SelfHealBase("paladin-self-heals", 2134, "selfHeals") {}

        protected:
            void AfterStage(Player& p) override
            {
                SelfHealBase::AfterStage(p);
                m_powerOn = false;
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(WaitRead(kStepMs, kStepMs - kReadBeforeEndMs));
                }
                return steps;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (!p)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    DropForced();
                    SpellAuraHolder const* conviction = p->Auras().GetSpellAuraHolder(kConvictionBuff, p->GetObjectGuid());
                    reads["conviction"] = conviction ? int64(conviction->GetStackAmount()) : 0;
                    return;
                }
                uint32 const heal = k < 3 ? kProtectorHeal : kEnlightenedHeal;
                uint32 const talent = k < 3 ? kProtectorRank3 : kEnlightenedRank1;
                uint32 const kind = k % 3;
                DropForced();
                p->Auras().RemoveAurasDueToSpell(kConvictionBuff);
                if (kind == 0 && m_powerOn)
                {
                    p->ApplySpellPowerBonus(kSpellPower, false);
                    m_powerOn = false;
                }
                if (kind == 1)
                {
                    p->ApplySpellPowerBonus(kSpellPower, true);
                    m_powerOn = true;
                }
                HealthTo(*p, 30.0f);
                reads["linked"] = p->Auras().GetAura(talent, EFFECT_INDEX_0) ? 1 : 0;
                KeepTerms(*p, reads, heal);
                if (kind == 2)
                {
                    NextHealCrits(*p);
                }
                else
                {
                    NextHealPlain(*p);
                }
                p->CastSpell(p, heal, true, NULL, p->Auras().GetAura(talent, EFFECT_INDEX_0));
                DropForced();
                m_rec.Note("step " + U(k) + ": the heal " + U(heal) + " cast at himself as the aura of " + U(talent) +
                           " casts it");
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(uint32(st.steps.size())) + " steps came of " +
                           U(kSteps) + ")";
                }
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    if (Kept(st, k, "term") != 1 || Kept(st, k, "linked") != 1)
                    {
                        return "INVALID(step " + U(k) + ": the data did not hold the scaled values, or the talent's "
                               "aura was not on him)";
                    }
                }
                if (Kept(st, 1, "power") < kSpellPower || Kept(st, 4, "power") < kSpellPower)
                {
                    return "INVALID(the spell power did not reach his healing power: " +
                           std::to_string(Kept(st, 1, "power")) + ")";
                }
                std::string value;
                bool ok = true;
                for (uint32 h = 0; h < 2; ++h)
                {
                    uint32 const heal = h == 0 ? kProtectorHeal : kEnlightenedHeal;
                    std::string kinds;
                    std::string stacks;
                    for (uint32 i = 0; i < 3; ++i)
                    {
                        uint32 const k = h * 3 + i;
                        kinds += (i ? "/" : "") + KindOf(st, k, HealsBy(k, st.player, st.player, heal));
                        stacks += (i ? "/" : "") + std::to_string(Kept(st, k, "conviction"));
                    }
                    value += (h ? "; " : "") + U(heal) + " " + kinds + ", conviction " + stacks;
                    ok = ok && kinds == "base/power/crit" && stacks == "0/0/1";
                }
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "each heal cast plain, with spell power and with a crit holds the base alone, then the share of "
                       "the spell power at its coefficient, then a crit, and the crit gives Conviction one stack)";
            }

        private:
            static constexpr uint32 kSteps = 6;
            static constexpr uint32 kStepMs = 3000;

            /// What the act reads of the terms of effect 0 of `spellId`, kept in `reads`: the mid and the half roll of
            /// its scaled base, his healing power, the share it gives (the effect's coefficient), the done percents
            /// (thousandths) and the percent the spell modifiers make of 100. `term` is 1 when the data held the
            /// scaled values.
            void KeepTerms(Player& p, std::map<std::string, int64>& reads, uint32 spellId)
            {
                ScaledBase const base = ScaledBaseOf(spellId, EFFECT_INDEX_0, p.getLevel());
                reads["term"] = base.ok ? 1 : 0;
                int32 const power = std::max(p.Combat().SpellBaseHealingBonusDone(SPELL_SCHOOL_MASK_HOLY), 0);
                float done = 1.0f;
                UnitAuras::AuraList const& percents = p.Auras().GetAurasByType(SPELL_AURA_MOD_HEALING_DONE_PERCENT);
                for (UnitAuras::AuraList::const_iterator i = percents.begin(); i != percents.end(); ++i)
                {
                    done *= (100.0f + float((*i)->GetModifier()->m_amount)) / 100.0f;
                }
                float mod = 100.0f;
                if (SpellModMgr* mods = p.GetSpellMods())
                {
                    mods->ApplySpellMod(spellId, SPELLMOD_DAMAGE, mod);
                }
                reads["mid"] = base.mid;
                reads["half"] = base.half;
                reads["power"] = power;
                reads["share"] = int64(int32(float(power) * base.coefficient));
                reads["done"] = int64(std::lround(done * 1000.0f));
                reads["mod"] = int64(std::lround(mod));
            }

            /// Whether `amount` lies in the band of the heal of step `k`: `(mid +- half [+ the spell power share]) x the
            /// done percents x the modifiers' percent`, with a slack of 1.5 percent and 4 points.
            static bool Fits(St const& st, uint32 k, int64 amount, bool withShare)
            {
                double const factor = double(Kept(st, k, "done")) / 1000.0 * double(Kept(st, k, "mod")) / 100.0;
                double const centre = double(Kept(st, k, "mid") + (withShare ? Kept(st, k, "share") : 0)) * factor;
                double const reach = double(Kept(st, k, "half")) * factor + 0.015 * centre + 4.0;
                return std::fabs(double(amount) - centre) <= reach;
            }

            static std::string KindOf(St const& st, uint32 k, HealSum const& sum)
            {
                if (sum.count != 1)
                {
                    return "none";
                }
                if (sum.crit)
                {
                    return "crit";
                }
                if (Fits(st, k, sum.whole, true) && !Fits(st, k, sum.whole, false))
                {
                    return "power";
                }
                return Fits(st, k, sum.whole, false) ? "base" : "none";
            }

            bool m_powerOn = false;
        };
    }

    void RegisterPaladinProtectorOfTheInnocentScenarios(Runner& r)
    {
        r.Register(new PaladinProtectorOfTheInnocent());
        r.Register(new PaladinProtectorEveryHeal());
        r.Register(new PaladinProtectorOwnHeal());
        r.Register(new PaladinSelfHeals());
    }
}
