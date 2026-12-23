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

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanStoneclawTotem.cpp
 * @brief Stoneclaw Totem's scenario (1615): the shield it puts on the shaman's other totems, and on the shaman himself
 * under Glyph of Stoneclaw Totem.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Stoneclaw Totem's summon (5730), its passive (5728) and what that triggers (5729 the
        /// taunt, 39796 the stun), its second spell (55328, the shield), the absorb it casts (55277) and the glyph
        /// (63298), and of the three totems he drops beside it with what each casts: Flametongue Totem (8227, 52109),
        /// Mana Spring Totem (5675, 5677) and Wrath of Air Totem (3738, 2895), as prints.py writes them from the
        /// client data.
        std::vector<SpellPrint> const& StoneclawPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
// 5730: 26 fields, fnv 56994541
{ 5730, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3579 }, { "eff0.EffectMiscValue_1", 81 }, { "eff0.EffectRealPointsPerLevel", 1077936128 }, { "eff0.ImplicitTarget_0", 41 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5728: 49 fields, fnv 00fc4c1d
{ 5728, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 23 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 5729 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 42 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 39796 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 5729: 26 fields, fnv 7713b7c4
{ 5729, { { "eff0.present", 1 }, { "eff0.Effect", 63 }, { "eff0.EffectBasePoints", 22 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 39796: 26 fields, fnv 67da24d9
{ 39796, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 55328: 49 fields, fnv a57af896
{ 55328, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectBasePoints", 21 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 27 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 55277: 26 fields, fnv e2c2a20f
{ 55277, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 450 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 63298: 26 fields, fnv b20d45bb
{ 63298, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7801 }, { "eff0.EffectSpellClassMask.Flags", 140737488355328 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 8227: 26 fields, fnv 86f027a1
{ 8227, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5950 }, { "eff0.EffectMiscValue_1", 63 }, { "eff0.ImplicitTarget_0", 44 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 52109: 26 fields, fnv 76cd4814
{ 52109, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 317 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.EffectRadiusIndex_0", 23 }, { "eff0.EffectRadiusIndex_1", 23 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5675: 26 fields, fnv ac229b37
{ 5675, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3573 }, { "eff0.EffectMiscValue_1", 82 }, { "eff0.ImplicitTarget_0", 42 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5677: 26 fields, fnv 4c6e0e8a
{ 5677, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 85 }, { "eff0.EffectBasePoints", 16 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 23 }, { "eff0.EffectRadiusIndex_1", 23 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 3738: 26 fields, fnv f409b3b0
{ 3738, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 15447 }, { "eff0.EffectMiscValue_1", 83 }, { "eff0.ImplicitTarget_0", 43 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 2895: 26 fields, fnv 85ee716c
{ 2895, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 65 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 23 }, { "eff0.EffectRadiusIndex_1", 23 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1615 `shaman-stoneclaw-shield`: a level 85 dwarf shaman at 3000 spell power with a Camel 25 yards away. He drops
         * Flametongue Totem (fire slot), Mana Spring Totem (water slot) and Wrath of Air Totem (air slot) and then Stoneclaw
         * Totem (earth slot), each by his triggered cast of its summon: Totem::Summon makes the Stoneclaw Totem cast its
         * second spell, 55328 (a script effect at the totem's master whose value is the shield: 9.353 x the class -1
         * scaling of his level, 443 at level 85 = 4143), and its row has the totem cast the absorb 55277 at each of his
         * other totems for that value. The three inert totems stand in for the plan's Searing and Healing Stream
         * Totems: a Searing Totem fires at the Camel with rolled damage and a Healing Stream Totem heals him, which this
         * scenario does not judge. Steps, each a wait whose act is named:
         *  1. at 0.3 s: the four totems dropped, Stoneclaw's last; the step lasts 2.0 s;
         *  2. at 2.3 s: the shield on each totem and on him read; the totems ended; Glyph of Stoneclaw Totem (63298)
         *     put on him by call; the step lasts 1.5 s;
         *  3. at 3.8 s: the four totems dropped again, Stoneclaw's last; the step lasts 2.0 s;
         *  4. at 5.8 s: the shield read again; the totems ended; the step lasts 1.0 s.
         *
         * `shield`: `shield=<55277 on the fire / water / air totem>,own=<55277 on the Stoneclaw Totem 1 or 0>,him=<on him>,
         * glyph=<on the fire / water / air totem>,own=<...>,him=<on him>`, an amount or `none` for a unit that holds
         * none. OK at `shield=4143/4143/4143,own=0,him=none,glyph=4143/4143/4143,own=0,him=16572`, each absorb cast by
         * the Stoneclaw Totem: the value the client data gives (4143), nothing on the Stoneclaw Totem itself, nothing on
         * him without the glyph and four times the value (the text's ${$55328m1*4}) with it. The master has no code that
         * casts a totem's second spell: BUG at `shield=none/none/none`.
         */
        class ShamanStoneclawShield : public ShamanProofScenario
        {
        public:
            ShamanStoneclawShield() : ShamanProofScenario("shaman-stoneclaw-shield", 1615, "shield") {}

        protected:
            float TargetDistance() const override { return kCamelYards; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kDropMs), Wait(kGlyphMs), Wait(kDropMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = PrintsFor({});
                prints.insert(prints.end(), StoneclawPrints().begin(), StoneclawPrints().end());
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
                if (k == kFirstDropStep || k == kSecondDropStep)
                {
                    for (uint32 spell : { kFlametongueTotemSpell, kManaSpringTotemSpell, kWrathOfAirTotemSpell, kStoneclawTotemSpell })
                    {
                        p->Casting().RemoveSpellCooldown(spell, true);
                        DropTotem(*p, spell);
                    }
                    reads["placed"] = Placed(*p) ? 1 : 0;
                    m_rec.Note(std::string("the four totems dropped: ") + (reads["placed"] ? "each stands in its slot" : "a slot does not hold its totem") +
                               "; his " + U(kGlyph) + " " + HolderOf(p, kGlyph));
                    return;
                }
                Read(reads, *p);
                m_rec.Note("the shield on the fire / water / air totems " + Shown(reads["fire"]) + " / " + Shown(reads["water"]) + " / " +
                           Shown(reads["air"]) + ", on the Stoneclaw Totem " + std::to_string(reads["own"]) + ", on him " + Shown(reads["him"]) +
                           "; each cast by the Stoneclaw Totem: " + std::to_string(reads["by"]) + " of the " + std::to_string(reads["held"]) + " held");
                EndTotems(p);
                if (k == kFirstReadStep)
                {
                    PutAura(p, kGlyph);
                    m_rec.Note("his " + U(kGlyph) + " put on him by call: " + HolderOf(p, kGlyph));
                }
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                bool const placed = Kept(st, kFirstDropStep, "placed") == 1 && Kept(st, kSecondDropStep, "placed") == 1;
                bool ok = placed;
                for (uint32 read : { kFirstReadStep, kLastReadStep })
                {
                    ok = ok && Kept(st, read, "fire") == kShield && Kept(st, read, "water") == kShield && Kept(st, read, "air") == kShield &&
                         Kept(st, read, "own") == 0 && Kept(st, read, "by") == Kept(st, read, "held");
                }
                ok = ok && Kept(st, kFirstReadStep, "him") == kNone && Kept(st, kLastReadStep, "him") == kShield * kGlyphTimes;
                std::string const value = "shield=" + Shown(Kept(st, kFirstReadStep, "fire")) + "/" + Shown(Kept(st, kFirstReadStep, "water")) + "/" +
                                          Shown(Kept(st, kFirstReadStep, "air")) + ",own=" + std::to_string(Kept(st, kFirstReadStep, "own")) +
                                          ",him=" + Shown(Kept(st, kFirstReadStep, "him")) + ",glyph=" + Shown(Kept(st, kLastReadStep, "fire")) + "/" +
                                          Shown(Kept(st, kLastReadStep, "water")) + "/" + Shown(Kept(st, kLastReadStep, "air")) + ",own=" +
                                          std::to_string(Kept(st, kLastReadStep, "own")) + ",him=" + Shown(Kept(st, kLastReadStep, "him"));
                std::string const detail =
                    "Stoneclaw Totem (" + U(kStoneclawTotemSpell) + ") casts its second spell (" + U(kShieldSpell) + "), whose value is 9.353 x 443 = 4143 at "
                    "level 85, and the totem casts the absorb " + U(kAbsorb) + " for it at each of his other three totems and, with Glyph of Stoneclaw "
                    "Totem (" + U(kGlyph) + "), at him for four times it; the master casts no second spell, so no absorb is cast";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// `value` as a trace prints it: `none` for a unit that holds no absorb.
            static std::string Shown(int64 value)
            {
                return value == kNone ? std::string("none") : std::to_string(value);
            }

            /// Whether each of his four slots holds the totem he dropped in it.
            static bool Placed(Player& p)
            {
                Totem* fire = TotemIn(p, 0);
                Totem* earth = TotemIn(p, 1);
                Totem* water = TotemIn(p, 2);
                Totem* air = TotemIn(p, 3);
                return fire && earth && water && air && fire->GetEntry() == kFlametongueTotem && earth->GetEntry() == kStoneclawTotem &&
                       water->GetEntry() == kManaSpringTotem && air->GetEntry() == kWrathOfAirTotem;
            }

            /// The absorb 55277 each of his totems holds (`fire`, `water`, `air`; the amount at effect 0, `none` for no
            /// absorb), whether the Stoneclaw Totem holds one (`own`), what he holds (`him`), how many of the holders are
            /// the Stoneclaw Totem's own casts (`by`) of the `held`.
            static void Read(std::map<std::string, int64>& reads, Player& p)
            {
                Totem* stoneclaw = TotemIn(p, 1);
                ObjectGuid const caster = stoneclaw ? stoneclaw->GetObjectGuid() : ObjectGuid();
                int64 by = 0;
                int64 held = 0;
                struct Slot
                {
                    uint32 slot;
                    char const* name;
                };
                for (Slot const& s : { Slot{ 0, "fire" }, Slot{ 2, "water" }, Slot{ 3, "air" } })
                {
                    Totem* totem = TotemIn(p, s.slot);
                    reads[s.name] = AmountOf(totem, kAbsorb, EFFECT_INDEX_0);
                    held += reads[s.name] != kNone ? 1 : 0;
                    by += totem && totem->Auras().GetSpellAuraHolder(kAbsorb, caster) ? 1 : 0;
                }
                reads["own"] = Holds(stoneclaw, kAbsorb);
                reads["him"] = AmountOf(&p, kAbsorb, EFFECT_INDEX_0);
                if (reads["him"] != kNone)
                {
                    ++held;
                    by += p.Auras().GetSpellAuraHolder(kAbsorb, caster) ? 1 : 0;
                }
                reads["by"] = by;
                reads["held"] = held;
            }

            static constexpr uint32 kStoneclawTotemSpell = 5730;   ///< the summon, with 5728 the totem's passive
            static constexpr uint32 kFlametongueTotemSpell = 8227;
            static constexpr uint32 kManaSpringTotemSpell = 5675;
            static constexpr uint32 kWrathOfAirTotemSpell = 3738;
            static constexpr uint32 kShieldSpell = 55328;          ///< the totem's second spell
            static constexpr uint32 kAbsorb = 55277;
            static constexpr uint32 kGlyph = 63298;                ///< Glyph of Stoneclaw Totem: a dummy aura, effect 0 = 4
            static constexpr int64 kNone = -9999;                  ///< AmountOf's answer for a unit that holds no such aura
            static constexpr int64 kShield = 4143;                 ///< 9.353 (55328 effect 0's coefficient) x 443 (the class -1 scaling of level 85) = 4143.4
            static constexpr int64 kGlyphTimes = 4;                ///< the text's ${$55328m1*4} and 63298's effect 0
            static constexpr float kCamelYards = 25.0f;
            static constexpr uint32 kDropMs = 2000;
            static constexpr uint32 kGlyphMs = 1500;
            static constexpr uint32 kEndMs = 1000;
            static constexpr uint32 kFirstDropStep = 0;
            static constexpr uint32 kFirstReadStep = 1;
            static constexpr uint32 kSecondDropStep = 2;
            static constexpr uint32 kLastReadStep = 3;
            static constexpr size_t kSteps = 4;
        };
    }

    void RegisterShamanStoneclawTotemScenarios(Runner& r)
    {
        r.Register(new ShamanStoneclawShield());
    }
}
