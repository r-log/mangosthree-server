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

#include "StagedWarlockScenario.h"

#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarlockLifeTapCurses.cpp
 * @brief The warlock's Life Tap and curse scenarios, orders 1314 and 1315: Life Tap's cost and mana with and without
 * its glyph's global cooldown, with Improved Life Tap's added share and with Mana Feed's share for his demon, and a
 * warlock's curses and banes on two hostile players, with Bane of Doom's Ebon Imp counted on a Camel.
 */

namespace Harness
{
    namespace
    {
        /**
         * What the two scenarios share: a level 85 human warlock, and the reads of what a step's act kept (Kept, Holds).
         * The steps are waits whose acts are in ReadOwn, so that a step may last as long as its ticks need.
         */
        class WarlockLifeTapCursesScenario : public StagedWarlockScenario
        {
        public:
            WarlockLifeTapCursesScenario(char const* name, int order, char const* ownCategory)
                : StagedWarlockScenario(name, order, ownCategory) {}

        protected:
            /// What ReadOwn kept of step k under `name`; -2 when the step was not read.
            static int64 Kept(St const& st, uint32 k, char const* name)
            {
                if (k >= st.seen.size())
                {
                    return -2;
                }
                std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
                return i == st.seen[k].reads.end() ? -2 : i->second;
            }

            /// 1 when `unit` holds `spell`, else 0.
            static int64 Holds(Unit const* unit, uint32 spell)
            {
                return unit && unit->HasAura(spell) ? 1 : 0;
            }
        };

