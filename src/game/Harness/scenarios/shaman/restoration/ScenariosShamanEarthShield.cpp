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

#include <algorithm>
#include <cstdio>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosShamanEarthShield.cpp
 * @brief Earth Shield (1720): what a charge heals for, fixed when the shield is cast.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Earth Shield (974) and the heal its charge casts (379), Glyph of Earth Shield (63279) and
        /// Healing Wave (331), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& EarthShieldPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 974: 49 fields, fnv cc4e5d79
                { 974, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 150 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 149 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.EffectMiscValue_1", 15 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 379: 26 fields, fnv 9f4b84ba
                { 379, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 63279: 26 fields, fnv c7b6154d
                { 63279, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 4398046511104 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 331: 26 fields, fnv aa4b5bdb
                { 331, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 33 }, { "eff0.EffectBonusCoefficient", 1050320830 }, { "eff0.EffectChainAmplitude", 1045220557 }, { "eff0.EffectDieSides", 11 }, { "eff0.EffectRealPointsPerLevel", 1060320051 }, { "eff0.ImplicitTarget_0", 45 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1720 `shaman-earth-shield`: the Restoration stage (a level 85 dwarf shaman at 3000 spell power, the crit aura at
         * -100, Tidal Focus's rank, the Mastery passive learnt and a mastery rating added), a friend of his 15 yards away in
         * his group, a Camel. Five steps of 4 s, each acting at its start and read at its end:
         *  1. the friend at half health, Earth Shield (974) cast at him, triggered: the stage reads his Nature healing power,
         *     his mastery points and the friend's health and maximum, and works out what a shield cast now holds; the
         *     holder's charges and its effect 0 amount are read;
         *  2-4. three times in each step the friend's health is set to half again, his cooldown of the heal 379 is taken
         *     off by call (the heal's 3 s proc cooldown runs on the clock the harness does not step) and the Camel swings
         *     at him (Unit::AttackerStateUpdate); the heal logs of 379 on the friend and the holder's charges are read;
         *  5. Glyph of Earth Shield (63279) put on him by call, the friend at full health, the shield taken off the friend
         *     and cast again: the holder's amount.
         *
         * `earthShield`: `earthShield=amount=<the holder's amount>,heals=<heals equal to it>/<heals landed>:<the amount>,
         * glyphed=<the glyphed holder's amount>`. OK when the amount is the one the client rule gives, taken(done(1416 +
         * 0.1949 x P) x (1 + 3 x M x (1 - h / H) / 100)), the base 1416 read from the spell's scaling and P, M, h and H from
         * him and the friend in the act that casts (the done and taken percents are 1 on this stage), within one point of
         * it and not the bare base, every heal landed equals the holder's amount (the friend's taken percent is 1) and at
         * least one landed (a melee roll: nine swings), every landed heal is logged with the shaman as its caster, the holder's charges after each step are 9 less the heals landed so far, and the glyphed holder's amount is the same rule at full health
         * raised by Glyph of Earth Shield's 20 percent, within one point and not the bare base. The master adds no power
         * share, no Deep Healing and no glyph at the cast: BUG at `amount=1416,heals=<n>/<n>:1416,glyphed=1416`.
         */
        class ShamanEarthShield : public RestorationProofScenario
        {
        public:
            ShamanEarthShield() : RestorationProofScenario("shaman-earth-shield", 1720, "earthShield") {}

        protected:
            std::vector<uint32> Spells() const override { return { kHealingWave }; }

            /// The friend, 15 yards from him, in his group.
            void AfterStage(Player& p) override
            {
                RestorationProofScenario::AfterStage(p);
                m_staged = StageFriend(p, kAheadYards);
                m_rec.Note(std::string("the friend ") + (m_staged ? "spawned" : "not spawned") + ", 15 yards from him, in his group");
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
                std::vector<SpellPrint> prints = RestorationPrintsFor({});
                prints.insert(prints.end(), EarthShieldPrints().begin(), EarthShieldPrints().end());
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                Player* friendPlayer = Friend();
                if (atRead)
                {
                    reads["read"] = 1;
                    reads["charges"] = ChargesOfHolder(friendPlayer, kEarthShield);
                    reads["amount"] = AmountOf(friendPlayer, kEarthShield, EFFECT_INDEX_0);
                    if (k == kSteps - 1)
                    {
                        LeaveTheGroup(p);
                    }
                    return;
                }
                reads["ran"] = 1;
                bool const here = m_staged && friendPlayer && camel && friendPlayer->GetGroup() == m_group.get();
                reads["staged"] = here ? 1 : 0;
                if (!here)
                {
                    m_rec.Note("the friend was not staged as wanted");
                    return;
                }
                m_shaman = p->GetObjectGuid();
                if (k == 0 || k == kSteps - 1)
                {
                    bool const glyphed = k != 0;
                    if (glyphed)
                    {
                        if (!p->HasAura(kGlyphOfEarthShield))
                        {
                            PutAura(p, kGlyphOfEarthShield, p);
                        }
                        m_rec.Note(std::string("Glyph of Earth Shield put on him by call: ") + (p->HasAura(kGlyphOfEarthShield) ? "held" : "not held"));
                        friendPlayer->SetHealth(friendPlayer->GetMaxHealth());
                    }
                    else
                    {
                        HalveHealth(friendPlayer);
                    }
                    friendPlayer->RemoveAurasDueToSpell(kEarthShield);
                    RecordWant(*p, *friendPlayer, reads, glyphed);
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    p->RemoveSpellCooldown(kEarthShield, true);
                    m_rec.Note(std::string("Earth Shield cast at the friend, triggered, ") + (glyphed ? "at full health with the glyph" : "at half health"));
                    p->CastSpell(friendPlayer, kEarthShield, true);
                    return;
                }
                for (uint32 swing = 0; swing < kSwingsPerStep; ++swing)
                {
                    HalveHealth(friendPlayer);
                    friendPlayer->RemoveSpellCooldown(kEarthShieldHeal, true);
                    camel->AttackerStateUpdate(friendPlayer);
                }
                m_rec.Note("three swings of the Camel at the friend, his health halved and the heal's cooldown taken off before each");
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps) || Kept(st, 0, "staged") != 1 || Kept(st, 0, "inputs") != 1 || Kept(st, kSteps - 1, "inputs") != 1)
                {
                    return "BUG(staging: the steps did not all run, or the friend and the inputs were not staged as wanted)";
                }
                int64 const amount = Kept(st, 0, "amount");
                int64 const want = Kept(st, 0, "want");
                int64 const base = Kept(st, 0, "base");
                int64 const glyphAmount = Kept(st, kSteps - 1, "amount");
                int64 const glyphWant = Kept(st, kSteps - 1, "want");
                uint32 landed = 0;
                uint32 equal = 0;
                uint32 fromShaman = 0;
                bool chargesOk = Kept(st, 0, "charges") == 9;
                std::string chargeText = U(uint32(Kept(st, 0, "charges")));
                if (m_friend)
                {
                    for (uint32 k = 1; k + 1 < kSteps; ++k)
                    {
                        std::vector<HealLog> const logs = HealLogsOf(k, kEarthShieldHeal, m_friend);
                        for (size_t i = 0; i < logs.size(); ++i)
                        {
                            landed += 1;
                            equal += logs[i].heal == amount ? 1 : 0;
                            fromShaman += logs[i].caster == m_shaman.GetRawValue() ? 1 : 0;
                        }
                        // the charges after the step fall by one per landed heal, from 9
                        int64 const left = Kept(st, k, "charges");
                        chargeText += "/" + std::to_string(left);
                        chargesOk = chargesOk && left == 9 - int64(landed);
                    }
                }
                bool const amountOk = amount >= want - 1 && amount <= want + 1 && amount != base;
                bool const glyphOk = glyphAmount >= glyphWant - 1 && glyphAmount <= glyphWant + 1 && glyphAmount != base;
                bool const casterOk = fromShaman == landed;
                bool const ok = amountOk && glyphOk && landed >= 1 && equal == landed && casterOk && chargesOk;
                std::string const line = "amount=" + std::to_string(amount) + ",heals=" + U(equal) + "/" + U(landed) + ":" + std::to_string(amount) +
                                         ",glyphed=" + std::to_string(glyphAmount);
                std::string const detail =
                    "Earth Shield's amount is fixed when it is cast: the base " + std::to_string(base) + " plus 0.1949 of his Nature healing power " +
                    std::to_string(Kept(st, 0, "power")) + ", raised by Deep Healing for the friend's health then (mastery " +
                    std::to_string(Kept(st, 0, "mastery1000")) + " thousandths), is " + std::to_string(want) + " (" + (amountOk ? "so it was" : "it was not") +
                    "); each charge heals that amount (" + (equal == landed && landed >= 1 ? "so it did" : "it did not") +
                    ", the heals credited to the shaman: " + U(fromShaman) + " of " + U(landed) + (casterOk ? ", so all" : ", not all") +
                    "; the charges after the steps " + chargeText + (chargesOk ? ", one fewer per heal" : ", not one fewer per heal") + "); with Glyph of Earth Shield at full health it is " +
                    std::to_string(glyphWant) + " (" + (glyphOk ? "so it was" : "it was not") + ")";
                return line + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kStepMs = 4000;
            static constexpr uint32 kSteps = 5;
            static constexpr uint32 kSwingsPerStep = 3;
            static constexpr float kAheadYards = 15.0f;        ///< the friend's distance ahead of him, in his +y direction
            static constexpr float kShieldCoefficient = 0.1949f;   ///< the 4.3 theorycraft's per-charge coefficient (Nature healing power)
            static constexpr uint32 kDeepHealing = 77226;          ///< the Restoration mastery: effect 0's bonus coefficient is 3.0

            bool m_staged = false;
            ObjectGuid m_shaman;

            /// What a shield cast now holds, by the client rule, kept in `reads`: the base (Earth Shield's effect 0 scaled
            /// as a cast scales it), his Nature healing power and mastery points, the friend's health and maximum, and
            /// the amount `want`: (base + the share) x (1 + coefficient x points x (1 - h / H) / 100), raised by the glyph's
            /// 20 percent when `glyphed`. The mastery counts only while he holds Deep Healing.
            void RecordWant(Player& p, Player& friendPlayer, std::map<std::string, int64>& reads, bool glyphed)
            {
                SpellEntry const* shield = sSpellStore.LookupEntry(kEarthShield);
                SpellEntry const* deep = sSpellStore.LookupEntry(kDeepHealing);
                SpellEffectEntry const* shieldEffect = shield ? shield->GetSpellEffect(EFFECT_INDEX_0) : NULL;
                SpellEffectEntry const* deepEffect = deep ? deep->GetSpellEffect(EFFECT_INDEX_0) : NULL;
                SpellEntry const* glyph = sSpellStore.LookupEntry(kGlyphOfEarthShield);
                SpellEffectEntry const* glyphEffect = glyph ? glyph->GetSpellEffect(EFFECT_INDEX_0) : NULL;
                if (!shieldEffect || !deepEffect || !glyphEffect)
                {
                    reads["inputs"] = 0;
                    return;
                }
                int32 points = shieldEffect->EffectBasePoints;
                int32 const base = p.CalculateSpellDamage(&friendPlayer, shield, EFFECT_INDEX_0, &points);
                int32 const power = p.SpellBaseHealingBonusDone(SPELL_SCHOOL_MASK_NATURE);
                int32 const share = int32(power * kShieldCoefficient);
                float const mastery = p.GetFloatValue(PLAYER_MASTERY);
                uint32 const maxHealth = friendPlayer.GetMaxHealth();
                float const missing = maxHealth ? 1.0f - float(friendPlayer.GetHealth()) / float(maxHealth) : 0.0f;
                float const factor = p.HasAura(kDeepHealing) ? 1.0f + deepEffect->EffectBonusCoefficient * mastery * missing / 100.0f : 1.0f;
                int64 want = int32(float(base + share) * factor);
                if (glyphed)
                {
                    want = want * (100 + glyphEffect->EffectBasePoints) / 100;
                }
                reads["inputs"] = 1;
                reads["base"] = base;
                reads["power"] = power;
                reads["mastery1000"] = int64(mastery * 1000.0f);
                reads["want"] = want;
                char buf[200];
                snprintf(buf, sizeof(buf), "his Nature healing power %d, mastery %.3f (Deep Healing %s), the friend's health %u of %u, the shield's base %d, share %d: the amount wanted %d",
                         power, mastery, p.HasAura(kDeepHealing) ? "held" : "not held", friendPlayer.GetHealth(), maxHealth, base, share, int32(want));
                m_rec.Note(buf);
            }
        };
    }

    void RegisterShamanEarthShieldScenarios(Runner& r)
    {
        r.Register(new ShamanEarthShield());
    }
}
