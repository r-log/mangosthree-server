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

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarlockShadowburn.cpp
 * @brief Shadowburn's scenario: Glyph of Shadowburn (56229) on a Destruction warlock who knows Shadowburn (17877).
 * Order 1360.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1360 `warlock-glyph-of-shadowburn`: Glyph of Shadowburn (56229, GlyphProperties 287) on a Destruction warlock who
         * knows Shadowburn (17877, taught as a spell); the Camel six yards ahead, its health set to 19 percent by call before
         * each cast (a Camel under 20 percent is what Shadowburn is usable at; the state is set by call too, as Unit::Update
         * sets it on the next update, so that no regeneration tick falls between the setting and the hit, which an instant
         * cast lands at once). His mana is set to its maximum before each cast. Steps, each a wait whose act is named:
         *  1. at 0.3 s: Shadowburn at the Camel, which is alive after its hit (a cast of 0 s; no flight);          the step lasts 2.2 s;
         *  2. at 2.5 s: Shadowburn again, at once;                                                                   the step lasts 2.2 s;
         *  3. at 4.7 s: Shadowburn a third time;                                                                      the step lasts 1 s;
         *  4. at 5.7 s: the step marks the end.
         * At the read of each cast step, 0.3 s after its act, the cooldown of Shadowburn and the glyph's own (56229, kept in his
         * cooldown store under the glyph's id) are read yes or no (Player::HasSpellCooldown, never the end time), with the
         * Camel's state. The cooldown store runs on time(NULL), which the stepped clock does not advance: a cooldown the
         * glyph starts is still running at the end.
         *
         * `glyphShadowburn`: `glyphShadowburn=first=<cast>,reset=<1 when Shadowburn is not on cooldown after the first hit
         * while the glyph's is, the Camel alive>,second=<cast or notReady>,third=<cast or notReady>`. OK at `first=cast,reset=1,
         * second=cast,third=notReady`: the glyph resets Shadowburn's cooldown after a hit that leaves its target alive ("If your
         * Shadowburn fails to kill the target at or below 20% health, your Shadowburn's cooldown is instantly reset. This effect
         * has a 6 sec cooldown"), so the second cast is allowed and the third, inside the glyph's own six seconds, finds the
         * cooldown of the second still running. The master (the glyph's misc value 7917 read by a loop that matches no 4.3.4
         * aura) keeps the 15 s cooldown: `first=cast,reset=0,second=notReady,third=notReady` (BUG).
         */
        class WarlockGlyphOfShadowburn : public WarlockFireTalentsScenario
        {
        public:
            WarlockGlyphOfShadowburn() : WarlockFireTalentsScenario("warlock-glyph-of-shadowburn", 1360, "shadowburnglyph") {}

        protected:
            std::vector<uint32> Spells() const override { return { kShadowburn }; }
            std::vector<uint32> Glyphs() const override { return { kGlyphOfShadowburnProperties }; }

            std::vector<Step> Steps() const override
            {
                return { WaitMs(kCastMs), WaitMs(kCastMs), WaitMs(kLastMs), WaitMs(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return PrintsWith({ kGlyphOfShadowburn, kShadowburn, kShadowburnMarker });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    reads["read"] = 1;
                    if (k <= kThirdStep)
                    {
                        reads["cooldown"] = p->HasSpellCooldown(kShadowburn) ? 1 : 0;
                        reads["glyphCooldown"] = p->HasSpellCooldown(kGlyphOfShadowburn) ? 1 : 0;
                        reads["alive"] = camel->IsAlive() ? 1 : 0;
                        reads["marker"] = Holds(camel, kShadowburnMarker);
                        m_rec.Note(std::string("at the read: his Shadowburn is ") + (reads["cooldown"] ? "on cooldown" : "not on cooldown") + ", the glyph's own " +
                                   (reads["glyphCooldown"] ? "on cooldown" : "not on cooldown") + "; the Camel " + (reads["alive"] ? "alive" : "dead") + ", its health " +
                                   U(camel->GetHealth()) + "; the marker " + (reads["marker"] ? "held" : "not held"));
                    }
                    return;
                }
                reads["ran"] = 1;
                if (k > kThirdStep)
                {
                    return;
                }
                if (k == kFirstStep)
                {
                    reads["glyph"] = p->Auras().HasAura(kGlyphOfShadowburn) ? 1 : 0;
                    m_rec.Note("his Glyph of Shadowburn (" + U(kGlyphOfShadowburn) + "): " + HolderOf(p, kGlyphOfShadowburn));
                }
                camel->SetHealth(camel->GetMaxHealth() * kLowPercent / 100);
                camel->Auras().ModifyAuraState(AURA_STATE_HEALTHLESS_20_PERCENT, true);
                reads["cooldownBefore"] = p->HasSpellCooldown(kShadowburn) ? 1 : 0;
                reads["glyphBefore"] = p->HasSpellCooldown(kGlyphOfShadowburn) ? 1 : 0;
                m_rec.Note("the Camel's health " + U(camel->GetHealth()) + " of " + U(camel->GetMaxHealth()) + " by call, its 20 percent state set by call: " +
                           (camel->Auras().HasAuraState(AURA_STATE_HEALTHLESS_20_PERCENT) ? "set" : "not set") + "; his Shadowburn " +
                           (reads["cooldownBefore"] ? "on cooldown" : "not on cooldown") + ", the glyph's own " + (reads["glyphBefore"] ? "on cooldown" : "not on cooldown"));
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                reads["cast"] = int64(CastAsHandler(p, kShadowburn, camel, uint8(k + 1)));
                m_rec.Note("he casts Shadowburn at the Camel: cast " + U(uint32(reads["cast"])));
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
                    ran = ran && Kept(st, k, "ran") == 1 && Kept(st, k, "read") == 1;
                }
                for (uint32 k = kFirstStep; k <= kThirdStep; ++k)
                {
                    ran = ran && Kept(st, k, "cast") == int64(kShadowburn);
                }
                std::string const first = CastWord(kFirstStep, kShadowburn);
                std::string const second = CastWord(kSecondStep, kShadowburn);
                std::string const third = CastWord(kThirdStep, kShadowburn);
                std::vector<std::string> const hits = HitAmounts(kFirstStep, kShadowburn);
                bool const hit = hits.size() == 1;
                bool const glyph = Kept(st, kFirstStep, "glyph") == 1;
                bool const alive = Kept(st, kFirstStep, "alive") == 1;
                bool const reset = hit && alive && Kept(st, kFirstStep, "cooldown") == 0 && Kept(st, kFirstStep, "glyphCooldown") == 1;
                bool const secondHit = HitAmounts(kSecondStep, kShadowburn).size() == 1;
                bool const ok = ran && glyph && first == "cast" && hit && reset && second == "cast" && secondHit && third == "notReady" &&
                                Kept(st, kThirdStep, "cooldownBefore") == 1 && Kept(st, kThirdStep, "glyphBefore") == 1;
                std::string const value = "glyphShadowburn=first=" + first + ",reset=" + (reset ? "1" : "0") + ",second=" + second + ",third=" + third;
                std::string const detail =
                    "with Glyph of Shadowburn (" + U(kGlyphOfShadowburn) + ") a Shadowburn (" + U(kShadowburn) + ") that leaves the Camel alive has its cooldown reset at once and the glyph's own 6 s "
                    "(kept in his cooldown store under 56229) begun, so the second cast is allowed and the third, inside the 6 s, finds the second's 15 s cooldown running; the 3.3.5 loop "
                    "for the glyph's misc value 7917 matches no 4.3.4 aura, so the 15 s cooldown of the first stays and the second and third are refused";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kCastMs = 2200;             ///< past the global cooldown of 1.5 s
            static constexpr uint32 kLastMs = 1000;
            static constexpr uint32 kEndMs = 500;
            static constexpr size_t kSteps = 4;
            static constexpr uint32 kFirstStep = 0;
            static constexpr uint32 kSecondStep = 1;
            static constexpr uint32 kThirdStep = 2;
            static constexpr uint32 kLowPercent = 19;           ///< the Camel's health: under Shadowburn's 20 percent
        };
    }

    void RegisterWarlockShadowburnScenarios(Runner& r)
    {
        r.Register(new WarlockGlyphOfShadowburn());
    }
}
