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
#include "entities/player/PlayerRegistry.h"
#include "spells/hooks/AuraHandle.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarlockUnstableAffliction.cpp
 * @brief Unstable Affliction's scenario: the backlash of a dispelled Unstable Affliction (30108). Orders 1326, 1426 (Glyph of Unstable Affliction) and 1439 (one Unstable Affliction or Immolate per warlock) and 1491 (its cast and ticks under haste).
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1326 `warlock-ua-backlash`: the backlash of a dispelled Unstable Affliction (30108). A level 85 human warlock
         * with Improved Life Tap, spell power 1000 (his intellect adds some: the number is read), Precision, and a crit
         * aura (23434) at +100 put on him by call, so that the backlash would crit if it could; two level 85 human
         * helpers, A (a warrior) five yards to one side of him and B (a priest) five yards to the other: friends of each
         * other and of him, as 1305 stages them (B casts the backlash at himself, at type 25); B holds Absolution (33167, put on him by call), which Dispel Magic (527) asks for to dispel a friendly
         * unit. Steps, each a wait whose act is named:
         *  1. at 0.3 s: his Unstable Affliction put on A by call, with him as its caster (a cast at a friendly unit is
         *     refused): the apply reckons the backlash into the holder's word; his spell power, the periodic effect's
         *     value (UnitCombat::CalculateSpellDamage), Shadow Mastery's percent and the word are read;       the step lasts 1 s;
         *  2. at 1.3 s: B casts Dispel Magic at A, triggered, by call: his own cast, whose script casts the friendly
         *     dispel (97690, two harmful magic effects off, since B is a friend of A); the dispel path it makes
         *     (UnitAuras::RemoveAuraHolderDueToSpellByDispel with B as the dispeller) takes the dot off A, and the backlash
         *     (31117) lands on B: a hit of school damage and a silence of 4 s, which B casts at himself for the
         *     warlock (the hit is the warlock's, and a unit's own cast at himself is not rolled against him, so it
         *     cannot miss); whether the client data keeps 31117 from critting (SPELL_ATTR_EX2_CANT_CRIT) is read from
         *     the spell store;                                                                           the step lasts 3 s;
         *  3. at 4.3 s: nothing done; the step marks the end.
         * The backlash's hit is the damage log of 31117 at B in step 2's windows: what it dealt, what B absorbed and
         * what he resisted, added, since the wanted number is the whole hit.
         *
         * `uabacklash`: `backlash=ua=<A holds the dot after step 1>/<after the dispel>,word=<the holder's word>/<wanted>,
         * dealt=<the hit>/<wanted>,crit=<yes/no/none>/<31117 cannot crit>,silence=<B's holder ms>/<B silenced>`. The wanted word is what the
         * client's text and the 4.1.0 notes give: twice nine times the periodic effect's value (223 at level 85: the
         * scaling row's 0.232 times the class's value) plus nine times 0.2 of his spell power (the coefficient of the
         * periodic effect's second row), the fraction cut off; the wanted hit is that times Shadow Mastery's 1.30, which
         * a cast for him takes once and which the spell, with no coefficient of its own (the client's data and the world
         * database hold none), adds no spell power to. OK at `ua=1/0`, the word and the hit as wanted (the hit within a
         * point), no crit although his crit aura is at +100 (31117 "can no longer be critical": the client data's
         * SPELL_ATTR_EX2_CANT_CRIT, read and judged), and the silence of
         * 4,000 ms on B. The master's case reads the first effect of the dot, a script effect of 0, times 9, so the
         * word is 0 and the backlash deals nothing: BUG.
         */
        class WarlockUaBacklash : public WarlockHauntUaScenario
        {
        public:
            WarlockUaBacklash() : WarlockHauntUaScenario("warlock-ua-backlash", 1326, "uabacklash") {}

        protected:
            int32 CritPoints() const override { return kCritAuraPoints; }
            int32 SpellPower() const override { return kSpellPower; }

            /// A and B stand on his two sides, each a level 85 human with his stats initialised, as 1305 stages them.
            void AfterStage(Player& p) override
            {
                WarlockHauntUaScenario::AfterStage(p);
                m_a = ObjectGuid();
                m_b = ObjectGuid();
                Helper(m_a, P0.y + kSideYards, CLASS_WARRIOR);
                Helper(m_b, P0.y - kSideYards, CLASS_PRIEST);
                if (Player* b = sPlayerRegistry.Find(m_b))
                {
                    PutAura(b, kAbsolution);
                    m_rec.Note("B holds Absolution (" + U(kAbsolution) + "), put on him by call: " + (b->Auras().HasAura(kAbsolution) ? "yes" : "no"));
                }
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kPutMs), Wait(kDispelMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return {
                    // 30108: 49 fields, fnv b5d76f6a
                    { 30108, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 3 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectBasePoints", 110 }, { "eff1.EffectBonusCoefficient", 1045220557 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 31117: 49 fields, fnv 7e1ce818
                    { 31117, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 27 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 9 }, { "eff1.ImplicitTarget_0", 25 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 527: 49 fields, fnv c8f9770e
                    { 527, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 97690: 26 fields, fnv 9dbcd9cd
                    { 97690, { { "eff0.present", 1 }, { "eff0.Effect", 38 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 33167: 26 fields, fnv 9b28f6f6
                    { 33167, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 554050781184 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps || atRead)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["ran"] = 1;
                Player* a = sPlayerRegistry.Find(m_a);
                Player* b = sPlayerRegistry.Find(m_b);
                if (k == kPut)
                {
                    if (!a)
                    {
                        m_rec.Note("helper A did not spawn");
                        return;
                    }
                    SpellEntry const* info = sSpellStore.LookupEntry(kUnstableAffliction);
                    reads["base"] = info ? int64(p->Combat().CalculateSpellDamage(a, info, EFFECT_INDEX_1)) : -1;
                    reads["sp"] = int64(p->Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_SHADOW));
                    Aura* mastery = p->Auras().GetAura(kShadowMastery, EFFECT_INDEX_0);
                    reads["mastery"] = mastery ? int64(mastery->GetModifier()->m_amount) : 0;
                    PutAura(a, kUnstableAffliction, p);
                    SpellAuraHolder* holder = a->Auras().GetSpellAuraHolder(kUnstableAffliction);
                    reads["held"] = holder ? 1 : 0;
                    reads["word"] = holder ? int64(AuraHandle(*holder).ScriptWord(EFFECT_INDEX_1)) : -1;
                    m_rec.Note("his " + U(kUnstableAffliction) + " put on A by call (a cast at a friend is refused): A " + (reads["held"] ? "holds it" : "does not hold it") +
                               "; the periodic effect's value " + std::to_string(reads["base"]) + ", his Shadow spell power " + std::to_string(reads["sp"]) +
                               ", Shadow Mastery " + std::to_string(reads["mastery"]) + "%, the holder's script word " + std::to_string(reads["word"]));
                }
                else if (k == kDispel)
                {
                    if (!a || !b)
                    {
                        m_rec.Note("a helper did not spawn");
                        return;
                    }
                    uint32 const healthBefore = b->GetHealth();
                    b->CastSpell(a, kDispelMagic, true);
                    SpellEntry const* backlash = sSpellStore.LookupEntry(kBacklash);
                    reads["cantCrit"] = backlash && backlash->HasAttribute(SPELL_ATTR_EX2_CANT_CRIT) ? 1 : 0;
                    SpellAuraHolder const* silence = b->Auras().GetSpellAuraHolder(kBacklash);
                    reads["gone"] = a->Auras().GetSpellAuraHolder(kUnstableAffliction) ? 0 : 1;
                    reads["silenceHeld"] = silence ? 1 : 0;
                    reads["positive"] = silence && silence->IsPositive() ? 1 : 0;
                    reads["ms"] = silence ? int64(silence->GetAuraMaxDuration()) : -1;
                    reads["silenced"] = b->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_SILENCED) ? 1 : 0;
                    reads["healthLost"] = int64(healthBefore) - int64(b->GetHealth());
                    m_rec.Note(std::string("B casts ") + U(kDispelMagic) + " at A, triggered: the dot is " +
                               (reads["gone"] ? "off A" : "still on A") + "; B's " + U(kBacklash) + " " + (silence ? "held" : "none") + ", " +
                               (reads["positive"] ? "positive" : "negative") + ", " + (reads["silenced"] ? "he is silenced" : "he is not silenced") +
                               "; B's health " + U(healthBefore) + " before and " + U(b->GetHealth()) + " after");
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                int64 const held = Kept(st, kPut, "held");
                int64 const gone = Kept(st, kDispel, "gone");
                int64 const base = Kept(st, kPut, "base");
                int64 const sp = Kept(st, kPut, "sp");
                int64 const mastery = Kept(st, kPut, "mastery");
                int64 const word = Kept(st, kPut, "word");
                int64 const silenceHeld = Kept(st, kDispel, "silenceHeld");
                int64 const positive = Kept(st, kDispel, "positive");
                int64 const ms = Kept(st, kDispel, "ms");
                int64 const silenced = Kept(st, kDispel, "silenced");
                int64 const cantCrit = Kept(st, kDispel, "cantCrit");

                // The wanted word and hit, from the numbers read at step 1.
                uint32 const wantedWord = base >= 0 && sp >= 0 ? BacklashWord(base, sp) : 0;
                uint32 const wanted = mastery > 0 ? uint32(float(wantedWord) * (1.0f + float(mastery) / 100.0f)) : 0;
                std::vector<Trace::SpellDamageLog> const logs = DamageLogs(kDispel, kBacklash, m_b.GetRawValue());
                bool const logged = logs.size() == 1;
                uint64 const hit = logged ? uint64(logs[0].damage) + logs[0].absorb + logs[0].resist : 0;
                bool const crit = logged && (logs[0].hitInfo & kHitInfoCrit) != 0;

                bool const ok = Kept(st, kPut, "ran") == 1 && Kept(st, kDispel, "ran") == 1 && held == 1 && gone == 1 && base == kBase &&
                                mastery == kMasteryPercent && wantedWord > 0 && word == int64(wantedWord) && logged && Near(hit, wanted) && !crit &&
                                cantCrit == 1 && silenceHeld == 1 && positive == 0 && ms == kSilenceMs && silenced == 1;
                std::string const value = "backlash=ua=" + std::to_string(held) + "/" + std::to_string(gone ? 0 : 1) + ",word=" + std::to_string(word) + "/" +
                                          U(wantedWord) + ",dealt=" + (logged ? U(hit) : std::string("none")) + "/" + U(wanted) + ",crit=" +
                                          (logged ? (crit ? "yes" : "no") : "none") + "/" + std::to_string(cantCrit) + ",silence=" + std::to_string(ms) + "/" + std::to_string(silenced);
                std::string const detail =
                    "Unstable Affliction (" + U(kUnstableAffliction) + ") on A, B's Dispel Magic (" + U(kDispelMagic) + ") takes it off and B casts the "
                    "backlash (" + U(kBacklash) + ") at himself for the warlock, never rolled against him: twice nine times the periodic effect's " + U(uint32(kBase)) + " plus nine times 0.2 of "
                    "his Shadow spell power, " + U(wantedWord) + ", times Shadow Mastery's " + std::to_string(mastery) + "% once, " + U(wanted) +
                    " within a point, never a crit although his crit aura is at +100 (the client data's CANT_CRIT), and the silence of " + U(uint32(kSilenceMs)) + " ms; the 3.3.5 case reads the "
                    "script effect of 0 times 9, so the word is 0 and the backlash deals nothing";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kUnstableAffliction = 30108;
            static constexpr uint32 kBacklash = 31117;          ///< school damage (type 25) and a 4 s silence (27, type 25)
            static constexpr uint32 kDispelMagic = 527;
            static constexpr uint32 kAbsolution = 33167;        ///< what Dispel Magic asks for to dispel a friendly unit
            static constexpr int32 kSpellPower = 1000;
            static constexpr int64 kBase = 223;                 ///< the periodic effect's value at level 85: 0.232 x 962.33563 (gtSpellScaling, class 9)
            static constexpr int64 kMasteryPercent = 30;        ///< Shadow Mastery's effect 0
            static constexpr int64 kSilenceMs = 4000;          ///< the backlash's second effect keeps its own duration
            static constexpr uint32 kHelperLevel = 85;
            static constexpr float kSideYards = 5.0f;
            static constexpr uint32 kPutMs = 1000;
            static constexpr uint32 kDispelMs = 3000;
            static constexpr uint32 kEndMs = 1000;
            static constexpr size_t kSteps = 3;
            static constexpr uint32 kPut = 0;
            static constexpr uint32 kDispel = 1;

            /// The whole backlash before Shadow Mastery, as the client's text and the 4.1.0 notes give it: twice ("the
            /// backlash damage is doubled") nine ("$*9;s2") times the periodic effect's value `base`, plus nine times
            /// 0.2 (the coefficient of the periodic effect's second row) of his Shadow spell power `sp`, the fraction cut off.
            static uint32 BacklashWord(int64 base, int64 sp)
            {
                return uint32(2 * 9 * base + 9 * 20 * sp / 100);
            }

            /// A level 85 human of `classId` at `y`, his guid kept in `guid`; the guid stays empty when he did not spawn.
            void Helper(ObjectGuid& guid, float y, uint8 classId)
            {
                if (Player* helper = SpawnPlayer(P0.x, y, Ground(P0.x, y, P0.z), PlayerFacing(), classId))
                {
                    guid = helper->GetObjectGuid();
                    helper->SetLevel(kHelperLevel);
                    helper->InitStatsForLevel(true);
                }
            }

            ObjectGuid m_a;
            ObjectGuid m_b;
        };
        /**
         * S1426 `warlock-glyph-of-unstable-affliction`: Glyph of Unstable Affliction (56233: ADD_FLAT_MODIFIER of -200 on the
         * casting time, misc 10, class mask [0, 256, 0], which names Unstable Affliction; `spell_info.py 56233 30108`: a base of
         * 1500 ms) put on a level 85 human warlock by call with him as its caster (lesson 22), who casts Unstable Affliction
         * (30108) at the Camel six yards ahead, first with no glyph and then with it, the cast time his client was sent in each
         * SMSG_SPELL_START read (lesson 14: the level 85 time is not the base). His mana is set to its maximum and the Camel's
         * health to its maximum before each cast. Steps, each a wait whose act is named:
         *  1. at 0.3 s: Unstable Affliction; the step lasts 4.0 s;
         *  2. at 4.3 s: the Unstable Affliction taken off the Camel, the glyph put on him, then the cast again; 4.0 s;
         *  3. at 8.3 s: the step marks the end.
         *
         * `uaglyph`: `uaglyph=cast=<ms with no glyph>/<ms with it>,less=<the first minus the second>`. OK when `less=200` and
         * both casts were made: the glyph takes 0.2 s off the casting time (the client's data; issue #925's claim records "a
         * cast at 0.862 of its Haunt's", a ratio of two sniffed times that this line does not reckon). Unit: milliseconds.
         * The master reads the same modifier: the line is the same on both trees.
         */
        class WarlockGlyphOfUnstableAffliction : public WarlockSpecProofScenario
        {
        public:
            WarlockGlyphOfUnstableAffliction() : WarlockSpecProofScenario("warlock-glyph-of-unstable-affliction", 1426, "uaglyph") {}

        protected:
            std::vector<uint32> Spells() const override { return { kUa }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kRunMs), Wait(kRunMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return StagePrints({
                    // 30108: 49 fields, fnv b5d76f6a
                    { 30108, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 3 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectBasePoints", 110 }, { "eff1.EffectBonusCoefficient", 1045220557 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 56233: 26 fields, fnv f8102c64
                    { 56233, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -200 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 1099511627776 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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
                if (k == kWith)
                {
                    camel->Auras().RemoveAurasDueToSpell(kUa);
                    PutAura(p, kGlyph, p);
                    m_rec.Note("Unstable Affliction taken off the Camel; Glyph of Unstable Affliction (" + U(kGlyph) + ") put on him by call: " + HolderOf(p, kGlyph));
                }
                camel->SetHealth(camel->GetMaxHealth());
                reads["cast"] = Cast(p, kUa, camel, k);
                m_rec.Note("he casts Unstable Affliction: cast " + U(uint32(reads["cast"])));
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                bool const cast = Kept(st, kPlain, "cast") == int64(kUa) && Kept(st, kWith, "cast") == int64(kUa);
                int64 const plain = int64(CastTime(kPlain)), with = int64(CastTime(kWith));
                bool const ok = cast && plain > 0 && plain - with == 200;
                std::string const value = "uaglyph=cast=" + std::to_string(plain) + "/" + std::to_string(with) + ",less=" + std::to_string(plain - with);
                std::string const detail =
                    "Glyph of Unstable Affliction (" + U(kGlyph) + ") takes 200 ms off Unstable Affliction's (" + U(kUa) + ") casting time";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kUa = 30108;
            static constexpr uint32 kGlyph = 56233;
            static constexpr uint32 kRunMs = 4000;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kPlain = 0;
            static constexpr uint32 kWith = 1;
            static constexpr uint32 kEnd = 2;
            static constexpr size_t kSteps = 3;
        };

        /**
         * S1439 `warlock-unstable-affliction-immolate`: "Only one Unstable Affliction or Immolate per Warlock can be active on any
         * one target" (the text of Immolate, 348, in the client's data, `spell_info.py 348 30108`; issue #925: "one Unstable
         * Affliction or Immolate per warlock (18 intervals, no overlap)", which names no overlap, so the claim is that the
         * second cast REPLACES the first, not that it is refused), by a level 85 human warlock (3000 spell power, no talent
         * staged, Precision, no crit) at the Camel six yards ahead. His mana is set to its maximum and the Camel's health to its
         * maximum before each cast. Steps, each a wait whose act is named:
         *  1. at 0.3 s: Unstable Affliction; the step lasts 3 s (a cast of 1.5 s, the flight);
         *  2. at 3.3 s: both holders read (after the Unstable Affliction), then Immolate (a cast of 2 s); 3.5 s;
         *  3. at 6.8 s: both read (after the Immolate), then Unstable Affliction again; 3 s;
         *  4. at 9.8 s: both read (after the second Unstable Affliction); the step marks the end.
         * Each read is whether the Camel holds his Unstable Affliction and whether it holds his Immolate (the holders he cast).
         *
         * `uaimmolate`: `uaimmolate=after-ua=<ua>/<immolate>,after-immolate=<ua>/<immolate>,after-ua-again=<ua>/<immolate>`,
         * each a 1 for a holder and a 0 for none. OK at `after-ua=1/0,after-immolate=0/1,after-ua-again=1/0`: each cast leaves
         * its own holder and takes the other off. The two ends tell the behaviours apart: a refusal reads `1/0` after the
         * Immolate (it would be 0/1 here), no exclusivity reads `1/1`. Both casts must have answered their own spell. The rule is
         * SPELL_UA_IMMOLATE (StackingTables.cpp:107-137), one per caster per target (SpellMgr.cpp:1013): the new holder
         * removes the old one (UnitAuras.cpp); 1370 pins `uaImmolate=1`. The master reads the same: the line is the same
         * on both trees.
         */
        class WarlockUnstableAfflictionImmolate : public WarlockSpecProofScenario
        {
        public:
            WarlockUnstableAfflictionImmolate() : WarlockSpecProofScenario("warlock-unstable-affliction-immolate", 1439, "uaimmolate") {}

        protected:
            std::vector<uint32> Spells() const override { return { kUa, kImmolate }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kUaMs), Wait(kImmolateMs), Wait(kUaMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return StagePrints({
// 30108: 49 fields, fnv b5d76f6a
{ 30108, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 3 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectBasePoints", 110 }, { "eff1.EffectBonusCoefficient", 1045220557 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 348: 72 fields, fnv 2c9c775e
{ 348, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1046562734 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 3 }, { "eff2.EffectAuraPeriod", 3000 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectBonusCoefficient", 1043609944 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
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
                    reads["ua"] = camel->Auras().GetSpellAuraHolder(kUa, p->GetObjectGuid()) ? 1 : 0;
                    reads["immolate"] = camel->Auras().GetSpellAuraHolder(kImmolate, p->GetObjectGuid()) ? 1 : 0;
                    m_rec.Note("after cast " + U(k) + ": the Camel holds his Unstable Affliction " + std::to_string(reads["ua"]) + ", his Immolate " + std::to_string(reads["immolate"]));
                }
                if (k == kEnd)
                {
                    return;
                }
                uint32 const spell = k == 1 ? kImmolate : kUa;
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
                std::string const afterUa = std::to_string(Kept(st, 1, "ua")) + "/" + std::to_string(Kept(st, 1, "immolate"));
                std::string const afterImmolate = std::to_string(Kept(st, 2, "ua")) + "/" + std::to_string(Kept(st, 2, "immolate"));
                std::string const afterAgain = std::to_string(Kept(st, 3, "ua")) + "/" + std::to_string(Kept(st, 3, "immolate"));
                bool const cast = Kept(st, 0, "cast") == int64(kUa) && Kept(st, 1, "cast") == int64(kImmolate) && Kept(st, 2, "cast") == int64(kUa);
                bool const ok = cast && afterUa == "1/0" && afterImmolate == "0/1" && afterAgain == "1/0";
                std::string const value = "uaimmolate=after-ua=" + afterUa + ",after-immolate=" + afterImmolate + ",after-ua-again=" + afterAgain;
                std::string const detail =
                    "only one of his Unstable Affliction (" + U(kUa) + ") and Immolate (" + U(kImmolate) + ") stands on the Camel: each cast replaces the other";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kUa = 30108;
            static constexpr uint32 kImmolate = 348;
            static constexpr uint32 kUaMs = 3000;
            static constexpr uint32 kImmolateMs = 3500;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kEnd = 3;
            static constexpr size_t kSteps = 4;
        };

        /**
         * S1491 `warlock-unstable-affliction-haste`: Unstable Affliction's (30108) cast and its damage over time under haste. The
         * spell has a cast of 1,500 ms, a periodic effect (effect 1) of 3,000 ms, a duration of 15,000 ms, Attr5 0x2000 (haste
         * affects the periodic effect) and no Attr8 0x20000, so that the hasted period is the plain one over the haste factor and
         * the duration is rounded to whole periods (`SpellRules.cpp` HastedDuration, as 1372 reads it for Drain Soul;
         * `spell_info.py 30108`). A level 85 human warlock (3000 spell power, Precision, no crit, no talent) casts it at the
         * Camel six yards ahead three times: plain; after 866 haste rating put on him by call as an item's is (`ApplyHasteRating`:
         * 866 / 128.05716 rating a percent at level 85 is 6.763 percent); after the 866 taken off and 2178 put on as one source
         * (17.008 percent: the engine compounds separate rating sources, 866 then 1312 more read 17.70 percent on the box). His mana
         * is set to its maximum and the Camel's health to its maximum before each cast; the holder is taken off before the next.
         * Each cast is two steps, a wait of 4 s whose act is the cast (which holds the cast and the first flight) and a wait of
         * 14 s whose act is the read of the holder (past its application, before its end), so a cast lasts 18 s in all, which holds
         * every tick (the last at the duration's end), and the ticks of a cast are counted over both steps' windows:
         *  1. 0.3 s: UA plain;              2. 4.3 s: the holder read;
         *  3. 18.3 s: 866 rating, UA;       4. 22.3 s: the holder read;
         *  5. 36.3 s: 2178 rating, UA;      6. 40.3 s: the holder read;     7. 54.3 s: the step marks the end.
         *
         * `uahaste`: `uahaste=haste=<his haste in hundredths of a percent at the three casts>,cast=<the cast time of the SMSG_SPELL_
         * START at the three casts, ms>,period=<the periodic aura's period at the three, ms>,whole=<the holder's maximum duration at
         * the three, ms>,ticks=<the periodic logs of each cast>`. OK at `haste=0/676x/1700x,cast=<c>/<c/1.0676>/<c/1.1701>,
         * period=3000/2810/2564,whole=15000/14050/15384,ticks=5/5/6` (the claim of issue #925 To prove 2: "UA's cast and ticks under
         * haste (14,050 ms = 5 x 2,810)"): the two hasted hastes within 3 hundredths of a percent of 676 and 1700 (the rating
         * rounds), each hasted cast within 1 ms of the plain cast over the measured haste factor, each period within 1 ms of 3000
         * over it, the duration exactly the ticks times the period (15000 / 2810 = 5.34 rounds to 5, 15000 / 2564 = 5.85 to 6, so
         * 14,050 and 15,384), and as many periodic logs. Units: haste in hundredths of a percent, times in milliseconds. A
         * duration that stays 15,000 under haste (the hasted period's ticks shorter than the whole) or a cast that does not shorten
         * is a BUG. The master reads the same pipeline: the line is the same on both trees.
         */
        class WarlockUnstableAfflictionHaste : public WarlockSpecProofScenario
        {
        public:
            WarlockUnstableAfflictionHaste() : WarlockSpecProofScenario("warlock-unstable-affliction-haste", 1491, "uahaste") {}

        protected:
            std::vector<uint32> Spells() const override { return { kUa }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kCastMs), Wait(kReadMs), Wait(kCastMs), Wait(kReadMs), Wait(kCastMs), Wait(kReadMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return StagePrints({
// 30108: 49 fields, fnv b5d76f6a
{ 30108, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 3 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectBasePoints", 110 }, { "eff1.EffectBonusCoefficient", 1045220557 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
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
                if (k % 2 == 1)
                {
                    SpellAuraHolder* holder = camel->Auras().GetSpellAuraHolder(kUa, p->GetObjectGuid());
                    Aura* aura = holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_1) : NULL;
                    reads["period"] = aura ? int64(aura->GetModifier()->periodictime) : -1;
                    reads["whole"] = holder ? int64(holder->GetAuraMaxDuration()) : -1;
                    m_rec.Note("Unstable Affliction's periodic aura on the Camel: period " + std::to_string(reads["period"]) + " ms, maximum duration " +
                               std::to_string(reads["whole"]) + " ms (-1 for no holder)");
                    return;
                }
                camel->Auras().RemoveAurasDueToSpell(kUa);
                if (k == 2)
                {
                    ApplyHasteRating(p, kFirstRating);
                }
                else if (k == 4)
                {
                    // the 866 taken off and 2178 put on as one source: the engine applies each rating source as its own
                    // multiplicative percent (Player::ApplyRatingMod, PlayerStats.cpp:370-374; Unit::ApplyCastTimePercentMod),
                    // so 866 then 1312 more read 17.70 percent where one rating of 2178 reads 17.008 (box run lc2c-030)
                    p->ApplyRatingMod(CR_HASTE_MELEE, kFirstRating, false);
                    p->ApplyRatingMod(CR_HASTE_RANGED, kFirstRating, false);
                    p->ApplyRatingMod(CR_HASTE_SPELL, kFirstRating, false);
                    ApplyHasteRating(p, kTotalRating);
                }
                float const castHaste = p->GetFloatValue(UNIT_MOD_CAST_HASTE);
                reads["haste"] = castHaste > 0.0f ? int64((1.0 / double(castHaste) - 1.0) * 10000.0 + 0.5) : -1;
                m_rec.Note("his haste " + std::to_string(reads["haste"]) + " hundredths of a percent");
                camel->SetHealth(camel->GetMaxHealth());
                reads["cast"] = Cast(p, kUa, camel, k);
                m_rec.Note("he casts Unstable Affliction: cast " + U(uint32(reads["cast"])));
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                int64 haste[3], cast[3], period[3], whole[3], ticks[3];
                bool ok = true;
                for (uint32 i = 0; i < 3; ++i)
                {
                    haste[i] = Kept(st, 2 * i, "haste");
                    cast[i] = int64(CastTime(2 * i));
                    period[i] = Kept(st, 2 * i + 1, "period");
                    whole[i] = Kept(st, 2 * i + 1, "whole");
                    ticks[i] = int64(TickAmounts(2 * i, kUa).size() + TickAmounts(2 * i + 1, kUa).size());
                    ok = ok && Kept(st, 2 * i, "cast") == int64(kUa) && cast[i] > 0 && period[i] > 0 && whole[i] > 0;
                }
                bool const wantTicks = ticks[0] == 5 && ticks[1] == 5 && ticks[2] == 6;
                bool const hastes = haste[0] == 0 && Near(haste[1], 676, 3) && Near(haste[2], 1700, 3);
                bool const casts = Near(cast[1], (cast[0] * 10000 + (10000 + haste[1]) / 2) / (10000 + haste[1]), 1) &&
                                   Near(cast[2], (cast[0] * 10000 + (10000 + haste[2]) / 2) / (10000 + haste[2]), 1);
                bool const periods = period[0] == 3000 && Near(period[1], (3000 * 10000 + (10000 + haste[1]) / 2) / (10000 + haste[1]), 1) &&
                                     Near(period[2], (3000 * 10000 + (10000 + haste[2]) / 2) / (10000 + haste[2]), 1);
                bool const wholes = whole[0] == 15000 && whole[1] == period[1] * 5 && whole[2] == period[2] * 6;
                ok = ok && wantTicks && hastes && casts && periods && wholes;
                std::string const value = "uahaste=haste=" + std::to_string(haste[0]) + "/" + std::to_string(haste[1]) + "/" + std::to_string(haste[2]) +
                                          ",cast=" + std::to_string(cast[0]) + "/" + std::to_string(cast[1]) + "/" + std::to_string(cast[2]) +
                                          ",period=" + std::to_string(period[0]) + "/" + std::to_string(period[1]) + "/" + std::to_string(period[2]) +
                                          ",whole=" + std::to_string(whole[0]) + "/" + std::to_string(whole[1]) + "/" + std::to_string(whole[2]) +
                                          ",ticks=" + std::to_string(ticks[0]) + "/" + std::to_string(ticks[1]) + "/" + std::to_string(ticks[2]);
                std::string const detail =
                    "Unstable Affliction (" + U(kUa) + ") casts and ticks faster under haste and its duration is whole periods: 5 ticks of 2810 ms (14,050 ms) at 6.76 percent, "
                    "6 of 2564 ms at 17 percent";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static bool Near(int64 got, int64 want, int64 slack) { return got >= want - slack && got <= want + slack; }

            static constexpr uint32 kUa = 30108;
            static constexpr int32 kFirstRating = 866;          ///< 866 / 128.05716 = 6.763 percent at level 85
            static constexpr int32 kTotalRating = 2178;         ///< one source: 2178 / 128.05716 = 17.008 percent
            static constexpr uint32 kCastMs = 4000;
            static constexpr uint32 kReadMs = 14000;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kEnd = 6;
            static constexpr size_t kSteps = 7;
        };
    }

    void RegisterWarlockUnstableAfflictionScenarios(Runner& r)
    {
        r.Register(new WarlockUaBacklash());
        r.Register(new WarlockGlyphOfUnstableAffliction());
        r.Register(new WarlockUnstableAfflictionImmolate());
        r.Register(new WarlockUnstableAfflictionHaste());
    }
}
