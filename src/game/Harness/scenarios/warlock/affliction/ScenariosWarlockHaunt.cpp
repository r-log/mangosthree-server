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
#include "Harness/scenarios/warlock/WarlockSpecProofHelpers.h"
#include "Opcodes.h"
#include "spells/SpellCooldownMgr.h"
#include "Utilities/WorldClock.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/data/SpellMgr.h"
#include "spells/pipeline/Spell.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarlockHaunt.cpp
 * @brief Haunt's scenario: Haunt (48181) cast at the Camel, and the heal it gives back. Orders 1325, 1425 (Glyph of Haunt), 1438 (its spell power share), 1492 (its cast, cost, cooldown and hit) and 1493 (its +20 percent on the damage over time).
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
                    if (Aura* aura = camel->Auras().GetAura(kShield, EFFECT_INDEX_0))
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
                    p->Casting().RemoveSpellCooldown(kHaunt, true);
                    reads["cast"] = int64(CastAsHandler(p, kHaunt, camel, uint8(k + 1)));
                    m_rec.Note("his health " + U(p->GetHealth()) + " of " + U(p->GetMaxHealth()) + " set to half by call, his mana full, his cooldown of " +
                               U(kHaunt) + " taken off; he casts Haunt at the Camel: cast " + U(uint32(reads["cast"])) + "; the Camel's health " +
                               U(camel->GetHealth()) + " of " + U(camel->GetMaxHealth()) + ", its shield " + std::to_string(ShieldAmount(camel)));
                }
                else if (k == kRemoveShield || k == kRemoveBig)
                {
                    SpellAuraHolder* holder = camel->Auras().GetSpellAuraHolder(kHaunt, p->GetObjectGuid());
                    Aura* dummy = camel->Auras().GetAura(kHaunt, EFFECT_INDEX_1);
                    reads["held"] = holder ? 1 : 0;
                    reads["word"] = holder ? int64(AuraHandle(*holder).ScriptWord(EFFECT_INDEX_1)) : -1;
                    reads["counter"] = dummy ? int64(dummy->GetModifier()->m_amount) : -1;
                    reads["shieldLeft"] = ShieldAmount(camel);
                    p->SetHealth(p->GetMaxHealth() / 2);
                    camel->Auras().RemoveAurasDueToSpell(kHaunt);
                    reads["gone"] = camel->Auras().HasAura(kHaunt) ? 0 : 1;
                    m_rec.Note("the Camel's Haunt before its removal: " + HolderOf(camel, kHaunt) + "; the holder's script word " +
                               std::to_string(reads["word"]) + " and the dummy aura's amount " + std::to_string(reads["counter"]) +
                               " (recorded, not judged), its shield " + std::to_string(reads["shieldLeft"]) + " (-1 for none); his health " +
                               U(p->GetHealth()) + " of " + U(p->GetMaxHealth()) + " set to half by call; Haunt taken off by call: " +
                               (reads["gone"] ? "gone" : "still on the Camel"));
                }
                else if (k == kLow)
                {
                    reads["shieldHeld"] = camel->Auras().HasAura(kShield) ? 1 : 0;
                    camel->Auras().RemoveAurasDueToSpell(kShield);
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
                Aura const* aura = camel->Auras().GetAura(kShield, EFFECT_INDEX_0);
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
                    camel->Auras().RemoveAurasDueToSpell(kHaunt);
                    p->Casting().RemoveSpellCooldown(kHaunt, true);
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
                    camel->Auras().RemoveAurasDueToSpell(kHaunt);
                    p->Casting().RemoveSpellCooldown(kHaunt, true);
                    p->ApplySpellPowerBonus(kMoreSpellPower, true);
                    m_rec.Note("Haunt taken off the Camel, its cooldown off him; " + std::to_string(kMoreSpellPower) + " spell power put on him by call");
                }
                reads["power"] = p->Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_SHADOW);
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

        /**
         * S1492 `warlock-haunt-cast`: Haunt's (48181) cast, cost, cooldown and hit (issue #925, To prove 2, "Haunt's cast, cost,
         * cooldown and hit"). Haunt: a cast of 1,500 ms (its scaling row's CastTimeMin and CastTimeMax are both 1500), a cost of
         * 12 percent of the caster's base mana (`powerCostPct` 12, SpellPower row), a recovery of 8,000 ms, a hit of the scaling
         * row's coefficient 0.9581 (no variance) of the gtSpellScaling value of class 9 at level 85 (962.33563) plus the spell
         * power share of the world row (`sSpellMgr.GetSpellBonusData(48181)`, which 1438 pins at 0.6971; `spell_info.py 48181`).
         * A level 85 human warlock (3000 spell power, no talent, Precision, no crit) casts Haunt once at the Camel six yards ahead,
         * which holds Hit Me (100446: +20 percent spell hit against its holder) from its spawn so that the hit lands, his mana
         * set to its maximum and the Camel's health to its maximum first (a removal of Haunt would heal him: the holder is left
         * standing). Steps, each a wait whose act is named:
         *  1. at 0.3 s: the reads that come before (his maximum mana, the cost the engine reckons, his shadow spell power, the
         *     world row's share), then Haunt; the step lasts 4.5 s, past the cast and its flight (lands about 2.2 s after);
         *  2. at 4.8 s: the stored end of Haunt's cooldown read against the clock of the cast's start; the step marks the
         *     end.
         * `paid` is his maximum less the mana of the first SMSG_POWER_UPDATE of him below his maximum in step 1's windows (the
         * cost Spell::TakePower takes; his mana was at its maximum before the cast).
         *
         * `hauntcast`: `hauntcast=cast=<the casttime of the SMSG_SPELL_START, ms>,cost=<Spell::CalculatePowerCost>/<his base
         * mana x 12 / 100>/<paid>,cooldown=<ms from the cast's start to the stored end>,hit=<the damage log's
         * amount>/<wanted>,logs=<damage logs>`, `wanted` the base int(0.9581 x 962.33563) plus int(share x his shadow
         * spell power), which is 922 + 2091 = 3013 at 3000 spell power (the print holds the power read). OK when the
         * cast is 1500, the three costs are equal and not 0, the cooldown ends 9500 ms after the cast began (1500 ms
         * of cast, then 8000), one hit log is within 2 of the wanted hit and neither crit, absorb nor resist. Units:
         * milliseconds, points of mana, points of damage. The master reads the same rows: the line is the same on
         * both trees.
         */
        class WarlockHauntCast : public WarlockSpecProofScenario
        {
        public:
            WarlockHauntCast() : WarlockSpecProofScenario("warlock-haunt-cast", 1492, "hauntcast") {}

        protected:
            std::vector<uint32> Spells() const override { return { kHaunt }; }
            uint32 TargetAura() const override { return kHitMe; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kRunMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return StagePrints({
// 48181: 72 fields, fnv 4258b409
{ 48181, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 271 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags", 1181116023818 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 48210: 26 fields, fnv 8eea3265
{ 48210, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 100446: 72 fields, fnv d831e1e8
{ 100446, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 49 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 184 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 186 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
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
                    SpellCooldowns const& stored = p->Casting().GetSpellCooldownMgr().GetSpellCooldownMap();
                    SpellCooldowns::const_iterator held = stored.find(kHaunt);
                    reads["cooldown"] = held == stored.end() ? -1 : held->second.endMs - Kept(st, 0, "castAt");
                    m_rec.Note("Haunt's cooldown ends " + std::to_string(reads["cooldown"]) + " ms after the cast began");
                    return;
                }
                SpellEntry const* info = sSpellStore.LookupEntry(kHaunt);
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                reads["maxmana"] = int64(p->GetMaxPower(POWER_MANA));
                reads["cost"] = info ? int64(Spell::CalculatePowerCost(info, p)) : -1;
                reads["base"] = int64(p->GetCreateMana()) * 12 / 100;
                reads["power"] = int64(p->Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_SHADOW));
                SpellBonusEntry const* bonus = sSpellMgr.GetSpellBonusData(kHaunt);
                float const share = bonus ? bonus->direct_damage : 0.0f;
                SpellScalingEntry const* scaling = info ? info->GetSpellScaling() : NULL;
                GtSpellScalingEntry const* gt = scaling ? sGtSpellScalingStore.LookupEntry(
                    (int32(scaling->Class) == -1 ? uint32(MAX_CLASSES - 1) : scaling->Class - 1) * GT_MAX_LEVEL + 85 - 1) : NULL;
                reads["wanted"] = scaling && gt ? int64(int32(scaling->Coefficient[0] * gt->value)) + int64(int32(share * float(reads["power"]))) : -1;
                m_rec.Note("his maximum mana " + std::to_string(reads["maxmana"]) + ", Haunt's cost " + std::to_string(reads["cost"]) + " (12 percent of his base mana is " +
                           std::to_string(reads["base"]) + "), his shadow spell power " + std::to_string(reads["power"]) + ", the row's share " +
                           std::to_string(int64(share * 10000.0f + 0.5f)) + " ten-thousandths, the wanted hit " + std::to_string(reads["wanted"]));
                reads["castAt"] = WorldClock::NowUnixMs();
                reads["cast"] = Cast(p, kHaunt, camel, k);
                m_rec.Note("he casts Haunt: cast " + U(uint32(reads["cast"])));
            }

            /// His maximum mana less the first update of his mana below it in step k's windows; -1 for none.
            int64 PaidIn(uint32 k, int64 maxMana) const
            {
                std::vector<std::string> const windows = StepWindows(k);
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    uint64 unit = 0;
                    uint8 type = 0;
                    uint32 value = 0;
                    if (packets[i].opcode == SMSG_POWER_UPDATE && !packets[i].payload.empty() &&
                        std::find(windows.begin(), windows.end(), packets[i].window) != windows.end() &&
                        Trace::ReadPowerUpdate(&packets[i].payload[0], packets[i].payload.size(), unit, type, value) &&
                        unit == m_rec.Roles().self && type == POWER_MANA && int64(value) < maxMana)
                    {
                        return maxMana - int64(value);
                    }
                }
                return -1;
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                std::vector<HitLog> const hits = HitLogs(0, kHaunt);
                int64 const cast = int64(CastTime(0));
                int64 const cost = Kept(st, 0, "cost"), base = Kept(st, 0, "base"), paid = PaidIn(0, Kept(st, 0, "maxmana"));
                int64 const cooldown = Kept(st, kEnd, "cooldown");
                int64 const wanted = Kept(st, 0, "wanted");
                int64 const hit = hits.size() == 1 ? int64(hits[0].damage) : -1;
                bool const clean = hits.size() == 1 && hits[0].crit == 0 && hits[0].absorb == 0 && hits[0].resist == 0;
                bool const ok = Kept(st, 0, "cast") == int64(kHaunt) && cast == 1500 && cost > 0 && cost == base && cost == paid && cooldown == kCooldownFromStartMs &&
                                clean && wanted > 0 && hit >= wanted - 2 && hit <= wanted + 2;
                std::string const value = "hauntcast=cast=" + std::to_string(cast) + ",cost=" + std::to_string(cost) + "/" + std::to_string(base) + "/" + std::to_string(paid) +
                                          ",cooldown=" + std::to_string(cooldown) + ",hit=" + std::to_string(hit) + "/" + std::to_string(wanted) +
                                          ",logs=" + U(uint32(hits.size())) + ",power=" + std::to_string(Kept(st, 0, "power"));
                std::string const detail =
                    "Haunt (" + U(kHaunt) + ") casts in 1500 ms, costs 12 percent of his base mana, goes on a recovery of 8 s and hits for 0.9581 of the level scaling plus the world row's share of his spell power";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kHaunt = 48181;
            static constexpr uint32 kHitMe = 100446;            ///< +20 percent spell hit against its holder, which the Camel holds from its spawn
            static constexpr int64 kCooldownFromStartMs = 9500; ///< the 1500 ms cast, then the 8000 ms recovery
            static constexpr uint32 kRunMs = 4500;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kEnd = 1;
            static constexpr size_t kSteps = 2;
        };

        /**
         * S1493 `warlock-haunt-dot-bonus`: Haunt's +20 percent on the damage over time of his Shadow spells on its holder (issue
         * #925, To prove 2, "Haunt's +20 percent on the DoTs (read every tick; three Shadow Embrace stacks x1.38)"). Haunt's
         * effect 2 is MOD_DAMAGE_FROM_CASTER of 20 on a class mask that names Corruption (`spell_info.py 48181`); Shadow Embrace's
         * debuff (32389: the same aura of 5 percent a stack, 3 stacks, 15 percent) is put on the Camel by call with him as caster
         * and held for 20 s by call (1457's way). The engine multiplies each such aura (`SpellScriptQueries.cpp:214-220`):
         * 1.20 x 1.15 = 1.38, where adding the percents would read 1.35. A level 85 human warlock (3000 spell power, Precision,
         * no crit, no talent) casts Corruption (172) at the Camel six yards ahead, which holds Hit Me (100446) so that Haunt lands.
         * His mana is set to its maximum and the Camel's health to its maximum before each cast. Taking Haunt off the Camel would
         * heal him, so his healing is declared (`Heals()`); Haunt stands to the end. Steps, each a wait whose act is named:
         *  1. at 0.3 s: Corruption; 4 s, which holds its first tick (3 s);
         *  2. at 4.3 s: the Corruption taken off, Haunt (lands about 2.2 s after); 3 s;
         *  3. at 7.3 s: Corruption again, Haunt on the Camel; 4 s, one tick;
         *  4. at 11.3 s: the Corruption taken off, the debuff put on the Camel by call at three stacks and 20 s, Corruption
         *     again, Haunt still on the Camel (its 12 s end at about 18 s); 4 s, one tick;
         *  5. at 15.3 s: the step marks the end.
         *
         * `hauntdot`: `hauntdot=tick=<a>/<b>/<c>,haunt=<b over a, thousandths>,both=<c over a>,held=<Haunt's effect 2 amount>/
         * <the debuff's stacks>/<its amount>`. OK when each tick step holds one tick, the held reads are 20/3/15 (the amount of a
         * 3-stack holder is 3 x 5: `SpellAuraHolder::SetStackAmount`, `SpellAuras.cpp:3343-3349`), `haunt` lies in
         * 1196 to 1204 and `both` in 1376 to 1384 thousandths (the rounding of two whole ticks): an additive stack would read
         * 1350. Units: the tick in points of damage, ratios in thousandths, the amounts in percent. The master reads the same
         * rows: the line is the same on both trees.
         */
        class WarlockHauntDotBonus : public WarlockSpecProofScenario
        {
        public:
            WarlockHauntDotBonus() : WarlockSpecProofScenario("warlock-haunt-dot-bonus", 1493, "hauntdot") {}

        protected:
            std::vector<uint32> Spells() const override { return { kCorruption, kHaunt }; }
            uint32 TargetAura() const override { return kHitMe; }
            bool Heals() const override { return true; }    ///< Haunt's end casts the soul's heal 48210 at him

            std::vector<Step> Steps() const override
            {
                return { Wait(kTickMs), Wait(kHauntMs), Wait(kTickMs), Wait(kTickMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return StagePrints({
// 172: 49 fields, fnv d737c349
{ 172, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1043609944 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 48181: 72 fields, fnv 4258b409
{ 48181, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 271 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags", 1181116023818 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 48210: 26 fields, fnv 8eea3265
{ 48210, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 32389: 26 fields, fnv c77410c9
{ 32389, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 271 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 32 }, { "eff0.EffectSpellClassMask.Flags", 1176821056538 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 100446: 72 fields, fnv d831e1e8
{ 100446, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 49 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 184 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 186 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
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
                uint32 spell = kCorruption;
                if (k == 1)
                {
                    camel->Auras().RemoveAurasDueToSpell(kCorruption);
                    spell = kHaunt;
                }
                else if (k == 3)
                {
                    camel->Auras().RemoveAurasDueToSpell(kCorruption);
                    PutAura(camel, kEmbrace, p);
                    SpellAuraHolder* holder = camel->Auras().GetSpellAuraHolder(kEmbrace, p->GetObjectGuid());
                    if (holder)
                    {
                        holder->ModStackAmount(2);
                    }
                    holder = camel->Auras().GetSpellAuraHolder(kEmbrace, p->GetObjectGuid());
                    if (holder)
                    {
                        holder->SetAuraMaxDuration(kEmbraceHoldMs);
                        holder->SetAuraDuration(kEmbraceHoldMs);
                    }
                    reads["stacks"] = holder ? int64(holder->GetStackAmount()) : 0;
                    reads["amount"] = AmountOf(camel, kEmbrace, p->GetObjectGuid(), EFFECT_INDEX_0);
                    reads["haunt"] = AmountOf(camel, kHaunt, p->GetObjectGuid(), EFFECT_INDEX_2);
                    m_rec.Note("Corruption taken off the Camel; Shadow Embrace (" + U(kEmbrace) + ") put on it by call: " + std::to_string(reads["stacks"]) +
                               " stacks, amount " + std::to_string(reads["amount"]) + "; Haunt's effect 2 amount " + std::to_string(reads["haunt"]));
                }
                camel->SetHealth(camel->GetMaxHealth());
                reads["cast"] = Cast(p, spell, camel, k);
                m_rec.Note("he casts " + U(spell) + ": cast " + U(uint32(reads["cast"])));
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                std::vector<uint32> const first = TickAmounts(0, kCorruption);
                std::vector<uint32> const second = TickAmounts(2, kCorruption);
                std::vector<uint32> const third = TickAmounts(3, kCorruption);
                int64 const a = first.empty() ? 0 : int64(first[0]);
                int64 const b = second.empty() ? 0 : int64(second[0]);
                int64 const c = third.empty() ? 0 : int64(third[0]);
                int64 const haunt = Permille(b, a), both = Permille(c, a);
                int64 const amount = Kept(st, 3, "haunt"), stacks = Kept(st, 3, "stacks"), embrace = Kept(st, 3, "amount");
                bool const ok = Kept(st, 0, "cast") == int64(kCorruption) && Kept(st, 1, "cast") == int64(kHaunt) && Kept(st, 2, "cast") == int64(kCorruption) &&
                                Kept(st, 3, "cast") == int64(kCorruption) && first.size() == 1 && second.size() == 1 && third.size() == 1 && a > 0 &&
                                amount == 20 && stacks == 3 && embrace == 15 && haunt >= 1196 && haunt <= 1204 && both >= 1376 && both <= 1384;
                std::string const value = "hauntdot=tick=" + std::to_string(a) + "/" + std::to_string(b) + "/" + std::to_string(c) + ",haunt=" + std::to_string(haunt) +
                                          ",both=" + std::to_string(both) + ",held=" + std::to_string(amount) + "/" + std::to_string(stacks) + "/" + std::to_string(embrace);
                std::string const detail =
                    "Haunt (" + U(kHaunt) + ") makes Corruption's tick 1.20 times as large, and Haunt with three stacks of Shadow Embrace (" + U(kEmbrace) +
                    ") 1.20 x 1.15 = 1.38 (multiplied, not added)";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kCorruption = 172;
            static constexpr uint32 kHaunt = 48181;
            static constexpr uint32 kEmbrace = 32389;           ///< 5 percent Shadow damage over time from him a stack, 3 stacks
            static constexpr uint32 kHitMe = 100446;            ///< +20 percent spell hit against its holder, which the Camel holds from its spawn
            static constexpr int32 kEmbraceHoldMs = 20000;
            static constexpr uint32 kTickMs = 4000;
            static constexpr uint32 kHauntMs = 3000;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kEnd = 4;
            static constexpr size_t kSteps = 5;
        };
    }

    void RegisterWarlockHauntScenarios(Runner& r)
    {
        r.Register(new WarlockHauntHeal());
        r.Register(new WarlockGlyphOfHaunt());
        r.Register(new WarlockHauntSpellPowerShare());
        r.Register(new WarlockHauntCast());
        r.Register(new WarlockHauntDotBonus());
    }
}
