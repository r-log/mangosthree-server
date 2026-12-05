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

#include "scenarios/shaman/ShamanScenarioHelpers.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanLightningShield.cpp
 * @brief Lightning Shield and Glyph of Lightning Shield (1651): the charges the shield holds after each hit he takes, without
 * and with the glyph.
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
                        p->RemoveAurasDueToSpell(kLightningShield);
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
                p->RemoveSpellCooldown(kLightningShieldDamage, true);
                p->RemoveSpellCooldown(kLightningShield, true);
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
                SpellAuraHolder* holder = p->GetSpellAuraHolder(kLightningShield);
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
    }

    void RegisterShamanLightningShieldScenarios(Runner& r)
    {
        r.Register(new ShamanLightningShieldGlyph());
    }
}