        /**
         * S1314 `warlock-life-tap`: Life Tap (1454) cast four times by a level 85 human warlock with no talents and spell
         * power 1000, at full health and with no mana (both set by call before each cast): the first time as it is, the
         * second with Glyph of Life Tap (63320, put on him by call), whose global cooldown modifier (-500 ms on the spell)
         * the engine applies to Life Tap's 1.5 s, the third with Improved Life Tap's second rank (18183, put on him by
         * call) as well, and the fourth with Mana Feed's second rank (85175, put on him by call) too, his Felhunter at his
         * side (built by PetEntry) with its mana set to 0 by call first. The cast is the cast handler's (CastAsHandler), an
         * instant spell, so his health, his mana, his global cooldown of Life Tap and his demon's mana are read right
         * after the call, before any update. Steps, each a wait whose act is named:
         *  1. at 0.3 s: health to its maximum and mana to 0, then Life Tap at himself; the step lasts 2.5 s;
         *  2. at 2.8 s: the glyph put on him, health and mana as before, then Life Tap again; the step lasts 2.5 s;
         *  3. at 5.3 s: Improved Life Tap's second rank put on him, health and mana as before, then Life Tap; 2.5 s;
         *  4. at 7.8 s: Mana Feed's second rank put on him, his demon's mana to 0, health and mana as before, then Life
         *     Tap; the step lasts 2.5 s;
         *  5. at 10.3 s: nothing done; the step marks the end.
         *
         * `lifetap`: `lifetap=full=<his maximum health>,cost=<15 percent of it, cut off>,paid=<health lost in step 1>/<in
         * step 2>,mana=<mana gained in step 1>/<in step 2>,want=<120 percent of the cost, cut off>,power=<his shadow spell
         * power>,gcd=<his global cooldown of Life Tap right after step 1's cast>/<after step 2's>,improvedpaid=<health lost
         * in step 3>,improvedmana=<mana gained in step 3>,improvedwant=<140 percent of the cost, cut off>,feedmana=<mana
         * gained in step 4>,feeddemon=<mana his demon gained in step 4>,feedwant=<60 percent of feedmana, cut off, or the
         * demon's maximum mana when that is less>`. OK when each tap costs the cost and gives the wanted mana (the text:
         * "Life Tap for $s3% of your total health, converting $<mana>% of that into mana": the third effect holds the 15
         * and the second the 120), the global cooldown is 1500 ms without the glyph and 1000 ms with it (the glyph's
         * "Reduces the global cooldown of your Life Tap by 0.5 sec"), the third tap's mana is 140 percent of the cost
         * (the tooltip variable of Life Tap, the client's SpellDescriptionVariables row 175: Improved Life Tap's 20 added
         * to the 120) and the fourth gives the same mana and his demon the 60 percent of it that Mana Feed's first effect
         * holds. The master costs 80 health at level 85 (the first effect's value, 1 point a level from the spell's
         * level 5) and gives those 80 plus half his spell power as mana (the 3.3.5 rule over the 4.3.4 data), times 1.2
         * with Improved Life Tap's second rank, and gives his demon 160 percent of that with Mana Feed's second rank (it
         * summed both of that talent's modifier effects, 60 and 100): BUG.
         */
        class WarlockLifeTap : public WarlockLifeTapCursesScenario
        {
        public:
            WarlockLifeTap() : WarlockLifeTapCursesScenario("warlock-life-tap", 1314, "lifetap") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return std::vector<std::pair<uint32, uint32> >();
            }
            std::vector<uint32> Spells() const override { return { kLifeTap }; }
            int32 SpellPower() const override { return kSpellPower; }
            uint32 PetEntry() const override { return kFelhunterEntry; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kTapMs), Wait(kGlyphTapMs), Wait(kImprovedTapMs), Wait(kFeedTapMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = {
                    // 1454: 72 fields, fnv fd091105
                    { 1454, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 28 }, { "eff0.EffectRealPointsPerLevel", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 120 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 15 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
                    // 18183: 26 fields, fnv b22354b4
                    { 18183, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 262144 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 31818: 26 fields, fnv 9e81b5a9
                    { 31818, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 32553: 26 fields, fnv aa1070d5
                    { 32553, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 5 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 63320: 26 fields, fnv e6df5d85
                    { 63320, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -500 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 21 }, { "eff0.EffectSpellClassMask.Flags", 262144 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 85175: 72 fields, fnv 458204fc
                    { 85175, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 60 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 12 }, { "eff0.EffectSpellClassMask.Flags", 16 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 18 }, { "eff1.EffectSpellClassMask.Flags2", 268435456 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 4 }, { "eff2.EffectBasePoints", 4 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 3 }, { "eff2.EffectSpellClassMask.Flags2", 268435456 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                };
                AppendDemonPrints(prints, DEMON_FELHUNTER);
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    reads["read"] = 1;
                    return;
                }
                reads["ran"] = 1;
                if (k == kEnd)
                {
                    return;
                }
                if (k == kGlyphTap)
                {
                    PutAura(p, kGlyph);
                    reads["glyph"] = Holds(p, kGlyph);
                    m_rec.Note("Glyph of Life Tap (" + U(kGlyph) + ") put on him by call: " + (reads["glyph"] ? "held" : "not held"));
                }
                if (k == kImprovedTap)
                {
                    PutAura(p, kImprovedLifeTap);
                    reads["improved"] = Holds(p, kImprovedLifeTap);
                    m_rec.Note("Improved Life Tap (" + U(kImprovedLifeTap) + ") put on him by call: " + (reads["improved"] ? "held" : "not held"));
                }
                Pet* demon = NULL;
                if (k == kFeedTap)
                {
                    PutAura(p, kManaFeed);
                    reads["feed"] = Holds(p, kManaFeed);
                    demon = p->GetPet();
                    reads["demon"] = demon ? 1 : 0;
                    if (demon)
                    {
                        demon->SetPower(POWER_MANA, 0);
                        reads["demonMax"] = int64(demon->GetMaxPower(POWER_MANA));
                        reads["demonBefore"] = int64(demon->GetPower(POWER_MANA));
                    }
                    m_rec.Note("Mana Feed (" + U(kManaFeed) + ") put on him by call: " + (reads["feed"] ? "held" : "not held") + "; his demon " +
                               (demon ? "stands, with " + std::to_string(reads["demonBefore"]) + " of " + std::to_string(reads["demonMax"]) + " mana"
                                      : std::string("is not there")));
                }
                p->SetHealth(p->GetMaxHealth());
                p->SetPower(POWER_MANA, 0);
                reads["full"] = p->GetMaxHealth();
                reads["power"] = p->SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_SHADOW);
                reads["cast"] = int64(CastAsHandler(p, kLifeTap, p, uint8(k + 1)));
                reads["paid"] = reads["full"] - int64(p->GetHealth());
                reads["mana"] = int64(p->GetPower(POWER_MANA));
                SpellEntry const* info = sSpellStore.LookupEntry(kLifeTap);
                reads["gcd"] = info ? int64(p->GetGlobalCooldownMgr().GetGlobalCooldown(info)) : -1;
                m_rec.Note("Life Tap at full health " + std::to_string(reads["full"]) + " and no mana: cast " + U(uint32(reads["cast"])) +
                           ", health lost " + std::to_string(reads["paid"]) + ", mana gained " + std::to_string(reads["mana"]) +
                           ", global cooldown " + std::to_string(reads["gcd"]) + " ms, his shadow spell power " +
                           std::to_string(reads["power"]));
                if (demon)
                {
                    reads["demonMana"] = int64(demon->GetPower(POWER_MANA));
                    m_rec.Note("his demon's mana after the tap: " + std::to_string(reads["demonMana"]) + " of " + std::to_string(reads["demonMax"]));
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                int64 const full = Kept(st, kTap, "full");
                int64 const cost = full > 0 ? full * kCostPercent / 100 : 0;
                int64 const mana = cost * kManaPercent / 100;
                int64 const improvedMana = cost * kImprovedManaPercent / 100;
                int64 const feedMana = Kept(st, kFeedTap, "mana");
                int64 const demonMax = Kept(st, kFeedTap, "demonMax");
                int64 const feedShare = feedMana * kManaFeedPercent / 100;
                int64 const feedWant = feedShare < demonMax ? feedShare : demonMax;
                bool const ran = Kept(st, kTap, "ran") == 1 && Kept(st, kGlyphTap, "ran") == 1 && Kept(st, kImprovedTap, "ran") == 1 &&
                                 Kept(st, kFeedTap, "ran") == 1 && Kept(st, kTap, "cast") == int64(kLifeTap) &&
                                 Kept(st, kGlyphTap, "cast") == int64(kLifeTap) && Kept(st, kImprovedTap, "cast") == int64(kLifeTap) &&
                                 Kept(st, kFeedTap, "cast") == int64(kLifeTap) && Kept(st, kGlyphTap, "glyph") == 1 &&
                                 Kept(st, kImprovedTap, "improved") == 1 && Kept(st, kFeedTap, "feed") == 1 && Kept(st, kFeedTap, "demon") == 1 &&
                                 Kept(st, kGlyphTap, "full") == full && Kept(st, kImprovedTap, "full") == full && Kept(st, kFeedTap, "full") == full;
                bool const ok = ran && cost > 0 && Kept(st, kTap, "paid") == cost && Kept(st, kGlyphTap, "paid") == cost &&
                                Kept(st, kTap, "mana") == mana && Kept(st, kGlyphTap, "mana") == mana &&
                                Kept(st, kTap, "gcd") == kGlobalCooldownMs && Kept(st, kGlyphTap, "gcd") == kGlyphGlobalCooldownMs &&
                                Kept(st, kImprovedTap, "paid") == cost && Kept(st, kImprovedTap, "mana") == improvedMana &&
                                Kept(st, kFeedTap, "paid") == cost && feedMana == improvedMana && demonMax > 0 &&
                                Kept(st, kFeedTap, "demonBefore") == 0 && Kept(st, kFeedTap, "demonMana") == feedWant;
                std::string const value = std::string("lifetap=full=") + std::to_string(full) + ",cost=" + std::to_string(cost) + ",paid=" +
                                          std::to_string(Kept(st, kTap, "paid")) + "/" + std::to_string(Kept(st, kGlyphTap, "paid")) +
                                          ",mana=" + std::to_string(Kept(st, kTap, "mana")) + "/" + std::to_string(Kept(st, kGlyphTap, "mana")) +
                                          ",want=" + std::to_string(mana) + ",power=" + std::to_string(Kept(st, kTap, "power")) + ",gcd=" +
                                          std::to_string(Kept(st, kTap, "gcd")) + "/" + std::to_string(Kept(st, kGlyphTap, "gcd")) +
                                          ",improvedpaid=" + std::to_string(Kept(st, kImprovedTap, "paid")) + ",improvedmana=" +
                                          std::to_string(Kept(st, kImprovedTap, "mana")) + ",improvedwant=" + std::to_string(improvedMana) +
                                          ",feedmana=" + std::to_string(feedMana) + ",feeddemon=" + std::to_string(Kept(st, kFeedTap, "demonMana")) +
                                          ",feedwant=" + std::to_string(feedWant);
                std::string const detail =
                    "Life Tap (" + U(kLifeTap) + ") costs 15 percent of his maximum health and gives 120 percent of that as mana, the global cooldown 1500 ms "
                    "and 1000 ms with the glyph (" + U(kGlyph) + "); Improved Life Tap's second rank (" + U(kImprovedLifeTap) + ") adds its 20 to the 120, and "
                    "Mana Feed's second rank (" + U(kManaFeed) + ") gives his demon 60 percent of the mana the tap gave; the 3.3.5 rule costs 80 health at "
                    "level 85 and gives those 80 plus half his spell power, times 1.2 with Improved Life Tap, and 160 percent of that to his demon with Mana Feed";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kLifeTap = 1454;
            static constexpr uint32 kGlyph = 63320;                 ///< Glyph of Life Tap: -500 ms of Life Tap's global cooldown
            static constexpr uint32 kImprovedLifeTap = 18183;       ///< Improved Life Tap's second rank: its first effect is 20
            static constexpr uint32 kManaFeed = 85175;              ///< Mana Feed's second rank: its first effect is 60
            static constexpr int32 kSpellPower = 1000;
            /// The numbers of Life Tap's effects in the client's data: the share of his maximum health it costs (the third
            /// effect) and the share of that cost it gives as mana (the second).
            static constexpr int64 kCostPercent = 15;
            static constexpr int64 kManaPercent = 120;
            /// Improved Life Tap's second rank adds its 20 to the 120 (the tooltip variable of Life Tap, the client's
            /// SpellDescriptionVariables row 175: $1454m2+20), and Mana Feed's second rank gives his demon its 60 percent of
            /// the mana the tap gave.
            static constexpr int64 kImprovedManaPercent = 140;
            static constexpr int64 kManaFeedPercent = 60;
            static constexpr int64 kGlobalCooldownMs = 1500;
            static constexpr int64 kGlyphGlobalCooldownMs = 1000;
            static constexpr uint32 kTapMs = 2500;
            static constexpr uint32 kGlyphTapMs = 2500;
            static constexpr uint32 kImprovedTapMs = 2500;
            static constexpr uint32 kFeedTapMs = 2500;
            static constexpr uint32 kEndMs = 1000;
            static constexpr size_t kSteps = 5;
            static constexpr uint32 kTap = 0;
            static constexpr uint32 kGlyphTap = 1;
            static constexpr uint32 kImprovedTap = 2;
            static constexpr uint32 kFeedTap = 3;
            static constexpr uint32 kEnd = 4;
        };

        /**
         * S1315 `warlock-curses`: a level 85 human warlock with Improved Life Tap's first rank (talent 11110) so that
         * Affliction is his primary tree, who knows Curse of Exhaustion (18223, a talent spell of that tree, taught here
         * by call) beside Curse of the Elements (1490), Bane of Agony (980), Curse of Tongues (1714) and Bane of Doom
         * (603); Precision (13843, by call) so that no curse can miss; he and two hostile level 85 human players (his
         * enemies by free-for-all PvP), A eight yards ahead and eight to one side and B eight yards ahead and eight to the
         * other, and the Camel ten yards ahead. His mana is set to its maximum before each cast, which is the cast
         * handler's (CastAsHandler). Steps, each a wait whose act is named:
         *  1. at 0.3 s: Curse of the Elements at A;                          the step lasts 2 s;
         *  2. at 2.3 s: Bane of Agony at A;                                   the step lasts 2 s;
         *  3. at 4.3 s: Curse of Tongues at A;                                the step lasts 2 s;
         *  4. at 6.3 s: Bane of Doom at A;                                    the step lasts 2 s;
         *  5. at 8.3 s: Curse of Exhaustion at B;                             the step lasts 2 s;
         *  6. to 9. at 10.3 s and every 61 s: Bane of Doom at the Camel, whose 60 s hold four ticks (every 15 s); the
         *     Ebon Imp that a tick may summon is looked for 0.6 s after each tick, among his guardians;
         *  10. at 254.3 s: nothing done, the last imp left to go; the step lasts 16 s and marks the end.
         * (Twenty ticks of Bane of Doom take 300 s with its first tick at 15 s and no time to stage: more than the 300 s a
         * scenario may run, so four casts hold sixteen.)
         *
         * `curses`: `curses=held=<A's curses and banes after steps 1, 2, 3 and 4, each a list joined by +, in the order
         * 1490, 980, 1714, 603>,whole=<the whole duration of the Elements on A after step 1>/<of Tongues on A after step
         * 3>/<of Exhaustion on B after step 5>,exhaustion=<1 when B holds Exhaustion after step 5>,doom=casts=<the casts
         * after which the Camel held Bane of Doom>,ticks=<its periodic logs>,imps=<the looks that found an Ebon Imp>/<the
         * looks made>`. OK when A holds 1490, then 1490+980, then 980+1714 and then 1714+603 (a Bane does not replace the
         * warlock's Curse, nor a Curse his Bane; each replaces its own kind: the texts "Only one Curse per Warlock" and
         * "Only one Bane per Warlock"), the whole durations on players are 120000, 12000 and 10000 (the retail 4.3.4
         * sniff, build 15595, 2012-05-28: the Elements 120 s in five of six captures, Tongues 12 s in three, Exhaustion
         * 10 s in two), B holds Exhaustion and the Camel held Bane of Doom after each of its four casts. The imps and
         * the ticks are recorded, not judged: the chance is 20 percent a tick (the text of Bane of Doom). The master
         * has each Curse and Bane remove the other kind (1490, then 980, 1714, 603 alone), and the whole durations
         * 300000, 8000 and 30000, and summons no imp: BUG.
         */
        class WarlockCurses : public WarlockLifeTapCursesScenario
        {
        public:
            WarlockCurses() : WarlockLifeTapCursesScenario("warlock-curses", 1315, "curses") {}

            void Prepare() override
            {
                m_player = ObjectGuid();
                m_hostileA = ObjectGuid();
                m_hostileB = ObjectGuid();
                m_looks.assign(kDoomCasts * kDoomTicks, -1);
                WarlockLifeTapCursesScenario::Prepare();
                for (uint32 cast = 0; cast < kDoomCasts; ++cast)
                {
                    uint32 const act = ActAt(kFirstDoom + cast);
                    for (uint32 tick = 1; tick <= kDoomTicks; ++tick)
                    {
                        At(act + tick * kTickMs + kLookAfterMs, [this, cast, tick]() { Look(cast, tick); });
                    }
                }
            }

        protected:
            /// Improved Life Tap's first rank (talent 11110, rank index 0): Affliction his primary tree. None of the
            /// tree's spells he holds carries proc flags.
            std::vector<std::pair<uint32, uint32> > Talents() const override { return { { kImprovedLifeTap, 0 } }; }
            std::vector<uint32> Spells() const override
            {
                return { kElements, kAgony, kTongues, kDoom, kExhaustionSpell };
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (size_t i = 0; i < kCurseSteps; ++i)
                {
                    steps.push_back(Wait(kCurseMs));
                }
                for (size_t i = 0; i < kDoomCasts; ++i)
                {
                    steps.push_back(Wait(kDoomMs));
                }
                steps.push_back(Wait(kEndMs));
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                return {
                    // 1490: 72 fields, fnv 4bc3085d
                    { 1490, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 22 }, { "eff0.EffectBasePoints", -45 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 87 }, { "eff1.EffectBasePoints", 8 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 226 }, { "eff2.EffectAuraPeriod", 2000 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                    // 1714: 49 fields, fnv 8c2ef312
                    { 1714, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 216 }, { "eff0.EffectBasePoints", -30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 75 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 8 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 18223: 26 fields, fnv 0f8f87b6
                    { 18223, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 702: 26 fields, fnv 8231c667
                    { 702, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 980: 49 fields, fnv 1bdfccfd
                    { 980, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 7 }, { "eff0.EffectBonusCoefficient", 1035221336 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 603: 49 fields, fnv 410f86f8
                    { 603, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 15000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1063339950 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 18662: 26 fields, fnv e7341601
                    { 18662, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 50675 }, { "eff0.EffectMiscValue_1", 3092 }, { "eff0.ImplicitTarget_0", 63 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 80240: 26 fields, fnv 9089ac08
                    { 80240, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectBonusCoefficient", 1036831949 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 13843: 49 fields, fnv c66a1548
                    { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 30108: 49 fields, fnv b5d76f6a
                    { 30108, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 3 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectBasePoints", 110 }, { "eff1.EffectBonusCoefficient", 1045220557 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 87339: 26 fields, fnv d2f9b333
                    { 87339, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 32 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 77215: 49 fields, fnv c3a903a8
                    { 77215, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBonusCoefficient", 1070596096 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 22 }, { "eff0.EffectSpellClassMask.Flags", 1176821056522 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 163 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 18182: 26 fields, fnv 9082b969
                    { 18182, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 262144 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }

            void AfterStage(Player& p) override
            {
                PutAura(&p, kPrecision);
                m_player = p.GetObjectGuid();
                m_rec.Note("Precision (" + U(kPrecision) + ") put on him by call: " + (p.HasAura(kPrecision) ? "held" : "not held"));
                m_hostileA = StageHostile(p, kSideYards, kSideYards, "first");
                m_hostileB = StageHostile(p, kSideYards, -kSideYards, "second");
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                Player* a = sPlayerRegistry.Find(m_hostileA);
                Player* b = sPlayerRegistry.Find(m_hostileB);
                if (atRead)
                {
                    reads["read"] = 1;
                    if (k == kEnd)
                    {
                        reads["imp"] = p->FindGuardianWithEntry(kEbonImp) ? 1 : 0;
                        m_rec.Note(std::string("at the end: an Ebon Imp ") + (reads["imp"] ? "still stands" : "stands no more"));
                    }
                    return;
                }
                reads["ran"] = 1;
                if (k == kEnd)
                {
                    return;
                }
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                uint32 const spell = SpellOfStep(k);
                Unit* target = k == kExhaustion ? static_cast<Unit*>(b) : k < kCurseSteps ? static_cast<Unit*>(a) : static_cast<Unit*>(camel);
                if (!target)
                {
                    m_rec.Note("the target of the cast did not spawn");
                    return;
                }
                reads["cast"] = int64(CastAsHandler(p, spell, target, uint8(k + 1)));
                if (k < kCurseSteps)
                {
                    reads["held"] = Mask(a);
                    reads["whole"] = HolderDuration(target, spell);
                    reads["bHeld"] = Holds(b, kExhaustionSpell);
                    m_rec.Note("his " + U(spell) + " cast at " + (k == kExhaustion ? "B" : "A") + ": cast " + U(uint32(reads["cast"])) + ", A holds [" +
                               Names(reads["held"]) + "], whole duration of it " + std::to_string(reads["whole"]) + " ms, B " +
                               (reads["bHeld"] ? "holds" : "does not hold") + " " + U(kExhaustionSpell));
                }
                else
                {
                    reads["doomHeld"] = Holds(camel, kDoom);
                    m_rec.Note("his Bane of Doom cast at the Camel: cast " + U(uint32(reads["cast"])) + ", the Camel " +
                               (reads["doomHeld"] ? "holds" : "does not hold") + " it, A " + (Holds(a, kDoom) ? "holds" : "does not hold") + " it");
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                bool ran = true;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    ran = ran && Kept(st, k, "ran") == 1;
                }
                for (uint32 k = 0; k < kCurseSteps; ++k)
                {
                    ran = ran && Kept(st, k, "cast") == int64(SpellOfStep(k));
                }
                uint32 casts = 0;
                uint32 ticks = 0;
                for (uint32 cast = 0; cast < kDoomCasts; ++cast)
                {
                    ran = ran && Kept(st, kFirstDoom + cast, "cast") == int64(kDoom);
                    casts += Kept(st, kFirstDoom + cast, "doomHeld") == 1 ? 1 : 0;
                    ticks += uint32(TickAmounts(kFirstDoom + cast, kDoom).size());
                }
                uint32 imps = 0;
                uint32 looks = 0;
                for (size_t i = 0; i < m_looks.size(); ++i)
                {
                    looks += m_looks[i] >= 0 ? 1 : 0;
                    imps += m_looks[i] == 1 ? 1 : 0;
                }
                std::string const held = Names(Kept(st, 0, "held")) + "/" + Names(Kept(st, 1, "held")) + "/" + Names(Kept(st, 2, "held")) + "/" +
                                         Names(Kept(st, 3, "held"));
                std::string const whole = std::to_string(Kept(st, 0, "whole")) + "/" + std::to_string(Kept(st, 2, "whole")) + "/" +
                                          std::to_string(Kept(st, kExhaustion, "whole"));
                bool const ok = ran && held == "1490/1490+980/980+1714/1714+603" && whole == "120000/12000/10000" &&
                                Kept(st, kExhaustion, "bHeld") == 1 && casts == kDoomCasts;
                std::string const value = "curses=held=" + held + ",whole=" + whole + ",exhaustion=" + std::to_string(Kept(st, kExhaustion, "bHeld")) +
                                          ",doom=casts=" + U(casts) + ",ticks=" + U(ticks) + ",imps=" + U(imps) + "/" + U(looks);
                std::string const detail =
                    "a Bane does not replace the warlock's Curse on a target, nor a Curse his Bane (1490, then 1490+980, then 980+1714, then 1714+603), "
                    "each replaces its own kind, and the curses last 120 s, 12 s and 10 s on players (the retail 4.3.4 sniff); the master has each "
                    "kind remove the other (1490, 980, 1714, 603 alone) and lasts 300 s, 8 s and 30 s";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kPrecision = 13843;             ///< +6% spell hit, put on him by call so that a curse cannot miss
            static constexpr uint32 kImprovedLifeTap = 11110;
            static constexpr uint32 kElements = 1490;
            static constexpr uint32 kAgony = 980;
            static constexpr uint32 kTongues = 1714;
            static constexpr uint32 kDoom = 603;
            static constexpr uint32 kExhaustionSpell = 18223;
            static constexpr uint32 kEbonImp = 50675;               ///< the creature Bane of Doom's summon (18662) makes
            static constexpr float kSideYards = 8.0f;
            static constexpr uint32 kCurseMs = 2000;
            static constexpr uint32 kDoomMs = 61000;                ///< a 60 s Bane of Doom and the time to its end
            static constexpr uint32 kEndMs = 16000;                 ///< the 15 s an imp stands, and one more second
            static constexpr uint32 kFirstAtMs = 300;               ///< the time of the first step: StagedCasterScenario::Prepare's
            static constexpr uint32 kTickMs = 15000;                ///< Bane of Doom ticks every 15 s
            static constexpr uint32 kLookAfterMs = 600;             ///< the look for an imp after each tick
            static constexpr uint32 kDoomTicks = 4;                 ///< 60 s every 15 s
            static constexpr uint32 kDoomCasts = 4;
            static constexpr size_t kCurseSteps = 5;
            static constexpr uint32 kExhaustion = 4;                ///< the step of Curse of Exhaustion
            static constexpr uint32 kFirstDoom = 5;
            static constexpr uint32 kEnd = 9;
            static constexpr size_t kSteps = 10;

            ObjectGuid m_player;                                    ///< the warlock
            ObjectGuid m_hostileA;                                  ///< the first hostile player
            ObjectGuid m_hostileB;                                  ///< the second
            std::vector<int> m_looks;                               ///< each look for an imp: 1 found, 0 not, -1 not made

            /// The spell step k casts: the four curses and banes in turn, Exhaustion fifth, Bane of Doom after.
            static uint32 SpellOfStep(uint32 k)
            {
                static uint32 const spells[kCurseSteps] = { kElements, kAgony, kTongues, kDoom, kExhaustionSpell };
                return k < kCurseSteps ? spells[k] : kDoom;
            }

            /// The time step k acts at: the first step's, and the time each earlier step lasts.
            static uint32 ActAt(uint32 k)
            {
                uint32 at = kFirstAtMs;
                for (uint32 j = 0; j < k; ++j)
                {
                    at += j < kCurseSteps ? kCurseMs : kDoomMs;
                }
                return at;
            }

            /// Which of Elements, Agony, Tongues and Doom `unit` holds, as a mask of bits 0 to 3.
            static int64 Mask(Unit const* unit)
            {
                int64 mask = 0;
                mask |= Holds(unit, kElements) << 0;
                mask |= Holds(unit, kAgony) << 1;
                mask |= Holds(unit, kTongues) << 2;
                mask |= Holds(unit, kDoom) << 3;
                return mask;
            }

            /// The ids of a Mask joined by `+` in the order 1490, 980, 1714, 603; `none` for none, `?` for a step not read.
            static std::string Names(int64 mask)
            {
                if (mask < 0)
                {
                    return "?";
                }
                uint32 const ids[4] = { kElements, kAgony, kTongues, kDoom };
                std::string out;
                for (uint32 i = 0; i < 4; ++i)
                {
                    if (mask & (int64(1) << i))
                    {
                        out += (out.empty() ? "" : "+") + U(ids[i]);
                    }
                }
                return out.empty() ? std::string("none") : out;
            }

            /// A level 85 human player `dx` and `dy` yards from the warlock, staged as the other players are, and his
            /// enemy: both in free-for-all PvP. The guid of the player; none when he did not spawn.
            ObjectGuid StageHostile(Player& p, float dx, float dy, char const* which)
            {
                float const x = P0.x + dx;
                float const y = P0.y + dy;
                Player* hostile = SpawnPlayer(x, y, Ground(x, y, P0.z), 0.0f);
                if (!hostile)
                {
                    m_rec.Note(std::string("the ") + which + " hostile player did not spawn");
                    return ObjectGuid();
                }
                StagePlan plan;
                plan.level = 85;
                bool const staged = StagePlayer(*hostile, plan);
                p.SetFFAPvP(true);
                hostile->SetFFAPvP(true);
                m_rec.Note(std::string("the ") + which + " hostile player: level " + U(hostile->getLevel()) + (staged ? ", staged" : ", not staged") +
                           "; his enemy: " + (p.IsHostileTo(hostile) ? "yes" : "no"));
                return hostile->GetObjectGuid();
            }

            /// The look for an Ebon Imp among his guardians, 0.6 s after tick `tick` (1 to 4) of Bane of Doom's cast
            /// number `cast`: an imp summoned by that tick stands for 15 s, so the look finds it, and the one of the tick
            /// before is gone.
            void Look(uint32 cast, uint32 tick)
            {
                Player* p = sPlayerRegistry.Find(m_player);
                if (!p)
                {
                    return;
                }
                bool const found = p->FindGuardianWithEntry(kEbonImp) != NULL;
                m_looks[cast * kDoomTicks + (tick - 1)] = found ? 1 : 0;
                m_rec.Note(std::string("look after tick ") + U(tick) + " of cast " + U(cast + 1) + ": " + (found ? "an Ebon Imp stands" : "no Ebon Imp"));
            }
        };
    }

    void RegisterWarlockLifeTapCursesScenarios(Runner& r)
    {
        r.Register(new WarlockLifeTap());
        r.Register(new WarlockCurses());
    }
}
