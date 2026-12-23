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
#include "data/dbc/DBCStores.h"
#include "entities/player/PlayerRegistry.h"
#include "spells/SpellModMgr.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosPaladinDefensiveKit.cpp
 * @brief The scenario of the paladin's defensive spells as a kit (2065): Divine Protection with its glyph, Divine
 * Shield, Hand of Freedom, Hand of Protection, Cleanse with its glyph and Righteous Fury, with Redemption's value read
 * from the data alone. It proves what master does already, but for Redemption (see below).
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2065 casts or puts on units beyond the base prints (the seals, the auras
        /// and what they trigger): Divine Protection (498) with Glyph of Divine Protection (54924), Divine Shield (642)
        /// and Hand of Protection (1022) with Forbearance (25771) and its companion aura (61988), Hand of Freedom
        /// (1044), Cleanse (4987) with Glyph of Cleansing (54935) and the poison (744) and the disease (6278) put on
        /// the friend, Righteous Fury (25780) and Redemption (7328), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& DefensiveKitPrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
            {
// 498: 72 fields, fnv c1866d72
{ 498, { { "eff0.present", 1 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 87 }, { "eff1.EffectBasePoints", -20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 87 }, { "eff2.EffectBasePoints", -20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 126 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 54924: 49 fields, fnv 470c773c
{ 54924, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 12 }, { "eff0.EffectSpellClassMask.Flags2", 256 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 23 }, { "eff1.EffectSpellClassMask.Flags2", 256 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 642: 72 fields, fnv 4b59fac0
{ 642, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 39 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 39 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 126 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 1022: 49 fields, fnv c60df797
{ 1022, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 39 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 57 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 57 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 25771: 26 fields, fnv 997a9aaa
{ 25771, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 25 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 61988: the companion aura is a server spell (spell_template, Rel22_16_045_Paladin_Class_Rows), which the client data
// lacks, so prints.py writes no effect for it. Its one effect is an aura (6) of the dummy kind (4) at the target kind
// 25, as the row's columns hold it. The entry is on several lines: reach_check.py reads the client data's shape and
// compares only a one-line entry.
{ 61988,
    { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.ImplicitTarget_0", 25 },
      { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1044: 49 fields, fnv 77cb6288
{ 1044, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 11 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 4987: 72 fields, fnv 77a04fe8
{ 4987, { { "eff0.present", 1 }, { "eff0.Effect", 38 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 4 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 38 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 3 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 38 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 1 }, { "eff2.ImplicitTarget_0", 21 }, { "eff2.EffectIndex", 2 } } },
// 54935: 26 fields, fnv c195b169
{ 54935, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 4096 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 744: 26 fields, fnv fa674942
{ 744, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectBonusCoefficient", 1036831949 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 6278: 26 fields, fnv d1add945
{ 6278, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 5000 }, { "eff0.EffectBasePoints", 7 }, { "eff0.EffectBonusCoefficient", 1036831949 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 25780: 49 fields, fnv c044c337
{ 25780, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 10 }, { "eff0.EffectBasePoints", 400 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 87 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 7328: 26 fields, fnv 1528c8db
{ 7328, { { "eff0.present", 1 }, { "eff0.Effect", 18 }, { "eff0.EffectBasePoints", 35 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S2065 `paladin-defensive-kit`: a level 85 human paladin with no talents, taught Divine Protection (498),
         * Divine Shield (642), Hand of Freedom (1044), Hand of Protection (1022), Cleanse (4987) and Righteous Fury
         * (25780), a friend (a priest of level 85 in his group) and the Camel three yards ahead. Eight steps 2.5 s
         * apart, each acting at its start with his mana full and the cooldowns of the spell it casts taken off first
         * (each cast is made as the cast handler makes it, CastAsHandler); every read is made in the act:
         *  - 0: Divine Protection at himself: the amounts of its two damage-taken effects; then its holder off him,
         *    Glyph of Divine Protection (54924) put on him by call and the spell cast again: the two amounts;
         *  - 1: Divine Shield at himself: its damage-done effect's amount and whether he is immune to physical and to
         *    magic damage; its holder, Forbearance and the companion aura off him afterwards;
         *  - 2: Hand of Freedom at the friend: the holder's maximum duration and the effects it holds;
         *  - 3: Hand of Protection at the friend: the holder's maximum duration, whether he is immune to physical
         *    damage and pacified; the holder, Forbearance and the companion aura off him afterwards;
         *  - 4: the poison 744 and the disease 6278 put on the friend by call (the Camel's), Cleanse at him: whether
         *    each is gone, and Cleanse's cost as a percent of the cost without Glyph of Cleansing (54935, put on him by
         *    call) and with it;
         *  - 5: Righteous Fury at himself: the amount of its threat effect;
         *  - 6: Redemption's first effect value, read from the spell data: a data read, not a server proof (a
         *    resurrection needs a dead friend's acceptance, which no record has made), so no key of the line is judged
         *    OK from it;
         *  - 7: a last wait.
         *
         * `defensiveKit`:
         * `protection=<e1>/<e2>,glyphed=<e1>/<e2>,shield=<e0>/<physical>/<magic>,freedom=<ms>/<effects>,
         * hand=<ms>/<physical>/<pacified>,cleanse=<poison>/<disease>/<cost>/<glyphed cost>,fury=<amount>,
         * fury=<amount>,redemptionData=<value>` (one line). The first seven keys are judged; `redemptionData` is
         * printed after them and judged by nothing. OK at `protection=-20/-20,glyphed=0/-40,shield=-50/yes/yes,
         * freedom=6000/2,hand=10000/yes/yes,cleanse=gone/gone/100/80,fury=400,redemptionData=35`: the damage taken cut
         * 20 and 20 percent,
         * the glyph taking the physical cut off and giving the magic one 40; the immunities and the -50 percent damage
         * done of Divine Shield; the 6 s of Hand of Freedom and the 10 s of Hand of Protection with its pacify; a
         * poison and a disease removed by one Cleanse, 80 percent of the cost with the glyph; Righteous Fury's +400
         * percent threat. Redemption (U3) stays unproven by the server: its 35 percent is the data's. Master runs all
         * of it already: the line reads the same at the W1 master with world 22.16.046.
         */
        class PaladinDefensiveKit : public PaladinProofScenario
        {
        public:
            PaladinDefensiveKit() : PaladinProofScenario("paladin-defensive-kit", 2065, "defensiveKit") {}

        protected:
            std::vector<uint32> KitSpells() const override
            {
                return { kDivineProtection, kDivineShield, kHandOfFreedom, kHandOfProtection, kCleanse,
                         kRighteousFury };
            }

            /// The poison ticks on the friend.
            bool TakesDamage() const override { return true; }

            void AfterStage(Player& /*p*/) override
            {
                m_friend = ObjectGuid();
                if (Player* mate = FriendCaster(CLASS_PRIEST, kFriendLevel))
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

            std::vector<SpellPrint> Prints() const override { return DefensiveKitPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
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
                    case kProtectionStep:
                        Cast(k, *p, kDivineProtection, *p);
                        reads["e1"] = Amount(p, kDivineProtection, EFFECT_INDEX_1);
                        reads["e2"] = Amount(p, kDivineProtection, EFFECT_INDEX_2);
                        p->Auras().RemoveAurasDueToSpell(kDivineProtection);
                        PutAura(p, kGlyphOfDivineProtection, p);
                        Cast(k, *p, kDivineProtection, *p);
                        reads["glyph1"] = Amount(p, kDivineProtection, EFFECT_INDEX_1);
                        reads["glyph2"] = Amount(p, kDivineProtection, EFFECT_INDEX_2);
                        p->Auras().RemoveAurasDueToSpell(kDivineProtection);
                        m_rec.Note("Divine Protection: " + std::to_string(reads["e1"]) + "/" +
                            std::to_string(reads["e2"]) +
                                   ", with the glyph " + std::to_string(reads["glyph1"]) + "/" +
                                   std::to_string(reads["glyph2"]));
                        break;
                    case kShieldStep:
                        Cast(k, *p, kDivineShield, *p);
                        reads["held"] = Holds(p, kDivineShield);
                        reads["done"] = Amount(p, kDivineShield, EFFECT_INDEX_0);
                        reads["physical"] = p->Auras().IsImmunedToDamage(SPELL_SCHOOL_MASK_NORMAL) ? 1 : 0;
                        reads["magic"] = p->Auras().IsImmunedToDamage(SPELL_SCHOOL_MASK_MAGIC) ? 1 : 0;
                        TakeOff(*p, kDivineShield);
                        m_rec.Note("Divine Shield: damage done " + std::to_string(reads["done"]) +
                            ", immune to physical " +
                                   Word(reads["physical"] == 1) + " and to magic " + Word(reads["magic"] == 1));
                        break;
                    case kFreedomStep:
                        Cast(k, *p, kHandOfFreedom, *mate);
                        reads["held"] = Holds(mate, kHandOfFreedom);
                        reads["ms"] = int64(HolderDuration(mate, kHandOfFreedom));
                        reads["effects"] = Effects(mate, kHandOfFreedom);
                        m_rec.Note("Hand of Freedom: " + HolderOf(mate, kHandOfFreedom) + ", " +
                                   std::to_string(reads["effects"]) + " effects");
                        break;
                    case kHandStep:
                        Cast(k, *p, kHandOfProtection, *mate);
                        reads["held"] = Holds(mate, kHandOfProtection);
                        reads["ms"] = int64(HolderDuration(mate, kHandOfProtection));
                        reads["physical"] = mate->Auras().IsImmunedToDamage(SPELL_SCHOOL_MASK_NORMAL) ? 1 : 0;
                        reads["pacified"] = mate->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PACIFIED) ? 1 : 0;
                        TakeOff(*mate, kHandOfProtection);
                        m_rec.Note("Hand of Protection: " + std::to_string(reads["ms"]) + " ms, immune to physical " +
                                   Word(reads["physical"] == 1) + ", pacified " + Word(reads["pacified"] == 1));
                        break;
                    case kCleanseStep:
                        PutAura(mate, kPoison, camel);
                        PutAura(mate, kDisease, camel);
                        reads["before"] = Holds(mate, kPoison) + Holds(mate, kDisease);
                        reads["cost"] = Modified(*p, kCleanse, SPELLMOD_COST, 100);
                        Cast(k, *p, kCleanse, *mate);
                        reads["poison"] = Holds(mate, kPoison);
                        reads["disease"] = Holds(mate, kDisease);
                        PutAura(p, kGlyphOfCleansing, p);
                        reads["costGlyph"] = Modified(*p, kCleanse, SPELLMOD_COST, 100);
                        mate->Auras().RemoveAurasDueToSpell(kPoison);
                        mate->Auras().RemoveAurasDueToSpell(kDisease);
                        m_rec.Note("Cleanse at the friend with a poison and a disease: the poison " +
                                   std::string(reads["poison"] ? "stands" : "is gone") + ", the disease " +
                                   (reads["disease"] ? "stands" : "is gone") + "; its cost " +
                                       std::to_string(reads["cost"]) +
                                   " percent, with the glyph " + std::to_string(reads["costGlyph"]));
                        break;
                    case kFuryStep:
                        Cast(k, *p, kRighteousFury, *p);
                        reads["held"] = Holds(p, kRighteousFury);
                        reads["amount"] = Amount(p, kRighteousFury, EFFECT_INDEX_0);
                        p->Auras().RemoveAurasDueToSpell(kRighteousFury);
                        m_rec.Note("Righteous Fury: " + std::to_string(reads["amount"]) + " percent threat");
                        break;
                    case kRedemptionStep:
                        {
                            SpellEntry const* redemption = sSpellStore.LookupEntry(kRedemption);
                            reads["value"] = redemption ? int64(redemption->CalculateSimpleValue(EFFECT_INDEX_0)) : -1;
                            m_rec.Note("Redemption's first effect: " + std::to_string(reads["value"]) + " percent");
                        }
                        break;
                    default:
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (Kept(st, kProtectionStep, "friend") != 1)
                {
                    return "INVALID(the friend was not staged)";
                }
                for (uint32 k : { kProtectionStep, kShieldStep, kFreedomStep, kHandStep, kCleanseStep, kFuryStep })
                {
                    if (!CastsTaken(k))
                    {
                        return "INVALID(a cast of step " + U(k + 1) + " was refused)";
                    }
                }
                if (Kept(st, kCleanseStep, "before") != 2)
                {
                    return "INVALID(the poison and the disease were not both on the friend before Cleanse)";
                }
                std::string const value =
                    "protection=" + std::to_string(Kept(st, kProtectionStep, "e1")) + "/" +
                    std::to_string(Kept(st, kProtectionStep, "e2")) + ",glyphed=" +
                    std::to_string(Kept(st, kProtectionStep, "glyph1")) + "/" +
                    std::to_string(Kept(st, kProtectionStep, "glyph2")) + ",shield=" +
                    std::to_string(Kept(st, kShieldStep, "done")) + "/" +
                        Word(Kept(st, kShieldStep, "physical") == 1) + "/" +
                    Word(Kept(st, kShieldStep, "magic") == 1) + ",freedom=" +
                        std::to_string(Kept(st, kFreedomStep, "ms")) +
                    "/" + std::to_string(Kept(st, kFreedomStep, "effects")) + ",hand=" +
                    std::to_string(Kept(st, kHandStep, "ms")) + "/" + Word(Kept(st, kHandStep, "physical") == 1) + "/" +
                    Word(Kept(st, kHandStep, "pacified") == 1) + ",cleanse=" +
                    (Kept(st, kCleanseStep, "poison") == 0 ? "gone" : "stands") + "/" +
                    (Kept(st, kCleanseStep, "disease") == 0 ? "gone" : "stands") + "/" +
                    std::to_string(Kept(st, kCleanseStep, "cost")) + "/" +
                        std::to_string(Kept(st, kCleanseStep, "costGlyph")) +
                    ",fury=" + std::to_string(Kept(st, kFuryStep, "amount"));
                bool const ok = value == kWanted && Kept(st, kShieldStep, "held") == 1 &&
                                Kept(st, kFreedomStep, "held") == 1 && Kept(st, kHandStep, "held") == 1 &&
                                Kept(st, kFuryStep, "held") == 1;
                std::string const detail =
                    "Divine Protection cuts physical and magic damage taken by 20 percent each and, with its glyph, "
                    "none and 40 percent; Divine Shield makes him immune to physical and magic damage at -50 percent "
                    "damage done; Hand of Freedom lasts 6 s and Hand of Protection 10 s with immunity to physical "
                    "damage and a pacify; one Cleanse takes a poison and a disease off the friend and costs 80 "
                    "percent with its glyph; Righteous Fury adds 400 percent threat; Redemption's first effect holds "
                    "the printed value in the data alone (U3 is unproven by the server)";
                return value + ",redemptionData=" + std::to_string(Kept(st, kRedemptionStep, "value")) +
                       (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The cast of `spell` at `at` as the cast handler takes it, his mana full and the spell's cooldowns off
            /// first.
            void Cast(uint32 k, Player& p, uint32 spell, Unit& at)
            {
                ReadyAgain(p, spell);
                SetMana(p, p.GetMaxPower(POWER_MANA));
                CastAsHandler(&p, spell, &at, uint8(k + 1));
            }

            /// Whether step `k`'s casts were not refused (no SMSG_CAST_FAILED of any spell the step casts).
            bool CastsTaken(uint32 k) const
            {
                for (uint32 spell : { kDivineProtection, kDivineShield, kHandOfFreedom, kHandOfProtection, kCleanse,
                                      kRighteousFury })
                {
                    if (CastFailedResult(k, spell) != -1)
                    {
                        return false;
                    }
                }
                return true;
            }

            /// The amount of effect `eff` of `unit`'s holder of `spell`; 0 when it has none.
            static int64 Amount(Unit const* unit, uint32 spell, SpellEffectIndex eff)
            {
                SpellAuraHolder const* holder = unit ? unit->Auras().GetSpellAuraHolder(spell) : NULL;
                Aura const* aura = holder ? holder->GetAuraByEffectIndex(eff) : NULL;
                return aura ? int64(aura->GetModifier()->m_amount) : 0;
            }

            /// How many aura effects `unit`'s holder of `spell` holds.
            static int64 Effects(Unit const* unit, uint32 spell)
            {
                SpellAuraHolder const* holder = unit ? unit->Auras().GetSpellAuraHolder(spell) : NULL;
                int64 effects = 0;
                for (uint32 i = 0; holder && i < MAX_EFFECT_INDEX; ++i)
                {
                    effects += holder->GetAuraByEffectIndex(SpellEffectIndex(i)) ? 1 : 0;
                }
                return effects;
            }

            /// A spell modifier read: what his modifiers of `op` make of `value` for `spell`.
            static int64 Modified(Player& p, uint32 spell, SpellModOp op, int32 value)
            {
                if (SpellModMgr* mods = p.GetSpellMods())
                {
                    mods->ApplySpellMod(spell, op, value);
                }
                return int64(value);
            }

            /// `spell`'s holder, Forbearance and the companion aura off `unit`.
            static void TakeOff(Unit& unit, uint32 spell)
            {
                for (uint32 aura : { spell, kForbearance, kMarker })
                {
                    unit.Auras().RemoveAurasDueToSpell(aura);
                }
            }

            static constexpr uint32 kDivineProtection = 498;
            static constexpr uint32 kGlyphOfDivineProtection = 54924;
            static constexpr uint32 kDivineShield = 642;
            static constexpr uint32 kHandOfFreedom = 1044;
            static constexpr uint32 kHandOfProtection = 1022;
            static constexpr uint32 kForbearance = 25771;
            static constexpr uint32 kMarker = 61988;
            static constexpr uint32 kCleanse = 4987;
            static constexpr uint32 kGlyphOfCleansing = 54935;
            static constexpr uint32 kPoison = 744;
            static constexpr uint32 kDisease = 6278;
            static constexpr uint32 kRighteousFury = 25780;
            static constexpr uint32 kRedemption = 7328;
            static constexpr uint32 kFriendLevel = 85;
            static constexpr uint32 kStepMs = 2500;
            static constexpr uint32 kProtectionStep = 0;
            static constexpr uint32 kShieldStep = 1;
            static constexpr uint32 kFreedomStep = 2;
            static constexpr uint32 kHandStep = 3;
            static constexpr uint32 kCleanseStep = 4;
            static constexpr uint32 kFuryStep = 5;
            static constexpr uint32 kRedemptionStep = 6;
            static constexpr size_t kSteps = 8;

            /// The value the line reads on both trees.
            static constexpr char const* kWanted =
                "protection=-20/-20,glyphed=0/-40,shield=-50/yes/yes,freedom=6000/2,hand=10000/yes/yes,"
                "cleanse=gone/gone/100/80,fury=400";

            ObjectGuid m_friend;
        };
    }

    void RegisterPaladinDefensiveKitScenarios(Runner& r)
    {
        r.Register(new PaladinDefensiveKit());
    }
}
