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
#include "combat/ThreatManager.h"
#include "entities/player/PlayerRegistry.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosPaladinHandOfSalvation.cpp
 * @brief The scenario of Hand of Salvation with Glyph of Salvation (2063): the Hand takes 2 percent of the target's
 * threat a second; with the glyph it holds all of it off for as long as it lasts and gives it back when it ends.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2063 casts or puts on him beyond the base prints (the seals, the auras and
        /// what they trigger): Hand of Salvation (1038), the spell its first effect casts every second (53055) and
        /// Glyph of Salvation (63225), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& HandOfSalvationPrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
            {
// 1038: 49 fields, fnv 5210b43e
{ 1038, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 227 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", -2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectTriggerSpell", 53055 }, { "eff0.ImplicitTarget_0", 57 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 103 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 57 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 53055: 26 fields, fnv 1b7823dc
{ 53055, { { "eff0.present", 1 }, { "eff0.Effect", 125 }, { "eff0.EffectBasePoints", -2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 12 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 63225: 26 fields, fnv 53b38964
{ 63225, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 281474978807808 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S2063 `paladin-hand-of-salvation`: a level 85 human paladin with no talents, taught Hand of Salvation (1038),
         * two friends (a priest and a mage of level 85 in his group) and the Camel three yards ahead, which holds 10000
         * threat on each friend (UnitCombat::AddThreat) when the friend gets the Hand. Five steps, the Hand cast as the
         * cast handler makes it with his mana full and the cooldown taken off first:
         *  - 0 (2.5 s): no glyph on him; the Hand at the priest: the holder's first effect (the 2 percent a second) and
         *    the amount of its second effect (the threat reduction);
         *  - 1 (2.5 s): the priest's threat on the Camel after two of the Hand's ticks (read by the act, 2.5 s after
         *    the cast), as a percent of the 10000, then the Hand taken off him;
         *  - 2 (2.5 s): Glyph of Salvation (63225) put on him by call, as the glyph socket holds it; the Hand at the
         *    mage: the same reads, and his threat on the Camel right after the cast;
         *  - 3 (8.5 s): the mage's threat after 2.5 s of the Hand;
         *  - 4: 11 s into the Hand: the mage's threat after the Hand's 10 s ended, as a percent of the 10000.
         * The Hand's first effect casts 53055 at the target each second, which takes 2 percent off the target's threat
         * on every enemy within 100 yards. With the glyph (its text: "no longer permanently reduces threat over time
         * but instead reduces all threat as long as Hand of Salvation lasts") the first effect is not on the holder and
         * the second one, a total-threat modifier, holds all of the threat off each enemy list until the holder ends.
         *
         * `handOfSalvation`: `plain=<e0>/<amount>/<pct>,glyph=<e0>/<amount>/<during>/<pct>/<after>` (one line): `e0` is
         * `yes` when the holder has its first effect, `amount` the second effect's amount, `pct` the target's threat in
         * percent of the 10000 after 2.5 s, `during` the same right after the glyph's cast and `after` after the Hand
         * ended. OK at `plain=yes/0/96,glyph=no/-1000000000/0/0/100`: the Hand without the glyph takes 2 percent a
         * second (two ticks: 96); with it the first effect is off the holder, the second effect holds all threat off,
         * and the threat is back in full after the Hand. At the W1 master the glyph does nothing (BUG):
         * `plain=yes/0/96,glyph=yes/0/100/96/82`: the same 2 percent a second under the glyph (ten ticks: 82), never
         * given back.
         */
        class PaladinHandOfSalvation : public PaladinProofScenario
        {
        public:
            PaladinHandOfSalvation() : PaladinProofScenario("paladin-hand-of-salvation", 2063, "handOfSalvation") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kHandOfSalvation }; }

            void AfterStage(Player& /*p*/) override
            {
                m_priest = ObjectGuid();
                m_mage = ObjectGuid();
                if (Player* mate = FriendCaster(CLASS_PRIEST, kFriendLevel))
                {
                    m_priest = mate->GetObjectGuid();
                }
                if (Player* mate = FriendCaster(CLASS_MAGE, kFriendLevel))
                {
                    m_mage = mate->GetObjectGuid();
                }
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kShortMs), Wait(kShortMs), Wait(kShortMs), Wait(kHandMs), Wait(kShortMs) };
            }

            std::vector<SpellPrint> Prints() const override { return HandOfSalvationPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    if (k == kSteps - 1 && p)
                    {
                        GroupBreak(*p);
                    }
                    return;
                }
                if (!p || !camel)
                {
                    return;
                }
                Player* priest = m_priest ? sPlayerRegistry.Find(m_priest) : NULL;
                Player* mage = m_mage ? sPlayerRegistry.Find(m_mage) : NULL;
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["friends"] = priest && mage ? 1 : 0;
                if (!priest || !mage)
                {
                    return;
                }
                switch (k)
                {
                    case kPlainStep:
                        reads["glyph"] = Holds(p, kGlyphOfSalvation);
                        CastHand(k, *p, *camel, *priest, reads);
                        break;
                    case kPlainReadStep:
                        reads["pct"] = Percent(*camel, *priest);
                        priest->Auras().RemoveAurasDueToSpell(kHandOfSalvation);
                        m_rec.Note("the priest's threat after two ticks: " + std::to_string(reads["pct"]) + " percent");
                        break;
                    case kGlyphStep:
                        PutAura(p, kGlyphOfSalvation, p);
                        reads["glyph"] = Holds(p, kGlyphOfSalvation);
                        CastHand(k, *p, *camel, *mage, reads);
                        reads["during"] = Percent(*camel, *mage);
                        m_rec.Note("the mage's threat right after the Hand under the glyph: " +
                                   std::to_string(reads["during"]) + " percent");
                        break;
                    case kGlyphReadStep:
                        reads["pct"] = Percent(*camel, *mage);
                        reads["held"] = Holds(mage, kHandOfSalvation);
                        m_rec.Note("the mage's threat after 2.5 s: " + std::to_string(reads["pct"]) +
                            " percent, the Hand " +
                                   (reads["held"] ? "stands" : "is gone"));
                        break;
                    default:
                        reads["pct"] = Percent(*camel, *mage);
                        reads["held"] = Holds(mage, kHandOfSalvation);
                        m_rec.Note("the mage's threat after the Hand: " + std::to_string(reads["pct"]) +
                            " percent, the Hand " +
                                   (reads["held"] ? "stands" : "is gone"));
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (Kept(st, kPlainStep, "friends") != 1)
                {
                    return "INVALID(the friends were not staged)";
                }
                if (Kept(st, kPlainStep, "glyph") != 0 || Kept(st, kGlyphStep, "glyph") != 1 ||
                    Kept(st, kPlainStep, "held") != 1 || Kept(st, kGlyphStep, "held") != 1)
                {
                    return "INVALID(the glyph or a Hand was not as the steps need: no glyph for the first Hand, the "
                           "glyph for "
                           "the second, both Hands held)";
                }
                if (CastFailedResult(kPlainStep, kHandOfSalvation) != -1 ||
                    CastFailedResult(kGlyphStep, kHandOfSalvation) != -1)
                {
                    return "INVALID(a cast of Hand of Salvation was refused)";
                }
                if (Kept(st, kPlainStep, "start") <= 0 || Kept(st, kGlyphStep, "start") <= 0)
                {
                    return "INVALID(a friend held no threat on the Camel before the Hand)";
                }
                std::string const value =
                    std::string("plain=") + Word(Kept(st, kPlainStep, "e0") == 1) + "/" +
                        std::to_string(Kept(st, kPlainStep, "amount")) +
                    "/" + std::to_string(Kept(st, kPlainReadStep, "pct")) + ",glyph=" +
                    Word(Kept(st, kGlyphStep, "e0") == 1) + "/" + std::to_string(Kept(st, kGlyphStep, "amount")) + "/" +
                    std::to_string(Kept(st, kGlyphStep, "during")) + "/" +
                        std::to_string(Kept(st, kGlyphReadStep, "pct")) +
                    "/" + std::to_string(Kept(st, kEndStep, "pct"));
                bool const ok = value == kWanted && Kept(st, kEndStep, "held") == 0;
                std::string const detail =
                    "without the glyph the Hand takes 2 percent of the target's threat a second (two ticks in 2.5 s: "
                    "96 percent of 10000); with it the Hand's first effect is off the holder and its second effect's "
                    "amount is the reduction of all threat, which holds the target's threat on the Camel at 0 for as "
                    "long as the Hand lasts and gives it back in full when the Hand ends";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The Hand cast at `friendUnit` as the cast handler makes it, after 10000 threat on the Camel is put on
            /// him (the friend and the Camel held in combat with each other first); the holder's first effect, the
            /// amount of its second and the threat before the cast kept in the step's reads.
            void CastHand(uint32 k, Player& p, Creature& camel, Player& friendUnit, std::map<std::string, int64>& reads)
            {
                friendUnit.Combat().SetInCombatWith(&camel);
                camel.Combat().SetInCombatWith(&friendUnit);
                camel.Combat().AddThreat(&friendUnit, kThreat);
                reads["start"] = int64(camel.Combat().GetThreatManager().getThreat(&friendUnit) + 0.5f);
                ReadyAgain(p, kHandOfSalvation);
                SetMana(p, p.GetMaxPower(POWER_MANA));
                reads["cast"] = CastAsHandler(&p, kHandOfSalvation, &friendUnit, uint8(k + 1)) ? 1 : 0;
                SpellAuraHolder const* holder = friendUnit.Auras().GetSpellAuraHolder(kHandOfSalvation);
                reads["held"] = holder ? 1 : 0;
                reads["e0"] = holder && holder->GetAuraByEffectIndex(EFFECT_INDEX_0) ? 1 : 0;
                Aura const* threatEffect = holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_1) : NULL;
                reads["amount"] = threatEffect ? int64(threatEffect->GetModifier()->m_amount) : 0;
                m_rec.Note("step " + U(k + 1) + ": the Hand " + HolderOf(&friendUnit, kHandOfSalvation) +
                           "; its first effect " + Word(reads["e0"] == 1) + ", its second effect's amount " +
                           std::to_string(reads["amount"]) + ", the glyph " + Word(reads["glyph"] == 1) +
                           ", the threat before it " + std::to_string(reads["start"]));
            }

            /// `friendUnit`'s threat on the Camel in percent of what it held when he got the Hand, rounded; the
            /// Camel's list is read through its threat manager.
            int64 Percent(Creature& camel, Player& friendUnit) const
            {
                float const threat = camel.Combat().GetThreatManager().getThreat(&friendUnit);
                return int64(threat * 100.0f / kThreat + 0.5f);
            }

            static constexpr uint32 kHandOfSalvation = 1038;
            static constexpr uint32 kGlyphOfSalvation = 63225;
            static constexpr uint32 kFriendLevel = 85;
            static constexpr float kThreat = 10000.0f;
            static constexpr uint32 kShortMs = 2500;
            /// From the step 2.5 s into the second Hand to the one after its 10 s.
            static constexpr uint32 kHandMs = 8500;
            static constexpr uint32 kPlainStep = 0;
            static constexpr uint32 kPlainReadStep = 1;
            static constexpr uint32 kGlyphStep = 2;
            static constexpr uint32 kGlyphReadStep = 3;
            static constexpr uint32 kEndStep = 4;
            static constexpr size_t kSteps = 5;

            /// The value the line reads at the head.
            static constexpr char const* kWanted = "plain=yes/0/96,glyph=no/-1000000000/0/0/100";

            ObjectGuid m_priest;
            ObjectGuid m_mage;
        };
    }

    void RegisterPaladinHandOfSalvationScenarios(Runner& r)
    {
        r.Register(new PaladinHandOfSalvation());
    }
}
