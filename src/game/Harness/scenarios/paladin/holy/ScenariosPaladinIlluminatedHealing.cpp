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

#include "Harness/scenarios/paladin/PaladinScenarioHelpers.h"
#include "Harness/scenarios/paladin/holy/HolyScenarioHelpers.h"
#include "combat/SpellBonus.h"
#include "data/dbc/DBCStores.h"
#include "entities/player/PlayerRegistry.h"
#include "spells/data/SpellMgr.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <utility>
#include <string>
#include <vector>

/**
 * @file ScenariosPaladinIlluminatedHealing.cpp
 * @brief The scenarios of Illuminated Healing (2099 to 2101): the exact mastery percent of the shield, the shields of
 * two Holy paladins on one unit with the cap of a third of the paladin's health, and the shields Holy Radiance's
 * pulses leave.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what the three scenarios cast or put on him beyond the Holy prints (the mastery passive,
        /// Holy Radiance and its pulse, Lay on Hands, Flash of Light and the crit aura), as prints.py writes them from
        /// the client data.
        std::vector<SpellPrint> const& IlluminatedPrints()
        {
            static std::vector<SpellPrint> const prints = HolyPrints(
            {
// 86474: 26 fields, fnv d7de8265
{ 86474, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 318 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 82327: 72 fields, fnv bdf01644
{ 82327, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 226 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 10 }, { "eff1.EffectBasePoints", 48 }, { "eff1.EffectBonusCoefficient", 1048877990 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 12 }, { "eff1.EffectRadiusIndex_1", 13 }, { "eff1.EffectRealPointsPerLevel", 1061997773 }, { "eff1.ImplicitTarget_0", 63 }, { "eff1.ImplicitTarget_1", 31 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 30 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 9 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 86452: 26 fields, fnv ac1a9d42
{ 86452, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectBonusCoefficient", 1027906470 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.ImplicitTarget_0", 63 }, { "eff0.ImplicitTarget_1", 31 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 633: 26 fields, fnv 97926bf8
{ 633, { { "eff0.present", 1 }, { "eff0.Effect", 67 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 19750: 26 fields, fnv aa15475e
{ 19750, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 80 }, { "eff0.EffectBonusCoefficient", 1063054737 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 13 }, { "eff0.EffectRealPointsPerLevel", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 23434: 26 fields, fnv 6bb46cc2
{ 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /// The spells the three scenarios cast, by id.
        constexpr uint32 kIlluminatedHealingSpell = 76669;      ///< the mastery
        constexpr uint32 kFlashOfLightSpell = 19750;
        constexpr uint32 kLayOnHandsSpell = 633;
        constexpr uint32 kHolyRadianceSpell = 82327;
        constexpr uint32 kHolyRadiancePulseSpell = 86452;

        /// The health of the staged friends: a heal of any size leaves room.
        constexpr uint32 kFriendHealth = 200000;

        /// What the three scenarios share on top of the Holy base: the Holy path with the mastery passive, the spells
        /// of the scenario in his book, and the reads of the mastery's percent, of the shield held by a paladin on a
        /// unit and of a shield against the heal that made it.
        class IlluminatedScenario : public PaladinHolyScenario
        {
        public:
            IlluminatedScenario(char const* name, int order, char const* ownCategory)
                : PaladinHolyScenario(name, order, ownCategory) {}
        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return PaladinTalents(HolyPath()); }
            std::vector<uint32> KitSpells() const override { return Appended(HolyMasteryKit(), OwnSpells()); }
            /// The spells the scenario casts.
            virtual std::vector<uint32> OwnSpells() const = 0;

            /// The mastery's percent for `p`, as the data gives it: the coefficient of Illuminated Healing's first
            /// effect (1.5 a point) times his mastery points, read live; 0 when the data lacks the spell.
            static double MasteryPercentOf(Player const& p)
            {
                SpellEntry const* mastery = sSpellStore.LookupEntry(kIlluminatedHealingSpell);
                if (!mastery)
                {
                    return 0.0;
                }
                float const coefficient = MasteryCoefficient(mastery, mastery->GetSpellEffect(EFFECT_INDEX_0));
                return double(Combat::MasteryAmount(coefficient, p.GetFloatValue(PLAYER_MASTERY)));
            }
            /// The whole percent the mastery's aura holds (the amount of Illuminated Healing's first effect on him),
            /// which is what a shield worked out from the aura's amount follows; 0 when he holds none.
            static int64 WholePercentOf(Player& p)
            {
                Aura const* aura = p.Auras().GetAura(kIlluminatedHealingSpell, EFFECT_INDEX_0);
                return aura ? int64(aura->GetModifier()->m_amount) : 0;
            }
            /// The share a shield makes of the heal that made it, in hundredths of a percent, with the slack of
            /// `slack` points of the shield: the exact percent's hundredths when the shield lies within `slack` of
            /// the exact percent of `whole`, the whole percent's when it lies within `slack` of that, else the ratio.
            /// 0 when `whole` is 0.
            static int64 Snapped(int64 shield, int64 whole, int64 slack, double exactPercent, int64 wholePercent)
            {
                if (whole <= 0)
                {
                    return 0;
                }
                int64 const exact = int64(std::llround(double(whole) * exactPercent / 100.0));
                if (std::llabs(shield - exact) <= slack)
                {
                    return int64(std::llround(exactPercent * 100.0));
                }
                int64 const old = int64(std::llround(double(whole) * double(wholePercent) / 100.0));
                if (std::llabs(shield - old) <= slack)
                {
                    return wholePercent * 100;
                }
                return ShareHundredths(shield, whole);
            }
            /// `hundredths` as a percent with two places: 3333 is `33.33`.
            static std::string Percent(int64 hundredths)
            {
                char text[40];
                snprintf(text, sizeof(text), "%lld.%02lld", static_cast<long long>(hundredths / 100),
                         static_cast<long long>(hundredths % 100));
                return text;
            }
            /// The paladin's shield on `unit`, kept in `reads` under `key` (`<key>Present`, `<key>Amount`,
            /// `<key>Ms`).
            static void KeepShield(Unit const* unit, ObjectGuid paladin, char const* key,
                                   std::map<std::string, int64>& reads)
            {
                ShieldRead const read = unit ? ShieldOf(*unit, paladin) : ShieldRead{ false, 0, 0 };
                reads[std::string(key) + "Present"] = read.present ? 1 : 0;
                reads[std::string(key) + "Amount"] = read.amount;
                reads[std::string(key) + "Ms"] = read.msLeft;
            }
        };

        /**
         * S2099 `paladin-mastery-exact`: a level 85 human Holy paladin (HolyPath, the mastery passive), 1000 mastery
         * rating (13.58 points at level 85, 1.5 percent a point: 20.37 percent) and 2000 spell power, so that a shield
         * that took the spell power would show; his spell crit taken to none, and two friends of his group 10 yards
         * from him, at 0 and 60 degrees, each at 50 percent of its health. Three steps, each acting at its start with
         * his mana full and the cast made as the cast handler makes it (CastAsHandler):
         *  - 0: a Flash of Light (19750, 1.5 s) at the first friend, read 3 s after the heal landed;
         *  - 1: a second Flash of Light at the first friend, read 0.2 s after the heal landed;
         *  - 2: his maximum health set to 300000 (a shield never holds more than a third of it, and Lay on Hands heals
         *    as much as that), then a Lay on Hands (633) at the second friend.
         *
         * `masteryExact`: `share=<hundredths of a percent>,both=<>,left=<s>s,loh=<>`. `share` is the shield after the
         * first heal over that heal (after its crit and the target's modifiers, before its absorbs and overheal: the
         * heal log's heal and absorbed part), `both` the shield after the second heal over the two heals, `left` the
         * shield's time then, in whole seconds, `loh` the shield of the Lay on Hands over its heal. A shield within 1
         * point (2 for the sum of two heals) of the exact percent of its heals reads as that percent's hundredths, and
         * one within that of the whole percent of the mastery's aura as that percent: the ratio of two whole numbers
         * is not exact. OK at `share=2037,both=2037,left=15s,loh=2037`; where the shield takes the aura's whole
         * percent (20 for 20.37) it reads `share=2000,both=2000,left=15s,loh=2000` (BUG). The shield stands on the
         * heals of 5000 points and more, which keep the two apart.
         */
        class PaladinMasteryExact : public IlluminatedScenario
        {
        public:
            PaladinMasteryExact() : IlluminatedScenario("paladin-mastery-exact", 2099, "masteryExact") {}
        protected:
            std::vector<uint32> OwnSpells() const override { return { kFlashOfLightSpell, kLayOnHandsSpell }; }
            int32 MasteryRating() const override { return kMasteryRating; }
            int32 SpellPower() const override { return kSpellPower; }
            void AfterStage(Player& p) override
            {
                m_rec.Note(std::string("his spell crit taken to none: ") + (NoCrit(p) ? "held" : "not held"));
                m_friends2.clear();
                for (float degrees : { 0.0f, 60.0f })
                {
                    if (Player* mate = InjuredFriend(CLASS_MAGE, 10.0f, degrees, 50.0f))
                    {
                        StageMaxHealth(*mate, kFriendHealth);
                        HealthTo(*mate, 50.0f);
                        m_friends2.push_back(mate->GetObjectGuid());
                    }
                }
                m_rec.Note(U(uint32(m_friends2.size())) + " of 2 friends spawned");
            }
            std::vector<Step> Steps() const override
            {
                return { WaitRead(5000, 4500), WaitRead(1800, 1700), Wait(2500) };
            }
            std::vector<SpellPrint> Prints() const override { return IlluminatedPrints(); }
            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (m_friends2.size() != 2)
                {
                    return;
                }
                Player* first = sPlayerRegistry.Find(m_friends2[0]);
                Player* second = sPlayerRegistry.Find(m_friends2[1]);
                if (atRead)
                {
                    KeepShield(k == 2 ? second : first, st.player, "shield", reads);
                    return;
                }
                if (!p || !first || !second)
                {
                    return;
                }
                DropForced();
                Player* target = k == 2 ? second : first;
                uint32 const spell = k == 2 ? kLayOnHandsSpell : kFlashOfLightSpell;
                if (k == 0)
                {
                    reads["exactE6"] = int64(std::llround(MasteryPercentOf(*p) * 1000000.0));
                    reads["wholePercent"] = WholePercentOf(*p);
                    m_rec.Note("his mastery percent " + std::to_string(reads["exactE6"]) +
                               " millionths, the aura holds " + std::to_string(reads["wholePercent"]) +
                               ", his spell power " +
                               std::to_string(p->Combat().SpellBaseHealingBonusDone(SPELL_SCHOOL_MASK_HOLY)));
                }
                if (k == 2)
                {
                    reads["health"] = StageMaxHealth(*p, kHighHealth) == kHighHealth ? 1 : 0;
                }
                HealthTo(*target, 50.0f);
                ReadyAgain(*p, spell);
                SetMana(*p, p->GetMaxPower(POWER_MANA));
                reads["cast"] = int64(CastAsHandler(p, spell, target, uint8(k + 1)));
                m_rec.Note("step " + U(k) + ": spell " + U(spell) + " at friend " + U(k == 2 ? 2u : 1u) + ": cast " +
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
                if (m_friends2.size() != 2 || Kept(st, 0, "cast") != int64(kFlashOfLightSpell) ||
                    Kept(st, 1, "cast") != int64(kFlashOfLightSpell) ||
                    Kept(st, 2, "cast") != int64(kLayOnHandsSpell) ||
                    Kept(st, 2, "health") != 1 || Kept(st, 0, "exactE6") <= 0)
                {
                    return "INVALID(the friends were not staged, a cast was refused by the spellbook, his maximum "
                           "health did not hold, or the mastery's percent was not read)";
                }
                HealSum const first = HealsBy(0, st.player, m_friends2[0], kFlashOfLightSpell);
                HealSum const second = HealsBy(1, st.player, m_friends2[0], kFlashOfLightSpell);
                HealSum const laid = HealsBy(2, st.player, m_friends2[1], kLayOnHandsSpell);
                if (first.count != 1 || second.count != 1 || laid.count != 1)
                {
                    return "INVALID(a heal was not seen once: " + U(first.count) + "/" + U(second.count) + "/" +
                           U(laid.count) + ")";
                }
                double const exact = double(Kept(st, 0, "exactE6")) / 1000000.0;
                int64 const whole = Kept(st, 0, "wholePercent");
                int64 const shareShield = Kept(st, 0, "shieldAmount");
                int64 const bothShield = Kept(st, 1, "shieldAmount");
                int64 const lohShield = Kept(st, 2, "shieldAmount");
                int64 const share = Snapped(shareShield, first.whole, 1, exact, whole);
                int64 const both = Snapped(bothShield, first.whole + second.whole, 2, exact, whole);
                int64 const loh = Snapped(lohShield, laid.whole, 1, exact, whole);
                int64 const left = int64(std::llround(double(Kept(st, 1, "shieldMs")) / 1000.0));
                int64 const wantHundredths = int64(std::llround(exact * 100.0));
                std::string const value = "share=" + std::to_string(share) + ",both=" + std::to_string(both) +
                                          ",left=" + std::to_string(left) + "s,loh=" + std::to_string(loh);
                bool const ok = share == wantHundredths && both == wantHundredths && loh == wantHundredths &&
                                left == 15;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "the shield of each heal is the exact mastery percent (" + std::to_string(wantHundredths) +
                       " hundredths, the aura holds " + std::to_string(whole) + " whole) of the whole heal: the "
                       "first Flash of Light " + std::to_string(first.whole) + " healed, the shield " +
                       std::to_string(shareShield) + "; the second " + std::to_string(second.whole) + ", the "
                       "shield " + std::to_string(bothShield) + " with " + std::to_string(Kept(st, 1, "shieldMs")) +
                       " ms left; the Lay on Hands " + std::to_string(laid.whole) + ", the shield " +
                       std::to_string(lohShield) + ", with his spell power and no cap in the way)";
            }
        private:
            static constexpr uint32 kSteps = 3;
            static constexpr int32 kMasteryRating = 1000;
            static constexpr int32 kSpellPower = 2000;
            static constexpr uint32 kHighHealth = 300000;
            std::vector<ObjectGuid> m_friends2;
        };

        /**
         * S2100 `paladin-mastery-shields`: a level 85 human Holy paladin (HolyPath, the mastery passive, 1000 mastery
         * rating), a second Holy paladin of his group 8 yards from him (Flash of Light and the mastery passive) and a
         * friend of his group 10 yards ahead of him, at 50 percent of its health, his spell crit taken to none. Three
         * steps of 2.5 s, each acting at its start, the cast made as the cast handler makes it:
         *  - 0: his Flash of Light at the friend;
         *  - 1: the second paladin's Flash of Light at the friend, which now stands under his shield and the second
         *    one's: the shields on the friend and whose they are are read;
         *  - 2: his maximum health set to 3000 (a third is 1000), then his Flash of Light at the friend again: the
         *    shield his heals have left over a third of his health is read against his maximum health.
         *
         * `masteryShields`: `shields=<the absorbs 86273 on the friend after step 1>,own=<his shield there>/<the
         * second paladin's>,cap=<his shield after step 2 as a percent of his maximum health>`. OK at
         * `shields=2,own=yes/yes,cap=33.33` (each paladin's shield stands beside the other's, the sum of a paladin's
         * heals held to a third of his maximum health); where the second paladin's shield takes the place of his and
         * the cap is 33 percent of the health, `shields=1,own=no/yes,cap=33.00` (BUG).
         */
        class PaladinMasteryShields : public IlluminatedScenario
        {
        public:
            PaladinMasteryShields() : IlluminatedScenario("paladin-mastery-shields", 2100, "masteryShields") {}
        protected:
            std::vector<uint32> OwnSpells() const override { return { kFlashOfLightSpell }; }
            int32 MasteryRating() const override { return kMasteryRating; }
            void AfterStage(Player& p) override
            {
                m_rec.Note(std::string("his spell crit taken to none: ") + (NoCrit(p) ? "held" : "not held"));
                m_friend = ObjectGuid();
                m_second = ObjectGuid();
                if (Player* mate = InjuredFriend(CLASS_MAGE, 10.0f, 0.0f, 50.0f))
                {
                    StageMaxHealth(*mate, kFriendHealth);
                    HealthTo(*mate, 50.0f);
                    m_friend = mate->GetObjectGuid();
                }
                if (Player* paladin = SecondHolyPaladin({ kFlashOfLightSpell }, 8.0f, 90.0f))
                {
                    m_second = paladin->GetObjectGuid();
                }
                m_rec.Note(std::string("the friend ") + (m_friend ? "spawned" : "not spawned") +
                           ", the second paladin " +
                           (m_second ? "spawned" : "not spawned"));
            }
            std::vector<Step> Steps() const override
            {
                return { WaitRead(kStepMs, kReadMs), WaitRead(kStepMs, kReadMs), WaitRead(kStepMs, kReadMs) };
            }
            std::vector<SpellPrint> Prints() const override { return IlluminatedPrints(); }
            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                Player* mate = sPlayerRegistry.Find(m_friend);
                Player* second = sPlayerRegistry.Find(m_second);
                if (atRead)
                {
                    if (mate)
                    {
                        reads["shields"] = ShieldsOn(*mate);
                        KeepShield(mate, st.player, "his", reads);
                        KeepShield(mate, m_second, "theirs", reads);
                    }
                    return;
                }
                if (!p || !mate || !second)
                {
                    return;
                }
                DropForced();
                if (k == 0)
                {
                    reads["secondMastery"] = second->Auras().HasAura(kIlluminatedHealingSpell) ? 1 : 0;
                }
                if (k == 2)
                {
                    reads["health"] = StageMaxHealth(*p, kLowHealth) == kLowHealth ? 1 : 0;
                }
                Player* caster = k == 1 ? second : p;
                HealthTo(*mate, 50.0f);
                ReadyAgain(*caster, kFlashOfLightSpell);
                SetMana(*caster, caster->GetMaxPower(POWER_MANA));
                reads["cast"] = int64(CastAsHandler(caster, kFlashOfLightSpell, mate, uint8(k + 1)));
                m_rec.Note("step " + U(k) + ": Flash of Light of " +
                           std::string(k == 1 ? "the second paladin" : "his") +
                           " at the friend: cast " + std::to_string(reads["cast"]));
            }
            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (!m_friend || !m_second || Kept(st, 0, "secondMastery") != 1 || Kept(st, 2, "health") != 1)
                {
                    return "INVALID(the friend or the second paladin was not staged (the second paladin is refused when his "
                           "76669 aura holds no amount above 0: his mastery was not worked out), he holds no mastery, "
                           "or the maximum health did not hold)";
                }
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    if (Kept(st, k, "cast") != int64(kFlashOfLightSpell))
                    {
                        return "INVALID(step " + U(k) + ": the cast was refused by the spellbook)";
                    }
                }
                int64 const shields = Kept(st, 1, "shields");
                bool const his = Kept(st, 1, "hisPresent") == 1;
                bool const theirs = Kept(st, 1, "theirsPresent") == 1;
                bool const kept = Kept(st, 2, "hisPresent") == 1;
                int64 const cap = kept ? ShareHundredths(Kept(st, 2, "hisAmount"), kLowHealth) : -1;
                std::string const value = "shields=" + std::to_string(shields) + ",own=" + Word(his) + "/" +
                                          Word(theirs) + ",cap=" + (kept ? Percent(cap) : std::string("none"));
                bool const ok = shields == 2 && his && theirs && kept && cap == 3333;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "two Holy paladins' shields stand side by side on one friend, each its own caster's (his "
                       "shield after the second paladin's heal: " + Word(his) + "), and the shield his heals have "
                       "left holds " + (kept ? std::to_string(Kept(st, 2, "hisAmount")) : std::string("none")) +
                       " points of his " + U(kLowHealth) + " maximum health, a third of it being " +
                       U(kLowHealth / 3) + ")";
            }
        private:
            static constexpr uint32 kSteps = 3;
            static constexpr uint32 kStepMs = 2500;
            static constexpr uint32 kReadMs = 2300;     ///< after the Flash of Light's cast time
            static constexpr int32 kMasteryRating = 1000;
            static constexpr uint32 kLowHealth = 3000;
            ObjectGuid m_friend;
            ObjectGuid m_second;
        };

        /**
         * S2101 `paladin-mastery-radiance`: a level 85 human Holy paladin (HolyPath, the mastery passive, no rating:
         * 8 points, 12 percent), his spell crit taken to none, and two friends of his group 8 yards from him, at 0
         * and 20 degrees, each at 50 percent of its health, about 3 yards apart: Holy Radiance's area (10 yards)
         * around the first takes the second and him. Two steps of 3.2 s: the first casts Holy Radiance (82327, 2.5 s
         * with the path's Clarity of Purpose) at the first friend and is read 0.4 s after the first heals landed,
         * before the first pulse; the second is read after the third pulse (the pulses come each second after the
         * heal).
         *
         * `masteryRadiance`: `first=<share on the first friend>/<on the second>,pulses=<yes|no>`, the share being the
         * shield after the first heals over each friend's first heal, in hundredths of a percent (the exact percent's
         * when the shield lies within 1 point of it), and `pulses` whether, after the last pulse, each friend's shield
         * holds the exact percent of its first heal and the three pulses (within 4 points). 8 points of mastery give
         * a whole 12 percent, so only the pulses tell the tree without the pulses' shields from the head: OK at
         * `first=1200/1200,pulses=yes`, BUG at `first=1200/1200,pulses=no`.
         */
        class PaladinMasteryRadiance : public IlluminatedScenario
        {
        public:
            PaladinMasteryRadiance() : IlluminatedScenario("paladin-mastery-radiance", 2101, "masteryRadiance") {}
        protected:
            std::vector<uint32> OwnSpells() const override { return { kHolyRadianceSpell }; }
            void AfterStage(Player& p) override
            {
                m_rec.Note(std::string("his spell crit taken to none: ") + (NoCrit(p) ? "held" : "not held"));
                m_friends2.clear();
                for (float degrees : { 0.0f, 20.0f })
                {
                    if (Player* mate = InjuredFriend(CLASS_MAGE, 8.0f, degrees, 50.0f))
                    {
                        StageMaxHealth(*mate, kFriendHealth);
                        HealthTo(*mate, 50.0f);
                        m_friends2.push_back(mate->GetObjectGuid());
                    }
                }
                m_rec.Note(U(uint32(m_friends2.size())) + " of 2 friends spawned");
            }
            std::vector<Step> Steps() const override
            {
                return { WaitRead(kStepMs, kReadMs), WaitRead(kStepMs, kReadMs) };
            }
            std::vector<SpellPrint> Prints() const override { return IlluminatedPrints(); }
            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (m_friends2.size() != 2)
                {
                    return;
                }
                Player* first = sPlayerRegistry.Find(m_friends2[0]);
                Player* second = sPlayerRegistry.Find(m_friends2[1]);
                if (atRead)
                {
                    KeepShield(first, st.player, "a", reads);
                    KeepShield(second, st.player, "b", reads);
                    return;
                }
                if (!p || !first || !second || k != 0)
                {
                    return;
                }
                DropForced();
                reads["exactE6"] = int64(std::llround(MasteryPercentOf(*p) * 1000000.0));
                reads["wholePercent"] = WholePercentOf(*p);
                HealthTo(*first, 50.0f);
                HealthTo(*second, 50.0f);
                ReadyAgain(*p, kHolyRadianceSpell);
                SetMana(*p, p->GetMaxPower(POWER_MANA));
                reads["cast"] = int64(CastAsHandler(p, kHolyRadianceSpell, first, uint8(k + 1)));
                m_rec.Note("step 0: Holy Radiance at the first friend: cast " + std::to_string(reads["cast"]));
            }
            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (m_friends2.size() != 2 || Kept(st, 0, "cast") != int64(kHolyRadianceSpell) ||
                    Kept(st, 0, "exactE6") <= 0)
                {
                    return "INVALID(the friends were not staged, the cast was refused by the spellbook, or the "
                           "mastery's percent was not read)";
                }
                ObjectGuid const targets[2] = { m_friends2[0], m_friends2[1] };
                HealSum firstHeal[2];
                HealSum pulses[2];
                for (uint32 i = 0; i < 2; ++i)
                {
                    firstHeal[i] = HealsBy(0, st.player, targets[i], kHolyRadianceSpell);
                    pulses[i] = HealsBy(1, st.player, targets[i], kHolyRadiancePulseSpell);
                    if (firstHeal[i].count != 1 || pulses[i].count != kPulses)
                    {
                        return "INVALID(friend " + U(i) + " took " + U(firstHeal[i].count) + " first heals and " +
                               U(pulses[i].count) + " pulses, not 1 and " + U(kPulses) + ")";
                    }
                }
                double const exact = double(Kept(st, 0, "exactE6")) / 1000000.0;
                int64 const whole = Kept(st, 0, "wholePercent");
                char const* const keys[2] = { "aAmount", "bAmount" };
                int64 first[2];
                bool pulsed = true;
                std::string amounts;
                for (uint32 i = 0; i < 2; ++i)
                {
                    int64 const early = Kept(st, 0, keys[i]);
                    int64 const late = Kept(st, 1, keys[i]);
                    first[i] = Snapped(early, firstHeal[i].whole, 1, exact, whole);
                    int64 const expected = int64(std::llround(double(firstHeal[i].whole + pulses[i].whole) * exact /
                                                              100.0));
                    pulsed = pulsed && std::llabs(late - expected) <= 4;
                    amounts += (amounts.empty() ? "" : ",") + std::to_string(early) + ">" + std::to_string(late) +
                               " of " + std::to_string(firstHeal[i].whole) + "+" + std::to_string(pulses[i].whole);
                }
                std::string const value = "first=" + std::to_string(first[0]) + "/" + std::to_string(first[1]) +
                                          ",pulses=" + Word(pulsed);
                int64 const want = int64(std::llround(exact * 100.0));
                bool const ok = first[0] == want && first[1] == want && pulsed;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "each friend's shield after Holy Radiance's first heal is the exact mastery percent (" +
                       std::to_string(want) + " hundredths) of that heal, and after the three pulses it holds that "
                       "percent of the first heal and the pulses together; the shield after the first heals, "
                       "after the pulses, of the first heal and the pulses: " + amounts + ")";
            }
        private:
            static constexpr uint32 kSteps = 2;
            static constexpr uint32 kPulses = 3;
            static constexpr uint32 kStepMs = 3200;
            static constexpr uint32 kReadMs = 2900;     ///< after the first heals at 2.5 s, before the first pulse at 3.5 s
            std::vector<ObjectGuid> m_friends2;
        };
    }

    void RegisterPaladinIlluminatedHealingScenarios(Runner& r)
    {
        r.Register(new PaladinMasteryExact());
        r.Register(new PaladinMasteryShields());
        r.Register(new PaladinMasteryRadiance());
    }
}
