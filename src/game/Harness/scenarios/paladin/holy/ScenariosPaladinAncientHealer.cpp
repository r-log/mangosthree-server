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
#include "entities/creature/Pet.h"
#include "entities/player/PlayerRegistry.h"
#include "spells/hooks/AuraHandle.h"

#include <cstdlib>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPaladinAncientHealer.cpp
 * @brief The scenarios of the Holy form of Guardian of Ancient Kings: the paladin's next five single-target heals are
 * each repeated by the guardian, in full on the healed unit and for a tenth on the allies within 10 yards of it (2160),
 * what does not count among the heals (2161), the end of the aura with the form (2162), the copy of a critical
 * heal on a unit under a healing-taken percent, with Avenging Wrath on him (2163), and the copy of a heal on a whole
 * unit
 * and of Lay on Hands (2165).
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        constexpr uint32 kGuardianSpell = 86150;            ///< Guardian of Ancient Kings (casts his tree's form)
        constexpr uint32 kHolyForm = 86669;                 ///< the Holy form: the guardian and the aura of the paladin
        constexpr uint32 kHealerAura = 86674;               ///< "your next 5 heals", on the paladin
        constexpr uint32 kLightOfTheKings = 86678;          ///< the guardian's heal
        constexpr uint32 kHealerCreature = 46499;           ///< the Holy form's guardian
        constexpr uint32 kBeaconCopySpell = 53652;          ///< Beacon of Light's copy of a heal
        constexpr uint32 kAvengingWrath = 31884;            ///< aura 136 on him: 20 percent more healing done
        constexpr uint32 kLayOnHands = 633;

        constexpr uint32 kFlashOfLight = 19750;
        constexpr uint32 kHolyLight = 635;
        constexpr uint32 kDivineLight = 82326;
        constexpr uint32 kWordOfGlory = 85673;
        constexpr uint32 kLightOfDawn = 85222;
        constexpr uint32 kHolyRadiance = 82327;
        constexpr uint32 kJudgementSpell = 20271;

        /// A step's length and how long before its end it is read (after the longest cast of a step). The form and its
        /// aura
        /// last 30 s, so the five heals of 2160 come in steps of 3.5 s, read 0.3 s before their end (the longest cast,
        /// Divine
        /// Light's, is 3 s) and the last read is made 27.7 s after the form.
        constexpr uint32 kStepMs = 5500;
        constexpr uint32 kReadBeforeEndMs = 500;
        constexpr uint32 kShortStepMs = 3500;
        constexpr uint32 kShortReadBeforeEndMs = 300;
        constexpr float kHurtPercent = 50.0f;               ///< the health of the units the heals are for

        /// The fingerprints of what the four scenarios cast or put on him beyond the Holy prints: Guardian of Ancient
        /// Kings (86150), its Holy form (86669), the aura (86674) and the guardian's heal (86678), the heals the
        /// scenarios cast and Light of Dawn, Holy Radiance and its pulse (86452) and Judgement, as prints.py writes
        /// them
        /// from the client data.
        std::vector<SpellPrint> const& AncientHealerPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
