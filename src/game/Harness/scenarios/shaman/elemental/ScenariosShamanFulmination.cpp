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
 * @file ScenariosShamanFulmination.cpp
 * @brief Fulmination (1688): the Lightning Shield charges above three that an Earth Shock spends in one Nature hit.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Earth Shock (8042), Lightning Shield (324) and the orb it triggers (26364), Fulmination (88766)
        /// and its hit (88767), the Elemental overload (77222), the Mastery passive (86478), the Elemental tree's primary
        /// spells (60188, 62099) and Precision (13843), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& FulminationPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 8042: 49 fields, fnv f993f465
                { 8042, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 342 }, { "eff0.EffectBasePoints", -20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 8 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 16 }, { "eff1.EffectBonusCoefficient", 1053139403 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 3 }, { "eff1.EffectRealPointsPerLevel", 1056964608 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 324: 26 fields, fnv 93c3c97a
                { 324, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 13 }, { "eff0.EffectBonusCoefficient", 1049146425 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 26364 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 26364: 26 fields, fnv f29e2e12
                { 26364, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 13 }, { "eff0.EffectBonusCoefficient", 1049146425 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 88766: 26 fields, fnv bdacff31
                { 88766, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 3 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 88767: 26 fields, fnv dcfca914
                { 88767, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 3 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 77222: 49 fields, fnv ee333e33
                { 77222, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1073741824 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 18 }, { "eff0.EffectSpellClassMask.Flags2", 32768 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 200 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 86478: 26 fields, fnv d7de8265
                { 86478, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 318 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 60188: 49 fields, fnv 480072b3
                { 60188, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 15 }, { "eff0.EffectSpellClassMask.Flags", 1178679974560771 }, { "eff0.EffectSpellClassMask.Flags2", 2654208 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -3000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 11 }, { "eff1.EffectSpellClassMask.Flags", 2 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 62099: 72 fields, fnv 6ebbb652
                { 62099, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 24 }, { "eff0.EffectSpellClassMask.Flags", 17592186044419 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 27 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 24 }, { "eff1.EffectSpellClassMask.Flags2", 32768 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 107 }, { "eff2.EffectBasePoints", -500 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 10 }, { "eff2.EffectSpellClassMask.Flags", 17592186044419 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 13843: 49 fields, fnv c66a1548
                { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1688 `shaman-fulmination`: a level 85 dwarf shaman at 3000 spell power with one point in the Elemental tree, Precision
         * (13843), his spell crit at -100 and Fulmination (88766, put on him by call with him as its caster, lesson 22), and one
         * Camel ten yards ahead. Each step is one case: his Lightning Shield (324) cast at himself, triggered, and its charges
         * set by call, his mana set to half its maximum, the Camel's health to its maximum and Earth Shock's cooldown taken off
         * him by call, then an Earth Shock (8042) at the Camel, triggered. What it did is read at the step's read: the damage
         * logs of Fulmination's hit (88767) in the step's windows, and the shield's charges. Steps (2 s):
         *  1. 9 charges;
         *  2. 5 charges;
         *  3. 3 charges.
         *
         * `fulmination`: `nine=<the hit's amount>/<charges left>,five=<...>/<...>,three=<...>/<...>`, `none` for no hit. The
         * amount is what the log carried before the Camel's resist (its damage with what was absorbed and resisted). The
         * client's rule: an orb is the hit the shield's own spell (26364) makes, its scaled base (the spell scaling row's
         * coefficient times the level 85 value of the class's table) and 0.267 of his Nature spell power (read from him: the
         * staged 3000 and his intellect's share, 3134 on this stage); the hit of
         * Fulmination is the surplus charges above 3 times an orb, its own spell (bonus coefficient 0) taking his done
         * percents once, and one crit roll (none: the crit aura is at -100). OK at `nine=<6 orbs>/3,five=<2 orbs>/3,three=none/3`,
         * each hit one damage log within 6 of the want (the rounding of the orbs) and above the bare scaled base times the
         * surplus (the spell power share is there), 88767 adding no spell power of its own, Earth Shock's own hit landing each
         * time. The master has no Fulmination: BUG at `nine=none/9,five=none/5,three=none/3`.
         */
        class ShamanFulmination : public ElementalProofScenario
        {
        public:
            ShamanFulmination() : ElementalProofScenario("shaman-fulmination", 1688, "fulmination") {}

        protected:
            void AfterStage(Player& p) override
            {
                ElementalProofScenario::AfterStage(p);
                PutAura(&p, kFulmination, &p);
                m_rec.Note(U(kFulmination) + " put on him with him as its caster: " + HolderOf(&p, kFulmination));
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
                prints.insert(prints.end(), FulminationPrints().begin(), FulminationPrints().end());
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
                    reads["charges"] = ElementalChargesOf(p, kLightningShieldAura);
                    m_rec.Note("at the read: Lightning Shield holds " + std::to_string(reads["charges"]) + " charges");
                    return;
                }
                reads["ran"] = 1;
                PutPrecision(*p);
                reads["talent"] = Holds(p, kFulmination);
                SpellAuraHolder* shield = p->Auras().GetSpellAuraHolder(kLightningShieldAura);
                if (!shield)
                {
                    p->CastSpell(p, kLightningShieldAura, true);
                    shield = p->Auras().GetSpellAuraHolder(kLightningShieldAura);
                }
                if (shield)
                {
                    shield->SetAuraCharges(ChargesOf(k));
                }
                reads["start"] = ElementalChargesOf(p, kLightningShieldAura);
                if (k == 0)
                {
                    KeepWants(reads, *p, camel);
                }
                HalfMana(*p);
                camel->SetHealth(camel->GetMaxHealth());
                p->Casting().RemoveSpellCooldown(kEarthShock, true);
                p->CastSpell(camel, kEarthShock, true);
                m_rec.Note("Lightning Shield set to " + std::to_string(reads["start"]) + " charges; he casts " + U(kEarthShock) + " at the Camel, triggered");
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                bool staged = Kept(st, 0, "wantKnown") == 1 && Kept(st, 0, "flat") == 0;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    staged = staged && Kept(st, k, "talent") == 1 && Kept(st, k, "start") == int64(ChargesOf(k)) && HitsIn(k, k, kEarthShock) == 1;
                }
                std::string parts;
                bool amountsOk = true;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    std::vector<HitLog> const hits = HitLogsOf(k, kFulminationHit);
                    uint32 const surplus = k == 0 ? 6 : k == 1 ? 2 : 0;
                    int64 total = -1;
                    if (hits.size() == 1)
                    {
                        total = int64(hits[0].damage) + int64(hits[0].absorbed) + int64(hits[0].resisted);
                    }
                    if (surplus == 0)
                    {
                        amountsOk = amountsOk && hits.empty();
                    }
                    else
                    {
                        int64 const want = Kept(st, 0, surplus == 6 ? "want6" : "want2");
                        int64 const bare = int64(surplus) * Kept(st, 0, "base");
                        int64 const gap = total > want ? total - want : want - total;
                        amountsOk = amountsOk && hits.size() == 1 && !hits[0].crit && gap <= kSlack && total > bare && total != bare;
                    }
                    parts += (k ? "," : "") + std::string(k == 0 ? "nine=" : k == 1 ? "five=" : "three=") +
                             (total >= 0 ? std::to_string(total) : std::string("none")) + "/" + std::to_string(Kept(st, k, "charges"));
                }
                bool const left = Kept(st, 0, "charges") == kKept && Kept(st, 1, "charges") == kKept && Kept(st, 2, "charges") == kKept;
                bool const ok = staged && amountsOk && left;
                std::string const detail =
                    "Fulmination (88766) makes an Earth Shock (8042) spend the Lightning Shield charges above 3, at most 6, in one Nature hit of "
                    "88767 worth that many orbs, one orb being the shield's own hit (26364: its scaled base " + std::to_string(Kept(st, 0, "base")) +
                    " and 0.267 of his Nature spell power " + std::to_string(Kept(st, 0, "power")) + ") and leaves the shield 3; the want for 6 orbs was " +
                    std::to_string(Kept(st, 0, "want6")) +
                    " and for 2 " + std::to_string(Kept(st, 0, "want2")) + " (within " + std::to_string(kSlack) + ", above the bare base times the "
                    "surplus, no crit, one log each; none for 3 charges); 88767 added no spell power of its own (its done reckoning of 0 is " +
                    std::to_string(Kept(st, 0, "flat")) + "); each step held the talent, the wanted charges at the shock and the shock's own hit: " +
                    (staged ? "yes" : "no") + "; the amounts are right: " + (amountsOk ? "yes" : "no") + "; the shield kept 3 after each: " +
                    (left ? "yes" : "no");
                return parts + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kEarthShock = 8042;
            static constexpr uint32 kFulmination = 88766;          ///< the talent's passive: effect 0 holds the 3 charges the shield keeps
            static constexpr uint32 kFulminationHit = 88767;
            static constexpr uint32 kShieldOrb = 26364;            ///< the hit a shield charge makes
            static constexpr int64 kKept = 3;
            static constexpr int64 kSlack = 6;                     ///< the rounding of the orbs (a surplus of six)
            static constexpr uint32 kStepMs = 2000;
            static constexpr uint32 kSteps = 3;

            /// The charges step k sets the shield to.
            static uint32 ChargesOf(uint32 k)
            {
                return k == 0 ? 9 : k == 1 ? 5 : 3;
            }

            /// What the client's rule wants: an orb's scaled base (the spell scaling row's coefficient times the level 85 value of
            /// the class's table, which UnitCombat::CalculateSpellDamage reckons for a scaled spell: no cast-time or nerf term at his level),
            /// and the want of 6 and of 2 orbs through the done reckoning of 88767 (spell power, percents) for the Camel. Keeps
            /// `wantKnown` 1 when the scaling is read, `base`, `want6`, `want2`, and `flat`: what 88767's done reckoning makes of 0.
            static void KeepWants(std::map<std::string, int64>& reads, Player& p, Creature* camel)
            {
                reads["wantKnown"] = 0;
                SpellEntry const* orb = sSpellStore.LookupEntry(kShieldOrb);
                SpellEntry const* hit = sSpellStore.LookupEntry(kFulminationHit);
                SpellScalingEntry const* scaling = orb ? orb->GetSpellScaling() : NULL;
                SpellEffectEntry const* effect = orb ? orb->GetSpellEffect(EFFECT_INDEX_0) : NULL;
                if (!hit || !scaling || !effect || !scaling->Coefficient[0] || !camel)
                {
                    return;
                }
                uint32 const level = p.getLevel();
                if (level < scaling->CastTimeMaxLevel || level < scaling->NerfMaxLevel || scaling->CastTimeMax)
                {
                    return;
                }
                uint32 const row = int32(scaling->Class) == -1 ? uint32(MAX_CLASSES - 1) : scaling->Class - 1;
                GtSpellScalingEntry const* gt = sGtSpellScalingStore.LookupEntry(row * GT_MAX_LEVEL + level - 1);
                if (!gt)
                {
                    return;
                }
                int32 const base = int32(scaling->Coefficient[0] * gt->value);
                int32 const power = p.Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_NATURE);
                int32 const share = power > 0 ? int32(double(effect->EffectBonusCoefficient) * double(power) + 0.5) : 0;
                reads["power"] = power;
                int32 const orbAmount = base + share;
                reads["base"] = base;
                reads["want6"] = int64(p.Combat().SpellDamageBonusDone(camel, hit, uint32(6 * orbAmount), SPELL_DIRECT_DAMAGE));
                reads["want2"] = int64(p.Combat().SpellDamageBonusDone(camel, hit, uint32(2 * orbAmount), SPELL_DIRECT_DAMAGE));
                reads["flat"] = int64(p.Combat().SpellDamageBonusDone(camel, hit, 0, SPELL_DIRECT_DAMAGE));
                reads["wantKnown"] = 1;
            }
        };
    }

    void RegisterShamanFulminationScenarios(Runner& r)
    {
        r.Register(new ShamanFulmination());
    }
}
