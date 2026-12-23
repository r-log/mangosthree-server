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
#include <vector>

/**
 * @file ScenariosWarlockSoulLink.cpp
 * @brief Soul Link's scenario: Soul Link (19028) cast by a warlock who holds Glyph of Soul Link, with his Voidwalker
 * out, then a blow at him. Orders 1350 and 1505 (the same without the glyph: the plain 20 percent).
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1350 `warlock-soul-link-glyph`: Soul Link (19028) cast by a level 85 human warlock who holds Glyph of Soul Link
         * (63312, staged as the glyph, GlyphProperties id 761) with his Voidwalker out, then a blow at him, the Camel's
         * physical blow of 12,345, through the calls the `.damage` command makes. Soul Link gives the Voidwalker its pet aura
         * 25228 (the world's `spell_pet_auras` row of 19028), an area aura of its owner that splits damage (SPLIT_DAMAGE_PCT,
         * 20, every school) and whose amount the engine reads when the damage is dealt. His mana is set to its maximum
         * before the cast, which is the cast handler's (CastAsHandler). Steps, each a wait whose act is named:
         *  1. at 0.3 s: Soul Link cast at himself; the step lasts 2.5 s;
         *  2. at 2.8 s: what he and the Voidwalker hold of 25228 is read (its first effect's amount), and the Voidwalker's
         *     health; the step lasts 1.5 s;
         *  3. at 4.3 s: the blow, his health at its maximum first; the Voidwalker's health after it is read; the step lasts
         *     1.5 s;
         *  4. at 5.8 s: the end.
         *
         * `soullink`: `soullink=amount=<his holder's amount>/<the Voidwalker's>,glyph=<1 when he holds 63312>/<its first
         * effect's amount>,split=<the damage of the 25228 log in the blow's step>/<the blow>/<the thousandths of the blow it
         * is>,lost=<the health the Voidwalker lost to the blow>`. OK when both holders hold 25 (the text:
         * "$?s63312[${25}][${20}]%": 20 and the glyph's 5) and the log is that share of the blow as the engine reckons it
         * (the blow x 25 / 100, the fraction cut off: 3086 of 12,345). The master holds 20 on both and takes a fifth: 2469
         * (BUG).
         */
        class WarlockSoulLinkGlyph : public WarlockKeeperScenario
        {
        public:
            WarlockSoulLinkGlyph() : WarlockKeeperScenario("warlock-soul-link-glyph", 1350, "soullink") {}

        protected:
            std::vector<uint32> Spells() const override { return { kSoulLink }; }
            std::vector<uint32> Glyphs() const override { return { kGlyphProperties }; }
            uint32 PetEntry() const override { return kVoidwalkerEntry; }
            bool TakesDamage() const override { return true; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kLinkMs), Wait(kReadMs), Blow(kBlow, SPELL_SCHOOL_MASK_NORMAL, kBlowMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = StagingPrints();
                std::vector<SpellPrint> const more = Pick({ kSoulLink, kSoulLinkAura, kGlyphOfSoulLink });
                prints.insert(prints.end(), more.begin(), more.end());
                AppendDemonPrints(prints, DEMON_VOIDWALKER);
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
                Pet* demon = p->GetPet();
                if (k == kLink)
                {
                    reads["demon"] = demon ? 1 : 0;
                    reads["glyph"] = Holds(p, kGlyphOfSoulLink);
                    reads["glyphAmount"] = AmountOf(p, kGlyphOfSoulLink, EFFECT_INDEX_0);
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    reads["cast"] = int64(CastAsHandler(p, kSoulLink, p, uint8(k + 1)));
                    m_rec.Note(std::string("his Glyph of Soul Link ") + (reads["glyph"] ? "held" : "not held") + ", its first effect " +
                               std::to_string(reads["glyphAmount"]) + "; his Soul Link: cast " + U(uint32(reads["cast"])));
                    return;
                }
                if (k == kRead)
                {
                    reads["his"] = Holds(p, kSoulLinkAura);
                    reads["hisAmount"] = AmountOf(p, kSoulLinkAura, EFFECT_INDEX_0);
                    reads["its"] = Holds(demon, kSoulLinkAura);
                    reads["itsAmount"] = AmountOf(demon, kSoulLinkAura, EFFECT_INDEX_0);
                    reads["before"] = demon ? int64(demon->GetHealth()) : -1;
                    m_rec.Note("he holds 25228 " + std::to_string(reads["his"]) + " with " + std::to_string(reads["hisAmount"]) + ", the Voidwalker " +
                               std::to_string(reads["its"]) + " with " + std::to_string(reads["itsAmount"]) + "; its health " + std::to_string(reads["before"]));
                    return;
                }
                if (k == kStrike)
                {
                    int64 const before = Kept(st, kRead, "before");
                    reads["after"] = demon ? int64(demon->GetHealth()) : -1;
                    reads["lost"] = before >= 0 && reads["after"] >= 0 ? before - reads["after"] : -1;
                    m_rec.Note("the Voidwalker's health after the blow " + std::to_string(reads["after"]) + ", " + std::to_string(reads["lost"]) + " lost");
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
                ran = ran && Kept(st, kLink, "demon") == 1 && Kept(st, kLink, "cast") == int64(kSoulLink);
                std::vector<DamageLine> const logs = DamageLogs(kStrike, kSoulLinkAura);
                int64 const split = logs.empty() ? -1 : int64(logs[0].damage);
                int64 const wanted = int64(uint32(int32(kBlow) * int32(kSplitPercent) / 100.0f));
                int64 const his = Kept(st, kRead, "hisAmount");
                int64 const its = Kept(st, kRead, "itsAmount");
                std::string const value = "soullink=amount=" + std::to_string(his) + "/" + std::to_string(its) + ",glyph=" +
                                          std::to_string(Kept(st, kLink, "glyph")) + "/" + std::to_string(Kept(st, kLink, "glyphAmount")) + ",split=" +
                                          std::to_string(split) + "/" + U(kBlow) + "/" + std::to_string(Permille(split, int64(kBlow))) +
                                          ",lost=" + std::to_string(Kept(st, kStrike, "lost"));
                bool const ok = ran && Kept(st, kRead, "his") == 1 && Kept(st, kRead, "its") == 1 && his == int64(kSplitPercent) &&
                                its == int64(kSplitPercent) && Kept(st, kLink, "glyph") == 1 && logs.size() == 1 && split == wanted;
                std::string const detail =
                    "Soul Link (" + U(kSoulLink) + ") makes the Voidwalker's pet aura " + U(kSoulLinkAura) + " hold 25 percent on both of its holders with "
                    "Glyph of Soul Link (" + U(kGlyphOfSoulLink) + ": the text \"$?s63312[${25}][${20}]%\", 20 and the glyph's 5), and the engine splits that "
                    "share of the blow (" + U(kBlow) + " x 25 / 100, the fraction cut off) to the Voidwalker; the master holds 20 and splits a fifth";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kSoulLink = 19028;
            static constexpr uint32 kSoulLinkAura = 25228;
            static constexpr uint32 kGlyphOfSoulLink = 63312;
            static constexpr uint32 kGlyphProperties = 761;     ///< GlyphProperties id of the glyph whose spell is 63312 (a major glyph)
            static constexpr uint32 kSplitPercent = 25;         ///< the share of the damage he takes that the demon takes: 20 and the glyph's 5
            static constexpr uint32 kBlow = 12345;
            static constexpr uint32 kLinkMs = 2500;
            static constexpr uint32 kReadMs = 1500;
            static constexpr uint32 kBlowMs = 1500;
            static constexpr uint32 kEndMs = 1000;
            static constexpr uint32 kLink = 0;
            static constexpr uint32 kRead = 1;
            static constexpr uint32 kStrike = 2;
            static constexpr uint32 kEnd = 3;
            static constexpr size_t kSteps = 4;
        };

        /**
         * S1505 `warlock-soul-link-split`: Soul Link's 20 percent split (issue #932, To prove 2, "Soul Link's 20 percent split"):
         * 1350 without Glyph of Soul Link, the same base (a level 85 human warlock with his Voidwalker out, Demonic Embrace's first
         * rank staged) and the same Blow of 12,345 (the Camel's physical blow, through the calls the `.damage` command makes). Soul
         * Link (19028) gives the Voidwalker its pet aura 25228 (the world's `spell_pet_auras` row of 19028), an area aura of its
         * owner that splits damage (SPLIT_DAMAGE_PCT of 20, every school) and whose amount the engine reads when the damage is dealt
         * (`UnitCombatDamage.cpp`: damage x 20 / 100, the fraction cut). His mana is set to its maximum before the cast (the cast
         * handler's, `CastAsHandler`). Steps, each a wait whose act is named:
         *  1. at 0.3 s: Soul Link cast at himself; the step lasts 2.5 s;
         *  2. at 2.8 s: what he and the Voidwalker hold of 25228 is read (its first effect's amount), and the Voidwalker's health;
         *     the step lasts 1.5 s;
         *  3. at 4.3 s: the blow, his health at its maximum first; the Voidwalker's health after it is read; the step lasts 1.5 s;
         *  4. at 5.8 s: the end.
         *
         * `soullinkplain`: `soullinkplain=amount=<his holder's amount>/<the Voidwalker's>,split=<the damage of the 25228 log in the
         * blow's step>/<the blow>/<the thousandths of the blow it is>,lost=<the health the Voidwalker lost to the blow>`. OK at
         * `amount=20/20,split=2469/12345/200`: both holders hold 20 (the text "$?s63312[${25}][${20}]%": 20 without the glyph) and the
         * log is that share of the blow as the engine reckons it (the blow x 20 / 100, the fraction cut off: 2469 of 12,345). `lost`
         * is a print. Units: percent, points of damage, thousandths. The master holds 20 and takes a fifth too: the line is the same
         * on both trees.
         */
        class WarlockSoulLinkSplit : public WarlockKeeperScenario
        {
        public:
            WarlockSoulLinkSplit() : WarlockKeeperScenario("warlock-soul-link-split", 1505, "soullinkplain") {}

        protected:
            std::vector<uint32> Spells() const override { return { kSoulLink }; }
            uint32 PetEntry() const override { return kVoidwalkerEntry; }
            bool TakesDamage() const override { return true; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kLinkMs), Wait(kReadMs), Blow(kBlow, SPELL_SCHOOL_MASK_NORMAL, kBlowMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = StagingPrints();
                std::vector<SpellPrint> const more = Pick({ kSoulLink, kSoulLinkAura });
                prints.insert(prints.end(), more.begin(), more.end());
                AppendDemonPrints(prints, DEMON_VOIDWALKER);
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
                Pet* demon = p->GetPet();
                if (k == kLink)
                {
                    reads["demon"] = demon ? 1 : 0;
                    reads["glyph"] = Holds(p, kGlyphOfSoulLink);
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    reads["cast"] = int64(CastAsHandler(p, kSoulLink, p, uint8(k + 1)));
                    m_rec.Note(std::string("his Glyph of Soul Link ") + (reads["glyph"] ? "held" : "not held") + "; his Soul Link: cast " + U(uint32(reads["cast"])));
                    return;
                }
                if (k == kRead)
                {
                    reads["his"] = Holds(p, kSoulLinkAura);
                    reads["hisAmount"] = AmountOf(p, kSoulLinkAura, EFFECT_INDEX_0);
                    reads["its"] = Holds(demon, kSoulLinkAura);
                    reads["itsAmount"] = AmountOf(demon, kSoulLinkAura, EFFECT_INDEX_0);
                    reads["before"] = demon ? int64(demon->GetHealth()) : -1;
                    m_rec.Note("he holds 25228 " + std::to_string(reads["his"]) + " with " + std::to_string(reads["hisAmount"]) + ", the Voidwalker " +
                               std::to_string(reads["its"]) + " with " + std::to_string(reads["itsAmount"]) + "; its health " + std::to_string(reads["before"]));
                    return;
                }
                if (k == kStrike)
                {
                    int64 const before = Kept(st, kRead, "before");
                    reads["after"] = demon ? int64(demon->GetHealth()) : -1;
                    reads["lost"] = before >= 0 && reads["after"] >= 0 ? before - reads["after"] : -1;
                    m_rec.Note("the Voidwalker's health after the blow " + std::to_string(reads["after"]) + ", " + std::to_string(reads["lost"]) + " lost");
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
                ran = ran && Kept(st, kLink, "demon") == 1 && Kept(st, kLink, "cast") == int64(kSoulLink) && Kept(st, kLink, "glyph") == 0;
                std::vector<DamageLine> const logs = DamageLogs(kStrike, kSoulLinkAura);
                int64 const split = logs.empty() ? -1 : int64(logs[0].damage);
                int64 const wanted = int64(uint32(int32(kBlow) * int32(kSplitPercent) / 100.0f));
                int64 const his = Kept(st, kRead, "hisAmount");
                int64 const its = Kept(st, kRead, "itsAmount");
                std::string const value = "soullinkplain=amount=" + std::to_string(his) + "/" + std::to_string(its) + ",split=" + std::to_string(split) + "/" + U(kBlow) + "/" +
                                          std::to_string(Permille(split, int64(kBlow))) + ",lost=" + std::to_string(Kept(st, kStrike, "lost"));
                bool const ok = ran && Kept(st, kRead, "his") == 1 && Kept(st, kRead, "its") == 1 && his == int64(kSplitPercent) && its == int64(kSplitPercent) &&
                                logs.size() == 1 && split == wanted && wanted == 2469;
                std::string const detail =
                    "Soul Link (" + U(kSoulLink) + ") makes the Voidwalker's pet aura " + U(kSoulLinkAura) + " hold 20 percent on both of its holders with no glyph, and the engine splits "
                    "that share of the blow (" + U(kBlow) + " x 20 / 100, the fraction cut off: 2469) to the Voidwalker";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kSoulLink = 19028;
            static constexpr uint32 kSoulLinkAura = 25228;
            static constexpr uint32 kGlyphOfSoulLink = 63312;   ///< not staged here: read as not held
            static constexpr uint32 kSplitPercent = 20;         ///< the share of the damage he takes that the demon takes, with no glyph
            static constexpr uint32 kBlow = 12345;
            static constexpr uint32 kLinkMs = 2500;
            static constexpr uint32 kReadMs = 1500;
            static constexpr uint32 kBlowMs = 1500;
            static constexpr uint32 kEndMs = 1000;
            static constexpr uint32 kLink = 0;
            static constexpr uint32 kRead = 1;
            static constexpr uint32 kStrike = 2;
            static constexpr uint32 kEnd = 3;
            static constexpr size_t kSteps = 4;
        };
    }

    void RegisterWarlockSoulLinkScenarios(Runner& r)
    {
        r.Register(new WarlockSoulLinkGlyph());
        r.Register(new WarlockSoulLinkSplit());
    }
}
