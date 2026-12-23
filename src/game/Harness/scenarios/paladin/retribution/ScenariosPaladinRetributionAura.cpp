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

#include <cstdlib>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosPaladinRetributionAura.cpp
 * @brief The scenario of Retribution Aura's damage shield (2031): each hit on a unit that holds the aura deals the
 * aura's amount with its caster's spell power and damage done percents.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /**
         * S2031 `paladin-retribution-aura`: a level 85 human paladin with no talents and 2000 spell power, a friend (a
         * paladin of level 85 in his group) and the Camel three yards ahead. Five steps, the first 1.5 s long (the
         * aura's area update reaches the friend), the others 1 s:
         *  - 0: he enters Retribution Aura (EnterAura: a triggered self-cast);
         *  - 1: the Camel's white swing at him, forced to a plain hit: the damage his aura's shield deals the Camel
         *    (the Camel's health before the swing less its health after, in the same act, so no regeneration is read;
         *    the shield holder's partial-resist roll forced to a plain hit, so none of it is resisted, and the Camel
         *    holds no absorb);
         *  - 2: the same swing at the friend (his holder of the aura, the paladin its caster);
         *  - 3: 2000 more spell power put on him by call (Player::ApplySpellPowerBonus, as the stage puts its own),
         *    the swing at him again;
         *  - 4: the swing at the friend again.
         * Each swing's act also reads his Holy spell power (UnitCombat::SpellBaseDamageBonusDone, the benefit the
         * engine takes the aura's share of) and the aura's amount on the unit struck (the holder's first aura effect:
         * 121 at level 85, read as the holder holds it). The client's text of the aura (effect 0: base points 10,
         * scaled by 0.118 of the level, and the effect's coefficient 0.033) gives each hit
         * `(amount + int32(SP x 0.033)) x his Holy damage done percents` (the product of 1 + each percent of his
         * MOD_DAMAGE_PERCENT_DONE auras that name Holy; the attacker's taken step is not added, plan question 19); one
         * point either side is allowed for the float product the engine takes the share by.
         *
         * `retributionAura`: `hits=<four>,want=<four>,base=<n>,sp=<two>`: each hit read, each hit wanted, the amount
         * of the aura and the spell power before and after. OK when every hit is its wanted one (and each wanted is
         * more than the bare amount by at least 20, so that the bare amount never passes). At the W1a master the
         * shield deals its bare amount (121 each: BUG).
         */
        class PaladinRetributionAura : public PaladinProofScenario
        {
        public:
            PaladinRetributionAura() : PaladinProofScenario("paladin-retribution-aura", 2031, "retributionAura") {}

        protected:
            /// The Camel strikes him and the friend.
            bool TakesDamage() const override { return true; }

            int32 SpellPower() const override { return kSpellPower; }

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
                steps.push_back(Wait(kAuraMs));
                for (uint32 k = 1; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kSwingMs));
                }
                return steps;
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
                if (k == kAuraStep)
                {
                    AuraRead const read = EnterAura(*p, kRetributionAura);
                    reads["entered"] = read.held ? 1 : 0;
                    m_rec.Note(std::string("his Retribution Aura is ") + (read.held ? "held" : "not held") +
                               ", its amount " + U(uint32(read.amount)));
                    return;
                }
                if (!mate)
                {
                    return;
                }
                if (k == kMoreStep)
                {
                    p->ApplySpellPowerBonus(kMoreSpellPower, true);
                }
                Player* victim = (k == kHimStep || k == kMoreStep) ? p : mate;
                reads["held"] = victim->Auras().HasAura(kRetributionAura) ? 1 : 0;
                reads["amount"] = FirstAmount(*victim, kRetributionAura);
                reads["sp"] = int64(p->Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_HOLY));
                reads["done"] = int64(DonePercents(*p) * kDoneScale + 0.5f);
                reads["hit"] = ShieldHit(*camel, *victim);
                p->Combat().AttackStop();
                mate->Combat().AttackStop();
                m_rec.Note("step " + U(k + 1) + ": the Camel strikes " + (victim == p ? "him" : "the friend") +
                           ", the shield (amount " + std::to_string(reads["amount"]) + ", Holy spell power " +
                           std::to_string(reads["sp"]) + ") deals " + std::to_string(reads["hit"]));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (Kept(st, kAuraStep, "entered") != 1 || Kept(st, kAuraStep, "friend") != 1)
                {
                    return "INVALID(his Retribution Aura or the friend was not staged)";
                }
                std::string hits;
                std::string wants;
                bool ok = true;
                for (uint32 k = kHimStep; k < kSteps; ++k)
                {
                    if (Kept(st, k, "held") != 1)
                    {
                        return "INVALID(the unit struck at step " + U(k + 1) + " did not hold the aura)";
                    }
                    int64 const hit = Kept(st, k, "hit");
                    if (hit <= 0)
                    {
                        return "INVALID(the shield dealt nothing at step " + U(k + 1) + ")";
                    }
                    int64 const base = Kept(st, k, "amount");
                    int64 const want = Wanted(base, Kept(st, k, "sp"), Kept(st, k, "done"));
                    hits += (hits.empty() ? "" : "/") + std::to_string(hit);
                    wants += (wants.empty() ? "" : "/") + std::to_string(want);
                    ok = ok && std::llabs(hit - want) <= 1 && want >= base + kShareAtLeast;
                }
                std::string const value = "hits=" + hits + ",want=" + wants + ",base=" +
                                          std::to_string(Kept(st, kHimStep, "amount")) + ",sp=" +
                                          std::to_string(Kept(st, kHimStep, "sp")) + "/" +
                                          std::to_string(Kept(st, kMoreStep, "sp"));
                std::string const detail =
                    "each hit on a unit that holds Retribution Aura deals the aura's amount and 0.033 of its caster's "
                    "Holy spell power, times his Holy damage done percents, at the spell power he holds at the hit "
                    "(the aura's text: effect 0's coefficient); the attacker's taken modifiers are not added";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// One white swing of `camel` at `victim`, forced to a plain hit, the partial-resist roll of the shield's
            /// holder (`victim`, the shield's roller) forced to a plain hit, and what the shield dealt the Camel: its
            /// health before the swing less its health after (no update runs between the two reads).
            static int64 ShieldHit(Creature& camel, Player& victim)
            {
                Force(camel, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Hit);
                Force(victim, Combat::ForcedRoll::PartialResist, Combat::ForcedOutcome::Hit);
                int64 const before = int64(camel.GetHealth());
                camel.Combat().AttackerStateUpdate(&victim);
                return before - int64(camel.GetHealth());
            }

            /// The product of 1 + each percent of the MOD_DAMAGE_PERCENT_DONE auras of `p` that name Holy and need no
            /// item (the staged paladin holds only those of his aura's own effect, 0 percent).
            static float DonePercents(Player const& p)
            {
                float done = 1.0f;
                UnitAuras::AuraList const& percents = p.Auras().GetAurasByType(SPELL_AURA_MOD_DAMAGE_PERCENT_DONE);
                for (UnitAuras::AuraList::const_iterator i = percents.begin(); i != percents.end(); ++i)
                {
                    SpellEquippedItemsEntry const* equip = (*i)->GetSpellProto()->GetSpellEquippedItems();
                    if (((*i)->GetModifier()->m_miscvalue & SPELL_SCHOOL_MASK_HOLY) &&
                        (!equip || (equip->EquippedItemClass == -1 && equip->EquippedItemInvTypes == 0)))
                    {
                        done *= ((*i)->GetModifier()->m_amount + 100.0f) / 100.0f;
                    }
                }
                return done;
            }

            /// The hit the aura's text gives: `amount` and `int32(spellPower x 0.033)` times the done percents (kept as
            /// parts of kDoneScale), the whole number below.
            static int64 Wanted(int64 amount, int64 spellPower, int64 done)
            {
                int32 const share = int32(float(spellPower) * kCoefficient);
                return int64(uint32(float(int32(amount) + share) * (float(done) / kDoneScale)));
            }

            static constexpr uint32 kFriendLevel = 85;
            /// The spell power the stage gives him and the spell power put on him after the second swing.
            static constexpr int32 kSpellPower = 2000;
            static constexpr int32 kMoreSpellPower = 2000;
            /// The share of his spell power each hit takes: effect 0 of 7294's bonus coefficient.
            static constexpr float kCoefficient = 0.033f;
            /// The parts a done percent product is kept in.
            static constexpr float kDoneScale = 1000000.0f;
            /// A wanted hit is above the bare amount by at least this much, or the line cannot tell the shield's bonus.
            static constexpr int64 kShareAtLeast = 20;
            static constexpr uint32 kAuraMs = 1500;
            static constexpr uint32 kSwingMs = 1000;
            static constexpr uint32 kAuraStep = 0;
            static constexpr uint32 kHimStep = 1;
            static constexpr uint32 kMoreStep = 3;
            static constexpr size_t kSteps = 5;

            ObjectGuid m_friend;
        };
    }

    void RegisterPaladinRetributionAuraScenarios(Runner& r)
    {
        r.Register(new PaladinRetributionAura());
    }
}
