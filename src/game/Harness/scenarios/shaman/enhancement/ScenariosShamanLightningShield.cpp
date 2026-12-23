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
#include "entities/player/PlayerRegistry.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanLightningShield.cpp
 * @brief Lightning Shield and Glyph of Lightning Shield (1651): the charges the shield holds after each hit he takes, without
 * and with the glyph; the elemental shields one to a target (1741).
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Lightning Shield (324, which triggers 26364 on a proc), its damage (26364) and Glyph of
        /// Lightning Shield (55448), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& ShieldPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 324: 26 fields, fnv 93c3c97a
                { 324, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 13 }, { "eff0.EffectBonusCoefficient", 1049146425 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 26364 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 26364: 26 fields, fnv f29e2e12
                { 26364, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 13 }, { "eff0.EffectBonusCoefficient", 1049146425 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 55448: 49 fields, fnv d604782a
                { 55448, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 1024 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 16384 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1651 `shaman-lightning-shield-glyph`: a level 85 dwarf shaman at 3000 spell power (the crit aura at -100) and a Camel
         * 10 yards ahead. Steps:
         *  1. at 0.3 s: Lightning Shield (324) cast at himself, triggered;
         *  2-5. the Camel swings at him four times, 0.6 s apart, with the proc's cooldown (26364, and 324) taken off him by call
         *       after each swing (record 933's rule: no proc re-attempted while a cooldown it set is uncleared);
         *  6. at 3.6 s: what is left of the shield taken off, Glyph of Lightning Shield (55448) put on him as a holder (no
         *     cast: the glyph is a passive aura), and Lightning Shield cast at himself again;
         *  7-10. the Camel swings at him four times as before.
         * Each swing step reads the shield's charges and whether the hit landed (his health fell below his maximum) right
         * after the swing, where the engine's proc and its drop of a charge have run.
         *
         * `lightning`: `lightning=plain=<charges after each swing, gone for none>,landed=<one digit for each swing, 1 for a hit
         * that landed>;glyph=<the same>`. A swing can miss or be dodged under the seeded RNG, so the judge counts the hits that
         * landed: OK when, without the glyph, the shield holds 3 charges less one for each hit landed so far, ending at gone
         * after the third, and, with the glyph, it holds 3 after every swing; at least one hit must have landed in each part.
         * The master drops one charge for each hit with or without the glyph (`plain=2/1/gone/gone` for four landed hits, and
         * the same for `glyph=`): BUG at the second part.
         */
        class ShamanLightningShieldGlyph : public ShamanProofScenario
        {
        public:
            ShamanLightningShieldGlyph() : ShamanProofScenario("shaman-lightning-shield-glyph", 1651, "lightning") {}

        protected:
            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(kCastMs));
                for (uint32 i = 0; i < kSwings; ++i)
                {
                    steps.push_back(Swing());
                }
                steps.push_back(Wait(kCastMs));
                for (uint32 i = 0; i < kSwings; ++i)
                {
                    steps.push_back(Swing());
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = PrintsFor({});
                prints.insert(prints.end(), ShieldPrints().begin(), ShieldPrints().end());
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
                if (k == kFirstCastStep || k == kSecondCastStep)
                {
                    if (k == kSecondCastStep)
                    {
                        p->Auras().RemoveAurasDueToSpell(kLightningShield);
                        PutAura(p, kGlyph);
                    }
                    reads["glyph"] = Holds(p, kGlyph);
                    p->CastSpell(p, kLightningShield, true);
                    reads["charges"] = ChargesOf(p);
                    m_rec.Note(std::string("he ") + (reads["glyph"] ? "holds " : "does not hold ") + U(kGlyph) + "; Lightning Shield cast at himself: " +
                               std::to_string(reads["charges"]) + " charges");
                }
                else
                {
                    reads["charges"] = ChargesOf(p);
                    reads["landed"] = p->GetHealth() < p->GetMaxHealth() ? 1 : 0;
                    m_rec.Note(std::string("the swing ") + (reads["landed"] ? "landed" : "did not land") + "; Lightning Shield holds " +
                               (reads["charges"] > 0 ? std::to_string(reads["charges"]) + " charges" : std::string("no charges (gone)")));
                }
                // The proc's cooldown, kept on the damage spell and on the shield, taken off for the next swing.
                p->Casting().RemoveSpellCooldown(kLightningShieldDamage, true);
                p->Casting().RemoveSpellCooldown(kLightningShield, true);
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                bool const staged = Kept(st, kFirstCastStep, "charges") == kShieldCharges && Kept(st, kSecondCastStep, "charges") == kShieldCharges &&
                                    Kept(st, kFirstCastStep, "glyph") == 0 && Kept(st, kSecondCastStep, "glyph") == 1;
                std::string plain, glyph;
                bool plainOk = staged, glyphOk = staged;
                uint32 plainLanded = 0, glyphLanded = 0;
                std::string plainDigits, glyphDigits;
                for (uint32 i = 0; i < kSwings; ++i)
                {
                    int64 const first = Kept(st, kFirstCastStep + 1 + i, "charges");
                    int64 const second = Kept(st, kSecondCastStep + 1 + i, "charges");
                    plainLanded += Kept(st, kFirstCastStep + 1 + i, "landed") == 1 ? 1 : 0;
                    glyphLanded += Kept(st, kSecondCastStep + 1 + i, "landed") == 1 ? 1 : 0;
                    plainDigits += Kept(st, kFirstCastStep + 1 + i, "landed") == 1 ? "1" : "0";
                    glyphDigits += Kept(st, kSecondCastStep + 1 + i, "landed") == 1 ? "1" : "0";
                    // Without the glyph one charge goes for each hit landed; with it the shield stays at its three.
                    int64 const wantPlain = plainLanded >= kShieldCharges ? 0 : kShieldCharges - int64(plainLanded);
                    plainOk = plainOk && (first > 0 ? first : 0) == wantPlain;
                    glyphOk = glyphOk && second == kShieldCharges;
                    plain += (i ? "/" : "") + ChargesText(first);
                    glyph += (i ? "/" : "") + ChargesText(second);
                }
                bool const hit = plainLanded >= 1 && glyphLanded >= 1;
                std::string const value = "lightning=plain=" + plain + ",landed=" + plainDigits + ";glyph=" + glyph + ",landed=" + glyphDigits;
                bool const ok = plainOk && glyphOk && hit;
                std::string const detail =
                    std::string("Lightning Shield holds 3 charges and loses one for each hit it procs on; Glyph of Lightning Shield keeps it at 3") +
                    (staged ? std::string() : std::string("; the staging did not hold (the shield's charges or the glyph)")) +
                    (hit ? std::string() : std::string("; no hit landed in one of the two parts, which proves nothing"));
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The charges of the Lightning Shield holder he holds; 0 for no holder.
            static int64 ChargesOf(Player* p)
            {
                SpellAuraHolder* holder = p->Auras().GetSpellAuraHolder(kLightningShield);
                return holder ? int64(holder->GetAuraCharges()) : 0;
            }

            /// `charges` as a value prints it: the count, or gone for none.
            static std::string ChargesText(int64 charges)
            {
                return charges > 0 ? std::to_string(charges) : std::string("gone");
            }

            static constexpr uint32 kLightningShield = 324;
            static constexpr uint32 kLightningShieldDamage = 26364;
            static constexpr uint32 kGlyph = 55448;
            static constexpr int64 kShieldCharges = 3;             ///< 324's proc charges
            static constexpr uint32 kSwings = 4;
            static constexpr uint32 kCastMs = 900;
            static constexpr uint32 kFirstCastStep = 0;
            static constexpr uint32 kSecondCastStep = 1 + kSwings;
            static constexpr uint32 kSteps = 2 * (1 + kSwings);
        };

        /// The fingerprints of what 1741 casts and what they trigger: Lightning Shield (324) and its damage (26364), Water
        /// Shield (52127) and its orb (52128), Earth Shield (974) and its heal (379), as prints.py writes them from the client
        /// data.
        std::vector<SpellPrint> const& ElementalShieldPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                ShieldPrints()[0],
                ShieldPrints()[1],
                // 52127: 49 fields, fnv 7a1e3d3b
                { 52127, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1077936128 }, { "eff0.EffectTriggerSpell", 52128 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 85 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 52128: 26 fields, fnv b2a06b8a
                { 52128, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1077936128 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 974: 49 fields, fnv cc4e5d79
                { 974, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 150 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 149 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.EffectMiscValue_1", 15 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 379: 26 fields, fnv 9f4b84ba
                { 379, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1741 `shaman-elemental-shields`: the plain stage (no talents, the crit aura at -100), a friend A 10 yards from him and
         * a second friend B 10 yards beyond A, both in his group. Six steps of 1 s, each cast triggered at its start and read
         * 0.3 s into it (the shields are instant; the engine's stacking rule runs as each holder is added):
         *  1. Lightning Shield (324) at himself; 2. Water Shield (52127) at himself; 3. Earth Shield (974) at himself;
         *  4. Water Shield at himself again; 5. Earth Shield at A, while he holds Water Shield; 6. Earth Shield at B.
         * Each step takes the cast spell's cooldown off him by call first. Elemental shields are one to a target from any caster,
         * and an Earth Shield is on one target at a time.
         *
         * `shields`: `shields=self=<what he holds after steps 1-4>,friend=<his Water Shield>+<A's Earth Shield>,second=<moved,
         * stays or lost>` with LS, WS and ES for the three shields (joined by + when more than one stands, - for none): OK at
         * `shields=self=LS>WS>ES>WS,friend=WS+ES,second=moved` (A's Earth Shield gone and B's held). The class's table answers
         * what the old family test answered, so the line reads OK on both trees.
         */
        class ShamanElementalShields : public ShamanProofScenario
        {
        public:
            ShamanElementalShields() : ShamanProofScenario("shaman-elemental-shields", 1741, "shields") {}

        protected:
            std::vector<uint32> Spells() const override
            {
                return { kLightningShield, kWaterShield, kEarthShield };
            }

            /// A, 10 yards from him in his group, and B, 10 yards beyond A, in the group too.
            void AfterStage(Player& p) override
            {
                ShamanProofScenario::AfterStage(p);
                bool const first = StageFriend(p, kAheadYards);
                Player* b = nullptr;
                if (first)
                {
                    float const y = P0.y + kAheadYards + kApartYards;
                    b = SpawnPlayer(P0.x, y, Ground(P0.x, y, P0.z), PlayerFacing(), CLASS_MAGE);
                    if (b)
                    {
                        b->SetLevel(kFriendLevel);
                        b->InitStatsForLevel(true);
                        b->SetGroup(m_group.get(), 0);
                    }
                }
                m_second = b ? b->GetObjectGuid() : ObjectGuid();
                m_staged = first && b;
                m_rec.Note(std::string("A and B ") + (m_staged ? "spawned" : "not both spawned") + "; both in his group");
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

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = PrintsFor({});
                prints.insert(prints.end(), ElementalShieldPrints().begin(), ElementalShieldPrints().end());
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                Player* a = Friend();
                Player* b = m_second ? sPlayerRegistry.Find(m_second) : NULL;
                if (atRead)
                {
                    reads["read"] = 1;
                    reads["self"] = ShieldsOf(p);
                    reads["a"] = ShieldsOf(a);
                    reads["b"] = ShieldsOf(b);
                    if (k == kSteps - 1)
                    {
                        if (b)
                        {
                            b->SetGroup(NULL);
                        }
                        LeaveTheGroup(p);
                    }
                    return;
                }
                reads["ran"] = 1;
                bool const here = m_staged && a && b && a->GetGroup() == m_group.get() && b->GetGroup() == m_group.get();
                reads["staged"] = here ? 1 : 0;
                if (!here)
                {
                    m_rec.Note("A and B were not staged as wanted");
                    return;
                }
                static uint32 const spells[kSteps] = { kLightningShield, kWaterShield, kEarthShield, kWaterShield, kEarthShield, kEarthShield };
                Unit* const targets[kSteps] = { p, p, p, p, a, b };
                p->Casting().RemoveSpellCooldown(spells[k], true);
                p->CastSpell(targets[k], spells[k], true);
                m_rec.Note(U(spells[k]) + " cast at " + (k < 4 ? "himself" : (k == 4 ? "A" : "B")) + ", triggered");
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps) || Kept(st, 0, "staged") != 1)
                {
                    return "BUG(staging: the steps did not all run, or A and B were not staged as wanted)";
                }
                std::string self;
                for (uint32 k = 0; k < 4; ++k)
                {
                    self += (k ? ">" : "") + ShieldsText(Kept(st, k, "self"));
                }
                // After the fifth step: his Water Shield and A's Earth Shield (bits: 1 LS, 2 WS, 4 ES).
                bool const stand = (Kept(st, 4, "self") & 2) != 0 && (Kept(st, 4, "a") & 4) != 0;
                std::string const friendText = ShieldsText(Kept(st, 4, "self") & 2) + "+" + ShieldsText(Kept(st, 4, "a") & 4);
                // After the sixth: A's Earth Shield gone and B's held.
                bool const gone = (Kept(st, 5, "a") & 4) == 0;
                bool const held = (Kept(st, 5, "b") & 4) != 0;
                std::string const second = gone && held ? "moved" : (!gone ? "stays" : "lost");
                std::string const value = "shields=self=" + self + ",friend=" + friendText + ",second=" + second;
                bool const ok = self == "LS>WS>ES>WS" && stand && gone && held;
                std::string const detail =
                    "elemental shields are one to a target from any caster, and an Earth Shield is on one target at a time";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The shields `unit` holds as bits: 1 Lightning Shield, 2 Water Shield, 4 Earth Shield; 0 for a unit that is not there.
            static int64 ShieldsOf(Unit const* unit)
            {
                return Holds(unit, kLightningShield) * 1 + Holds(unit, kWaterShield) * 2 + Holds(unit, kEarthShield) * 4;
            }

            /// The shields of `bits` by name, joined by +; `-` for none.
            static std::string ShieldsText(int64 bits)
            {
                std::string text;
                if (bits & 1)
                {
                    text += "LS";
                }
                if (bits & 2)
                {
                    text += std::string(text.empty() ? "" : "+") + "WS";
                }
                if (bits & 4)
                {
                    text += std::string(text.empty() ? "" : "+") + "ES";
                }
                return text.empty() ? std::string("-") : text;
            }

            static constexpr uint32 kLightningShield = 324;
            static constexpr uint32 kWaterShield = 52127;
            static constexpr uint32 kEarthShield = 974;
            static constexpr float kAheadYards = 10.0f;
            static constexpr float kApartYards = 10.0f;
            static constexpr uint32 kStepMs = 1000;
            static constexpr uint32 kSteps = 6;

            ObjectGuid m_second;
            bool m_staged = false;
        };
    }

    void RegisterShamanLightningShieldScenarios(Runner& r)
    {
        r.Register(new ShamanLightningShieldGlyph());
        r.Register(new ShamanElementalShields());
    }
}
