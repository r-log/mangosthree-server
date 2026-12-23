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

#include "Harness/StagedWarlockScenario.h"
#include "Harness/scenarios/warlock/WarlockScenarioHelpers.h"
#include "entities/creature/Pet.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarlockLifeTap.cpp
 * @brief Life Tap's scenario: Life Tap (1454) cast four times, at full health and with no mana, the later casts with
 * Glyph of Life Tap. Order 1314.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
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
                reads["power"] = p->Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_SHADOW);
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
    }

    void RegisterWarlockLifeTapScenarios(Runner& r)
    {
        r.Register(new WarlockLifeTap());
    }
}
