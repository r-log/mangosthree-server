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
#include <set>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPaladinLightOfDawn.cpp
 * @brief The scenarios of Light of Dawn (85222): its charges, who it heals, Glyph of Light of Dawn and the Beacon and
 * shields it carries. Each reads the heal logs of his casts and the amounts the client's data gives them; none names a
 * Paladin:: leaf, so each builds and runs on a tree without the fix.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        constexpr uint32 kLightOfDawn = 85222;
        constexpr uint32 kGlyphOfLightOfDawn = 54940;
        constexpr uint32 kBeaconCopySpell = 53652;
        /// Spell power put on him for the steps that want it: enough that its share of one charge (0.132 of it) stands
        /// well clear of the roll of the heal's base (a twentieth either way).
        constexpr int32 kSpellPower = 20000;
        /// The width of Light of Dawn's cone in the client's data: SpellTargetRestrictions field 1 of 85222.
        constexpr int32 kConeDegrees = 180;

        /// The fingerprints of Light of Dawn (85222), Glyph of Light of Dawn (54940) and Divine Purpose (90174), as
        /// prints.py writes them from the client data. The cone's angle is no field of a fingerprint: each scenario
        /// reads it from the data itself.
        std::vector<SpellPrint> LightOfDawnPrints()
        {
            return
            {
// 85222: 49 fields, fnv b70caf81
{ 85222, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1040657154 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 10 }, { "eff0.ImplicitTarget_0", 59 }, { "eff1.present", 1 }, { "eff1.Effect", 10 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1040657154 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 54940: 49 fields, fnv 9123e2e3
{ 54940, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags2", 262144 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags2", 262144 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 90174: 26 fields, fnv f71915b3
{ 90174, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 562949953421312 }, { "eff0.EffectSpellClassMask.Flags2", 2154496 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
        }

        /**
         * What the Light of Dawn scenarios share: his cast of the spell with no unit target, as the client casts a
         * spell of self range (CastAsHandler needs a target), the terms of its heal read in the act, and the band of
         * an amount.
         */
        class LightOfDawnScenario : public PaladinHolyScenario
        {
        public:
            LightOfDawnScenario(char const* name, int order, char const* ownCategory)
                : PaladinHolyScenario(name, order, ownCategory) {}

        protected:
            std::vector<SpellPrint> Prints() const override { return HolyPrints(LightOfDawnPrints()); }

            /// His cast of `spellId` with no unit target, started as the cast handler starts one after the spellbook
            /// check; the spell's id, 0 when the spellbook refuses it.
            uint32 CastAtNothing(Player& p, uint32 spellId, uint8 castCount)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spellId);
                if (!info)
                {
                    m_rec.Note("no spell " + U(spellId));
                    return 0;
                }
                bool const known = p.HasActiveSpell(spellId) && !IsPassiveSpell(info);
                m_rec.Note(std::string("spellbook ") + (known ? "has it" : "refuses it"));
                if (!known)
                {
                    return 0;
                }
                SpellCastTargets targets;
                Spell* spell = new Spell(&p, info, false, p.GetObjectGuid(), NULL);
                spell->m_cast_count = castCount;
                spell->m_glyphIndex = 0;
                spell->SpellStart(&targets, NULL);
                return info->ID;
            }

            /// The act's staging of one cast: his cooldown and mana, his Holy Power set to `charges`.
            void ReadyCast(Player& p, uint32 charges)
            {
                ReadyAgain(p, kLightOfDawn);
                SetMana(p, p.GetMaxPower(POWER_MANA));
                m_rec.Note("his Holy Power set to " + U(SetHolyPower(p, charges)));
            }

            /// What the act reads of the terms of the heal's first effect, kept in `reads`: the mid and the half roll
            /// of its scaled base, his healing power, the share it gives (the effect's coefficient), the done
            /// percents (thousandths) and the percent the spell modifiers of the spell make of 100. `term` is 1
            /// when the data held the scaled values.
            void KeepTerms(Player& p, std::map<std::string, int64>& reads)
            {
                ScaledBase const base = ScaledBaseOf(kLightOfDawn, EFFECT_INDEX_0, p.getLevel());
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
                    mods->ApplySpellMod(kLightOfDawn, SPELLMOD_DAMAGE, mod);
                }
                reads["mid"] = base.mid;
                reads["half"] = base.half;
                reads["power"] = power;
                reads["share"] = int64(int32(float(power) * base.coefficient));
                reads["done"] = int64(std::lround(done * 1000.0f));
                reads["mod"] = int64(std::lround(mod));
                reads["angle"] = ConeDegrees();
                m_rec.Note("his healing power " + std::to_string(power) + ", the scaled base " +
                           std::to_string(base.mid) + " (a roll of " + std::to_string(base.half) + " either way), " +
                           "his done percents " + std::to_string(reads["done"]) + " thousandths, the spell modifiers " +
                           std::to_string(reads["mod"]) + " percent, the cone " + std::to_string(reads["angle"]) +
                           " degrees");
            }

            /// The cone's width in the client's data, SpellTargetRestrictions field 1; -1 when the data holds none.
            static int64 ConeDegrees()
            {
                SpellEntry const* spell = sSpellStore.LookupEntry(kLightOfDawn);
                SpellTargetRestrictionsEntry const* restrictions = spell ? spell->GetSpellTargetRestrictions() : NULL;
                return restrictions ? int64(std::lround(restrictions->MaxTargetRadius)) : -1;
            }

            /// Whether `amount` lies in the band of `charges` charges of step `k`: `(mid +- half [+ the spell power
            /// share]) x the done percents x the modifiers' percent x the charges`, with a slack of 1.5 percent and 4
            /// points.
            static bool Fits(St const& st, uint32 k, int64 amount, uint32 charges, bool withShare)
            {
                double const factor = double(Kept(st, k, "done")) / 1000.0 * double(Kept(st, k, "mod")) / 100.0 *
                                      double(charges);
                double const centre = double(Kept(st, k, "mid") + (withShare ? Kept(st, k, "share") : 0)) * factor;
                double const reach = double(Kept(st, k, "half")) * factor + 0.015 * centre + 4.0;
                return std::fabs(double(amount) - centre) <= reach;
            }

            /// The charges, 1 to 3, whose band holds `amount` in step `k` with the share of his spell power or
            /// without it; 0 when none does.
            static uint32 ChargesOf(St const& st, uint32 k, int64 amount)
            {
                for (uint32 charges = 1; charges <= 3; ++charges)
                {
                    if (Fits(st, k, amount, charges, true) || Fits(st, k, amount, charges, false))
                    {
                        return charges;
                    }
                }
                return 0;
            }

            /// The guids healed by `spell` in step `k` with the count of each, from `healer`.
            std::map<uint64, uint32> HealedIn(uint32 k, ObjectGuid healer, uint32 spell) const
            {
                std::map<uint64, uint32> healed;
                for (HealSeen const& heal : HealsOf(k, spell))
                {
                    if (heal.caster == healer.GetRawValue())
                    {
                        ++healed[heal.target];
                    }
                }
                return healed;
            }
        };

        /**
         * S2102 `paladin-light-of-dawn-charges`: a level 85 human paladin with Light of Dawn (the kit), his spell
         * crit taken to none (NoCrit) and a friend of his group 10 yards ahead at 50 percent of its health. Five steps
         * of 4 s, each cast with no target after his Holy Power is set (SetHolyPower):
         *  - 0, 1 and 2: 1, 2 and 3 Holy Power;
         *  - 3: 3 Holy Power with 20000 spell power put on him (ApplySpellPower);
         *  - 4: 3 Holy Power, the spell power on, and the next heal made a crit (NextHealCrits).
         * The friend's heal of each step is judged against the band of `(mid +- half) x done x modifiers x charges`
         * from the data (ScaledBaseOf), with the share of the spell power 0.132 of it (coefficient of the first
         * effect), within 1.5 percent and 4 points.
         *
         * `lightOfDawnCharges`: `charges=<n>/<n>/<n>,power=<yes|no>,crit=<yes|no>`: the charges whose band holds the
         * friend's heal in steps 0 to 2, whether step 3's heal holds the spell power share of every charge (and not
         * without it), whether step 4's heal is a crit. The record run: the base heals one charge always, with no spell
         * power and no crit: BUG at `charges=1/1/1,power=no,crit=no`; the head: OK at `charges=1/2/3,power=yes,
         * crit=yes`. The base never asks the crit roll, so the armed roll is dropped after the step.
         */
        class PaladinLightOfDawnCharges : public LightOfDawnScenario
        {
        public:
            PaladinLightOfDawnCharges()
                : LightOfDawnScenario("paladin-light-of-dawn-charges", 2102, "lightOfDawnCharges") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kLightOfDawn }; }

            void AfterStage(Player& p) override
            {
                m_rec.Note(std::string("his spell crit taken to none: ") + (NoCrit(p) ? "held" : "not held"));
                m_friend = ObjectGuid();
                if (Player* mate = InjuredFriend(CLASS_MAGE, kYards, 0.0f, kStagedPercent))
                {
                    m_friend = mate->GetObjectGuid();
                }
                m_rec.Note(std::string("the friend ") + (m_friend ? "spawned" : "not spawned"));
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kStepMs));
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
                if (atRead)
                {
                    DropForced();
                    if (k == kSteps - 1 && p)
                    {
                        GroupBreak(*p);
                    }
                    return;
                }
                Player* mate = p ? sPlayerRegistry.Find(m_friend) : NULL;
                if (!mate)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                DropForced();
                HealthTo(*mate, kStagedPercent);
                if (k == 3)
                {
                    p->ApplySpellPowerBonus(kSpellPower, true);
                }
                if (k == 4)
                {
                    NextHealCrits(*p);
                }
                ReadyCast(*p, kCharges[k]);
                KeepTerms(*p, reads);
                reads["cast"] = int64(CastAtNothing(*p, kLightOfDawn, uint8(k + 1)));
                m_rec.Note("step " + U(k) + ": Light of Dawn with " + U(kCharges[k]) + " Holy Power: cast " +
                           std::to_string(reads["cast"]));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (!m_friend)
                {
                    return "INVALID(the friend was not staged)";
                }
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    if (Kept(st, k, "cast") != int64(kLightOfDawn) || Kept(st, k, "term") != 1 ||
                        Kept(st, k, "angle") != kConeDegrees)
                    {
                        return "INVALID(step " + U(k) + ": the cast was refused by the spellbook, or the data did not "
                               "hold the scaled values or the cone of " + U(uint32(kConeDegrees)) + " degrees)";
                    }
                }
                if (Kept(st, 3, "power") < kSpellPower)
                {
                    return "INVALID(the spell power did not reach his healing power: " +
                           std::to_string(Kept(st, 3, "power")) + ")";
                }
                uint32 charges[kSteps] = {};
                HealSum sums[kSteps];
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    sums[k] = HealsBy(k, st.player, m_friend, kLightOfDawn);
                    charges[k] = sums[k].count == 1 ? ChargesOf(st, k, sums[k].whole) : 0;
                }
                bool const power = charges[3] != 0 && Fits(st, 3, sums[3].whole, charges[3], true) &&
                                   !Fits(st, 3, sums[3].whole, charges[3], false);
                bool const crit = sums[4].count == 1 && sums[4].crit;
                std::string const value = "charges=" + U(charges[0]) + "/" + U(charges[1]) + "/" + U(charges[2]) +
                                          ",power=" + Word(power) + ",crit=" + Word(crit);
                bool const ok = charges[0] == 1 && charges[1] == 2 && charges[2] == 3 && power && crit;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "cast with 1, 2 and 3 Holy Power the heal on the friend is one, two and three charges of the "
                       "spell's amount; with spell power the heal holds the share of every charge; with the next heal "
                       "made a crit it is a crit; the friend's heals by step: " + U(uint32(sums[0].whole)) + ", " +
                       U(uint32(sums[1].whole)) + ", " + U(uint32(sums[2].whole)) + ", " + U(uint32(sums[3].whole)) +
                       ", " + U(uint32(sums[4].whole)) + ")";
            }

        private:
            static constexpr uint32 kSteps = 5;
            static constexpr uint32 kStepMs = 4000;
            static constexpr float kYards = 10.0f;
            static constexpr float kStagedPercent = 50.0f;
            static constexpr uint32 kCharges[kSteps] = { 1, 2, 3, 3, 3 };

            ObjectGuid m_friend;
        };

        /**
         * What the two scenarios of the cone share: five members of his group at 10 yards, at 0, 30, 60, 80 and -80
         * degrees (0 ahead, positive to his left) at 40, 45, 50, 55 and 60 percent of their health, set again at each
         * step's act.
         */
        class LightOfDawnConeScenario : public LightOfDawnScenario
        {
        public:
            LightOfDawnConeScenario(char const* name, int order, char const* ownCategory)
                : LightOfDawnScenario(name, order, ownCategory) {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kLightOfDawn }; }

            /// Him at 90 percent, the members at their places and healths, the stranger and the sixth member (when
            /// the scenario has them) as the step wants. False when a unit is missing.
            bool Stand(Player& p, uint32 k)
            {
                if (m_members.size() != kMembers)
                {
                    return false;
                }
                HealthTo(p, kHisPercent);
                for (uint32 i = 0; i < kFive; ++i)
                {
                    Player* mate = sPlayerRegistry.Find(m_members[i]);
                    if (!mate)
                    {
                        return false;
                    }
                    PlaceAt(p, *mate, kYards, kDegrees[i]);
                    HealthTo(*mate, kPercents[i]);
                }
                if (Player* sixth = sPlayerRegistry.Find(m_members[kFive]))
                {
                    PlaceAt(p, *sixth, kYards, k == 0 ? kSixthDegrees : 180.0f);
                    HealthTo(*sixth, k == 0 ? kSixthPercent : kBehindPercent);
                }
                if (Player* stranger = sPlayerRegistry.Find(m_stranger))
                {
                    PlaceAt(p, *stranger, kYards, kStrangerDegrees);
                    HealthTo(*stranger, kStrangerPercent);
                }
                return true;
            }

            /// The five members, the sixth and (when `withOthers`) the stranger spawned by the act of staging.
            void Spawn(bool withOthers)
            {
                m_members.clear();
                m_stranger = ObjectGuid();
                for (uint32 i = 0; i < kFive; ++i)
                {
                    if (Player* mate = InjuredFriend(CLASS_MAGE, kYards, kDegrees[i], kPercents[i]))
                    {
                        m_members.push_back(mate->GetObjectGuid());
                    }
                }
                if (withOthers)
                {
                    if (Player* sixth = InjuredFriend(CLASS_MAGE, kYards, kSixthDegrees, kSixthPercent))
                    {
                        m_members.push_back(sixth->GetObjectGuid());
                    }
                    if (Player* stranger = InjuredStranger(CLASS_MAGE, kYards, kStrangerDegrees, kStrangerPercent))
                    {
                        m_stranger = stranger->GetObjectGuid();
                    }
                }
                m_rec.Note(U(uint32(m_members.size())) + " members spawned, the stranger " +
                           (m_stranger ? "spawned" : "not spawned"));
            }

            static constexpr uint32 kFive = 5;
            static constexpr uint32 kMembers = 6;                       ///< the five and the sixth (S2103)
            static constexpr float kYards = 10.0f;
            static constexpr float kDegrees[kFive] = { 0.0f, 30.0f, 60.0f, 80.0f, -80.0f };
            static constexpr float kPercents[kFive] = { 40.0f, 45.0f, 50.0f, 55.0f, 60.0f };
            static constexpr float kSixthDegrees = -45.0f;
            static constexpr float kSixthPercent = 95.0f;
            static constexpr float kBehindPercent = 20.0f;
            static constexpr float kStrangerDegrees = 10.0f;
            static constexpr float kStrangerPercent = 10.0f;
            static constexpr float kHisPercent = 90.0f;
            static constexpr uint32 kStepMs = 4000;

            std::vector<ObjectGuid> m_members;
            ObjectGuid m_stranger;
        };

        /**
         * S2103 `paladin-light-of-dawn-targets`: eight players, the harness's limit: him at 90 percent, five members
         * of his group at 0, 30, 60, 80 and -80 degrees at 40, 45, 50, 55 and 60 percent, a sixth member at -45
         * degrees at 95 percent and a stranger in no group at 10 degrees at 10 percent, all 10 yards from him. Two
         * steps, each with 3 Holy Power and a cast with no target; in the second the sixth member is moved behind him
         * (180 degrees) and set to 20 percent.
         *
         * `lightOfDawnTargets`: `members=<a>/<b>,stranger=<n>,least=<yes|no>,self=<n>,behind=<yes|no>`: how many of
         * the six members step 0 and step 1 healed, whether the stranger was healed in either step (1 or 0), whether
         * step 0 healed the sixth member (the least injured), how often he was healed (the count of each step, or the
         * one number when they are the same), whether step 1 healed the member behind him. The base's cone is 30
         * degrees wide: it holds the member ahead and the stranger at 10 degrees alone, and heals the stranger: BUG
         * at `members=1/1,stranger=1,least=no,self=1,behind=no`. The head heals the five most injured members of the
         * cone, none behind him and no stranger, and him once by his own effect: OK at
         * `members=5/5,stranger=0,least=no,self=1,behind=no`.
         */
        class PaladinLightOfDawnTargets : public LightOfDawnConeScenario
        {
        public:
            PaladinLightOfDawnTargets()
                : LightOfDawnConeScenario("paladin-light-of-dawn-targets", 2103, "lightOfDawnTargets") {}

        protected:
            void AfterStage(Player& p) override
            {
                m_rec.Note(std::string("his spell crit taken to none: ") + (NoCrit(p) ? "held" : "not held"));
                Spawn(true);
            }

            std::vector<Step> Steps() const override { return { Wait(kStepMs), Wait(kStepMs) }; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    DropForced();
                    if (k == kSteps - 1 && p)
                    {
                        GroupBreak(*p);
                    }
                    return;
                }
                if (!p || !Stand(*p, k) || !m_stranger)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                DropForced();
                ReadyCast(*p, 3);
                KeepTerms(*p, reads);
                reads["cast"] = int64(CastAtNothing(*p, kLightOfDawn, uint8(k + 1)));
                m_rec.Note("step " + U(k) + ": Light of Dawn with 3 Holy Power: cast " + std::to_string(reads["cast"]));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (m_members.size() != kMembers || !m_stranger)
                {
                    return "INVALID(the six members or the stranger were not staged)";
                }
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    if (Kept(st, k, "cast") != int64(kLightOfDawn) || Kept(st, k, "angle") != kConeDegrees)
                    {
                        return "INVALID(step " + U(k) + ": the cast was refused by the spellbook, or the data did not "
                               "hold the cone of " + U(uint32(kConeDegrees)) + " degrees)";
                    }
                }
                uint32 members[kSteps] = {};
                uint32 self[kSteps] = {};
                bool stranger = false;
                bool least = false;
                bool behind = false;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    std::map<uint64, uint32> const healed = HealedIn(k, st.player, kLightOfDawn);
                    for (uint32 i = 0; i < kMembers; ++i)
                    {
                        members[k] += healed.count(m_members[i].GetRawValue()) ? 1 : 0;
                    }
                    std::map<uint64, uint32>::const_iterator mine = healed.find(st.player.GetRawValue());
                    self[k] = mine == healed.end() ? 0 : mine->second;
                    stranger = stranger || healed.count(m_stranger.GetRawValue()) != 0;
                }
                least = HealedIn(0, st.player, kLightOfDawn).count(m_members[kFive].GetRawValue()) != 0;
                behind = HealedIn(1, st.player, kLightOfDawn).count(m_members[kFive].GetRawValue()) != 0;
                std::string const selfText = self[0] == self[1] ? U(self[0]) : U(self[0]) + "/" + U(self[1]);
                std::string const value = "members=" + U(members[0]) + "/" + U(members[1]) + ",stranger=" +
                                          (stranger ? "1" : "0") + ",least=" + Word(least) + ",self=" + selfText +
                                          ",behind=" + Word(behind);
                bool const ok = members[0] == 5 && members[1] == 5 && !stranger && !least && self[0] == 1 &&
                                self[1] == 1 && !behind;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "cast in a frontal cone of 180 degrees with six members in it the heal reaches the five most "
                       "injured, not the sixth at 95 percent; the stranger of no group is not healed; he is healed "
                       "once by his own effect; a member behind him is not healed even when the most injured)";
            }

        private:
            static constexpr uint32 kSteps = 2;
        };

        /**
         * S2104 `paladin-light-of-dawn-glyph`: the five members of S2103 (no sixth member and no stranger), two
         * steps with 3 Holy Power: the first without Glyph of Light of Dawn (54940, put on him as the GM aura command
         * puts an aura), the second with it.
         *
         * `lightOfDawnGlyph`: `members=<n>,self=<n>,each=<percent>`: how many members the glyphed cast healed, how
         * often it healed him, and the average heal of those members in percent of the unglyphed cast's amount (the
         * data's scaled base and his spell power share, times the done percents, times the charges that cast's heals
         * hold: one on the base, three on the head); within 5 points of 100 or 125 it reads as that, any other percent
         * is printed as it is (the roll of the base makes a heal of a twentieth either way). The base's cone holds the member
         * ahead alone and its heal is no spell heal, so the glyph's percent never reaches it: BUG at `members=1,self=1,
         * each=100`. The head heals the three most injured members and him, each a quarter more: OK at
         * `members=3,self=1,each=125`.
         */
        class PaladinLightOfDawnGlyph : public LightOfDawnConeScenario
        {
        public:
            PaladinLightOfDawnGlyph()
                : LightOfDawnConeScenario("paladin-light-of-dawn-glyph", 2104, "lightOfDawnGlyph") {}

        protected:
            void AfterStage(Player& p) override
            {
                m_rec.Note(std::string("his spell crit taken to none: ") + (NoCrit(p) ? "held" : "not held"));
                Spawn(false);
            }

            std::vector<Step> Steps() const override { return { Wait(kStepMs), Wait(kStepMs) }; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    DropForced();
                    if (k == kSteps - 1 && p)
                    {
                        GroupBreak(*p);
                    }
                    return;
                }
                if (!p || m_members.size() != kFive || !StandFive(*p))
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                DropForced();
                if (k == 1)
                {
                    PutAura(p, kGlyphOfLightOfDawn, p);
                }
                reads["glyph"] = Holds(p, kGlyphOfLightOfDawn);
                ReadyCast(*p, 3);
                KeepTerms(*p, reads);
                reads["cast"] = int64(CastAtNothing(*p, kLightOfDawn, uint8(k + 1)));
                m_rec.Note("step " + U(k) + ": Light of Dawn with 3 Holy Power, the glyph " +
                           (reads["glyph"] ? "on him" : "not on him") + ": cast " + std::to_string(reads["cast"]));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (m_members.size() != kFive)
                {
                    return "INVALID(the five members were not staged)";
                }
                if (Kept(st, 0, "glyph") != 0 || Kept(st, 1, "glyph") != 1)
                {
                    return "INVALID(the glyph was not off in step 0 and on in step 1)";
                }
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    if (Kept(st, k, "cast") != int64(kLightOfDawn) || Kept(st, k, "term") != 1)
                    {
                        return "INVALID(step " + U(k) + ": the cast was refused by the spellbook, or the data did not "
                               "hold the scaled values)";
                    }
                }
                // the members' heals of each step: the count and the average
                uint32 members = 0;
                double sum = 0.0;
                uint32 unglyphed = 0;
                double unglyphedSum = 0.0;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    for (HealSeen const& heal : HealsOf(k, kLightOfDawn))
                    {
                        for (uint32 i = 0; i < kFive; ++i)
                        {
                            if (heal.caster == st.player.GetRawValue() && heal.target == m_members[i].GetRawValue())
                            {
                                (k == 0 ? unglyphed : members) += 1;
                                (k == 0 ? unglyphedSum : sum) += double(heal.Whole());
                            }
                        }
                    }
                }
                uint32 const self = HealsBy(1, st.player, st.player, kLightOfDawn).count;
                // the nominal heal of the unglyphed cast: the charges whose band holds the average of its heals (the
                // base's cast is one charge always, the head's three), with the data's scaled base, his spell power
                // share and done percents of step 0 and without the glyph's modifier
                uint32 const charges = unglyphed > 0 ? ChargesOf(st, 0, int64(unglyphedSum / double(unglyphed))) : 0;
                double const nominal = double(Kept(st, 0, "mid") + Kept(st, 0, "share")) *
                                       double(Kept(st, 0, "done")) / 1000.0 * double(charges);
                int64 each = 0;
                if (members > 0 && nominal > 0.0)
                {
                    each = int64(std::lround(sum / double(members) / nominal * 100.0));
                    // within 5 points of a wanted percent reads as that percent; any other prints as it is
                    for (int64 wanted : { int64(100), int64(125) })
                    {
                        each = std::llabs(each - wanted) <= 5 ? wanted : each;
                    }
                }
                std::string const value = "members=" + U(members) + ",self=" + U(self) + ",each=" +
                                          std::to_string(each);
                bool const ok = members == 3 && self == 1 && each == 125;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "cast with the glyph on him the heal reaches the three most injured of five members and him "
                       "once, each heal a quarter more than the unglyphed cast's amount (the average of the members "
                       "healed is " + std::to_string(members ? int64(sum / double(members)) : 0) + " against " +
                       std::to_string(int64(nominal)) + " for " + U(charges) + " charges)";
            }

        private:
            static constexpr uint32 kSteps = 2;

            /// The five members at their places and healths, him at 90 percent.
            bool StandFive(Player& p)
            {
                HealthTo(p, kHisPercent);
                for (uint32 i = 0; i < kFive; ++i)
                {
                    Player* mate = sPlayerRegistry.Find(m_members[i]);
                    if (!mate)
                    {
                        return false;
                    }
                    PlaceAt(p, *mate, kYards, kDegrees[i]);
                    HealthTo(*mate, kPercents[i]);
                }
                return true;
            }
        };

        /**
         * S2105 `paladin-light-of-dawn-carry` (a guard: it reads the same on both trees): a level 85 human paladin
         * with the deep Holy path (Beacon of Light) and the mastery, his Beacon on a member 5 yards behind him at 60
         * percent of its health, himself at 40 percent and two friends 10 yards ahead, at 5 and -5 degrees, at 50 and
         * 55 percent. Two steps: 4 s for the Beacon's area aura to stand, then a cast with 3 Holy Power and no target,
         * the shields and the copies read at its end.
         *
         * `lightOfDawnCarry`: `shields=<n>,copies=<n>,share=<percent>`: how many of the three healed units (the two
         * friends and him) hold his Illuminated Healing absorb, how many Beacon copies (53652) the Beacon holder
         * took, and the copies' sum in percent of the heals' sum (the whole of each heal, none overhealed at these
         * healths), rounded. Both runs: `shields=3,copies=3,share=50`.
         */
        class PaladinLightOfDawnCarry : public LightOfDawnScenario
        {
        public:
            PaladinLightOfDawnCarry()
                : LightOfDawnScenario("paladin-light-of-dawn-carry", 2105, "lightOfDawnCarry") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return PaladinTalents(HolyDeepPath()); }

            std::vector<uint32> KitSpells() const override { return Appended({ kLightOfDawn }, HolyMasteryKit()); }

            void AfterStage(Player& p) override
            {
                m_rec.Note(std::string("his spell crit taken to none: ") + (NoCrit(p) ? "held" : "not held"));
                m_holder = ObjectGuid();
                m_ahead.clear();
                if (Player* holder = InjuredFriend(CLASS_MAGE, kBehindYards, 180.0f, kHolderPercent))
                {
                    m_holder = holder->GetObjectGuid();
                    m_rec.Note(std::string("his Beacon on the member behind him: ") +
                               (BeaconOn(p, *holder) ? "held" : "not held"));
                }
                for (uint32 i = 0; i < kAhead; ++i)
                {
                    if (Player* mate = InjuredFriend(CLASS_MAGE, kYards, kDegrees[i], kPercents[i]))
                    {
                        m_ahead.push_back(mate->GetObjectGuid());
                    }
                }
                m_rec.Note(U(uint32(m_ahead.size())) + " friends ahead spawned, the holder " +
                           (m_holder ? "spawned" : "not spawned"));
            }

            std::vector<Step> Steps() const override { return { Wait(kBeaconMs), Wait(kCastMs) }; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (k == 0 || !p)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    DropForced();
                    ReadShields(*p, reads);
                    GroupBreak(*p);
                    return;
                }
                Player* holder = sPlayerRegistry.Find(m_holder);
                if (!holder || m_ahead.size() != kAhead)
                {
                    return;
                }
                reads["beacon"] = Holds(holder, kBeaconSpell);
                HealthTo(*p, kHisPercent);
                HealthTo(*holder, kHolderPercent);
                for (uint32 i = 0; i < kAhead; ++i)
                {
                    Player* mate = sPlayerRegistry.Find(m_ahead[i]);
                    if (!mate)
                    {
                        return;
                    }
                    PlaceAt(*p, *mate, kYards, kDegrees[i]);
                    HealthTo(*mate, kPercents[i]);
                }
                DropForced();
                ReadyCast(*p, 3);
                KeepTerms(*p, reads);
                reads["cast"] = int64(CastAtNothing(*p, kLightOfDawn, uint8(k + 1)));
                m_rec.Note("step " + U(k) + ": Light of Dawn with 3 Holy Power: cast " + std::to_string(reads["cast"]));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (!m_holder || m_ahead.size() != kAhead || Kept(st, 1, "beacon") != 1 ||
                    Kept(st, 1, "cast") != int64(kLightOfDawn))
                {
                    return "INVALID(the friends or the Beacon holder were not staged, the Beacon was not on its holder "
                           "or the cast was refused by the spellbook)";
                }
                std::set<uint64> healed;
                int64 healedSum = 0;
                for (HealSeen const& heal : HealsOf(1, kLightOfDawn))
                {
                    if (heal.caster == st.player.GetRawValue())
                    {
                        healed.insert(heal.target);
                        healedSum += int64(heal.Whole());
                    }
                }
                HealSum const copies = HealsBy(1, st.player, m_holder, kBeaconCopySpell);
                int64 const share = healedSum > 0 ? int64(std::lround(double(copies.whole) * 100.0 / double(healedSum)))
                                                  : 0;
                int64 const shields = Kept(st, 1, "shields");
                std::string const value = "shields=" + std::to_string(shields) + ",copies=" + U(copies.count) +
                                          ",share=" + std::to_string(share);
                bool const ok = healed.size() == 3 && shields == 3 && copies.count == 3 && share == 50;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "cast with his Beacon on the member behind him and the mastery on, each of the three units "
                       "healed (the two friends ahead and himself by his own effect) holds an Illuminated Healing "
                       "absorb of his and the Beacon holder takes a copy of each heal at half of it; " +
                       U(uint32(healed.size())) + " units were healed for " + std::to_string(healedSum) + ")";
            }

        private:
            static constexpr uint32 kSteps = 2;
            static constexpr uint32 kAhead = 2;
            static constexpr uint32 kBeaconMs = 4000;
            static constexpr uint32 kCastMs = 4000;
            static constexpr float kBehindYards = 5.0f;
            static constexpr float kYards = 10.0f;
            static constexpr float kDegrees[kAhead] = { 5.0f, -5.0f };
            static constexpr float kPercents[kAhead] = { 50.0f, 55.0f };
            static constexpr float kHolderPercent = 60.0f;
            static constexpr float kHisPercent = 40.0f;

            std::vector<ObjectGuid> m_ahead;
            ObjectGuid m_holder;

            /// How many of the two friends ahead and himself hold his absorb 86273, kept as `shields`.
            void ReadShields(Player& p, std::map<std::string, int64>& reads)
            {
                int64 shields = ShieldOf(p, p.GetObjectGuid()).present ? 1 : 0;
                for (uint32 i = 0; i < m_ahead.size(); ++i)
                {
                    Player* mate = sPlayerRegistry.Find(m_ahead[i]);
                    shields += mate && ShieldOf(*mate, p.GetObjectGuid()).present ? 1 : 0;
                }
                reads["shields"] = shields;
                m_rec.Note("his absorb on the three healed units: " + std::to_string(shields));
            }
        };
    }

    void RegisterPaladinLightOfDawnScenarios(Runner& r)
    {
        r.Register(new PaladinLightOfDawnCharges());
        r.Register(new PaladinLightOfDawnTargets());
        r.Register(new PaladinLightOfDawnGlyph());
        r.Register(new PaladinLightOfDawnCarry());
    }
}