// 86150: 26 fields, fnv 0eb4e195
{ 86150, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 86669: 49 fields, fnv 24d0bb4d
{ 86669, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 46499 }, { "eff0.EffectMiscValue_1", 3158 }, { "eff0.EffectRadiusIndex_0", 7 }, { "eff0.ImplicitTarget_0", 64 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 86674: 26 fields, fnv 9b50fda6
{ 86674, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 86678: 49 fields, fnv d3d9c6d0
{ 86678, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 10 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 13 }, { "eff1.ImplicitTarget_0", 31 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 85222: 49 fields, fnv b70caf81
{ 85222, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1040657154 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 10 }, { "eff0.ImplicitTarget_0", 59 }, { "eff1.present", 1 }, { "eff1.Effect", 10 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1040657154 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 82327: 72 fields, fnv bdf01644
{ 82327, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 226 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 10 }, { "eff1.EffectBasePoints", 48 }, { "eff1.EffectBonusCoefficient", 1048877990 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 12 }, { "eff1.EffectRadiusIndex_1", 13 }, { "eff1.EffectRealPointsPerLevel", 1061997773 }, { "eff1.ImplicitTarget_0", 63 }, { "eff1.ImplicitTarget_1", 31 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 30 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 9 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 86452: 26 fields, fnv ac1a9d42
{ 86452, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectBonusCoefficient", 1027906470 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.ImplicitTarget_0", 63 }, { "eff0.ImplicitTarget_1", 31 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 20271: 26 fields, fnv cea984e9
{ 20271, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 85673: 49 fields, fnv f03171dd
{ 85673, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 49 }, { "eff0.EffectBonusCoefficient", 1045824537 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 11 }, { "eff0.EffectRealPointsPerLevel", 1061997773 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 8 }, { "eff1.EffectAuraPeriod", 2000 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1024363122 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 635: 26 fields, fnv 5cada969
{ 635, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 49 }, { "eff0.EffectBonusCoefficient", 1054682907 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 11 }, { "eff0.EffectRealPointsPerLevel", 1061997773 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 19750: 26 fields, fnv aa15475e
{ 19750, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 80 }, { "eff0.EffectBonusCoefficient", 1063054737 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 13 }, { "eff0.EffectRealPointsPerLevel", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 82326: 26 fields, fnv 6570111f
{ 82326, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 49 }, { "eff0.EffectBonusCoefficient", 1066636673 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 11 }, { "eff0.EffectRealPointsPerLevel", 1061997773 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 31884: 72 fields, fnv 24166043
{ 31884, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 136 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 11 }, { "eff2.EffectSpellClassMask.Flags", 549755813888 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 633: 26 fields, fnv 97926bf8
{ 633, { { "eff0.present", 1 }, { "eff0.Effect", 67 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * What the four scenarios share: a level 85 human paladin of the Holy tree (HolyDeepPath, so Holy Shock is his
         * first primary spell and the form is Holy's), taught Guardian of Ancient Kings, the five heals, Light of Dawn,
         * Holy Radiance and Judgement, and the friends the scenario places. The form is cast as the cast handler makes
         * it, at himself, after his cooldown, its category's and the global cooldown are taken off.
         */
        class AncientHealerScenario : public PaladinHolyScenario
        {
        public:
            AncientHealerScenario(char const* name, int order, char const* ownCategory)
                : PaladinHolyScenario(name, order, ownCategory) {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return PaladinTalents(HolyDeepPath());
            }

            std::vector<uint32> KitSpells() const override
            {
                return Appended(HolyMasteryKit(), { kGuardianSpell, kFlashOfLight, kHolyLight, kDivineLight,
                                                    kWordOfGlory, kLightOfDawn, kHolyRadiance, kJudgementSpell,
                                                    kLayOnHands });
            }

            std::vector<SpellPrint> Prints() const override { return HolyPrints(AncientHealerPrints()); }

            /// The player `guid` names; NULL when none is found.
            static Player* Friend(ObjectGuid const& guid) { return guid ? sPlayerRegistry.Find(guid) : NULL; }

            /// The form cast at himself as the cast handler makes it (the spell id cast, 0 when the spellbook refuses
            /// it), after the guardians of an earlier cast are ended.
            int64 CastForm(Player& p, uint32 k)
            {
                // A form still held (on a base nothing ends it when its guardian dies) is refreshed by a second cast
                // and summons nothing: the earlier form and its aura are taken off first, as the first cast finds
                // none.
                EndGuardiansOf(p, kHealerCreature);
                p.Auras().RemoveAurasDueToSpell(kHolyForm);
                p.Auras().RemoveAurasDueToSpell(kHealerAura);
                ReadyAgain(p, kGuardianSpell);
                SetMana(p, p.GetMaxPower(POWER_MANA));
                return int64(CastAsHandler(&p, kGuardianSpell, &p, uint8(k + 1)));
            }

            /// `spell` at `target`, made ready first with his mana full (and three Holy Power for Word of Glory and
            /// Light of Dawn); the spell id cast, 0 when the spellbook refuses it.
            int64 CastAt(Player& p, Unit& target, uint32 spell, uint32 k)
            {
                ReadyAgain(p, spell);
                SetMana(p, p.GetMaxPower(POWER_MANA));
                if (spell == kWordOfGlory || spell == kLightOfDawn)
                {
                    SetHolyPower(p, kMaxHolyPower);
                }
                return int64(CastAsHandler(&p, spell, &target, uint8(k + 1)));
            }

            /// What step k's read keeps of the form: his aura 86674 and the form, the guardian and its guid, and the
            /// count the aura's holder holds in its script word (-1 for no aura).
            static void ReadForm(std::map<std::string, int64>& reads, Player& p)
            {
                reads["held"] = Holds(&p, kHealerAura);
                reads["form"] = Holds(&p, kHolyForm);
                Pet* const guardian = GuardianOf(p, kHealerCreature).guardian;
                reads["guardian"] = guardian ? 1 : 0;
                reads["guardianGuid"] = guardian ? int64(guardian->GetObjectGuid().GetRawValue()) : 0;
                SpellAuraHolder* aura = p.Auras().GetSpellAuraHolder(kHealerAura, p.GetObjectGuid());
                reads["used"] = aura ? int64(AuraHandle(*aura).ScriptWord(EFFECT_INDEX_0)) : -1;
            }

            /// A friend of `classId` in his group at `yards` and `degrees` from `around`, hurt to the staged health;
            /// its
            /// guid, empty when the spawn failed.
            ObjectGuid Ally(Player& around, uint8 classId, float yards, float degrees)
            {
                Player* mate = FriendCaster(classId);
                if (!mate)
                {
                    return ObjectGuid();
                }
                PlaceAt(around, *mate, yards, degrees);
                HealthTo(*mate, kHurtPercent);
                return mate->GetObjectGuid();
            }

            /// `unit` hurt to the staged health again.
            static void Hurt(Unit* unit)
            {
                if (unit)
                {
                    HealthTo(*unit, kHurtPercent);
                }
            }

            /// The first heal of `spell` on `target` in step k's windows, put in `out`; false when there is none.
            bool HealOn(HealSeen& out, uint32 k, uint32 spell, ObjectGuid const& target) const
            {
                std::vector<HealSeen> const heals = HealsOf(k, spell);
                HealSeen const* heal = FindHeal(heals, spell, target);
                if (heal)
                {
                    out = *heal;
                }
                return heal != NULL;
            }

            /// How many heals of `spell` on `target` step k's windows hold.
            uint32 HealCount(uint32 k, uint32 spell, ObjectGuid const& target) const
            {
                uint32 count = 0;
                for (HealSeen const& heal : HealsOf(k, spell))
                {
                    count += heal.target == target.GetRawValue() ? 1 : 0;
                }
                return count;
            }
        };

        /**
         * S2160 `paladin-ancient-healer-five`: the Holy form's aura repeats the paladin's next five single-target
         * heals, each in full on the healed unit and for a tenth on the allies within 10 yards of it, and is gone after
         * the fifth while the guardian stands. A level 85 human paladin of the Holy tree (HolyDeepPath) with his spell
         * crit taken to none (NoCrit); a mage of his group 12 yards to his left at half its health, a priest 5 yards
         * from it and a warlock 15 yards from it, each at half its health. Eight steps of 3.5 s, each acting at its
         * start
         * with the cast made as the cast handler makes it (his cooldown, its category's and the global cooldown off,
         * his
         * mana full, three Holy Power for Word of Glory) and read 0.3 s before its end:
         *  - 0: Guardian of Ancient Kings, the form; read: 86674 held, the guardian found;
         *  - 1 to 7: Flash of Light, Holy Light, Holy Shock, Divine Light, Word of Glory and Flash of Light twice at
         *   the
         *    mage (Holy Shock's heal is 25914); read: the heal on the mage, the guardian's heal (86678) on the mage, on
         *    the priest and on the warlock.
         * The first five each give one copy on the mage whose amount (the heal as logged, with its overheal) equals the
         * heal's, and one on the priest of a tenth of it (rounded down); the warlock, beyond 10 yards of the mage, gets
         * none; the sixth and the seventh give none, and after them 86674 is gone and the guardian stands.
         *
         * `ancientHealerFive`: `aura=<yes|no>,copies=<seven counts>,equal=<yes|no>,tenth=<yes|no>,
         * caster=<guardian|other>,far=<count>,after=<held|gone>/<guardian|no-guardian>`, `caster` the logged caster
         * of the copies on the mage. OK at `aura=yes,copies=1/1/1/1/1/0/0,equal=yes,tenth=yes,caster=guardian,far=0,
         * after=gone/guardian`. BUG on the base with the part of Holy that has no form code (the form only
         * summons): `aura=no,copies=0/0/0/0/0/0/0,equal=no,tenth=no,caster=other,far=0,after=gone/guardian`. INVALID
         * when the spellbook refuses a cast, a friend did not spawn, the form summoned no guardian or a heal of the
         * paladin did not land.
         */
        class PaladinAncientHealerFive : public AncientHealerScenario
        {
        public:
            PaladinAncientHealerFive()
                : AncientHealerScenario("paladin-ancient-healer-five", 2160, "ancientHealerFive") {}

        protected:
            void AfterStage(Player& p) override
            {
                m_rec.Note(std::string("his spell crit taken to none: ") + (NoCrit(p) ? "held" : "not held"));
                m_friend = ObjectGuid();
                m_close = ObjectGuid();
                m_far = ObjectGuid();
                if (Player* healed = InjuredFriend(CLASS_MAGE, kHealedYards, kHealedDegrees, kHurtPercent))
                {
                    m_friend = healed->GetObjectGuid();
                    m_close = Ally(*healed, CLASS_PRIEST, kCloseYards, 0.0f);
                    m_far = Ally(*healed, CLASS_WARLOCK, kFarYards, 180.0f);
                }
                bool const staged = m_friend && m_close && m_far;
                m_rec.Note(std::string("the three friends: ") + (staged ? "spawned" : "not spawned"));
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(WaitRead(kShortStepMs, kShortStepMs - kShortReadBeforeEndMs));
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
                    ReadForm(reads, *p);
                    if (k == kSteps - 1)
                    {
                        GroupBreak(*p);
                    }
                    return;
                }
                Player* healed = Friend(m_friend);
                if (!healed)
                {
                    return;
                }
                DropForced();
                Hurt(healed);
                Hurt(Friend(m_close));
                Hurt(Friend(m_far));
                reads["cast"] = k == 0 ? CastForm(*p, k) : CastAt(*p, *healed, kCasts[k - 1], k);
                m_rec.Note("step " + U(k) + ": cast " + std::to_string(reads["cast"]));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (!m_friend || !m_close || !m_far)
                {
                    return "INVALID(a friend was not staged)";
                }
                if (Kept(st, 0, "cast") != int64(kGuardianSpell) || Kept(st, 0, "form") != 1 ||
                    Kept(st, 0, "guardian") != 1)
                {
                    return "INVALID(the form was refused by the spellbook, its aura did not land or it summoned no "
                           "guardian)";
                }
                int64 const guardianGuid = Kept(st, 0, "guardianGuid");
                std::vector<int64> copies;
                bool equal = true;
                bool byGuardian = true;
                bool tenth = true;
                uint32 distant = 0;
                for (uint32 i = 0; i < kHeals; ++i)
                {
                    uint32 const k = i + 1;
                    if (Kept(st, k, "cast") != int64(kCasts[i]))
                    {
                        return "INVALID(step " + U(k) + ": the cast was refused by the spellbook)";
                    }
                    HealSeen heal;
                    if (!HealOn(heal, k, kHealed[i], m_friend))
                    {
                        return "INVALID(step " + U(k) + ": the heal of the paladin did not land on the mage)";
                    }
                    copies.push_back(int64(HealCount(k, kLightOfTheKings, m_friend)));
                    if (i < kRepeats)
                    {
                        HealSeen copy;
                        HealSeen beside;
                        bool const found = HealOn(copy, k, kLightOfTheKings, m_friend);
                        equal = equal && found && copy.Whole() == heal.Whole();
                        byGuardian = byGuardian && found && int64(copy.caster) == guardianGuid;
                        tenth = tenth && HealOn(beside, k, kLightOfTheKings, m_close) &&
                                beside.Whole() == heal.Whole() / 10;
                    }
                    distant += HealCount(k, kLightOfTheKings, m_far);
                }
                bool const held = Kept(st, 0, "held") == 1;
                bool const afterHeld = Kept(st, kSteps - 1, "held") == 1;
                bool const afterGuardian = Kept(st, kSteps - 1, "guardian") == 1;
                std::vector<int64> const wanted = { 1, 1, 1, 1, 1, 0, 0 };
                std::string const value = std::string("aura=") + Word(held) + ",copies=" + Slashed(copies) +
                                          ",equal=" + Word(equal) + ",tenth=" + Word(tenth) + ",caster=" +
                                          (byGuardian ? "guardian" : "other") + ",far=" + U(distant) +
                                          ",after=" + (afterHeld ? "held" : "gone") + "/" +
                                          (afterGuardian ? "guardian" : "no-guardian");
                bool const ok = held && copies == wanted && equal && tenth && byGuardian && distant == 0 &&
                                !afterHeld && afterGuardian;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "the form gives him 86674; each of his next five heals (Flash of Light, Holy Light, Holy Shock, "
                       "Divine Light, Word of Glory) is repeated by the guardian once on the healed mage for the "
                       "whole amount and once on the ally 5 yards from it for a tenth, never on the one 15 yards "
                       "away; the sixth and seventh heals are not; 86674 is gone after the fifth and the guardian "
                       "stands)";
            }

        private:
            static constexpr uint32 kHeals = 7;
            static constexpr uint32 kRepeats = 5;
            static constexpr uint32 kSteps = kHeals + 1;
            static constexpr float kHealedYards = 12.0f;
            static constexpr float kHealedDegrees = 90.0f;
            static constexpr float kCloseYards = 5.0f;
            static constexpr float kFarYards = 15.0f;
            /// The casts of steps 1 to 7 and the heals they log: Holy Shock's cast is 20473 and its heal 25914.
            static constexpr uint32 kCasts[kHeals] = { kFlashOfLight, kHolyLight, kHolyShockSpell, kDivineLight,
                                                       kWordOfGlory, kFlashOfLight, kFlashOfLight };
            static constexpr uint32 kHealed[kHeals] = { kFlashOfLight, kHolyLight, kHolyShockHealSpell, kDivineLight,
                                                        kWordOfGlory, kFlashOfLight, kFlashOfLight };

            ObjectGuid m_friend;
            ObjectGuid m_close;
            ObjectGuid m_far;
        };

        /**
         * S2161 `paladin-ancient-healer-not-counted`: Light of Dawn, Holy Radiance, Enlightened Judgements' heal and
         * a Judgement give the guardian nothing to repeat and the aura no count; the next Flash of Light is repeated
         * and the aura has four heals left. A level 85 human paladin of the Holy tree (HolyDeepPath, Enlightened
         * Judgements 2/2 among it) with his spell crit taken to none; a mage of his group 8 yards ahead of him at half
         * its health, and the Camel three yards ahead. Five steps of 5.5 s, each acting at its start with the cast made
         * as
         * the cast handler makes it and read 0.5 s before its end:
         *  - 0: the form;
         *  - 1: Light of Dawn (three Holy Power) with the mage in front of him;
         *  - 2: Holy Radiance at the mage (its pulses heal him and the allies around him);
         *  - 3: Seal of Righteousness put on him (Judgement is refused with no seal: the caster aura state), then
         *    Judgement at the Camel, every roll of it a plain hit (Enlightened Judgements heals on it);
         *  - 4: Flash of Light at the mage; read: the aura's count in its holder's script word, the first effect's.
         *
         * `ancientHealerNotCounted`: `stray=<86678 heals in step 1>/<step 2>/<step 3>,flash=<86678 heals on the mage in
         * step 4>,left=<5 less the count>`. OK at `stray=0/0/0,flash=1,left=4`. BUG on the base with no form code:
         * `stray=0/0/0,flash=0,left=none`. INVALID when the spellbook refuses a cast, the friend did not spawn or a
         * heal
         * the step is for (Light of Dawn's, the Radiance's, Enlightened Judgements', the Flash of Light's) did not
         * land.
         */
        class PaladinAncientHealerNotCounted : public AncientHealerScenario
        {
        public:
            PaladinAncientHealerNotCounted()
                : AncientHealerScenario("paladin-ancient-healer-not-counted", 2161, "ancientHealerNotCounted") {}

        protected:
            void AfterStage(Player& p) override
            {
                m_rec.Note(std::string("his spell crit taken to none: ") + (NoCrit(p) ? "held" : "not held"));
                m_friend = ObjectGuid();
                if (Player* healed = InjuredFriend(CLASS_MAGE, kHealedYards, 0.0f, kHurtPercent))
                {
                    m_friend = healed->GetObjectGuid();
                }
                m_rec.Note(std::string("the friend ") + (m_friend ? "spawned" : "not spawned"));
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

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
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
                    ReadForm(reads, *p);
                    if (k == kSteps - 1)
                    {
                        GroupBreak(*p);
                    }
                    return;
                }
                Player* healed = Friend(m_friend);
                if (!healed || !camel)
                {
                    return;
                }
                DropForced();
                Hurt(healed);
                camel->SetHealth(camel->GetMaxHealth());
                switch (k)
                {
                    case 0:
                        reads["cast"] = CastForm(*p, k);
                        break;
                    case 1:
                        reads["cast"] = CastAt(*p, *healed, kLightOfDawn, k);
                        break;
                    case 2:
                        reads["cast"] = CastAt(*p, *healed, kHolyRadiance, k);
                        break;
                    case 3:
                        // Judgement is refused (caster aura state) with no seal on him
                        reads["sealed"] = EnterSeal(*p, kSealOfRighteousness) ? 1 : 0;
                        ForceCleanHit(*p);
                        Force(*p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                        Force(*p, Combat::ForcedRoll::MagicResist, Combat::ForcedOutcome::Hit);
                        Force(*p, Combat::ForcedRoll::PartialResist, Combat::ForcedOutcome::Hit);
                        reads["cast"] = CastAt(*p, *camel, kJudgementSpell, k);
                        break;
                    default:
                        reads["cast"] = CastAt(*p, *healed, kFlashOfLight, k);
                        break;
                }
                m_rec.Note("step " + U(k) + ": cast " + std::to_string(reads["cast"]));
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
                    return "INVALID(his friend was not staged)";
                }
                static uint32 const casts[kSteps] = { kGuardianSpell, kLightOfDawn, kHolyRadiance, kJudgementSpell,
                                                      kFlashOfLight };
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    if (Kept(st, k, "cast") != int64(casts[k]))
                    {
                        return "INVALID(step " + U(k) + ": the cast was refused by the spellbook)";
                    }
                }
                if (Kept(st, 0, "form") != 1 || Kept(st, 0, "guardian") != 1 || Kept(st, 3, "sealed") != 1)
                {
                    return "INVALID(the form's aura did not land, it summoned no guardian, or no seal stood for the "
                           "Judgement)";
                }
                HealSeen heal;
                bool const dawn = HealOn(heal, 1, kLightOfDawn, m_friend);
                bool const radiance = HealOn(heal, 2, kHolyRadiance, m_friend) ||
                                      HealOn(heal, 2, kHolyRadiancePulse, m_friend);
                bool const judgements = !HealsOf(3, kEnlightenedJudgementsHeal).empty();
                bool const flash = HealOn(heal, 4, kFlashOfLight, m_friend);
                if (!dawn || !radiance || !judgements || !flash)
                {
                    return std::string("INVALID(a heal the steps are for did not land: Light of Dawn ") + Word(dawn) +
                           ", Holy Radiance " + Word(radiance) + ", Enlightened Judgements " + Word(judgements) +
                           ", Flash of Light " + Word(flash) + ")";
                }
                std::vector<int64> stray;
                for (uint32 k = 1; k <= 3; ++k)
                {
                    stray.push_back(int64(HealsOf(k, kLightOfTheKings).size()));
                }
                uint32 const flashCopies = HealCount(4, kLightOfTheKings, m_friend);
                int64 const used = Kept(st, 4, "used");
                std::string const left = used < 0 ? std::string("none") : std::to_string(int64(kRepeats) - used);
                std::string const value = "stray=" + Slashed(stray) + ",flash=" + U(flashCopies) + ",left=" + left;
                bool const ok = stray == std::vector<int64>({ 0, 0, 0 }) && flashCopies == 1 && used == 1;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Light of Dawn, Holy Radiance with its pulses and a Judgement with Enlightened Judgements' "
                       "heal are repeated by nobody and use none of the five; the Flash of Light after them is "
                       "repeated once on the mage and leaves four)";
            }

        private:
            static constexpr uint32 kSteps = 5;
            static constexpr float kHealedYards = 8.0f;
            static constexpr uint32 kRepeats = 5;
            static constexpr uint32 kHolyRadiancePulse = 86452;
            static constexpr uint32 kEnlightenedJudgementsHeal = 87189;

            ObjectGuid m_friend;
        };

        /**
         * S2162 `paladin-ancient-healer-end`: the aura ends with the form, whether the guardian is killed or the 30 s
         * run out. A level 85 human paladin of the Holy tree (HolyDeepPath) and the Camel three yards ahead. Four steps
         * of 5.5 s, each acting at its start and read 0.5 s before its end:
         *  - 0: the form cast as the cast handler makes it; read: 86674 held;
         *  - 1: the Camel deals the guardian its health as plain damage; read: the guardian dead, the form and 86674
         *    gone;
         *  - 2: the form again (the guardians of the first pass ended by call first); read: 86674 held;
         *  - 3: the form's holder set to no time left (Expire: the unit removes it at its next update, where the 30 s
         *    would end it); read: the form and 86674 gone.
         *
         * `ancientHealerEnd`: `on=<yes|no>/<yes|no>,killed=<aura>/<form>,expired=<aura>/<form>`, the first pair what
         * step 0 and step 2 read of 86674, the others `held` or `gone` for 86674 and the form after the guardian's
         * death
         * and after the expiry. OK at `on=yes/yes,killed=gone/gone,expired=gone/gone`. BUG on the base with no form
         * code: `on=no/no,killed=gone/held,expired=gone/gone` (nothing ends the form when its guardian dies, and the
         * form is still held at the read, inside its 30 s; 86674 is never on). INVALID when the spellbook refuses a
         * cast, a form did not land or the guardian was not found or did not die.
         */
        class PaladinAncientHealerEnd : public AncientHealerScenario
        {
        public:
            PaladinAncientHealerEnd()
                : AncientHealerScenario("paladin-ancient-healer-end", 2162, "ancientHealerEnd") {}

        protected:
            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(WaitRead(kStepMs, kStepMs - kReadBeforeEndMs));
                }
                return steps;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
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
                    ReadForm(reads, *p);
                    if (k == kKillStep)
                    {
                        // The dead guardian is unsummoned now, after the read: Unsummon takes effect at the next
                        // update, and a form cast in the same act as the call summons nothing while it still stands.
                        EndGuardiansOf(*p, kHealerCreature);
                    }
                    return;
                }
                if (!camel)
                {
                    return;
                }
                switch (k)
                {
                    case kFormA:
                    case kFormB:
                        reads["cast"] = CastForm(*p, k);
                        break;
                    case kKillStep:
                    {
                        Pet* guardian = GuardianOf(*p, kHealerCreature).guardian;
                        reads["found"] = guardian ? 1 : 0;
                        if (guardian)
                        {
                            camel->Combat().DealDamage(guardian, guardian->GetHealth(), NULL, DIRECT_DAMAGE,
                                                       SPELL_SCHOOL_MASK_NORMAL, NULL, false);
                            reads["killed"] = guardian->IsAlive() ? 0 : 1;
                        }
                        break;
                    }
                    default:
                    {
                        SpellAuraHolder* form = p->Auras().GetSpellAuraHolder(kHolyForm, p->GetObjectGuid());
                        reads["found"] = form ? 1 : 0;
                        if (form)
                        {
                            AuraHandle(*form).Expire();
                        }
                        break;
                    }
                }
                m_rec.Note("step " + U(k) + ": " + std::to_string(reads["cast"]) + " cast, found " +
                           std::to_string(reads["found"]) + ", killed " + std::to_string(reads["killed"]));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (!st.staged)
                {
                    return "INVALID(he was not staged)";
                }
                for (uint32 k : { kFormA, kFormB })
                {
                    if (Kept(st, k, "cast") != int64(kGuardianSpell) || Kept(st, k, "form") != 1 ||
                        Kept(st, k, "guardian") != 1)
                    {
                        return "INVALID(step " + U(k) + ": the form was refused by the spellbook, did not land or "
                               "summoned no guardian)";
                    }
                }
                if (Kept(st, kKillStep, "found") != 1 || Kept(st, kKillStep, "killed") != 1 ||
                    Kept(st, kExpireStep, "found") != 1)
                {
                    return "INVALID(the guardian was not found or did not die, or the form's holder was not found)";
                }
                bool const onA = Kept(st, kFormA, "held") == 1;
                bool const onB = Kept(st, kFormB, "held") == 1;
                bool const killedAura = Kept(st, kKillStep, "held") == 1;
                bool const killedForm = Kept(st, kKillStep, "form") == 1;
                bool const expiredAura = Kept(st, kExpireStep, "held") == 1;
                bool const expiredForm = Kept(st, kExpireStep, "form") == 1;
                std::string const value = std::string("on=") + Word(onA) + "/" + Word(onB) + ",killed=" +
                                          (killedAura ? "held" : "gone") + "/" + (killedForm ? "held" : "gone") +
                                          ",expired=" + (expiredAura ? "held" : "gone") + "/" +
                                          (expiredForm ? "held" : "gone");
                bool const ok = onA && onB && !killedAura && !killedForm && !expiredAura && !expiredForm;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "the form gives him 86674, and 86674 goes with the form in both passes: when its guardian is "
                       "killed, and when its 30 s run out)";
            }

        private:
            static constexpr uint32 kSteps = 4;
            static constexpr uint32 kFormA = 0;
            static constexpr uint32 kKillStep = 1;
            static constexpr uint32 kFormB = 2;
            static constexpr uint32 kExpireStep = 3;
        };

        /**
         * S2163 `paladin-ancient-healer-crit`: a critical heal on a unit under a healing-taken percent is repeated in
         * full, as a plain heal, and the copy starts no Beacon copy and no mastery shield. A level 85 human paladin of
         * the Holy tree (HolyDeepPath: Beacon of Light, and the mastery that shields) and two friends of his group, a
         * mage 12 yards to his left (the healed one, at half its health, 50 percent more healing taken) and a priest 12
         * yards to his right (the Beacon's holder). Four steps of 5.5 s, each acting at its start and read 0.5 s before
         * its
         * end:
         *  - 0: his Beacon of Light on the priest (the area aura stands 1.5 s on);
         *  - 1: with no form, Avenging Wrath (31884, 20 percent more healing done: an aura 136 of his, which the copy
         *    must not take a second time) put on him, the mage's absorb of the mastery taken off, 50 percent more
         *    healing taken put on the mage, the next heal made a crit (NextHealCrits) and a Flash of Light at him;
         * read:
         *    the heal and its Beacon copy on the priest, and the absorb 86273 the mage holds from it, as a share of the
         *    heal;
         *  - 2: the form;
         *  - 3: the same as step 1.
         *
         * `ancientHealerCrit`: `copy=<equal|differs|none>,crit=<heal yes|no>/<copy yes|no>,beacon=<Beacon copies in
         * step
         * 1>/<in step 3>,shield=<absorb share in step 1>/<in step 3>` (shares in hundredths of a percent). OK at
         * `copy=equal,crit=yes/no,beacon=1/1,shield=<s>/<s>` with the two shares within 3 hundredths: the copy heals
         * for
         * what the heal healed, cannot crit, gives the Beacon's holder no second copy and the mage no second absorb.
         * BUG on the base with no form code: `copy=none,crit=yes/no,beacon=1/1,shield=<s>/<s>`. With the form and
         * Light of the Ancient Kings taking his healing-done percent a second time (the done bonus not kept off it):
         * `copy=differs` (1.2 times the heal). INVALID when the spellbook refuses a cast, a friend did not spawn, the
         * form summoned no guardian, a forced crit did not land, Avenging Wrath is absent at a heal or at its read, no
         * absorb stands in step 1 or no Beacon copy comes in step 1.
         */
        class PaladinAncientHealerCrit : public AncientHealerScenario
        {
        public:
            PaladinAncientHealerCrit()
                : AncientHealerScenario("paladin-ancient-healer-crit", 2163, "ancientHealerCrit") {}

        protected:
            void AfterStage(Player& p) override
            {
                m_friend = ObjectGuid();
                m_holder = ObjectGuid();
                Player* healed = InjuredFriend(CLASS_MAGE, kSideYards, 90.0f, kHurtPercent);
                Player* holder = InjuredFriend(CLASS_PRIEST, kSideYards, -90.0f, kHurtPercent);
                m_friend = healed ? healed->GetObjectGuid() : ObjectGuid();
                m_holder = holder ? holder->GetObjectGuid() : ObjectGuid();
                m_rec.Note(std::string("the two friends: ") + (healed && holder ? "spawned" : "not spawned") +
                           "; his mastery aura 76669 holds " + U(uint32(MasteryPoints(p))) + " points");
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
                Player* healed = Friend(m_friend);
                Player* holder = Friend(m_holder);
                if (!p || !healed || !holder)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    DropForced();
                    ReadForm(reads, *p);
                    reads["wrathRead"] = Holds(p, kAvengingWrath);
                    reads["shield"] = int64(ShieldOf(*healed, p->GetObjectGuid()).amount);
                    if (k == kSteps - 1)
                    {
                        GroupBreak(*p);
                    }
                    return;
                }
                DropForced();
                if (k == 0)
                {
                    reads["beacon"] = BeaconOn(*p, *holder) ? 1 : 0;
                }
                else if (k == kFormStep)
                {
                    reads["cast"] = CastForm(*p, k);
                }
                else
                {
                    Hurt(healed);
                    p->Auras().RemoveAurasDueToSpell(kAvengingWrath);
                    PutAura(p, kAvengingWrath, p);
                    reads["wrath"] = Holds(p, kAvengingWrath);
                    reads["taken"] = HealingTaken(*healed, kTakenPercent) ? 1 : 0;
                    healed->Auras().RemoveAurasDueToSpell(kIlluminatedShieldSpell);
                    NextHealCrits(*p);
                    reads["cast"] = CastAt(*p, *healed, kFlashOfLight, k);
                }
                m_rec.Note("step " + U(k) + ": cast " + std::to_string(reads["cast"]));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (!m_friend || !m_holder)
                {
                    return "INVALID(a friend was not staged)";
                }
                if (Kept(st, 0, "beacon") != 1 || Kept(st, kFormStep, "cast") != int64(kGuardianSpell) ||
                    Kept(st, kFormStep, "form") != 1 || Kept(st, kFormStep, "guardian") != 1)
                {
                    return "INVALID(the Beacon did not stand, or the form was refused by the spellbook, did not land "
                           "or "
                           "summoned no guardian)";
                }
                for (uint32 k : { kControlStep, kCopyStep })
                {
                    if (Kept(st, k, "cast") != int64(kFlashOfLight) || Kept(st, k, "taken") != 1)
                    {
                        return "INVALID(step " + U(k) + ": the cast was refused by the spellbook, or the healing taken "
                               "was not put on the mage)";
                    }
                    if (Kept(st, k, "wrath") != 1 || Kept(st, k, "wrathRead") != 1)
                    {
                        return "INVALID(step " + U(k) + ": Avenging Wrath was not on him at the cast, or ran out "
                               "before the heal was read)";
                    }
                }
                HealSeen control;
                HealSeen heal;
                if (!HealOn(control, kControlStep, kFlashOfLight, m_friend) ||
                    !HealOn(heal, kCopyStep, kFlashOfLight, m_friend) || !control.crit || !heal.crit)
                {
                    return "INVALID(a Flash of Light did not land on the mage, or its forced crit did not land)";
                }
                int64 const controlShare = ShareHundredths(Kept(st, kControlStep, "shield"), control.Whole());
                int64 const copyShare = ShareHundredths(Kept(st, kCopyStep, "shield"), heal.Whole());
                uint32 const controlBeacon = HealCount(kControlStep, kBeaconCopySpell, m_holder);
                uint32 const copyBeacon = HealCount(kCopyStep, kBeaconCopySpell, m_holder);
                if (controlShare == 0 || controlBeacon == 0)
                {
                    return "INVALID(no absorb stood on the mage, or no Beacon copy came, in the step with no form)";
                }
                HealSeen copy;
                bool const found = HealOn(copy, kCopyStep, kLightOfTheKings, m_friend);
                bool const equal = found && copy.Whole() == heal.Whole();
                std::string const copyWord = !found ? "none" : equal ? "equal" : "differs";
                std::string const value = "copy=" + copyWord + ",crit=" + Word(heal.crit) + "/" +
                                          Word(found && copy.crit) + ",beacon=" + U(controlBeacon) + "/" +
                                          U(copyBeacon) + ",shield=" + std::to_string(controlShare) + "/" +
                                          std::to_string(copyShare);
                bool const ok = equal && !copy.crit && controlBeacon == 1 && copyBeacon == 1 &&
                                std::llabs(copyShare - controlShare) <= kShareToleranceHundredths;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "a Flash of Light that crits on a mage with 50 percent more healing taken is repeated by the "
                       "guardian for the same amount, as a plain heal; the copy gives the Beacon's holder no second "
                       "heal and the mage no second absorb)";
            }

        private:
            static constexpr uint32 kSteps = 4;
            static constexpr uint32 kControlStep = 1;
            static constexpr uint32 kFormStep = 2;
            static constexpr uint32 kCopyStep = 3;
            static constexpr float kSideYards = 12.0f;
            static constexpr int32 kTakenPercent = 50;
            static constexpr int64 kShareToleranceHundredths = 3;

            ObjectGuid m_friend;
            ObjectGuid m_holder;
        };

        /**
         * S2165 `paladin-ancient-healer-whole`: a heal on a unit that is whole (all of it overheal) and Lay on Hands
         * are repeated like any other of the five, and the guardian is the caster the copy is logged for. A level 85
         * human paladin of the Holy tree (HolyDeepPath) with his spell crit taken to none and a mage of his group 12
         * yards to his left. Three steps of 5.5 s, each acting at its start and read 0.5 s before its end:
         *  - 0: the form;
         *  - 1: the mage at full health, a Flash of Light at him;
         *  - 2: the mage at half his health, Lay on Hands at him.
         *
         * `ancientHealerWhole`: `aura=<yes|no>,flash=<equal|differs|none>,lay=<equal|differs|none>,
         * caster=<guardian|other>`, each `equal` when the guardian's heal (86678) on the mage holds the amount of the
         * heal it repeats (the whole of it, overheal included) and `caster` the logged caster of the copies. OK at
         * `aura=yes,flash=equal,lay=equal,caster=guardian`. BUG on the base with no form code:
         * `aura=no,flash=none,lay=none,caster=other`. INVALID when the spellbook refuses a cast, the friend did not
         * spawn, the form summoned no guardian, or a heal of the paladin was not logged (a heal of a whole unit that
         * the log leaves out would be this).
         */
        class PaladinAncientHealerWhole : public AncientHealerScenario
        {
        public:
            PaladinAncientHealerWhole()
                : AncientHealerScenario("paladin-ancient-healer-whole", 2165, "ancientHealerWhole") {}

        protected:
            void AfterStage(Player& p) override
            {
                m_rec.Note(std::string("his spell crit taken to none: ") + (NoCrit(p) ? "held" : "not held"));
                m_friend = ObjectGuid();
                if (Player* healed = InjuredFriend(CLASS_MAGE, kSideYards, 90.0f, kHurtPercent))
                {
                    m_friend = healed->GetObjectGuid();
                }
                m_rec.Note(std::string("the friend ") + (m_friend ? "spawned" : "not spawned"));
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
                Player* healed = Friend(m_friend);
                if (!p || !healed)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    DropForced();
                    ReadForm(reads, *p);
                    if (k == kSteps - 1)
                    {
                        GroupBreak(*p);
                    }
                    return;
                }
                DropForced();
                if (k == 0)
                {
                    reads["cast"] = CastForm(*p, k);
                }
                else if (k == kFlashStep)
                {
                    HealthTo(*healed, 100.0f);
                    reads["cast"] = CastAt(*p, *healed, kFlashOfLight, k);
                }
                else
                {
                    Hurt(healed);
                    reads["cast"] = CastAt(*p, *healed, kLayOnHands, k);
                }
                m_rec.Note("step " + U(k) + ": cast " + std::to_string(reads["cast"]));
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
                    return "INVALID(his friend was not staged)";
                }
                if (Kept(st, 0, "cast") != int64(kGuardianSpell) || Kept(st, 0, "form") != 1 ||
                    Kept(st, 0, "guardian") != 1 || Kept(st, kFlashStep, "cast") != int64(kFlashOfLight) ||
                    Kept(st, kLayStep, "cast") != int64(kLayOnHands))
                {
                    return "INVALID(a cast was refused by the spellbook, or the form did not land or summoned no "
                           "guardian)";
                }
                HealSeen flash;
                HealSeen lay;
                if (!HealOn(flash, kFlashStep, kFlashOfLight, m_friend) ||
                    !HealOn(lay, kLayStep, kLayOnHands, m_friend))
                {
                    return "INVALID(a heal of the paladin on the mage was not logged)";
                }
                int64 const guardianGuid = Kept(st, 0, "guardianGuid");
                HealSeen flashCopy;
                HealSeen layCopy;
                bool const flashFound = HealOn(flashCopy, kFlashStep, kLightOfTheKings, m_friend);
                bool const layFound = HealOn(layCopy, kLayStep, kLightOfTheKings, m_friend);
                bool const byGuardian = flashFound && layFound && int64(flashCopy.caster) == guardianGuid &&
                                        int64(layCopy.caster) == guardianGuid;
                bool const flashEqual = flashFound && flashCopy.Whole() == flash.Whole();
                bool const layEqual = layFound && layCopy.Whole() == lay.Whole();
                bool const held = Kept(st, 0, "held") == 1;
                std::string const value = std::string("aura=") + Word(held) + ",flash=" +
                                          (!flashFound ? "none" : flashEqual ? "equal" : "differs") + ",lay=" +
                                          (!layFound ? "none" : layEqual ? "equal" : "differs") + ",caster=" +
                                          (byGuardian ? "guardian" : "other");
                bool const ok = held && flashEqual && layEqual && byGuardian;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "a Flash of Light on a whole mage and Lay on Hands are each repeated by the guardian for the "
                       "whole amount, the guardian being the logged caster)";
            }

        private:
            static constexpr uint32 kSteps = 3;
            static constexpr uint32 kFlashStep = 1;
            static constexpr uint32 kLayStep = 2;
            static constexpr float kSideYards = 12.0f;

            ObjectGuid m_friend;
        };
    }

    void RegisterPaladinAncientHealerScenarios(Runner& r)
    {
        r.Register(new PaladinAncientHealerFive());
        r.Register(new PaladinAncientHealerNotCounted());
        r.Register(new PaladinAncientHealerEnd());
        r.Register(new PaladinAncientHealerCrit());
        r.Register(new PaladinAncientHealerWhole());
    }
}
