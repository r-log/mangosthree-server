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
 * @file ScenariosShamanStaticShock.cpp
 * @brief Static Shock (1700): the Lightning Shield orb a Stormstrike, a Lava Lash or a Primal Strike gives, one roll for each use of the ability, no charge spent.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Static Shock rank 3 (51527), Lightning Shield (324) and its orb (26364), Stormstrike (17364) with
        /// its two weapon hits (32175, 32176), Primal Strike (73899), Lava Lash (60103) and Precision (13843), as prints.py
        /// writes them from the client data; the stage's holders come with the stage.
        std::vector<SpellPrint> const& StaticShockPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 51527: 26 fields, fnv b2c0732e
                { 51527, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 3 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 324: 26 fields, fnv 93c3c97a
                { 324, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 13 }, { "eff0.EffectBonusCoefficient", 1049146425 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 26364 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 26364: 26 fields, fnv f29e2e12
                { 26364, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 13 }, { "eff0.EffectBonusCoefficient", 1049146425 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 17364: 72 fields, fnv 1dd9e448
                { 17364, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 308 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectSpellClassMask.Flags", 1049603 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 32175 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 32176 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                // 32175: 26 fields, fnv b4df0a15
                { 32175, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 225 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 32176: 26 fields, fnv b4df0a15
                { 32176, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 225 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 73899: 26 fields, fnv 2194ba6e
                { 73899, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 60103: 49 fields, fnv 3b044c7a
                { 60103, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 260 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 40 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 13843: 49 fields, fnv c66a1548
                { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1700 `shaman-static-shock`: the Enhancement stage (a level 85 dwarf shaman at 3000 spell power, the crit aura at
         * -100, Stormstrike and Primal Strike known), the outfit's Worn Mace (36) in the main hand and a Mace (852) in the
         * off hand (the shield of his start outfit goes), Static Shock rank 3 (51527, 45 percent, put on him by call with
         * him as its caster), Precision (13843) and a Lightning
         * Shield (324) of 3 charges, and a Camel 3 yards ahead. Each step is one use of an ability at the Camel, a triggered
         * cast with the strikes' cooldowns taken off him by call and the Camel's health set to its maximum first; what it
         * did is read in the step's windows (the damage logs of the hits that landed, of the orb (26364), and the shield's
         * charges at the read). Steps (2.4 s):
         *  1. the staging;
         *  2-11. ten Stormstrikes (17364);
         *  12-21. ten Lava Lashes (60103);
         *  22-31. ten Primal Strikes (73899);
         *  32-36. the shield taken off him and five Stormstrikes.
         *
         * `staticShock`: `storm=<orbs>/<landed main-hand hits>,twoOrbs=<steps with two orbs>,charges=<the shield's charges at
         * every read, or the first other>,lash=<orbs>/<landed>,strike=<orbs>/<landed>,noShield=<orbs>`. The client's rule: a
         * Stormstrike, a Lava Lash or a Primal Strike that lands under Lightning Shield rolls the talent's chance once (a
         * Stormstrike's off hand rolls only after its main hand failed: never two orbs a cast) and the orb costs the shield
         * no charge. The rolls are the seeded RNG's: the counts are printed, and judged as `n >= 1` over the casts (the
         * chance of none is under 0.5 percent for each), never one roll. OK at `storm=<n1 >= 1>/<landed>,twoOrbs=0,charges=3,
         * lash=<n2 >= 1>/<landed>,strike=<n3 >= 1>/<landed>,noShield=0`, no count above its landed hits, each orb one damage
         * log that is no crit and within 6 of the orb of the client's rule: 26364's scaled base (the spell scaling row's
         * coefficient times the level 85 value of the class's table) through the done reckoning for the Camel (his Nature spell
         * power, read from him, is in it), above the bare base. The master's talent branch is reached by no event: BUG at
         * `storm=0/<landed>,twoOrbs=0,charges=3,lash=0/<landed>,strike=0/<landed>,noShield=0`.
         */
        class ShamanStaticShock : public EnhancementProofScenario
        {
        public:
            ShamanStaticShock() : EnhancementProofScenario("shaman-static-shock", 1700, "staticShock") {}

        protected:
            float TargetDistance() const override { return 3.0f; }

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
                std::vector<SpellPrint> prints = EnhancementPrintsFor({});
                prints.insert(prints.end(), StaticShockPrints().begin(), StaticShockPrints().end());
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
                    reads["charges"] = ChargesOf(p, kLightningShield);
                    m_rec.Note("at the read: Lightning Shield holds " + std::to_string(reads["charges"]) + " charges");
                    return;
                }
                reads["ran"] = 1;
                camel->SetHealth(camel->GetMaxHealth());
                if (k == kStageStep)
                {
                    uint32 shield = 0;
                    Item* off = OffHandWeapon(*p, shield);
                    reads["off"] = off ? 1 : 0;
                    PutAura(p, kStaticShockRankThree, p);
                    reads["talent"] = Holds(p, kStaticShockRankThree);
                    PutPrecision(*p);
                    p->CastSpell(p, kLightningShield, true);
                    reads["start"] = ChargesOf(p, kLightningShield);
                    KeepOrbWant(reads, *p, camel);
                    m_rec.Note(std::string("his off hand: ") + (off ? "a weapon" : "none") + "; Static Shock rank 3 " + (reads["talent"] ? "held" : "not held") +
                               "; Lightning Shield holds " + std::to_string(reads["start"]) + " charges");
                    return;
                }
                if (k == kBareFirst)
                {
                    p->Auras().RemoveAurasDueToSpell(kLightningShield);
                    m_rec.Note("Lightning Shield taken off him");
                }
                PutPrecision(*p);
                ClearStrikeCooldowns(*p);
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                reads["shield"] = Holds(p, kLightningShield);
                uint32 const spell = SpellOf(k);
                p->CastSpell(camel, spell, true);
                m_rec.Note("he uses " + U(spell) + " at the Camel, triggered; Lightning Shield " + (reads["shield"] ? "up" : "down"));
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                bool staged = Kept(st, kStageStep, "off") == 1 && Kept(st, kStageStep, "talent") == 1 && Kept(st, kStageStep, "start") == kShieldCharges &&
                              Kept(st, kStageStep, "wantKnown") == 1;
                for (uint32 k = kStageStep + 1; k < kSteps; ++k)
                {
                    staged = staged && Kept(st, k, "shield") == (k < kBareFirst ? 1 : 0);
                }
                Tally const storm = TallyOf(st, kStormFirst, kLashFirst - 1, kStormstrikeMainHit);
                Tally const lash = TallyOf(st, kLashFirst, kStrikeFirst - 1, kLavaLash);
                Tally const strike = TallyOf(st, kStrikeFirst, kBareFirst - 1, kPrimalStrike);
                Tally const bare = TallyOf(st, kBareFirst, kSteps - 1, kStormstrikeMainHit);
                int64 charges = kShieldCharges;
                for (uint32 k = kStormFirst; k < kBareFirst; ++k)
                {
                    if (Kept(st, k, "charges") != kShieldCharges)
                    {
                        charges = Kept(st, k, "charges");
                        break;
                    }
                }
                uint32 const multi = storm.multi + lash.multi + strike.multi + bare.multi;
                bool const counted = storm.orbs >= 1 && lash.orbs >= 1 && strike.orbs >= 1 && storm.orbs <= storm.landed && lash.orbs <= lash.landed &&
                                     strike.orbs <= strike.landed && bare.landed >= 1;
                bool const ok = staged && counted && multi == 0 && charges == kShieldCharges && bare.orbs == 0 && storm.amountsOk && lash.amountsOk &&
                                strike.amountsOk && bare.amountsOk;
                std::string const value = "storm=" + U(storm.orbs) + "/" + U(storm.landed) + ",twoOrbs=" + U(multi) + ",charges=" + std::to_string(charges) +
                                          ",lash=" + U(lash.orbs) + "/" + U(lash.landed) + ",strike=" + U(strike.orbs) + "/" + U(strike.landed) +
                                          ",noShield=" + U(bare.orbs);
                std::string const detail =
                    "a Stormstrike (its main-hand hit; its off hand rolls only after the main hand failed), a Lava Lash or a Primal Strike that lands "
                    "under Lightning Shield rolls Static Shock's 45 percent once and the orb (26364) costs the shield no charge: at least one orb of "
                    "each over the casts, never two in a cast, none with no shield; each orb is no crit and within " + U(kSlack) + " of " +
                    std::to_string(Kept(st, kStageStep, "want")) + " (26364's scaled base " + std::to_string(Kept(st, kStageStep, "base")) +
                    " through the done reckoning, his Nature spell power " + std::to_string(Kept(st, kStageStep, "power")) + "), above the bare base; " +
                    "the staging held: " + (staged ? "yes" : "no");
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// What one phase of the steps counted: the hits of its ability that landed, the orbs, the steps with two orbs, and
            /// whether every orb was a no-crit hit of the wanted amount.
            struct Tally
            {
                uint32 landed = 0;
                uint32 orbs = 0;
                uint32 multi = 0;
                bool amountsOk = true;
            };

            Tally TallyOf(St const& st, uint32 first, uint32 last, uint32 hitSpell) const
            {
                Tally tally;
                int64 const want = Kept(st, kStageStep, "want");
                int64 const base = Kept(st, kStageStep, "base");
                for (uint32 k = first; k <= last; ++k)
                {
                    tally.landed += uint32(HitLogsOf(k, hitSpell).size());
                    std::vector<HitLog> const orbs = HitLogsOf(k, kLightningShieldOrb);
                    tally.orbs += uint32(orbs.size());
                    tally.multi += orbs.size() >= 2 ? 1 : 0;
                    for (size_t i = 0; i < orbs.size(); ++i)
                    {
                        int64 const total = int64(orbs[i].damage) + int64(orbs[i].absorbed) + int64(orbs[i].resisted);
                        int64 const gap = total > want ? total - want : want - total;
                        tally.amountsOk = tally.amountsOk && !orbs[i].crit && gap <= kSlack && total > base;
                    }
                }
                return tally;
            }

            /// The spell step k uses: Stormstrike in the first and last phases, Lava Lash in the second, Primal Strike in the third.
            static uint32 SpellOf(uint32 k)
            {
                return k < kLashFirst ? kStormstrike : k < kStrikeFirst ? kLavaLash : k < kBareFirst ? kPrimalStrike : kStormstrike;
            }

            /// What the client's rule wants of an orb: 26364's scaled base (the spell scaling row's coefficient times the level 85
            /// value of the class's table, which UnitCombat::CalculateSpellDamage reckons for a scaled spell) through the done reckoning
            /// for the Camel, which adds his Nature spell power by the orb's own coefficient. Keeps `wantKnown` 1 when the scaling
            /// is read, `base`, `power` (his Nature spell power) and `want`.
            static void KeepOrbWant(std::map<std::string, int64>& reads, Player& p, Creature* camel)
            {
                reads["wantKnown"] = 0;
                SpellEntry const* orb = sSpellStore.LookupEntry(kLightningShieldOrb);
                SpellScalingEntry const* scaling = orb ? orb->GetSpellScaling() : NULL;
                SpellEffectEntry const* effect = orb ? orb->GetSpellEffect(EFFECT_INDEX_0) : NULL;
                if (!scaling || !effect || !scaling->Coefficient[0] || !camel)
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
                reads["base"] = base;
                reads["power"] = p.Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_NATURE);
                reads["want"] = int64(p.Combat().SpellDamageBonusDone(camel, orb, uint32(base), SPELL_DIRECT_DAMAGE));
                reads["wantKnown"] = reads["want"] > base ? 1 : 0;
            }

            static constexpr int64 kShieldCharges = 3;
            static constexpr int64 kSlack = 6;                     ///< the rounding of the orb
            static constexpr uint32 kStepMs = 2400;
            static constexpr uint32 kStageStep = 0;
            static constexpr uint32 kStormFirst = 1;               ///< ten Stormstrikes
            static constexpr uint32 kLashFirst = 11;               ///< ten Lava Lashes
            static constexpr uint32 kStrikeFirst = 21;             ///< ten Primal Strikes
            static constexpr uint32 kBareFirst = 31;               ///< five Stormstrikes with no shield
            static constexpr uint32 kSteps = 36;
        };
    }

    void RegisterShamanStaticShockScenarios(Runner& r)
    {
        r.Register(new ShamanStaticShock());
    }
}
