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
#include "combat/DamageInfo.h"

#include <string>
#include <vector>

/**
 * @file ScenariosPaladinFixture.cpp
 * @brief The scenario of the staged paladin (2000): the fixture's self-test of the seals, the auras, the Holy Power,
 * the gear, the forced outcomes and the friend.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what the scenario reads or may reach beyond the base prints (PaladinPrints: the seals,
        /// the auras and what they trigger): Judgement (20271) and the three it casts (Judgement of Truth 31804,
        /// of Justice and Insight 54158, of Righteousness 20187), and Crusader Strike (35395), as prints.py writes
        /// them from the client data.
        std::vector<SpellPrint> const& FixturePrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
            {
// 20271: 26 fields, fnv cea984e9
{ 20271, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 31804: 26 fields, fnv f546586c
{ 31804, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1046764061 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 54158: 26 fields, fnv 78e37b50
{ 54158, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1048576000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 20187: 49 fields, fnv 9cdb474d
{ 20187, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1050924810 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 108 }, { "eff2.EffectBonusCoefficient", 1030590824 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1099956224 }, { "eff2.EffectIndex", 2 } } },
// 35395: 72 fields, fnv 0a1bc219
{ 35395, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 135 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 30 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 9 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
            });
            return prints;
        }

        /**
         * S2000 `paladin-fixture`: the self-test of the staged paladin: a level 85 human paladin with no talents and a
         * Camel three yards ahead. Two steps; the first acts (at 0.3 s), the second reads (and ends his group), each
         * roll and call made at the engine's own function and read from what it returned:
         *  - each seal entered one at a time (EnterSeal: Truth 31801, Righteousness 20154, Justice 20164, Insight
         *    20165; the others taken off first, so no seal is judged against another: that is S1 of the seals' PR), its
         *    holder read back with HasAura, and taken off again;
         *  - each aura entered (EnterAura: Devotion 465, Retribution 7294, Concentration 19746, Resistance 19891,
         *    Crusader 32223; the others and the overflow holders taken off first), its holder read back, with its
         *    amount and the three overflow casts (63510, 63514, 63531: the engine casts them at the paladin beside an
         *    aura of his own) printed in the detail, and taken off again;
         *  - his Holy Power set to 0, 1, 2 and 3 (SetHolyPower) and read back (HolyPower), then set to 5 and read back
         *    as the bar's maximum;
         *  - each gear set (a two-hander of 3.6 s, a one-hander and a shield of 2.6 s, nothing in his hands) with the
         *    swing delay of his main hand read back (Unit::GetAttackTime, the unhasted base);
         *  - his white swing at the Camel (UnitCombat::CalculateMeleeDamage, whose outcome is
         *    UnitCombat::RollMeleeOutcomeAgainst's) forced miss, dodge, parry, crit and hit, in that order, Crusader
         *    Strike's hit roll (UnitCombat::MeleeSpellHitResult) forced dodge and parry and its crit roll
         *    (UnitCombat::IsSpellCrit) forced crit, and the magic hit roll (UnitCombat::MagicSpellHitResult) of Seal of
         *    Justice's stun, a holy magic spell (20170), forced miss;
         *  - after each of those nine uses, the same roll once more with nothing armed: the log shows the seam asked
         *    and answered none, and nothing is left armed;
         *  - a friend (FriendCaster: a paladin at level 85 with that level's stats) in his group, read at the second
         *    step as the group's members and the friend's level, and the group ended there (GroupBreak).
         *
         * `fixture`:
         * `seals=<held>/4,auras=<held>/5,hp=0/1/2/3,gear=3600/2600/2000,white=<five>,special=<three>,magic=<one>,
         * cleared=<cleared uses>/<uses>,friend=<members>@<level>`. OK at
         * `seals=4/4,auras=5/5,hp=0/1/2/3,gear=3600/2600/2000,
         * white=miss/dodge/parry/crit/hit,special=dodge/parry/crit,magic=miss,cleared=9/9,friend=2@85`: every seal and
         * aura enters and is held, the bar holds 0 to 3, each gear set has its delay, every forced outcome is the
         * engine's outcome, each used once and cleared by the roll after it, and the friend stands in his group at
         * level 85. The line reads OK on both trees (the amounts and the overflow casts the aura entries print are in
         * the detail, which a change of the aura amounts' rounding moves, not the value).
         */
        class PaladinFixture : public PaladinProofScenario
        {
        public:
            PaladinFixture() : PaladinProofScenario("paladin-fixture", 2000, "fixture") {}

        protected:
            /// Crusader Strike (35395): the spell whose rolls the scenario forces. It is not cast.
            std::vector<uint32> KitSpells() const override { return { kCrusaderStrike }; }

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
                return { Wait(kActMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override { return FixturePrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p || !camel)
                {
                    return;
                }
                if (k == kActStep)
                {
                    m_ran = true;
                    ReadSeals(*p);
                    ReadAuras(*p);
                    ReadHolyPower(*p);
                    ReadGear(*p);
                    ReadRolls(*p, *camel);
                    m_rec.Note("seals " + m_seals + "; auras " + m_auras + "; Holy Power " + m_hp + "; gear " + m_gear +
                               "; white " + m_white + "; special " + m_special + "; magic " + m_magic + "; uses " +
                               std::to_string(m_uses) + ", cleared " + std::to_string(m_cleared));
                    return;
                }
                Player* mate = sPlayerRegistry.Find(m_friend);
                m_members = PartyMembers(*p);
                m_friendLevel = mate ? mate->getLevel() : 0;
                GroupBreak(*p);
                m_rec.Note("his group held " + U(m_members) + " members, the friend at level " + U(m_friendLevel));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || !m_ran)
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                if (m_gearSets != 3)
                {
                    return "INVALID(his gear did not all hold in his hands; the gear notes name what he holds)";
                }
                std::string const value = "seals=" + std::to_string(m_sealsHeld) + "/4,auras=" + std::to_string(m_aurasHeld) +
                                          "/5,hp=" + m_hp + ",gear=" + m_gear + ",white=" + m_white + ",special=" + m_special +
                                          ",magic=" + m_magic + ",cleared=" + std::to_string(m_cleared) + "/" +
                                          std::to_string(m_uses) + ",friend=" + std::to_string(m_members) + "@" +
                                          std::to_string(m_friendLevel);
                bool const ok = m_sealsHeld == 4 && m_aurasHeld == 5 && m_hp == "0/1/2/3" && m_capped == kMaxHolyPower &&
                                m_gear == "3600/2600/2000" && m_white == "miss/dodge/parry/crit/hit" &&
                                m_special == "dodge/parry/crit" && m_magic == "miss" && m_uses == kUses &&
                                m_cleared == kUses && m_members == 2 && m_friendLevel == kFriendLevel;
                std::string const detail =
                    "each seal and aura enters by its own spell and is read back with HasAura; " + m_auraDetail +
                    "; the bar holds 0 to 3 and a set of 5 reads " + std::to_string(m_capped) + "; every forced outcome is the "
                    "engine's own, used once and cleared by the roll after it; his group held " + std::to_string(m_members) +
                    " members";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// Takes every seal, every aura and every overflow holder off him.
            void ClearHolders(Player& p)
            {
                for (uint32 seal : { kSealOfTruth, kSealOfRighteousness, kSealOfJustice, kSealOfInsight })
                {
                    p.Auras().RemoveAurasDueToSpell(seal);
                }
                for (uint32 aura : { kDevotionAura, kRetributionAura, kConcentrationAura, kResistanceAura, kCrusaderAura })
                {
                    p.Auras().RemoveAurasDueToSpell(aura);
                }
                for (uint32 overflow : kAuraOverflows)
                {
                    p.Auras().RemoveAurasDueToSpell(overflow);
                }
            }

            /// Each seal entered alone, read back, and taken off.
            void ReadSeals(Player& p)
            {
                ClearHolders(p);
                for (uint32 seal : { kSealOfTruth, kSealOfRighteousness, kSealOfJustice, kSealOfInsight })
                {
                    bool const held = EnterSeal(p, seal);
                    m_sealsHeld += held ? 1 : 0;
                    m_seals += (m_seals.empty() ? "" : "/") + U(seal) + (held ? ":held" : ":not-held");
                    ClearHolders(p);
                }
            }

            /// Each aura entered alone, its holder, amount and overflow casts read back, and taken off.
            void ReadAuras(Player& p)
            {
                ClearHolders(p);
                for (uint32 aura : { kDevotionAura, kRetributionAura, kConcentrationAura, kResistanceAura, kCrusaderAura })
                {
                    AuraRead const read = EnterAura(p, aura);
                    m_aurasHeld += read.held ? 1 : 0;
                    m_auras += (m_auras.empty() ? "" : "/") + U(aura) + (read.held ? ":held" : ":not-held");
                    m_auraDetail += (m_auraDetail.empty() ? "" : "; ") + std::string("aura ") + U(aura) + " amount " +
                                    std::to_string(read.amount) + ", overflows " + Word(read.overflow[0]) + "/" +
                                    Word(read.overflow[1]) + "/" + Word(read.overflow[2]);
                    ClearHolders(p);
                }
            }

            /// His Holy Power set to 0 to 3 and read back, then set past the bar.
            void ReadHolyPower(Player& p)
            {
                for (uint32 set = 0; set <= kMaxHolyPower; ++set)
                {
                    m_hp += (m_hp.empty() ? "" : "/") + U(SetHolyPower(p, set));
                }
                m_capped = SetHolyPower(p, kBeyondTheBar);
                SetHolyPower(p, 0);
            }

            /// Each gear set equipped and the delay of his main hand read back: the two-hander, the one-hander and a
            /// shield, nothing in his hands.
            void ReadGear(Player& p)
            {
                if (GiveTwoHander(p))
                {
                    ++m_gearSets;
                }
                m_gear = U(p.GetAttackTime(BASE_ATTACK));
                if (GiveOneHandAndShield(p))
                {
                    ++m_gearSets;
                }
                m_gear += "/" + U(p.GetAttackTime(BASE_ATTACK));
                if (GiveUnarmed(p))
                {
                    ++m_gearSets;
                }
                m_gear += "/" + U(p.GetAttackTime(BASE_ATTACK));
            }

            /// The forced rolls: five white swings of his, three of Crusader Strike's rolls and the magic hit roll
            /// of Seal of Justice's stun.
            void ReadRolls(Player& p, Creature& camel)
            {
                Combat::ForcedOutcome const whiteForced[] = { Combat::ForcedOutcome::Miss, Combat::ForcedOutcome::Dodge,
                                                              Combat::ForcedOutcome::Parry, Combat::ForcedOutcome::Crit,
                                                              Combat::ForcedOutcome::Hit };
                for (Combat::ForcedOutcome forced : whiteForced)
                {
                    m_white += (m_white.empty() ? "" : "/") + std::string(Swing(p, camel, forced));
                }
                if (SpellEntry const* strike = sSpellStore.LookupEntry(kCrusaderStrike))
                {
                    Combat::ForcedOutcome const specialForced[] = { Combat::ForcedOutcome::Dodge, Combat::ForcedOutcome::Parry,
                                                                    Combat::ForcedOutcome::Crit };
                    for (Combat::ForcedOutcome forced : specialForced)
                    {
                        m_special += (m_special.empty() ? "" : "/") + std::string(Special(p, camel, *strike, forced));
                    }
                }
                if (SpellEntry const* stun = sSpellStore.LookupEntry(kSealOfJusticeStun))
                {
                    m_magic = Magic(p, camel, *stun, Combat::ForcedOutcome::Miss);
                }
            }

            /// A white swing of `p` at `camel` with `forced` armed, then one with nothing armed: the first's
            /// outcome as the engine answered it. The log must show the first answered as armed, the second
            /// asked and not answered.
            char const* Swing(Player& p, Creature& camel, Combat::ForcedOutcome forced)
            {
                size_t const before = ForcedOutcomes::LogSize();
                Force(p, Combat::ForcedRoll::WhiteSwing, forced);
                CalcDamageInfo first;
                p.Combat().CalculateMeleeDamage(&camel, &first, BASE_ATTACK);
                CalcDamageInfo second;
                p.Combat().CalculateMeleeDamage(&camel, &second, BASE_ATTACK);
                Settle(before, forced);
                return SwingName(first.hitOutCome);
            }

            /// A special attack of `p` at `camel` with `forced` armed on the roll that decides it (the hit
            /// result for a dodge or parry, the crit roll for a crit), then the same roll with nothing armed:
            /// the first's result as the engine answered it, as a word. The log must show the first answered
            /// as armed, the second asked and not answered.
            char const* Special(Player& p, Creature& camel, SpellEntry const& spell, Combat::ForcedOutcome forced)
            {
                size_t const before = ForcedOutcomes::LogSize();
                char const* word = "?";
                if (forced == Combat::ForcedOutcome::Crit)
                {
                    Force(p, Combat::ForcedRoll::SpecialCrit, forced);
                    bool const first = p.Combat().IsSpellCrit(&camel, &spell, SPELL_SCHOOL_MASK_NORMAL, BASE_ATTACK, SPELL_DIRECT_DAMAGE);
                    p.Combat().IsSpellCrit(&camel, &spell, SPELL_SCHOOL_MASK_NORMAL, BASE_ATTACK, SPELL_DIRECT_DAMAGE);
                    word = first ? "crit" : "none";
                }
                else
                {
                    Force(p, Combat::ForcedRoll::SpecialHit, forced);
                    SpellMissInfo const first = p.Combat().MeleeSpellHitResult(&camel, &spell);
                    p.Combat().MeleeSpellHitResult(&camel, &spell);
                    word = MissName(first);
                }
                Settle(before, forced);
                return word;
            }

            /// A holy magic spell's hit roll of `p` at `camel` with `forced` armed (a Miss), then the same roll with
            /// nothing armed: the first's result as the engine answered it, as a word.
            std::string Magic(Player& p, Creature& camel, SpellEntry const& spell, Combat::ForcedOutcome forced)
            {
                size_t const before = ForcedOutcomes::LogSize();
                Force(p, Combat::ForcedRoll::MagicHit, forced);
                SpellMissInfo const first = p.Combat().MagicSpellHitResult(&camel, &spell);
                p.Combat().MagicSpellHitResult(&camel, &spell);
                Settle(before, forced);
                return MissName(first);
            }

            /// Counts one use, and one cleared use when the two asks since `before` were as the swing or roll wanted.
            void Settle(size_t before, Combat::ForcedOutcome forced)
            {
                std::vector<ForcedOutcomes::Asked> const asks = ForcedOutcomes::LogFrom(before);
                ++m_uses;
                if (asks.size() == 2 && asks[0].answered && asks[0].outcome == forced && !asks[1].answered &&
                    ForcedOutcomes::Pending() == 0)
                {
                    ++m_cleared;
                }
            }

            static constexpr uint32 kCrusaderStrike = 35395;
            static constexpr uint32 kSealOfJusticeStun = 20170;
            static constexpr uint32 kFriendLevel = 85;
            static constexpr uint32 kBeyondTheBar = 5;
            static constexpr uint32 kActMs = 1500;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kActStep = 0;
            static constexpr size_t kSteps = 2;
            /// five white swings, three of Crusader Strike's rolls and one magic hit roll
            static constexpr uint32 kUses = 9;

            ObjectGuid m_friend;
            bool m_ran = false;
            uint32 m_sealsHeld = 0;
            uint32 m_aurasHeld = 0;
            uint32 m_gearSets = 0;
            uint32 m_capped = 0;
            uint32 m_uses = 0;
            uint32 m_cleared = 0;
            uint32 m_members = 0;
            uint32 m_friendLevel = 0;
            std::string m_seals;
            std::string m_auras;
            std::string m_auraDetail;
            std::string m_hp;
            std::string m_gear;
            std::string m_white;
            std::string m_special;
            std::string m_magic = "none";
        };
    }

    void RegisterPaladinFixtureScenarios(Runner& r)
    {
        r.Register(new PaladinFixture());
    }
}
