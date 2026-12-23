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
 * @file ScenariosPaladinAuraKit.cpp
 * @brief The scenario of the paladin's five auras as a kit (2032): each aura entered alone with the overflow casts the
 * engine makes beside it, a second aura replacing his first, a friend paladin's other aura beside his, and the friend's
 * same aura standing as one holder.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /**
         * S2032 `paladin-aura-kit`: a level 85 human paladin with no talents, a friend (a paladin of level 85 in his
         * group) and the Camel three yards ahead. Four steps, each acting at its start:
         *  - 0 (1 s): each of the five auras entered alone (EnterAura: a triggered self-cast, his other auras and the
         *    overflow holders taken off first), its holder and the three overflow casts (63510, 63514, 63531) read in
         *    the act; then Devotion Aura and, with it held, Retribution Aura entered: the second replaces the first;
         *  - 1 (1.5 s): both paladins' auras taken off, the friend enters Devotion Aura and he Retribution Aura (the
         *    area auras reach the group at the next updates of the world);
         *  - 2 (1.5 s): each paladin's holders read (his own aura and the other's, by caster); both taken off, both
         *    paladins enter Devotion Aura;
         *  - 3 (0.5 s): the holders of Devotion Aura on each of the two read.
         * The overflow casts are the engine's placeholders of the talents that change an aura: 63510, 63514 and 63531
         * beside each aura, Retribution Aura included (the retail capture casts 63531 beside 7294 too).
         *
         * `auraKit`: `auras=<five>,replace=<old>/<new>,beside=<him>/<friend>,same=<him>/<friend>`: for each aura, in
         * the order Devotion, Retribution, Concentration, Resistance, Crusader, four letters (y or n): the aura held
         * and the three overflow holders held; `replace` the holders of Devotion and of Retribution after the second
         * was entered over the first (y or n each); `beside` whether each paladin holds his own aura and the other's
         * (y or n); `same` how many holders of Devotion Aura each of the two holds. OK at
         * `auras=yyyy/yyyy/yyyy/yyyy/yyyy,replace=n/y,beside=y/y,same=1/1`: one holder of each aura with its three
         * overflows, the second aura taking the first's place, two paladins' different auras standing side by side and
         * the same aura once.
         *
         * The record (the W1a top, world 22.16.045) reads `auras=yyyy/yyyn/yyyy/yyyy/yyyy,replace=n/y,beside=n/n,
         * same=1/1` (BUG); the W1 head lets the pair stand (Spells::PaladinSpellsStack, read by
         * SpellMgr::IsNoStackSpellDueToSpell before the icon rule) and reads `beside=y/y`. A tree that still casts no
         * 63531 beside Retribution Aura (the 3.3.5 rule, dropped with Communion's fix) reads
         * `auras=yyyy/yyyn/yyyy/yyyy/yyyy,replace=n/y,beside=y/y,same=1/1` (BUG on the second aura alone). The cause
         * of `beside=n/n` on the record: the friend's
         * Devotion Aura casts Retribution Aura Overflow (63531), a party area aura, beside itself (SpellAuras.cpp,
         * SpellAuraHolder::HandleSpellSpecificBoosts), and
         * SpellMgr::IsNoStackSpellDueToSpell takes 63531 and Retribution Aura (7294) for one stack by their shared icon
         * 555 (its generic icon rule; the paladin family's exemptions before it name the icons 291, 3028 and 1487, not
         * 555), so the overflow landing on him takes his Retribution Aura off (UnitAuras::RemoveNoStackAurasDueToAuraHolder)
         * before it reaches the friend; the other way round the same pair would take the friend's own overflow off.
         * Every other pair of the five auras and their overflows stands.
         */
        class PaladinAuraKit : public PaladinProofScenario
        {
        public:
            PaladinAuraKit() : PaladinProofScenario("paladin-aura-kit", 2032, "auraKit") {}

        protected:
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
                return { Wait(kSingleMs), Wait(kAreaMs), Wait(kAreaMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override { return PaladinPrints(); }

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
                    case kSingleStep:
                        ReadSingles(reads, *p);
                        ReadReplace(reads, *p);
                        break;
                    case kEnterStep:
                        ClearAuras(*p);
                        ClearAuras(*mate);
                        EnterAura(*mate, kDevotionAura);
                        EnterAura(*p, kRetributionAura);
                        break;
                    case kBesideStep:
                        reads["himBoth"] = BothHeld(*p, kRetributionAura, *mate, kDevotionAura) ? 1 : 0;
                        reads["friendBoth"] = BothHeld(*mate, kDevotionAura, *p, kRetributionAura) ? 1 : 0;
                        m_rec.Note("beside read: he holds Retribution Aura " + U(HoldersOf(*p, kRetributionAura)) +
                                   ", Devotion Aura " + U(HoldersOf(*p, kDevotionAura)) + " and Retribution Aura "
                                   "Overflow " + U(HoldersOf(*p, kRetributionOverflow)) + "; the friend holds Devotion "
                                   "Aura " + U(HoldersOf(*mate, kDevotionAura)) + ", Retribution Aura " +
                                   U(HoldersOf(*mate, kRetributionAura)) + " and Retribution Aura Overflow " +
                                   U(HoldersOf(*mate, kRetributionOverflow)));
                        ClearAuras(*p);
                        ClearAuras(*mate);
                        EnterAura(*p, kDevotionAura);
                        EnterAura(*mate, kDevotionAura);
                        break;
                    default:
                        reads["himCount"] = int64(HoldersOf(*p, kDevotionAura));
                        reads["friendCount"] = int64(HoldersOf(*mate, kDevotionAura));
                        break;
                }
                if (k != kSingleStep)
                {
                    m_rec.Note("step " + U(k + 1) + ": his holders of Devotion Aura " +
                               U(HoldersOf(*p, kDevotionAura)) + ", of Retribution Aura " +
                               U(HoldersOf(*p, kRetributionAura)) + "; the friend's " +
                               U(HoldersOf(*mate, kDevotionAura)) + ", " + U(HoldersOf(*mate, kRetributionAura)));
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
                if (Kept(st, kSingleStep, "friend") != 1)
                {
                    return "INVALID(the friend was not staged)";
                }
                std::string auras;
                for (uint32 i = 0; i < kAuraCount; ++i)
                {
                    std::string const key = "aura" + U(i);
                    auras += (i ? "/" : "") + std::string(Kept(st, kSingleStep, key.c_str()) == 1 ? "y" : "n");
                    for (uint32 o = 0; o < 3; ++o)
                    {
                        std::string const overflow = key + "." + U(o);
                        auras += Kept(st, kSingleStep, overflow.c_str()) == 1 ? "y" : "n";
                    }
                }
                std::string const value =
                    "auras=" + auras + ",replace=" + YesNo(Kept(st, kSingleStep, "oldHeld")) + "/" +
                    YesNo(Kept(st, kSingleStep, "newHeld")) + ",beside=" + YesNo(Kept(st, kBesideStep, "himBoth")) +
                    "/" + YesNo(Kept(st, kBesideStep, "friendBoth")) + ",same=" +
                    std::to_string(Kept(st, kSameStep, "himCount")) + "/" +
                    std::to_string(Kept(st, kSameStep, "friendCount"));
                bool const ok = value == kWanted;
                std::string const detail =
                    "each aura is held with the three overflow casts the engine makes beside it, a second aura takes "
                    "the first's place, a friend paladin's other aura stands beside his own and his same aura is one "
                    "holder";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// `y` for 1, else `n`.
            static std::string YesNo(int64 value) { return value == 1 ? "y" : "n"; }

            /// Whether `unit` holds his own `own` and the `other` aura of `caster`'s (a holder of it with that caster).
            static bool BothHeld(Unit const& unit, uint32 own, Unit const& caster, uint32 other)
            {
                return unit.Auras().HasAura(own) && unit.Auras().GetSpellAuraHolder(other, caster.GetObjectGuid()) != NULL;
            }

            /// How many holders of `spell` `unit` holds.
            static uint32 HoldersOf(Unit const& unit, uint32 spell)
            {
                uint32 count = 0;
                UnitAuras::SpellAuraHolderConstBounds const bounds = unit.Auras().GetSpellAuraHolderBounds(spell);
                for (UnitAuras::SpellAuraHolderMap::const_iterator i = bounds.first; i != bounds.second; ++i)
                {
                    ++count;
                }
                return count;
            }

            /// Every aura of the five and every overflow holder taken off `unit`.
            static void ClearAuras(Unit& unit)
            {
                for (uint32 aura : kAuras)
                {
                    unit.Auras().RemoveAurasDueToSpell(aura);
                }
                for (uint32 overflow : kAuraOverflows)
                {
                    unit.Auras().RemoveAurasDueToSpell(overflow);
                }
            }

            /// Each aura entered alone: whether it is held and the three overflow casts' holders, kept as
            /// `aura<i>` and `aura<i>.<n>`.
            void ReadSingles(std::map<std::string, int64>& reads, Player& p)
            {
                for (uint32 i = 0; i < kAuraCount; ++i)
                {
                    ClearAuras(p);
                    AuraRead const read = EnterAura(p, kAuras[i]);
                    std::string const key = "aura" + U(i);
                    reads[key] = read.held ? 1 : 0;
                    for (uint32 o = 0; o < 3; ++o)
                    {
                        reads[key + "." + U(o)] = read.overflow[o] ? 1 : 0;
                    }
                    m_rec.Note("aura " + U(kAuras[i]) + ": " + Word(read.held) + ", amount " +
                               U(uint32(read.amount)) + ", overflows " + Word(read.overflow[0]) + "/" +
                               Word(read.overflow[1]) + "/" + Word(read.overflow[2]));
                }
                ClearAuras(p);
            }

            /// Devotion Aura entered, then Retribution Aura over it: whether each is held afterwards.
            void ReadReplace(std::map<std::string, int64>& reads, Player& p)
            {
                EnterAura(p, kDevotionAura);
                EnterAura(p, kRetributionAura);
                reads["oldHeld"] = p.Auras().HasAura(kDevotionAura) ? 1 : 0;
                reads["newHeld"] = p.Auras().HasAura(kRetributionAura) ? 1 : 0;
                m_rec.Note(std::string("Retribution Aura entered over Devotion Aura: Devotion Aura ") +
                           (reads["oldHeld"] ? "held" : "gone") + ", Retribution Aura " +
                           (reads["newHeld"] ? "held" : "not held"));
                ClearAuras(p);
            }

            static constexpr uint32 kAuraCount = 5;
            /// Devotion, Retribution, Concentration, Resistance and Crusader.
            static constexpr uint32 kAuras[kAuraCount] =
            {
                kDevotionAura, kRetributionAura, kConcentrationAura, kResistanceAura, kCrusaderAura
            };
            /// Retribution Aura Overflow: the placeholder cast beside every paladin aura.
            static constexpr uint32 kRetributionOverflow = 63531;
            static constexpr uint32 kFriendLevel = 85;
            static constexpr uint32 kSingleMs = 1000;
            static constexpr uint32 kAreaMs = 1500;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kSingleStep = 0;
            static constexpr uint32 kEnterStep = 1;
            static constexpr uint32 kBesideStep = 2;
            static constexpr uint32 kSameStep = 3;
            static constexpr size_t kSteps = 4;

            /// The value the line reads once the paladin's auras stand side by side (see the class comment).
            static constexpr char const* kWanted =
                "auras=yyyy/yyyy/yyyy/yyyy/yyyy,replace=n/y,beside=y/y,same=1/1";

            ObjectGuid m_friend;
        };
    }

    void RegisterPaladinAuraKitScenarios(Runner& r)
    {
        r.Register(new PaladinAuraKit());
    }
}
