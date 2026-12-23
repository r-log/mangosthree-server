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
#include "Opcodes.h"
#include "data/world/ObjectMgr.h"
#include "spells/pipeline/Spell.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanGroundingTotem.cpp
 * @brief Grounding Totem's scenario (1616): the totem under Glyph of Grounding Totem reflects a Camel's Spark back at the
 * Camel and ends, and without the glyph it casts the magnet.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Grounding Totem (8177), its first spell, the magnet (8178), its second spell, the reflect
        /// (89523), Glyph of Grounding Totem (55441), the Camel's Spark (32110) and Precision (13843), which makes the
        /// reflected Spark certain to hit the Camel, as prints.py writes them from the client data.
        std::vector<SpellPrint> const& GroundingPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
// 8177: 26 fields, fnv c1474072
{ 8177, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5925 }, { "eff0.EffectMiscValue_1", 83 }, { "eff0.ImplicitTarget_0", 43 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 8178: 26 fields, fnv aa82cfcd
{ 8178, { { "eff0.present", 1 }, { "eff0.Effect", 35 }, { "eff0.EffectAura", 96 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 10 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 89523: 26 fields, fnv c4d9c45d
{ 89523, { { "eff0.present", 1 }, { "eff0.Effect", 35 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectAura", 28 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 10 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 55441: 49 fields, fnv 3a6bfc56
{ 55441, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 35000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 262144 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 16384 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 32110: 26 fields, fnv 56b50723
{ 32110, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 13843: 49 fields, fnv c66a1548
{ 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1616 `shaman-grounding-glyph`: a level 85 dwarf shaman at 3000 spell power, who has learned Grounding Totem (8177)
         * and holds Glyph of Grounding Totem (glyph 227, aura 55441, which adds 35 s to the totem's 25 s cooldown), with a
         * Camel 10 yards away that has Precision put on it by call. The Camel's Spark (32110: a magic spell at an enemy, no
         * attribute that stops a reflect, 2.0 s cast) is cast at him by call. Steps, each a wait whose act is named:
         *  1. at 0.3 s: he casts Grounding Totem as the client's cast handler does (his mana full); the step lasts 3.0 s,
         *     for the totem's two spells and the party aura to land;
         *  2. at 3.3 s: his 89523 and 8178, the cooldown of 8177 and the totem read; the Camel casts Spark at him; the step
         *     lasts 3.5 s;
         *  3. at 6.8 s: Spark's damage logs of the Spark step read (him and the Camel as its targets) and the totem read,
         *     Spark having landed 2.0 s after the act; the totems ended and the glyph taken off him by call, his
         *     cooldown of 8177 taken off by call, and Grounding Totem dropped again by his triggered cast; the step lasts
         *     3.0 s;
         *  4. at 9.8 s: his 89523 and 8178 read for the totem of a shaman with no glyph; the totem ended; the step lasts 1.0 s.
         *
         * `grounding`: `grounding=glyph:<89523 on him>/<8178 on him>,spark:<the Camel's health fell>/<his fell>,totem:<dead
         * or alive>,cooldown:<long or short or none>,plain:<8178 on him>/<89523 on him>`, each 1 or 0. OK at
         * `grounding=glyph:1/0,spark:1/0,totem:dead,cooldown:long,plain:1/0`: with the glyph the totem casts the reflect
         * and not the magnet, so that Spark is turned back at the Camel and does not touch him, the reflect is spent and
         * the totem ends, 8177's cooldown is the 25 s and the glyph's 35 s, and without the glyph the totem casts the
         * magnet and not the reflect. The master has no row for 89523: BUG at `glyph:0/1,spark:0/0,totem:dead`, the magnet
         * drawing Spark to the totem, which ends.
         */
        class ShamanGroundingGlyph : public ShamanProofScenario
        {
        public:
            ShamanGroundingGlyph() : ShamanProofScenario("shaman-grounding-glyph", 1616, "grounding") {}

        protected:
            std::vector<uint32> Spells() const override { return { kGroundingTotemSpell }; }
            std::vector<uint32> Glyphs() const override { return { kGlyphOfGroundingTotemSlot }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kCastMs), Wait(kSparkMs), Wait(kEndMs), Wait(kPlainMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = PrintsFor({});
                prints.insert(prints.end(), GroundingPrints().begin(), GroundingPrints().end());
                return prints;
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
                    return;
                }
                reads["ran"] = 1;
                if (!camel)
                {
                    m_rec.Note("the Camel did not spawn");
                    return;
                }
                if (k == kCastStep)
                {
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    PutAura(camel, kPrecision);
                    reads["cast"] = int64(CastAsHandler(p, kGroundingTotemSpell, p, uint8(k + 1)));
                    Totem* totem = FirstTotem(*p);
                    reads["totem"] = totem && totem->GetEntry() == kGroundingTotem ? 1 : 0;
                    m_rec.Note("he casts Grounding Totem as the client does: cast " + U(uint32(reads["cast"])) + "; his " + U(kGlyph) + " " + HolderOf(p, kGlyph) +
                               "; " + TotemText(ReadTotem(totem)));
                }
                else if (k == kSparkStep)
                {
                    reads["reflect"] = Holds(p, kReflect);
                    reads["magnet"] = Holds(p, kMagnet);
                    time_t const left = p->GetSpellCooldownDelay(kGroundingTotemSpell);
                    reads["cooldown"] = left >= kLongCooldownSeconds ? 2 : left > 0 ? 1 : 0;
                    reads["alive"] = FirstTotem(*p) ? 1 : 0;
                    camel->CastSpell(p, kSpark, false);
                    Spell const* cast = camel->Casting().GetCurrentSpell(CURRENT_GENERIC_SPELL);
                    reads["casting"] = cast && cast->m_spellInfo->ID == kSpark ? 1 : 0;
                    m_rec.Note(std::string("the party aura on him: the reflect ") + (reads["reflect"] ? "held" : "not held") + ", the magnet " +
                               (reads["magnet"] ? "held" : "not held") + "; the cooldown of Grounding Totem " + CooldownWord(reads["cooldown"]) +
                               "; the Camel casts " + U(kSpark) + " at him: " + (reads["casting"] ? "it is casting it" : "it casts nothing"));
                }
                else if (k == kEndStep)
                {
                    // Spark's hit is read from its damage logs in the Spark step's windows, not from health: out of combat
                    // the Camel regains a third of its health every 2 s (Creature::RegenerateHealth), before this read
                    reads["himHurt"] = SparkHits(kSparkStep, camel->GetObjectGuid(), p->GetObjectGuid()) > 0 ? 1 : 0;
                    reads["camelHurt"] = SparkHits(kSparkStep, camel->GetObjectGuid(), camel->GetObjectGuid()) > 0 ? 1 : 0;
                    reads["totemGone"] = FirstTotem(*p) ? 0 : 1;
                    m_rec.Note(std::string("Spark's log: it ") + (reads["himHurt"] ? "hit" : "did not hit") + " him, it " +
                               (reads["camelHurt"] ? "hit" : "did not hit") + " the Camel, the totem " + (reads["totemGone"] ? "is gone" : "stands"));
                    EndTotems(p);
                    p->Auras().RemoveAurasDueToSpell(kGlyph);
                    p->Casting().RemoveSpellCooldown(kGroundingTotemSpell, true);
                    DropTotem(*p, kGroundingTotemSpell);
                    Totem* plain = FirstTotem(*p);
                    reads["plainTotem"] = plain && plain->GetEntry() == kGroundingTotem ? 1 : 0;
                    // the template DB-SW1 gives it: the magnet first, the glyph's reflect second, so 8178 is cast once
                    TotemRead const plainRead = ReadTotem(plain);
                    reads["plainSpells"] = plainRead.spell1 == kMagnet && plainRead.spell2 == kReflect ? 1 : 0;
                    m_rec.Note("his " + U(kGlyph) + " taken off by call: " + HolderOf(p, kGlyph) + "; Grounding Totem dropped again: " + TotemText(ReadTotem(plain)));
                }
                else if (k == kPlainStep)
                {
                    reads["plainMagnet"] = Holds(p, kMagnet);
                    reads["plainReflect"] = Holds(p, kReflect);
                    m_rec.Note("with no glyph: the magnet on him " + std::to_string(reads["plainMagnet"]) + ", the reflect on him " + std::to_string(reads["plainReflect"]));
                    EndTotems(p);
                }
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                bool const staged = Kept(st, kCastStep, "cast") == int64(kGroundingTotemSpell) && Kept(st, kCastStep, "totem") == 1 &&
                                    Kept(st, kSparkStep, "casting") == 1 && Kept(st, kSparkStep, "alive") == 1 && Kept(st, kEndStep, "plainTotem") == 1 &&
                                    Kept(st, kEndStep, "plainSpells") == 1;
                bool const ok = staged && Kept(st, kSparkStep, "reflect") == 1 && Kept(st, kSparkStep, "magnet") == 0 &&
                                Kept(st, kEndStep, "camelHurt") == 1 && Kept(st, kEndStep, "himHurt") == 0 && Kept(st, kEndStep, "totemGone") == 1 &&
                                Kept(st, kSparkStep, "cooldown") == 2 && Kept(st, kPlainStep, "plainMagnet") == 1 && Kept(st, kPlainStep, "plainReflect") == 0;
                std::string const value = "grounding=glyph:" + std::to_string(Kept(st, kSparkStep, "reflect")) + "/" + std::to_string(Kept(st, kSparkStep, "magnet")) +
                                          ",spark:" + std::to_string(Kept(st, kEndStep, "camelHurt")) + "/" + std::to_string(Kept(st, kEndStep, "himHurt")) +
                                          ",totem:" + (Kept(st, kEndStep, "totemGone") == 1 ? "dead" : "alive") + ",cooldown:" +
                                          CooldownWord(Kept(st, kSparkStep, "cooldown")) + ",plain:" + std::to_string(Kept(st, kPlainStep, "plainMagnet")) + "/" +
                                          std::to_string(Kept(st, kPlainStep, "plainReflect"));
                std::string const detail =
                    "Grounding Totem (" + U(kGroundingTotemSpell) + ") under Glyph of Grounding Totem (" + U(kGlyph) + ") casts the reflect (" + U(kReflect) +
                    ", its second spell) and not the magnet (" + U(kMagnet) + "), so that the Camel's Spark (" + U(kSpark) + ") turns back at the Camel and the "
                    "spent reflect ends the totem, with the cooldown of 25 s and the glyph's 35 s; with no glyph it casts the magnet and not the reflect; "
                    "the master casts the magnet and no reflect, so that the totem takes the Spark and ends, and he has no reflect";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// 2 for a cooldown of 8177 of at least kLongCooldownSeconds, 1 for a shorter one, 0 for none, as a word.
            static std::string CooldownWord(int64 kind)
            {
                return kind == 2 ? "long" : kind == 1 ? "short" : "none";
            }

            /// How many damage logs of Spark (SMSG_SPELLNONMELEEDAMAGELOG) step k's windows hold whose attacker is
            /// `attacker` and whose target is `target`.
            int64 SparkHits(uint32 k, ObjectGuid const& attacker, ObjectGuid const& target) const
            {
                int64 hits = 0;
                for (std::string const& window : StepWindows(k))
                {
                    for (Recorder::Seen const* seen : m_rec.SeenIn(window, SMSG_SPELLNONMELEEDAMAGELOG))
                    {
                        Trace::SpellDamageLog log;
                        if (!seen->payload.empty() && Trace::ReadSpellDamageLog(&seen->payload[0], seen->payload.size(), log) &&
                            log.spell == kSpark && log.attacker == attacker.GetRawValue() && log.target == target.GetRawValue())
                        {
                            ++hits;
                        }
                    }
                }
                return hits;
            }

            static constexpr uint32 kGroundingTotemSpell = 8177;
            static constexpr uint32 kMagnet = 8178;                ///< the totem's first spell
            static constexpr uint32 kReflect = 89523;              ///< the totem's second spell
            static constexpr uint32 kGlyph = 55441;                ///< Glyph of Grounding Totem's aura
            static constexpr uint32 kGlyphOfGroundingTotemSlot = 227;   ///< its glyph id (GlyphProperties), whose SpellID is 55441
            static constexpr uint32 kSpark = 32110;
            static constexpr uint32 kPrecision = 13843;            ///< +6% spell hit: the reflected Spark cannot miss the Camel
            static constexpr time_t kLongCooldownSeconds = 55;     ///< the 25 s and the glyph's 35 s are 60; the 25 s alone are not
            static constexpr uint32 kCastMs = 3000;
            static constexpr uint32 kSparkMs = 3500;
            static constexpr uint32 kEndMs = 3000;
            static constexpr uint32 kPlainMs = 1000;
            static constexpr uint32 kCastStep = 0;
            static constexpr uint32 kSparkStep = 1;
            static constexpr uint32 kEndStep = 2;
            static constexpr uint32 kPlainStep = 3;
            static constexpr size_t kSteps = 4;
        };
    }

    void RegisterShamanGroundingTotemScenarios(Runner& r)
    {
        r.Register(new ShamanGroundingGlyph());
    }
}
