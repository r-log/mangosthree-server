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
#include "scenarios/warlock/WarlockSpecProofHelpers.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarlockHaunt.cpp
 * @brief Haunt's scenario: Haunt (48181) cast at the Camel, and the heal it gives back. Orders 1325, 1425 (Glyph of Haunt) and 1438 (its spell power share).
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
        /**
         * S1425 `warlock-glyph-of-haunt`: Glyph of Haunt (63302: ADD_FLAT_MODIFIER of 3 on the third effect, misc 23, class mask
         * [0, 262144, 0], which names Haunt; `spell_info.py 63302 48181`: Haunt's third effect, MOD_DAMAGE_FROM_CASTER, holds 20
         * points: the damage over time of the caster's Shadow effects +20 percent) put on a level 85 human warlock by call
         * with him as its caster (lesson 22), who casts Haunt (48181) at the Camel six yards ahead, first with no glyph and then
         * with it. His mana is set to its maximum and the Camel's health to its maximum before each cast (Haunt's cooldown of
         * 8 s taken off by call before the second). Steps, each a wait whose act is named:
         *  1. at 0.3 s: Haunt; the step lasts 4.5 s (a cast of 1.5 s and more at level 85, the flight, the margin);
         *  2. at 4.8 s: the third effect's amount of his Haunt on the Camel read, Haunt taken off the Camel, the glyph put on
         *     him, then Haunt again; 4.5 s;
         *  3. at 9.3 s: the amount read again; the step marks the end.
         * Taking Haunt off the Camel is a default-mode removal, so HauntRemoved (haunt/Haunt.cpp:67-86) casts the soul's heal
         * (48210) at him: his healing is declared (`Heals()`), as 1325 declares it.
         *
         * `glyphhaunt`: `glyphhaunt=amount=<points with no glyph>/<with it>`. OK at `amount=20/23`: the client's 20 and the
         * glyph's 3 more (issue #925's claim: "the bonus damage granted by your Haunt spell is increased by an additional
         * 3 percent"). Unit: percent of the damage over time. The master reads the same modifier on the same aura:
         * the line is the same on both trees.
         */
        class WarlockGlyphOfHaunt : public WarlockSpecProofScenario
        {
        public:
            WarlockGlyphOfHaunt() : WarlockSpecProofScenario("warlock-glyph-of-haunt", 1425, "glyphhaunt") {}

        protected:
            std::vector<uint32> Spells() const override { return { kHaunt }; }
            bool Heals() const override { return true; }    ///< removing Haunt from the Camel casts the soul's heal 48210 at him

            std::vector<Step> Steps() const override
            {
                return { Wait(kRunMs), Wait(kRunMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return StagePrints({
                    // 48181: 72 fields, fnv 4258b409
                    { 48181, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 271 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags", 1181116023818 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                    // 63302: 26 fields, fnv 9b7aa16b
                    { 63302, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 23 }, { "eff0.EffectSpellClassMask.Flags", 1125899906842624 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 48210: 26 fields, fnv 8eea3265
                    { 48210, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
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
                if (k > 0)
                {
                    reads["amount"] = AmountOf(camel, kHaunt, p->GetObjectGuid(), EFFECT_INDEX_2);
                    m_rec.Note("his Haunt on the Camel after cast " + U(k) + ": " + HolderOf(camel, kHaunt) + ", third effect amount " + std::to_string(reads["amount"]));
                }
                if (k == kEnd)
                {
                    return;
                }
                if (k == kWith)
                {
                    camel->RemoveAurasDueToSpell(kHaunt);
                    p->RemoveSpellCooldown(kHaunt, true);
                    PutAura(p, kGlyph, p);
                    m_rec.Note("Haunt taken off the Camel, its cooldown taken off him; Glyph of Haunt (" + U(kGlyph) + ") put on him by call: " + HolderOf(p, kGlyph));
                }
                camel->SetHealth(camel->GetMaxHealth());
                reads["cast"] = Cast(p, kHaunt, camel, k);
                m_rec.Note("he casts Haunt: cast " + U(uint32(reads["cast"])));
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                bool const cast = Kept(st, kPlain, "cast") == int64(kHaunt) && Kept(st, kWith, "cast") == int64(kHaunt);
                int64 const plain = Kept(st, kWith, "amount"), with = Kept(st, kEnd, "amount");
                bool const ok = cast && plain == 20 && with == 23;
                std::string const value = "glyphhaunt=amount=" + std::to_string(plain) + "/" + std::to_string(with);
                std::string const detail =
                    "Haunt's (" + U(kHaunt) + ") third effect holds 20 percent and, with Glyph of Haunt (" + U(kGlyph) + "), 23";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kHaunt = 48181;
            static constexpr uint32 kGlyph = 63302;
            static constexpr uint32 kRunMs = 4500;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kPlain = 0;
            static constexpr uint32 kWith = 1;
            static constexpr uint32 kEnd = 2;
            static constexpr size_t kSteps = 3;
        };

        /**
         * S1438 `warlock-haunt-spell-power-share`: Haunt's (48181) direct hit and the spell power it takes, by a level 85 human
         * warlock (3000 spell power staged, no talent, Precision, no crit) at the Camel six yards ahead, cast twice, the second
         * time with 3000 more spell power put on him by call (Player::ApplySpellPowerBonus, as 1436 puts it). His mana is set to
         * its maximum and the Camel's health to its maximum before each cast; Haunt is taken off the Camel and its cooldown off
         * him before the second. Steps, each a wait whose act is named:
         *  1. at 0.3 s: his shadow spell power read, Haunt; the step lasts 4.5 s (a cast of 1.5 s and more, the flight);
         *  2. at 4.8 s: Haunt off the Camel, 3000 spell power put on him, the power read, Haunt again; 4.5 s;
         *  3. at 9.3 s: the step marks the end.
         * Taking Haunt off the Camel heals him (HauntRemoved casts 48210 at him), so his healing is declared (`Heals()`).
         *
         * `hauntshare`: `hauntshare=hit=<damage of the first>/<of the second>,power=<his spell power at the casts>,share=<the
         * rise of the hit over the rise of the power, in ten-thousandths>`. OK when each step holds one hit log that nothing
         * absorbed or resisted and the share lies in 6871 to 7071 ten-thousandths: Haunt's spell power share of 0.6971 (issue
         * #925: "Haunt's spell power share: 0.6971 from the 4.3.3 tooltip, not measured; the world row stays"; the client's
         * own EffectBonusCoefficient of Haunt's first effect is 0, SpellEffect row 40331, so the 4.3.3 tooltip is the only
         * source and the world row is what is read: a pin of the world row, `spell_bonus_data.sql:59`, 48181 at 0.6971; retail
         * unknown, #925 Left: not measured), within 0.01 for the whole-number rounding of two hits. Units: the hit in
         * points of damage, the power in points of spell power, the share in ten-thousandths of a point of damage per point
         * of spell power. A share of 0 (the row missing) is a BUG against the claim. The master reads the same row: the line
         * is the same on both trees.
         */
        class WarlockHauntSpellPowerShare : public WarlockSpecProofScenario
        {
        public:
            WarlockHauntSpellPowerShare() : WarlockSpecProofScenario("warlock-haunt-spell-power-share", 1438, "hauntshare") {}

        protected:
            std::vector<uint32> Spells() const override { return { kHaunt }; }
            bool Heals() const override { return true; }    ///< taking Haunt off the Camel casts the soul's heal 48210 at him

            std::vector<Step> Steps() const override
            {
                return { Wait(kRunMs), Wait(kRunMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return StagePrints({
// 48181: 72 fields, fnv 4258b409
{ 48181, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 271 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags", 1181116023818 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 48210: 26 fields, fnv 8eea3265
{ 48210, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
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
                if (k == kEnd)
                {
                    return;
                }
                if (k == 1)
                {
                    camel->RemoveAurasDueToSpell(kHaunt);
                    p->RemoveSpellCooldown(kHaunt, true);
                    p->ApplySpellPowerBonus(kMoreSpellPower, true);
                    m_rec.Note("Haunt taken off the Camel, its cooldown off him; " + std::to_string(kMoreSpellPower) + " spell power put on him by call");
                }
                reads["power"] = p->SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_SHADOW);
                m_rec.Note("his shadow spell power " + std::to_string(reads["power"]));
                camel->SetHealth(camel->GetMaxHealth());
                reads["cast"] = Cast(p, kHaunt, camel, k);
                m_rec.Note("he casts Haunt: cast " + U(uint32(reads["cast"])));
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                std::vector<HitLog> const first = HitLogs(0, kHaunt);
                std::vector<HitLog> const second = HitLogs(1, kHaunt);
                bool const logged = first.size() == 1 && second.size() == 1 && first[0].absorb + first[0].resist + second[0].absorb + second[0].resist == 0 &&
                                    first[0].crit == 0 && second[0].crit == 0;
                int64 const a = logged ? int64(first[0].damage) : 0;
                int64 const b = logged ? int64(second[0].damage) : 0;
                int64 const power = Kept(st, 1, "power") - Kept(st, 0, "power");
                int64 const share = power > 0 ? ((b - a) * 10000 + power / 2) / power : 0;
                bool const ok = Kept(st, 0, "cast") == int64(kHaunt) && Kept(st, 1, "cast") == int64(kHaunt) && logged && power == kMoreSpellPower &&
                                share >= 6871 && share <= 7071;
                std::string const value = "hauntshare=hit=" + std::to_string(a) + "/" + std::to_string(b) + ",power=" + std::to_string(Kept(st, 0, "power")) + "/" +
                                          std::to_string(Kept(st, 1, "power")) + ",share=" + std::to_string(share);
                std::string const detail =
                    "Haunt's (" + U(kHaunt) + ") hit grows 0.6971 points of damage for each point of spell power (6871 to 7071 ten-thousandths)";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kHaunt = 48181;
            static constexpr int32 kMoreSpellPower = 3000;
            static constexpr uint32 kRunMs = 4500;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kEnd = 2;
            static constexpr size_t kSteps = 3;
        };
    }

    void RegisterWarlockHauntScenarios(Runner& r)
    {
        r.Register(new WarlockHauntHeal());
        r.Register(new WarlockGlyphOfHaunt());
        r.Register(new WarlockHauntSpellPowerShare());
    }
}
