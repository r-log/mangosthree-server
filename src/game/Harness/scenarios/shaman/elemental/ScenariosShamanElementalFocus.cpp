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
#include "spells/SpellModMgr.h"

#include <cstdlib>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanElementalFocus.cpp
 * @brief Elemental Focus and Clearcasting (1681): the charges Clearcasting spends, one for each cast of a spell its discount
 * makes cheaper.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Lightning Shield (324) and its damage (26364), Lightning Bolt (403), Chain Lightning (421), Lava
        /// Burst (51505), Earthquake (61882) with its shake (77478) and knock-down (77505), Elemental Focus (16164),
        /// Clearcasting (16246), Precision (13843) and the overload mastery (77222) the Elemental stage's first talent
        /// teaches, as prints.py writes them from the client data.
        std::vector<SpellPrint> const& ElementalFocusPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 324: 26 fields, fnv 93c3c97a
                { 324, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 13 }, { "eff0.EffectBonusCoefficient", 1049146425 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 26364 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 26364: 26 fields, fnv f29e2e12
                { 26364, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 13 }, { "eff0.EffectBonusCoefficient", 1049146425 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 403: 26 fields, fnv f4bb39fb
                { 403, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectBonusCoefficient", 1060554932 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.EffectRealPointsPerLevel", 1053609165 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 421: 26 fields, fnv 03f68b44
                { 421, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 190 }, { "eff0.EffectBonusCoefficient", 1058155790 }, { "eff0.EffectChainAmplitude", 1060320051 }, { "eff0.EffectChainTargets", 3 }, { "eff0.EffectDieSides", 27 }, { "eff0.EffectRealPointsPerLevel", 1072902963 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 51505: 26 fields, fnv a7771e5a
                { 51505, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1011 }, { "eff0.EffectBonusCoefficient", 1059112092 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 279 }, { "eff0.EffectRealPointsPerLevel", 1084647014 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 61882: 49 fields, fnv 421f01b1
                { 61882, { { "eff0.present", 1 }, { "eff0.Effect", 27 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 674 }, { "eff0.EffectBonusCoefficient", 1039382086 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 151 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.EffectRadiusIndex_1", 14 }, { "eff0.EffectRealPointsPerLevel", 1036831949 }, { "eff0.ImplicitTarget_0", 87 }, { "eff0.ImplicitTarget_1", 28 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 226 }, { "eff1.EffectAuraPeriod", 1000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 77478: 49 fields, fnv 778732ca
                { 77478, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 36 }, { "eff0.EffectBonusCoefficient", 1038174126 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 14 }, { "eff0.EffectRealPointsPerLevel", 1036831949 }, { "eff0.ImplicitTarget_0", 87 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 1 }, { "eff1.Effect", 77 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_1", 14 }, { "eff1.ImplicitTarget_0", 87 }, { "eff1.ImplicitTarget_1", 16 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 77505: 26 fields, fnv 951f5690
                { 77505, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 16164: 26 fields, fnv 51cf3a5a
                { 16164, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 16246 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 16246: 72 fields, fnv 26f18ed3
                { 16246, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 21992783741379 }, { "eff0.EffectSpellClassMask.Flags2", 1639440 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 79 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 28 }, { "eff1.EffectSpellClassMask.Flags", 26459415511043 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags2", 524288 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 13843: 49 fields, fnv c66a1548
                { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 77222: 49 fields, fnv ee333e33
                { 77222, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1073741824 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 18 }, { "eff0.EffectSpellClassMask.Flags2", 32768 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 200 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1681 `shaman-clearcasting-charge`: a level 85 dwarf shaman at 3000 spell power with one point in the Elemental
         * tree, Elemental Focus (16164, put on him by call with him as its caster, lesson 22) and Precision (13843), and three
         * Camels in a row (A ten yards ahead, B and C four yards apart from it and each other, within Chain Lightning's jump).
         * Every act is his triggered cast, his mana at its maximum and the Camel's health set to its maximum first, the spell's
         * cooldown taken off him by call. The crit aura is set before each cast to certain (the bolts: each one's crit gives
         * him Clearcasting, two charges) or to none (every other spell: its hit gives him nothing). There is no Flame Shock on
         * A, so that Lava Burst's own crit rule does not give a second Clearcasting at its hit and the charges read are the
         * discount's. What each act did is read in the act of the step after it (each step lasts 1.5 s). Steps:
         *  1. Lightning Bolt at A, crit (his cost read: no discount, the spell's own cost);
         *  2. his charges read; Lava Burst (51505) at A, no crit;
         *  3. his charges read; Earthquake (61882) at A's feet, no crit;
         *  4. his charges read; Lightning Bolt, crit;
         *  5. his charges read; Chain Lightning (421) at A, no crit, which hits A, B and C;
         *  6. his charges read; Lightning Bolt, crit;
         *  7. his charges read; Lightning Shield (324) at himself;
         *  8. his charges read.
         * Each spell's cost is read at its act as the engine reckons it for the cast: the spell's base mana (its mana cost and
         * its percent of his base mana) through his spell modifiers of the cost (SpellModMgr::ApplySpellMod, SPELLMOD_COST),
         * against the base itself (the client's rule: Clearcasting's effect 0 is -40 percent). The acts are triggered casts,
         * which spend no mana, so this is the discount's reach (a staging check, the same on the master), not a spent cost.
         * At each act his charges are read again right after the crit aura is set (23434, a cast the discount does not
         * reduce: it has no class options): unchanged.
         *
         * `clearcasting`: `gain=<charges after step 1>,outside=<charges after the crit aura's cast at step 2's act>,lavaBurst=<after
         * step 2>,earthquake=<after step 3>,chain=<after step 5>,shield=<after step 7>`. OK at
         * `gain=2,outside=2,lavaBurst=1,earthquake=0,chain=1,shield=2`, the charges unchanged by the crit aura's cast at every act,
         * with the cost of Lava Burst, Earthquake and
         * Chain Lightning 60 percent of the spell's base (within one point) while he held Clearcasting, the bolt's cost at step
         * 1 and Lightning Shield's at step 7 the spell's base (Lightning Shield has no mana cost and is not in the discount's mask: it spends
         * no charge), and each bolt's gain 2 (steps 4 and 6 gain it again, 2 after each). On the master with the world at 032 (the
         * 3.3.5 row of 16246 gone), a damage spell's hit already spends no charge (the engine counts all three effects as
         * cast-end modifiers for a spell with a damage effect), but a spell the discount does not reduce spends charges: the
         * crit aura's cast (23434: no class options, a positive aura on him) one at its cast end through effect 0 and one at
         * its hit on him through effect 1 (aura 79 is no cast-end modifier for a spell with no damage effect), and
         * Earthquake's ticks (77478: no cost, in effect 0's mask) one at each cast end. BUG at
         * `gain=2,outside=0,lavaBurst=0,earthquake=0,chain=0,shield=0` (the W3 box, try 2).
         */
        class ShamanClearcastingCharge : public ElementalProofScenario
        {
        public:
            ShamanClearcastingCharge() : ElementalProofScenario("shaman-clearcasting-charge", 1681, "clearcasting") {}

        protected:
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { 0.0f, 4.0f }, { 0.0f, 8.0f } };
            }

            void AfterStage(Player& p) override
            {
                ElementalProofScenario::AfterStage(p);
                PutAura(&p, kElementalFocusAura, &p);
                m_rec.Note(U(kElementalFocusAura) + " put on him with him as its caster: " + HolderOf(&p, kElementalFocusAura));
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
                prints.insert(prints.end(), ElementalFocusPrints().begin(), ElementalFocusPrints().end());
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
                // What the step before did: his Clearcasting at this moment.
                reads["charges"] = ElementalChargesOf(p, kClearcastingAura);
                m_rec.Note("Clearcasting holds " + std::to_string(reads["charges"]) + " charges (" + HolderOf(p, kClearcastingAura) + ")");
                if (k == kLastStep)
                {
                    return;
                }
                PutPrecision(*p);
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                camel->SetHealth(camel->GetMaxHealth());
                uint32 const spell = SpellOf(k);
                bool const crit = spell == kLightningBolt;
                SetCrit(*p, crit);
                // The crit aura's cast (23434) is one the discount does not reduce: it must leave the charges as they were.
                reads["afterCrit"] = ElementalChargesOf(p, kClearcastingAura);
                if (reads["afterCrit"] != reads["charges"])
                {
                    m_rec.Note("the crit aura's cast took Clearcasting from " + std::to_string(reads["charges"]) + " to " +
                               std::to_string(reads["afterCrit"]) + " charges");
                }
                reads["cost"] = CostOf(*p, spell, true);
                reads["base"] = CostOf(*p, spell, false);
                p->Casting().RemoveSpellCooldown(spell, true);
                m_rec.Note("he casts " + U(spell) + (crit ? " (certain crit)" : " (no crit)") + ", triggered; its cost " + std::to_string(reads["cost"]) +
                           " of a base " + std::to_string(reads["base"]));
                if (spell == kLightningShieldAura)
                {
                    p->CastSpell(p, spell, true);
                }
                else if (spell == kEarthquakeSpell)
                {
                    Geometry::Placement const feet = camel->Where();
                    p->CastSpell(feet.X(), feet.Y(), feet.Z(), spell, true);
                }
                else
                {
                    p->CastSpell(camel, spell, true);
                }
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                int64 const gain = Kept(st, 1, "charges");
                int64 const lavaBurst = Kept(st, 2, "charges");
                int64 const earthquake = Kept(st, 3, "charges");
                int64 const gainAgain = Kept(st, 4, "charges");
                int64 const chain = Kept(st, 5, "charges");
                int64 const gainThird = Kept(st, 6, "charges");
                int64 const shield = Kept(st, 7, "charges");
                int64 const outside = Kept(st, 1, "afterCrit");
                // At every act the crit aura's cast leaves the charges as they were.
                bool untouched = true;
                for (uint32 k = 1; k < kLastStep; ++k)
                {
                    untouched = untouched && Kept(st, k, "afterCrit") == Kept(st, k, "charges");
                }
                // The costs: at step 1 and step 6 (bolts, with no Clearcasting up before step 4 reads; the bolt at step 6 runs with
                // none left or one), only the first is judged; at steps 2, 3 and 5 the discount holds; at step 7 none.
                bool const plainBolt = Kept(st, 0, "cost") == Kept(st, 0, "base") && Kept(st, 0, "base") > 0;
                bool const lavaCost = Discounted(st, 1);
                bool const quakeCost = Discounted(st, 2);
                bool const chainCost = Discounted(st, 4);
                bool const shieldCost = Kept(st, 6, "cost") == Kept(st, 6, "base") && Kept(st, 6, "base") >= 0;
                bool const ok = gain == 2 && outside == 2 && untouched && lavaBurst == 1 && earthquake == 0 && gainAgain == 2 && chain == 1 && gainThird == 2 && shield == 2 &&
                                plainBolt && lavaCost && quakeCost && chainCost && shieldCost;
                std::string const line = "gain=" + std::to_string(gain) + ",outside=" + std::to_string(outside) + ",lavaBurst=" + std::to_string(lavaBurst) + ",earthquake=" +
                                         std::to_string(earthquake) + ",chain=" + std::to_string(chain) + ",shield=" + std::to_string(shield);
                std::string const detail =
                    "Clearcasting (16246: two charges, -40 percent mana cost) gives him two charges at the crit of a bolt (" + std::to_string(gain) +
                    "; the next bolt " + std::to_string(gainAgain) + ", the third " + std::to_string(gainThird) + "), spends one at the cast of Lava Burst (" +
                    std::to_string(lavaBurst) + ", wanted 1), the last at the cast of Earthquake (" + std::to_string(earthquake) + ", wanted 0), and one at a Chain "
                    "Lightning that hits three (" + std::to_string(chain) + ", wanted 1) and none at Lightning Shield, which its mask does not hold (" +
                    std::to_string(shield) + ", wanted 2); a cast the discount does not reduce (the crit aura, 23434) spends no charge (" +
                    std::to_string(outside) + " after it at Lava Burst's act, wanted 2; unchanged at every act: " + (untouched ? "yes" : "no") +
                    "); the discount's reach read by call at the acts (a staging check): the first bolt's the spell's base (" + (plainBolt ? "yes" : "no") +
                    "), Lava Burst's (" + std::to_string(Kept(st, 1, "cost")) + " of " + std::to_string(Kept(st, 1, "base")) + "), Earthquake's (" +
                    std::to_string(Kept(st, 2, "cost")) + " of " + std::to_string(Kept(st, 2, "base")) + ") and Chain Lightning's (" +
                    std::to_string(Kept(st, 4, "cost")) + " of " + std::to_string(Kept(st, 4, "base")) + ") 60 percent of the base: " +
                    ((lavaCost && quakeCost && chainCost) ? "yes" : "no") + ", and Lightning Shield's (" + std::to_string(Kept(st, 6, "cost")) + " of " +
                    std::to_string(Kept(st, 6, "base")) + ") the base: " + (shieldCost ? "yes" : "no");
                return line + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The spell step k casts; 0 for the last step, which only reads.
            static uint32 SpellOf(uint32 k)
            {
                static uint32 const casts[] = { kLightningBolt, kLavaBurstSpell, kEarthquakeSpell, kLightningBolt, kChainLightning,
                                                kLightningBolt, kLightningShieldAura };
                return k < sizeof(casts) / sizeof(casts[0]) ? casts[k] : 0;
            }

            /// The mana cost of `spell` for him: its mana cost and its percent of his base mana, through his spell modifiers of the
            /// cost when `withMods`; -1 for a spell the data lacks.
            static int64 CostOf(Player& p, uint32 spell, bool withMods)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                if (!info)
                {
                    return -1;
                }
                int32 cost = int32(info->GetManaCost()) + int32(info->GetManaCostPercentage() * p.GetCreateMana() / 100);
                if (withMods)
                {
                    if (SpellModMgr* mods = p.GetSpellMods())
                    {
                        mods->ApplySpellMod(spell, SPELLMOD_COST, cost);
                    }
                }
                return cost;
            }

            /// Whether the cost read at step k is 60 percent of the base, within one point.
            static bool Discounted(St const& st, uint32 k)
            {
                int64 const base = Kept(st, k, "base");
                return base > 0 && std::llabs(Kept(st, k, "cost") - base * 60 / 100) <= 1;
            }

            static constexpr uint32 kStepMs = 1500;
            static constexpr uint32 kLastStep = 7;
            static constexpr uint32 kSteps = 8;
        };
    }

    void RegisterShamanElementalFocusScenarios(Runner& r)
    {
        r.Register(new ShamanClearcastingCharge());
    }
}
