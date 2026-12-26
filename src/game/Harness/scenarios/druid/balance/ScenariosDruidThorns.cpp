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

#include "Harness/scenarios/druid/DruidScenarioHelpers.h"
#include <cmath>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosDruidThorns.cpp
 * @brief Thorns (2422): the shield's share of his power, its duration under the glyph and the damage it takes back.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2422 `druid-thorns`: a druid in the caster leather with 5000 spell power and 10000 attack power casts
         * Thorns (467, triggered) on himself. `feral` and `caster` are what the shield holds above its bare amount, in
         * thousandths of the power it scales with: the attack power with Mangle (33876) known, the spell power without
         * it. `vengeance` is what Vengeance's buff (76691 at 3000) adds to the shield with Mangle known. `seconds` is
         * the shield's duration with Glyph of Thorns (57862), `endless` for a time below 0; `shield` is the health one
         * swing of the Camel loses to it.
         *
         * OK at `feral=168,caster=168,vengeance=0,seconds=20,shield=1859` (the client's text: 16.8%, the glyph shortens
         * the cooldown only; 178.6 + 1680, one point of rounding allowed). BUG with no share and the glyph on the
         * duration: `feral=0,caster=0,vengeance=0,seconds=endless,shield=179`.
         */
        class DruidThorns : public DruidProofScenario
        {
        public:
            DruidThorns() : DruidProofScenario("druid-thorns", 2422, "thorns") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kThorns, kMangle }; }

            bool TakesDamage() const override { return true; }      // the Camel swings at him

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 467: 26 fields, fnv e0971262
{ 467, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 15 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 57862: 26 fields, fnv abf2470b
{ 57862, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -20000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 256 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 33876: 72 fields, fnv 1ec77a41
{ 33876, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBasePoints", 99 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 255 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 15 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 285 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1080633065 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 76691: 72 fields, fnv 86c7b8fe
{ 76691, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 99 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 31 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 124 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 226 }, { "eff2.EffectAuraPeriod", 2000 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 84840: 26 fields, fnv 2a1aaa36
{ 84840, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 17184063488 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                SpellEntry const* thorns = sSpellStore.LookupEntry(kThorns);
                if (!thorns)
                {
                    return;
                }
                reads["worn"] = GiveLeather(*p, kCasterLeather);
                reads["staged"] = StageSpellPower(*p, kSpellPower) && StageAttackPower(*p, kAttackPower) ? 1 : 0;
                int64 const bare = p->Combat().CalculateSpellDamage(p, thorns, EFFECT_INDEX_0);

                int64 const feral = Shield(*p);
                reads["feral"] = Share(feral - bare, kAttackPower);

                int32 bp = kVengeance;
                p->CastCustomSpell(p, kVengeanceBuff, &bp, &bp, NULL, true);
                reads["buffed"] = int32(p->GetTotalAttackPowerValue(BASE_ATTACK) + 0.5f) > kAttackPower ? 1 : 0;
                reads["vengeance"] = Shield(*p) - feral;
                p->Auras().RemoveAurasDueToSpell(kVengeanceBuff);

                p->removeSpell(kMangle);
                reads["forgot"] = p->HasSpell(kMangle) ? 0 : 1;
                reads["caster"] = Share(Shield(*p) - bare, kSpellPower);
                p->learnSpell(kMangle, false);
                reads["known"] = p->HasSpell(kMangle) ? 1 : 0;

                p->CastSpell(p, kGlyph, true);
                reads["glyph"] = Holds(p, kGlyph);
                Shield(*p);
                SpellAuraHolder const* holder = p->Auras().GetSpellAuraHolder(kThorns);
                reads["held"] = holder ? 1 : 0;
                int32 const duration = holder ? holder->GetAuraMaxDuration() : 0;
                reads["seconds"] = duration < 0 ? -1 : duration / 1000;
                Swing(*p, *camel, reads);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1))
                {
                    return "BUG(the step did not run)";
                }
                if (Kept(st, 0, "worn") != 8 || Kept(st, 0, "staged") != 1 || Kept(st, 0, "buffed") != 1 ||
                    Kept(st, 0, "forgot") != 1 || Kept(st, 0, "known") != 1 || Kept(st, 0, "glyph") != 1 ||
                    Kept(st, 0, "held") != 1 || Kept(st, 0, "swung") != 1)
                {
                    return "INVALID(the leather, the staged powers, an aura or the Camel's swing did not hold)";
                }
                int64 const seconds = Kept(st, 0, "seconds");
                int64 const shield = Kept(st, 0, "shield");
                std::string const head = "feral=" + std::to_string(Kept(st, 0, "feral")) + ",caster=" +
                                         std::to_string(Kept(st, 0, "caster")) + ",vengeance=" +
                                         std::to_string(Kept(st, 0, "vengeance")) + ",seconds=" +
                                         (seconds < 0 ? std::string("endless") : std::to_string(seconds));
                bool const ok = head == "feral=168,caster=168,vengeance=0,seconds=20" &&
                                std::llabs(shield - kShield) <= 1;
                return head + ",shield=" + std::to_string(shield) + (ok ? "(OK: " : "(BUG: ") +
                       "Thorns takes 16.8% of his power, Vengeance's aside, for 20 seconds)";
            }

        private:
            static constexpr uint32 kThorns = 467;
            static constexpr uint32 kGlyph = 57862;
            static constexpr uint32 kMangle = 33876;
            static constexpr uint32 kVengeanceBuff = 76691;
            static constexpr int32 kVengeance = 3000;
            static constexpr int32 kAttackPower = 10000;
            static constexpr int32 kSpellPower = 5000;
            static constexpr int64 kShield = 1859;
            static constexpr uint32 kActMs = 2000;
            static constexpr uint32 kBlow = 100;
            static constexpr uint32 kCamelHealth = 1000000;

            /// Thorns cast on him afresh; the shield's amount.
            static int64 Shield(Player& p)
            {
                p.Auras().RemoveAurasDueToSpell(kThorns);
                ReadyAgain(p, kThorns);
                p.CastSpell(&p, kThorns, true);
                return AmountOf(p, kThorns, EFFECT_INDEX_0);
            }

            /// `above` in thousandths of `power`, rounded.
            static int64 Share(int64 above, int32 power)
            {
                return int64(std::floor(double(above) * 1000.0 / double(power) + 0.5));
            }

            /// One swing of the Camel at him that hits; `shield` the health the Camel loses by it.
            void Swing(Player& p, Creature& camel, std::map<std::string, int64>& reads)
            {
                camel.SetMaxHealth(kCamelHealth);
                camel.SetHealth(kCamelHealth);
                uint32 const health = p.GetHealth();
                DropForced();
                Force(camel, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Hit);
                CamelDamage(camel, kBlow);
                camel.Combat().AttackerStateUpdate(&p);
                camel.Combat().AttackStop();
                DropForced();
                p.Combat().AttackStop();
                reads["swung"] = p.GetHealth() < health ? 1 : 0;
                reads["shield"] = int64(kCamelHealth) - int64(camel.GetHealth());
            }
        };
    }

    void RegisterDruidThornsScenarios(Runner& r)
    {
        r.Register(new DruidThorns());
    }
}
