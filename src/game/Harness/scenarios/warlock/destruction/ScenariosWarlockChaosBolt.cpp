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

#include <cmath>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarlockChaosBolt.cpp
 * @brief Chaos Bolt's scenario: its hit at a Camel with a very high fire resistance and a real absorb, and Glyph of Chaos Bolt's
 * cooldown. Order 1380.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1380 `warlock-chaos-bolt-resist`: Chaos Bolt (50796: a cast of 2500 ms, a cooldown of 12,000 ms, the text "Chaos Bolt
         * cannot be resisted, and pierces through all absorption effects") and its passive (58284, put on a level 85
         * Destruction warlock by call when taught Chaos Bolt left him without it: the aura that makes the spell ignore
         * absorption) at a Camel whose fire resistance is raised by call to 10000 (UNIT_MOD_RESISTANCE_FIRE, a total value:
         * the victim's resistance 10000 / (10000 + 587.5), held at 0.75 (the client's ResistancePercent at the caster's
         * level 85) by `UnitCombatDamage.cpp` CalculateDamageAbsorbAndResist, so that most of an ordinary fire hit is
         * resisted: steps of 60 to 90 percent). Incinerate (29722) at the same Camel is the control. Chaos Bolt's
         * cooldown is taken off him by call before each cast; Glyph of Chaos Bolt (63304) is put on him by call (its
         * cooldown is read after the first Chaos Bolt, before the cooldown is taken off); a real absorb (Nether Ward's
         * absorb, 91711, at 1,000,000: every magic school) is put on the Camel by call at the start; his
         * mana is set to its maximum before each cast, which is the cast handler's (CastAsHandler).
         * Steps, each a wait whose act is named:
         *  1. at 0.3 s: the Camel's resistance raised, its absorb and his glyph put on, then Incinerate; the step lasts 4.0 s;
         *  2. at 4.3 s: Incinerate again; 4.0 s;
         *  3. at 8.3 s: Chaos Bolt; 4.0 s;
         *  4. at 12.3 s: the glyph's cooldown read (what his cooldown modifiers make of 12,000 ms for Chaos Bolt, the engine's own
         *     call), then Chaos Bolt again; 4.0 s;
         *  5. at 16.3 s: Chaos Bolt a third time; 4.0 s;
         *  6. at 20.3 s: the step marks the end.
         *
         * `chaosbolt`: `chaosbolt=resisted=<the three Chaos Bolts' resisted amounts joined by +>,absorbed=<their absorbed
         * amounts joined by +>,control=<the two Incinerates' resisted amounts joined by +>,controlabsorbed=<their absorbed
         * amounts joined by +>,cooldown=<ms>`. OK at `resisted=0+0+0,absorbed=0+0+0` with a resisted amount above 0 in at
         * least one Incinerate, an absorbed amount above 0 in each Incinerate (the real absorb is in force: Chaos Bolt "pierces
         * through all absorption effects") and `cooldown=10000` (Glyph of Chaos Bolt, 63304: -2000 ms on 50796's 12,000 ms). Chaos Bolt takes no resistance (the client's text,
         * and the code: the passive makes `CalcNotIgnoreAbsorbDamage` hand 0 of the hit to the absorb-and-resist calculation,
         * which returns for a damage of 0, so that the resistance is skipped together with the absorbs, as the Warlock issue's
         * left item words it), and the control shows the Camel's resistance is in force. The master reads the same pipeline:
         * the line is the same on both trees.
         */
        class WarlockChaosBoltResist : public WarlockProofScenario
        {
        public:
            WarlockChaosBoltResist() : WarlockProofScenario("warlock-chaos-bolt-resist", 1380, "chaosbolt") {}

        protected:
            std::vector<uint32> Spells() const override { return { kIncinerate, kChaosBolt }; }

            void AfterStage(Player& p) override
            {
                WarlockProofScenario::AfterStage(p);
                bool const taught = p.Auras().HasAura(kChaosBoltPassive);
                if (!taught)
                {
                    PutAura(&p, kChaosBoltPassive, &p);
                }
                m_rec.Note("his Chaos Bolt passive (" + U(kChaosBoltPassive) + (taught ? ") came with the spells he is taught: " : ") put on him by call: ") +
                           HolderOf(&p, kChaosBoltPassive));
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kBoltMs), Wait(kBoltMs), Wait(kBoltMs), Wait(kBoltMs), Wait(kBoltMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return PrintsAnd(PrintsWith({ kIncinerate, kShield }), Extra());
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
                if (k == 0)
                {
                    camel->HandleStatModifier(UNIT_MOD_RESISTANCE_FIRE, TOTAL_VALUE, kResistance, true);
                    reads["resistance"] = int64(camel->GetResistance(SPELL_SCHOOL_FIRE));
                    int32 const shield = 1000000;
                    camel->CastCustomSpell(camel, kShield, &shield, NULL, NULL, true);
                    PutAura(p, kGlyphOfChaosBolt, p);
                    reads["shield"] = camel->Auras().HasAura(kShield) ? 1 : 0;
                    m_rec.Note("the Camel's absorb (" + U(kShield) + ") " + std::string(reads["shield"] ? "held" : "not held") + "; his Glyph of Chaos Bolt " + HolderOf(p, kGlyphOfChaosBolt));
                    m_rec.Note("the Camel's fire resistance raised by call: " + std::to_string(reads["resistance"]));
                }
                if (k == kSteps - 1)
                {
                    return;
                }
                uint32 const spell = k < 2 ? kIncinerate : kChaosBolt;
                if (k == 3)
                {
                    float cooldown = 12000.0f;
                    if (SpellModMgr* mods = p->GetSpellMods())
                    {
                        mods->ApplySpellMod(kChaosBolt, SPELLMOD_COOLDOWN, cooldown);
                    }
                    reads["cooldown"] = int64(std::lround(cooldown));
                    m_rec.Note("his cooldown of Chaos Bolt: 12000 ms through his modifiers " + std::to_string(reads["cooldown"]) + " ms");
                }
                if (spell == kChaosBolt)
                {
                    p->Casting().RemoveSpellCooldown(kChaosBolt, true);
                }
                reads["cast"] = Cast(p, spell, camel, k);
                m_rec.Note("he casts spell " + U(spell) + " at the Camel: cast " + U(uint32(reads["cast"])));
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
                for (uint32 k = 0; k + 1 < kSteps; ++k)
                {
                    ran = ran && Kept(st, k, "cast") == int64(k < 2 ? kIncinerate : kChaosBolt);
                }
                ran = ran && Kept(st, 0, "resistance") >= int64(kResistance);
                std::string resisted, absorbed, control, controlAbsorbed;
                bool bolts = true;
                bool controlled = false;
                bool shielded = Kept(st, 0, "shield") == 1;
                for (uint32 k = 2; k < 5; ++k)
                {
                    std::vector<HitLog> const hits = HitLogs(k, kChaosBolt);
                    bool const one = hits.size() == 1;
                    bolts = bolts && one && hits[0].damage > 0 && hits[0].resist == 0 && hits[0].absorb == 0;
                    resisted += (k > 2 ? "+" : "") + (one ? U(hits[0].resist) : std::string("none"));
                    absorbed += (k > 2 ? "+" : "") + (one ? U(hits[0].absorb) : std::string("none"));
                }
                for (uint32 k = 0; k < 2; ++k)
                {
                    std::vector<HitLog> const hits = HitLogs(k, kIncinerate);
                    bool const one = hits.size() == 1;
                    controlled = controlled || (one && hits[0].resist > 0);
                    shielded = shielded && one && hits[0].absorb > 0;
                    control += (k ? "+" : "") + (one ? U(hits[0].resist) : std::string("none"));
                    controlAbsorbed += (k ? "+" : "") + (one ? U(hits[0].absorb) : std::string("none"));
                }
                std::string const value = "chaosbolt=resisted=" + resisted + ",absorbed=" + absorbed + ",control=" + control + ",controlabsorbed=" + controlAbsorbed + ",cooldown=" + std::to_string(Kept(st, 3, "cooldown"));
                std::string const detail =
                    "Chaos Bolt (" + U(kChaosBolt) + ") deals its hit with nothing resisted and nothing absorbed at a Camel whose fire resistance holds the resist roll at "
                    "75 percent (the text: it cannot be resisted), and past a real absorb on the Camel (Nether Ward's absorb, " + U(kShield) + "), where the control (Incinerate, " +
                    U(kIncinerate) + ") is resisted and absorbed; Glyph of Chaos Bolt (" + U(kGlyphOfChaosBolt) + ") makes its cooldown 10000 ms";
                return value + (ran && bolts && controlled && shielded && Kept(st, 3, "cooldown") == 10000 ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kChaosBolt = 50796;
            static constexpr uint32 kChaosBoltPassive = 58284; ///< the aura that makes Chaos Bolt ignore absorption (mask: Chaos Bolt)
            static constexpr uint32 kShield = 91711;           ///< Nether Ward's absorb (every magic school), put on the Camel at a million by call: a real absorb
            static constexpr uint32 kGlyphOfChaosBolt = 63304;  ///< -2000 ms on Chaos Bolt's cooldown
            static constexpr float kResistance = 10000.0f;
            static constexpr uint32 kBoltMs = 4000;             ///< a cast of 2.5 s and a flight of 0.3 s, then the margin
            static constexpr uint32 kEndMs = 500;
            static constexpr size_t kSteps = 6;

            static std::vector<SpellPrint> Extra()
            {
                return {
                    // 50796: 26 fields, fnv d1954466
                    { 50796, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 836 }, { "eff0.EffectBonusCoefficient", 1059112092 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 225 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 63304: 26 fields, fnv 0708844d
                    { 63304, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -2000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 562949953421312 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 58284: 26 fields, fnv c49ef45c
                    { 58284, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 195 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectSpellClassMask.Flags", 562949953421312 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }
        };
    }

    void RegisterWarlockChaosBoltScenarios(Runner& r)
    {
        r.Register(new WarlockChaosBoltResist());
    }
}
