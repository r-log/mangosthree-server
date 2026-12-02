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

#include "StagedWarlockScenario.h"
#include "scenarios/warlock/WarlockScenarioHelpers.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarlockHaunt.cpp
 * @brief Haunt's scenario: Haunt (48181) cast at the Camel, and the heal it gives back. Order 1325.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1325 `warlock-haunt-heal`: Haunt (48181) at the Camel ten yards ahead, by a level 85 human warlock with
         * Improved Life Tap, no spell power staged (his intellect still adds some), Precision and no crit (23434 at
         * -100); his mana is set to its maximum and his health to half before each Haunt and each removal, the Haunt's
         * cooldown taken off by call. The Camel holds a Power Word: Shield (17) put on it by call, cast by him, whose
         * effect 0 amount is set by call: the same shield the priest scenarios put on a unit to read an absorb. Haunt's
         * heal is the Camel's cast of 48210 at him, whose log (SMSG_SPELLHEALLOG about him) is read; the hit's own log
         * (SMSG_SPELLNONMELEEDAMAGELOG) names what it dealt and what the shield took. Steps, the first seven waits whose act
         * is named:
         *  1. at 0.3 s: the shield of 500 put on the Camel;                                    the step lasts 1 s;
         *  2. at 1.3 s: Haunt at the Camel, a cast of 1.5 s and a flight of 0.5 s: its hit deals what 500 of it
         *     leaves and the shield takes 500;                                                 the step lasts 6 s;
         *  3. at 7.3 s: the holder's word and the shield read, then Haunt taken off the Camel by call (the plain
         *     removal, AURA_REMOVE_BY_DEFAULT): the Camel casts the heal at him;              the step lasts 2.5 s;
         *  4. at 9.8 s: a shield of 100,000 put on the Camel;                                  the step lasts 1 s;
         *  5. at 10.8 s: Haunt again: the shield takes the whole hit, which deals nothing;     the step lasts 6 s;
         *  6. at 16.8 s: the holder's word read, Haunt taken off by call;                      the step lasts 2.5 s;
         *  7. at 19.3 s: the shield taken off and the Camel's health set to 1% of its maximum, below the hit;
         *                                                                                      the step lasts 1 s;
         *  8. at 20.3 s: Haunt, a killing cast (KillingCast) that must not crit, read kCastReadMs after it: the hit
         *     kills the Camel, whose death takes Haunt off it before the heal can be left in the holder.
         * Each heal is the SMSG_SPELLHEALLOG of 48210 about him in its step's windows, each hit the damage log of 48181
         * at the Camel in its own.
         *
         * `haunt`: `haunt=partial=<heal>/<dealt>+<absorbed>,full=<heal>/<dealt>+<absorbed>,kill=<heal>/<dealt>+<absorbed>`
         * (`none` for a heal that did not come). OK when each step's heals are one heal of what its hit dealt plus
         * what the shield took of it, never the resisted part: the first hit has 500 absorbed and a part dealt, the
         * second is fully absorbed (0 dealt, the whole hit absorbed: retail's 0 dealt and 2,765 absorbed healed 2,765,
         * the retail 4.3.4 sniff, build 15595, 2012-05-28, packets 72214 and 76386), the third kills the Camel and heals
         * its damage once (nothing absorbed). The master stores the part dealt alone (the shield's part is not in it) and
         * so heals 500 less at the first, nothing at the second (a word of 0), and the same at the third: BUG.
         *
         * Judged by the logs, not by a typed number: the heal is the hit's own log fields added. The word the holder
         * keeps and the master's counter in the dummy aura are noted, not judged.
         */
        class WarlockHauntHeal : public WarlockHauntUaScenario
        {
        public:
            WarlockHauntHeal() : WarlockHauntUaScenario("warlock-haunt-heal", 1325, "haunt") {}

        protected:
            int32 CritPoints() const override { return -kCritAuraPoints; }
            int32 NonCritAuraPoints() const override { return -kCritAuraPoints; }
            std::vector<uint32> Spells() const override { return { kHaunt }; }
            bool Heals() const override { return true; }

            std::vector<Step> Steps() const override
            {
                Step kill = KillingCast(kHaunt, false);
                kill.clearCooldown = true;
                return { Wait(kShieldMs), Wait(kHauntMs), Wait(kRemoveMs), Wait(kShieldMs), Wait(kHauntMs), Wait(kRemoveMs), Wait(kLowMs), kill };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return {
                    // 48181: 72 fields, fnv 4258b409
                    { 48181, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 271 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags", 1181116023818 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                    // 48210: 26 fields, fnv 8eea3265
                    { 48210, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 17: 26 fields, fnv bff13de9
                    { 17, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 87339: 26 fields, fnv d2f9b333
                    { 87339, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 32 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 18182: 26 fields, fnv 9082b969
                    { 18182, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 262144 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 13843: 49 fields, fnv c66a1548
                    { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 23434: 26 fields, fnv 6bb46cc2
                    { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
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
                    if (k == kKill)
                    {
                        reads["dead"] = camel->IsAlive() ? 0 : 1;
                        m_rec.Note(std::string("the Camel is ") + (reads["dead"] ? "dead" : "alive") + " at the killing hit's read");
                    }
                    return;
                }
                reads["ran"] = 1;
                if (k == kPutShield || k == kPutBig)
                {
                    int32 const amount = k == kPutShield ? kShieldAmount : kBigAmount;
                    PutReadyAura(camel, kShield, kShieldAuraMs, p);
                    if (Aura* aura = camel->GetAura(kShield, EFFECT_INDEX_0))
                    {
                        aura->GetModifier()->m_amount = amount;
                    }
                    reads["shield"] = ShieldAmount(camel);
                    m_rec.Note("his " + U(kShield) + " put on the Camel by call: " + HolderOf(camel, kShield) + ", absorbing " +
                               std::to_string(reads["shield"]) + " (wanted " + std::to_string(amount) + ")");
                }
                else if (k == kHauntShield || k == kHauntBig)
                {
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    p->SetHealth(p->GetMaxHealth() / 2);
                    p->RemoveSpellCooldown(kHaunt, true);
                    reads["cast"] = int64(CastAsHandler(p, kHaunt, camel, uint8(k + 1)));
                    m_rec.Note("his health " + U(p->GetHealth()) + " of " + U(p->GetMaxHealth()) + " set to half by call, his mana full, his cooldown of " +
                               U(kHaunt) + " taken off; he casts Haunt at the Camel: cast " + U(uint32(reads["cast"])) + "; the Camel's health " +
                               U(camel->GetHealth()) + " of " + U(camel->GetMaxHealth()) + ", its shield " + std::to_string(ShieldAmount(camel)));
                }
                else if (k == kRemoveShield || k == kRemoveBig)
                {
                    SpellAuraHolder* holder = camel->GetSpellAuraHolder(kHaunt, p->GetObjectGuid());
                    Aura* dummy = camel->GetAura(kHaunt, EFFECT_INDEX_1);
                    reads["held"] = holder ? 1 : 0;
                    reads["word"] = holder ? int64(AuraHandle(*holder).ScriptWord(EFFECT_INDEX_1)) : -1;
                    reads["counter"] = dummy ? int64(dummy->GetModifier()->m_amount) : -1;
                    reads["shieldLeft"] = ShieldAmount(camel);
                    p->SetHealth(p->GetMaxHealth() / 2);
                    camel->RemoveAurasDueToSpell(kHaunt);
                    reads["gone"] = camel->HasAura(kHaunt) ? 0 : 1;
                    m_rec.Note("the Camel's Haunt before its removal: " + HolderOf(camel, kHaunt) + "; the holder's script word " +
                               std::to_string(reads["word"]) + " and the dummy aura's amount " + std::to_string(reads["counter"]) +
                               " (recorded, not judged), its shield " + std::to_string(reads["shieldLeft"]) + " (-1 for none); his health " +
                               U(p->GetHealth()) + " of " + U(p->GetMaxHealth()) + " set to half by call; Haunt taken off by call: " +
                               (reads["gone"] ? "gone" : "still on the Camel"));
                }
                else if (k == kLow)
                {
                    reads["shieldHeld"] = camel->HasAura(kShield) ? 1 : 0;
                    camel->RemoveAurasDueToSpell(kShield);
                    camel->SetHealth(camel->GetMaxHealth() / 100);
                    reads["health"] = camel->GetHealth();
                    m_rec.Note(std::string("his shield on the Camel ") + (reads["shieldHeld"] ? "was still held; taken off by call" : "is gone") +
                               "; the Camel's health " + U(camel->GetHealth()) + " of " + U(camel->GetMaxHealth()) + " set to 1% by call");
                }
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
                    ran = ran && Kept(st, k, "ran") == 1;
                }
                uint64 const camel = st.target.GetRawValue();
                ran = ran && Kept(st, kPutShield, "shield") == kShieldAmount && Kept(st, kPutBig, "shield") == kBigAmount &&
                      Kept(st, kHauntShield, "cast") == int64(kHaunt) && Kept(st, kHauntBig, "cast") == int64(kHaunt) &&
                      Kept(st, kRemoveShield, "gone") == 1 && Kept(st, kRemoveBig, "gone") == 1 && Kept(st, kLow, "health") > 0;

                std::vector<Trace::SpellDamageLog> const first = DamageLogs(kHauntShield, kHaunt, camel);
                std::vector<Trace::SpellDamageLog> const second = DamageLogs(kHauntBig, kHaunt, camel);
                std::vector<Trace::SpellDamageLog> const third = DamageLogs(kKill, kHaunt, camel);
                std::vector<uint32> const healFirst = HealAmounts(kRemoveShield, kHauntHeal);
                std::vector<uint32> const healSecond = HealAmounts(kRemoveBig, kHauntHeal);
                std::vector<uint32> const healThird = HealAmounts(kKill, kHauntHeal);
                bool const logged = first.size() == 1 && second.size() == 1 && third.size() == 1;
                uint32 const dealt1 = logged ? first[0].damage : 0;
                uint32 const taken1 = logged ? first[0].absorb : 0;
                uint32 const dealt2 = logged ? second[0].damage : 0;
                uint32 const taken2 = logged ? second[0].absorb : 0;
                uint32 const dealt3 = logged ? third[0].damage : 0;
                uint32 const taken3 = logged ? third[0].absorb : 0;

                // The first hit: the shield took its points and a part was dealt; the heal is the two added, and the shield
                // holds what the hit left of it (or is gone, when the hit took all 500). The second: the shield took the whole
                // hit; the heal is what it took. The third: the Camel's death; the heal is its damage.
                int64 const left = Kept(st, kRemoveShield, "shieldLeft");
                bool const bookkept = left == (taken1 >= uint32(kShieldAmount) ? int64(-1) : int64(kShieldAmount) - int64(taken1));
                bool const partial = logged && healFirst.size() == 1 && dealt1 > 0 && taken1 > 0 && taken1 <= uint32(kShieldAmount) && bookkept &&
                                     healFirst[0] == dealt1 + taken1;
                bool const full = logged && healSecond.size() == 1 && dealt2 == 0 && taken2 > 0 && healSecond[0] == taken2;
                bool const kill = logged && healThird.size() == 1 && dealt3 > 0 && healThird[0] == dealt3 + taken3 && Kept(st, kKill, "dead") == 1;

                bool const ok = ran && partial && full && kill;
                std::string const value = "haunt=partial=" + Joined(healFirst) + "/" + U(dealt1) + "+" + U(taken1) + ",full=" + Joined(healSecond) + "/" +
                                          U(dealt2) + "+" + U(taken2) + ",kill=" + Joined(healThird) + "/" + U(dealt3) + "+" + U(taken3);
                std::string const detail =
                    "Haunt (" + U(kHaunt) + ") heals him through " + U(kHauntHeal) + " for the damage its hit dealt plus what the Camel's shield (" + U(kShield) +
                    ") absorbed of it, at the removal of the aura: a hit with " + U(uint32(kShieldAmount)) + " absorbed heals its dealt part and the " +
                    U(uint32(kShieldAmount)) + " too, a hit the shield took whole heals what it took, and a hit that kills the Camel heals its damage once; "
                    "the 3.3.5 code stores the dealt part alone, so it heals " + U(uint32(kShieldAmount)) + " less at the first, nothing at the second and the "
                    "same at the third";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kHaunt = 48181;
            static constexpr uint32 kHauntHeal = 48210;         ///< the soul's heal, cast by the Camel at him when Haunt ends
            static constexpr uint32 kShield = 17;               ///< Power Word: Shield, an absorb of every school, put on the Camel by call
            static constexpr int32 kShieldAmount = 500;         ///< under every Haunt hit: the first hit is partly absorbed
            static constexpr int32 kBigAmount = 100000;         ///< over every Haunt hit: the second hit is fully absorbed
            static constexpr int32 kShieldAuraMs = 60000;      ///< the shield's duration: past the whole scenario
            static constexpr uint32 kShieldMs = 1000;
            static constexpr uint32 kHauntMs = 6000;
            static constexpr uint32 kRemoveMs = 2500;
            static constexpr uint32 kLowMs = 1000;
            static constexpr size_t kSteps = 8;
            static constexpr uint32 kPutShield = 0;
            static constexpr uint32 kHauntShield = 1;
            static constexpr uint32 kRemoveShield = 2;
            static constexpr uint32 kPutBig = 3;
            static constexpr uint32 kHauntBig = 4;
            static constexpr uint32 kRemoveBig = 5;
            static constexpr uint32 kLow = 6;
            static constexpr uint32 kKill = 7;

            /// The effect 0 amount of the Camel's holder of the shield; -1 when it holds none.
            static int64 ShieldAmount(Unit* camel)
            {
                Aura const* aura = camel->GetAura(kShield, EFFECT_INDEX_0);
                return aura ? int64(aura->GetModifier()->m_amount) : -1;
            }
        };
    }

    void RegisterWarlockHauntScenarios(Runner& r)
    {
        r.Register(new WarlockHauntHeal());
    }
}
