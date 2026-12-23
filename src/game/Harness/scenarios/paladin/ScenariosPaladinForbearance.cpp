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

#include "Harness/scenarios/paladin/PaladinScenarioHelpers.h"
#include "entities/player/PlayerRegistry.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosPaladinForbearance.cpp
 * @brief The scenario of Forbearance (2030): Divine Shield, Hand of Protection and Lay on Hands leave Forbearance and
 * its companion aura (61988) on their target for 60 s and are refused at a target that holds the companion; Divine
 * Protection, Avenging Wrath and Hand of Reckoning leave none.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2030 casts, puts or reads beyond the base prints (the seals, the auras and
        /// what they trigger): Divine Shield (642), Hand of Protection (1022), Lay on Hands (633), Divine Protection
        /// (498), Forbearance (25771), Avenging Wrath (31884), Hand of Reckoning (62124) and the companion aura
        /// (61988), as prints.py writes them from the client data for the first seven.
        std::vector<SpellPrint> const& ForbearancePrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
            {
// 642: 72 fields, fnv 4b59fac0
{ 642, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 39 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 39 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 126 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 1022: 49 fields, fnv c60df797
{ 1022, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 39 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 57 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 57 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 633: 26 fields, fnv 97926bf8
{ 633, { { "eff0.present", 1 }, { "eff0.Effect", 67 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 498: 72 fields, fnv c1866d72
{ 498, { { "eff0.present", 1 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 87 }, { "eff1.EffectBasePoints", -20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 87 }, { "eff2.EffectBasePoints", -20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 126 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 25771: 26 fields, fnv 997a9aaa
{ 25771, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 25 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 31884: 72 fields, fnv 24166043
{ 31884, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 136 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 11 }, { "eff2.EffectSpellClassMask.Flags", 549755813888 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 62124: 49 fields, fnv f85d673f
{ 62124, { { "eff0.present", 1 }, { "eff0.Effect", 114 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 11 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 61988: the companion aura is a server spell (spell_template, Rel22_16_045_Paladin_Class_Rows), which the client data
// lacks, so prints.py writes no effect for it. Its one effect is an aura (6) of the dummy kind (4) at the target kind
// 25, as the row's columns hold it. The entry is on several lines: reach_check.py reads the client data's shape and
// compares only a one-line entry.
{ 61988,
    { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.ImplicitTarget_0", 25 },
      { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S2030 `paladin-forbearance`: a level 85 human paladin with no talents, taught Divine Shield (642), Hand of
         * Protection (1022), Lay on Hands (633), Divine Protection (498), Avenging Wrath (31884) and Hand of Reckoning
         * (62124), a friend (a paladin of level 85 in his group) and the Camel three yards ahead. Nine steps 2.5 s
         * apart, each acting at its start, his mana full and the cooldowns of the spell it casts taken off first (the
         * cast is made as the cast handler makes it, CastAsHandler), each cast's refusal read from its own
         * SMSG_CAST_FAILED (the holders on the units are read in the same act, the casts being instant):
         *  - 0: Divine Shield at himself: Forbearance (25771) and its companion aura (61988) on him, the holders' full
         *    time (the maximum duration of each);
         *  - 1: Divine Shield again at himself, both held: the refusal;
         *  - 2: his Divine Shield taken off by call, Hand of Protection at the friend: both on the friend;
         *  - 3: Lay on Hands at the friend, who holds the companion aura: the refusal;
         *  - 4: both taken off him and the friend by call (the holders expire), Lay on Hands at himself: both on him;
         *  - 5: both taken off him and the friend by call, Lay on Hands at the friend: both on the friend;
         *  - 6: both taken off, Divine Protection at himself: neither on him;
         *  - 7: Avenging Wrath at himself: its holder on him;
         *  - 8: Hand of Reckoning at the Camel (its hit made certain: a melee-class spell): not refused.
         * The old precast marker 61987 and 67485, the spells Avenging Wrath's and Hand of Reckoning's casts named, are
         * not in the spell store: each cast that names one logs an unknown-spell line (the box's run log holds them at
         * the base and none at the head; a scenario reads no log).
         *
         * `forbearance`: `shield=<f>/<m>@<fMs>/<mMs>,again=<refusal>,hand=<f>/<m>@<fMs>/<mMs>,lohAtFriend=<refusal>,
         * lohSelf=<f>/<m>,lohOther=<f>/<m>,protection=<f>/<m>,wrath=<held or none>,reckoning=<taken or refused>` (one
         * line): `f` and `m` are yes or no for Forbearance and the companion aura on the unit named, `fMs` and `mMs`
         * the maximum durations of their holders (-1 for none). OK at
         * `shield=yes/yes@60000/60000,again=caster-aurastate,hand=yes/yes@60000/60000,lohAtFriend=caster-aurastate,
         * lohSelf=yes/yes,lohOther=yes/yes,protection=no/no,wrath=held,reckoning=taken`: the three spells place both
         * auras for 60 s on their target, himself or another, Divine Protection none, and the cast checks refuse at the
         * companion aura. At the W1a master (the old precasts) the companion aura is never placed and Divine
         * Protection places Forbearance: `shield=yes/no@60000/-1,again=target-aurastate,hand=yes/no@60000/-1,
         * lohAtFriend=none,lohSelf=yes/no,lohOther=no/no,protection=yes/no,wrath=held,reckoning=taken` (BUG). The
         * second Divine Shield is refused there too, by Forbearance's own mechanic immunity (the check of a positive
         * spell at a unit immune to its mechanic), with that check's result; Lay on Hands at the friend is accepted.
         */
        class PaladinForbearance : public PaladinProofScenario
        {
        public:
            PaladinForbearance() : PaladinProofScenario("paladin-forbearance", 2030, "forbearance") {}

        protected:
            std::vector<uint32> KitSpells() const override
            {
                return { kDivineShield, kHandOfProtection, kLayOnHands, kDivineProtection, kAvengingWrath,
                         kHandOfReckoning };
            }

            /// Lay on Hands heals (a unit at full health, so nothing).
            bool Heals() const override { return true; }

            void AfterStage(Player& /*p*/) override
            {
                m_friend = ObjectGuid();
                if (Player* mate = FriendCaster(CLASS_PALADIN, kFriendLevel))
                {
                    m_friend = mate->GetObjectGuid();
                }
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

            std::vector<SpellPrint> Prints() const override { return ForbearancePrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    // every roll of the act was made by its read: what is left armed is dropped
                    DropForced();
                    if (k == kSteps - 1 && p)
                    {
                        GroupBreak(*p);
                    }
                    return;
                }
                if (!p || !camel)
                {
                    return;
                }
                Player* mate = m_friend ? sPlayerRegistry.Find(m_friend) : NULL;
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["friend"] = mate ? 1 : 0;
                if (!mate)
                {
                    return;
                }
                switch (k)
                {
                    case kShieldStep:
                    case kAgainStep:
                        reads["cast"] = Cast(k, *p, kDivineShield, *p);
                        ReadHolders(reads, "him", p);
                        reads["own"] = p->Auras().HasAura(kDivineShield) ? 1 : 0;
                        break;
                    case kHandStep:
                        p->Auras().RemoveAurasDueToSpell(kDivineShield);
                        reads["cast"] = Cast(k, *p, kHandOfProtection, *mate);
                        ReadHolders(reads, "friend", mate);
                        reads["own"] = mate->Auras().HasAura(kHandOfProtection) ? 1 : 0;
                        break;
                    case kLohAtFriendStep:
                        reads["cast"] = Cast(k, *p, kLayOnHands, *mate);
                        ReadHolders(reads, "friend", mate);
                        break;
                    case kLohSelfStep:
                        Expire(*p, *mate);
                        reads["cast"] = Cast(k, *p, kLayOnHands, *p);
                        ReadHolders(reads, "him", p);
                        break;
                    case kLohOtherStep:
                        Expire(*p, *mate);
                        reads["cast"] = Cast(k, *p, kLayOnHands, *mate);
                        ReadHolders(reads, "friend", mate);
                        break;
                    case kProtectionStep:
                        Expire(*p, *mate);
                        reads["cast"] = Cast(k, *p, kDivineProtection, *p);
                        ReadHolders(reads, "him", p);
                        break;
                    case kWrathStep:
                        Expire(*p, *mate);
                        p->Auras().RemoveAurasDueToSpell(kDivineProtection);
                        reads["cast"] = Cast(k, *p, kAvengingWrath, *p);
                        reads["wrath"] = p->Auras().HasAura(kAvengingWrath) ? 1 : 0;
                        break;
                    default:
                        // Hand of Reckoning's hit roll is a melee-class one: a plain hit armed for it
                        ForceCleanHit(*p);
                        reads["cast"] = Cast(k, *p, kHandOfReckoning, *camel);
                        break;
                }
                m_rec.Note("step " + U(k + 1) + ": the cast " +
                           (reads["cast"] ? "was taken" : "was refused by the spellbook") +
                           "; his Forbearance and companion aura " + Word(p->Auras().HasAura(kForbearance)) + "/" +
                           Word(p->Auras().HasAura(kMarker)) + ", the friend's " + Word(mate->Auras().HasAura(kForbearance)) + "/" +
                           Word(mate->Auras().HasAura(kMarker)));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (Kept(st, kShieldStep, "friend") != 1)
                {
                    return "INVALID(the friend was not staged)";
                }
                // every cast must have been taken by the spellbook, and each a step wants to land must not be refused
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    if (Kept(st, k, "cast") != 1)
                    {
                        return "INVALID(the spellbook refused the cast of step " + U(k + 1) + ")";
                    }
                }
                int32 const wanted[] = { CastFailedResult(kShieldStep, kDivineShield),
                                         CastFailedResult(kHandStep, kHandOfProtection),
                                         CastFailedResult(kLohSelfStep, kLayOnHands),
                                         CastFailedResult(kLohOtherStep, kLayOnHands),
                                         CastFailedResult(kProtectionStep, kDivineProtection),
                                         CastFailedResult(kWrathStep, kAvengingWrath),
                                         CastFailedResult(kReckoningStep, kHandOfReckoning) };
                for (int32 refusal : wanted)
                {
                    if (refusal != -1)
                    {
                        return "INVALID(a cast the line needs was refused: " + RefusalName(refusal) + ")";
                    }
                }
                std::string const value =
                    "shield=" + Both(st, kShieldStep, "him", true) +
                    ",again=" + RefusalName(CastFailedResult(kAgainStep, kDivineShield)) +
                    ",hand=" + Both(st, kHandStep, "friend", true) +
                    ",lohAtFriend=" + RefusalName(CastFailedResult(kLohAtFriendStep, kLayOnHands)) +
                    ",lohSelf=" + Both(st, kLohSelfStep, "him", false) +
                    ",lohOther=" + Both(st, kLohOtherStep, "friend", false) +
                    ",protection=" + Both(st, kProtectionStep, "him", false) +
                    ",wrath=" + (Kept(st, kWrathStep, "wrath") == 1 ? "held" : "none") +
                    ",reckoning=" + (CastFailedResult(kReckoningStep, kHandOfReckoning) == -1 ? "taken" : "refused");
                // Forbearance lands before the spell's own aura (the pre-hit moment): Divine Shield's immunity and Hand
                // of Protection's must still land on the unit after it
                bool const ownHeld = Kept(st, kShieldStep, "own") == 1 && Kept(st, kHandStep, "own") == 1;
                bool const ok = value == kWanted && ownHeld;
                std::string const detail =
                    "Divine Shield, Hand of Protection and Lay on Hands place Forbearance and the companion aura on "
                    "their target for 60 s (the maximum duration of each holder), himself or a friend; Divine "
                    "Protection, Avenging Wrath and Hand of Reckoning place none; a second Divine Shield and a Lay on "
                    "Hands at a unit that holds the companion aura are refused with the caster aura state result; "
                    "Divine Shield's and Hand of Protection's own auras held after Forbearance: " + std::string(Word(ownHeld));
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The cast of `spell` at `at` as the cast handler takes it, his mana full and the spell's cooldowns off
            /// first; 1 when the spellbook took it, 0 when it refused it.
            int64 Cast(uint32 k, Player& p, uint32 spell, Unit& at)
            {
                ReadyAgain(p, spell);
                SetMana(p, p.GetMaxPower(POWER_MANA));
                return CastAsHandler(&p, spell, &at, uint8(k + 1)) ? 1 : 0;
            }

            /// Whether `unit` holds Forbearance and the companion aura, and the maximum duration of each holder (-1 for
            /// a holder it does not hold), kept under `who` in the step's reads.
            static void ReadHolders(std::map<std::string, int64>& reads, std::string const& who, Unit* unit)
            {
                reads[who + ".f"] = unit && unit->Auras().HasAura(kForbearance) ? 1 : 0;
                reads[who + ".m"] = unit && unit->Auras().HasAura(kMarker) ? 1 : 0;
                reads[who + ".fMs"] = HolderDuration(unit, kForbearance);
                reads[who + ".mMs"] = HolderDuration(unit, kMarker);
            }

            /// What step `k` kept under `who` as `<f>/<m>`, with `@<fMs>/<mMs>` when `withTime`.
            static std::string Both(St const& st, uint32 k, char const* who, bool withTime)
            {
                std::string const name = who;
                std::string text = std::string(Kept(st, k, (name + ".f").c_str()) == 1 ? "yes" : "no") + "/" +
                                   (Kept(st, k, (name + ".m").c_str()) == 1 ? "yes" : "no");
                if (withTime)
                {
                    text += "@" + std::to_string(Kept(st, k, (name + ".fMs").c_str())) + "/" +
                            std::to_string(Kept(st, k, (name + ".mMs").c_str()));
                }
                return text;
            }

            /// The holders expire: Forbearance, its companion aura, Divine Shield and Hand of Protection taken off him
            /// and the friend by call.
            static void Expire(Player& p, Player& mate)
            {
                for (Player* unit : { &p, &mate })
                {
                    for (uint32 spell : { kForbearance, kMarker, kDivineShield, kHandOfProtection })
                    {
                        unit->Auras().RemoveAurasDueToSpell(spell);
                    }
                }
            }

            static constexpr uint32 kDivineShield = 642;
            static constexpr uint32 kHandOfProtection = 1022;
            static constexpr uint32 kLayOnHands = 633;
            static constexpr uint32 kDivineProtection = 498;
            static constexpr uint32 kAvengingWrath = 31884;
            static constexpr uint32 kHandOfReckoning = 62124;
            static constexpr uint32 kForbearance = 25771;
            static constexpr uint32 kMarker = 61988;
            static constexpr uint32 kFriendLevel = 85;
            static constexpr uint32 kStepMs = 2500;
            static constexpr uint32 kShieldStep = 0;
            static constexpr uint32 kAgainStep = 1;
            static constexpr uint32 kHandStep = 2;
            static constexpr uint32 kLohAtFriendStep = 3;
            static constexpr uint32 kLohSelfStep = 4;
            static constexpr uint32 kLohOtherStep = 5;
            static constexpr uint32 kProtectionStep = 6;
            static constexpr uint32 kWrathStep = 7;
            static constexpr uint32 kReckoningStep = 8;
            static constexpr size_t kSteps = 9;

            /// The value the line reads at the head.
            static constexpr char const* kWanted =
                "shield=yes/yes@60000/60000,again=caster-aurastate,hand=yes/yes@60000/60000,"
                "lohAtFriend=caster-aurastate,lohSelf=yes/yes,lohOther=yes/yes,protection=no/no,wrath=held,"
                "reckoning=taken";

            ObjectGuid m_friend;
        };
    }

    void RegisterPaladinForbearanceScenarios(Runner& r)
    {
        r.Register(new PaladinForbearance());
    }
}
