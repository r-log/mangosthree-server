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

#include "Harness/scenarios/shaman/ShamanScenarioHelpers.h"
#include "combat/DamageInfo.h"

#include <string>
#include <vector>
#include <map>

/**
 * @file ScenariosShamanAncestralResolveShields.cpp
 * @brief Ancestral Resolve (4100) beside a damage shield: the percent comes off the hit before the shield takes it.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /**
         * S4100 `shaman-ancestral-resolve-shields`: the Restoration stage, a friend 8 yards in front of him. While his
         * Healing Wave (331) at the friend casts, a 10,000 physical hit from the Camel is run through
         * UnitCombat::CalculateDamageAbsorbAndResist twice, with Ancestral Resolve rank 2 (77830, 10 percent) on him and
         * one shield of 20,000 beside it:
         *  - the friend's Power Word: Shield (17), put on him before the passive, the order a login can leave them in;
         *  - Divine Aegis (47753), which a hit spends before every other shield.
         *
         * `shields`: `pws=<absorbed>/<points the shield lost>,aegis=<absorbed>/<points the aegis lost>`. OK at
         * `pws=10000/9000,aegis=10000/9000`; a server that spends a shield before the cut reads `10000/10000`.
         */
        class ShamanAncestralResolveShields : public RestorationProofScenario
        {
        public:
            ShamanAncestralResolveShields() : RestorationProofScenario("shaman-ancestral-resolve-shields", 4100, "shields") {}

        protected:
            std::vector<uint32> Spells() const override { return { kHealingWave }; }

            float TargetDistance() const override { return 20.0f; }

            void AfterStage(Player& p) override
            {
                RestorationProofScenario::AfterStage(p);
                m_staged = StageFriendInFront(p, kAheadYards);
            }

            std::vector<Step> Steps() const override { return { Wait(500) }; }

            std::vector<SpellPrint> Prints() const override { return RestorationPrintsFor({}); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k != 0)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    reads["read"] = 1;
                    LeaveTheGroup(p);
                    return;
                }
                reads["ran"] = 1;
                Player* friendPlayer = Friend();
                if (!m_staged || !friendPlayer || !camel)
                {
                    m_rec.Note("the friend was not staged as wanted");
                    return;
                }
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                p->SetHealth(p->GetMaxHealth());
                HalveHealth(friendPlayer);
                reads["cast"] = CastAsHandler(p, kHealingWave, friendPlayer, 1) ? 1 : 0;
                reads["casting"] = p->Casting().IsNonMeleeSpellCasted(false) ? 1 : 0;
                Hit(reads, "pws", *p, *camel, *friendPlayer, kPowerWordShield);
                Hit(reads, "aegis", *p, *camel, *friendPlayer, kDivineAegis);
                p->Casting().InterruptNonMeleeSpells(false);
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, 1) || Kept(st, 0, "cast") != 1 || Kept(st, 0, "casting") != 1 ||
                    Kept(st, 0, "pws_held") != 1 || Kept(st, 0, "aegis_held") != 1)
                {
                    return "BUG(staging: the friend, the cast, the shields or the passive were not staged as wanted)";
                }
                std::string const line = "pws=" + std::to_string(Kept(st, 0, "pws_absorbed")) + "/" + std::to_string(Kept(st, 0, "pws_lost")) +
                                         ",aegis=" + std::to_string(Kept(st, 0, "aegis_absorbed")) + "/" + std::to_string(Kept(st, 0, "aegis_lost"));
                bool const ok = line == "pws=10000/9000,aegis=10000/9000";
                return line + (ok ? "(OK: " : "(BUG: ") + "Ancestral Resolve takes its 10 percent before the shield takes the rest)";
            }

        private:
            static constexpr uint32 kAncestralResolve = 77830;
            static constexpr uint32 kPowerWordShield = 17;
            static constexpr uint32 kDivineAegis = 47753;
            static constexpr int32 kShield = 20000;
            static constexpr uint32 kBlow = 10000;
            static constexpr float kAheadYards = 8.0f;

            bool m_staged = false;

            /// The shield `spell` of the friend's and then Ancestral Resolve put on him, the shield set to kShield, and
            /// one hit of kBlow: what the hit had absorbed and what the shield lost.
            static void Hit(std::map<std::string, int64>& reads, std::string const& name, Player& p, Creature& camel,
                            Player& friendPlayer, uint32 spell)
            {
                p.Auras().RemoveAurasDueToSpell(kAncestralResolve);
                PutAura(&p, spell, &friendPlayer);
                PutAura(&p, kAncestralResolve, &p);
                Aura* shield = p.Auras().GetAura(spell, EFFECT_INDEX_0);
                reads[name + "_held"] = shield && p.Auras().HasAura(kAncestralResolve) ? 1 : 0;
                if (!shield)
                {
                    return;
                }
                shield->GetModifier()->m_amount = kShield;
                uint32 absorbed = 0;
                uint32 resisted = 0;
                p.Combat().CalculateDamageAbsorbAndResist(&camel, SPELL_SCHOOL_MASK_NORMAL, DIRECT_DAMAGE, kBlow, &absorbed,
                                                          &resisted, false, false);
                reads[name + "_absorbed"] = absorbed;
                Aura const* left = p.Auras().GetAura(spell, EFFECT_INDEX_0);
                reads[name + "_lost"] = kShield - (left ? left->GetModifier()->m_amount : 0);
                p.Auras().RemoveAurasDueToSpell(spell);
            }
        };
    }

    void RegisterShamanAncestralResolveShieldsScenarios(Runner& r)
    {
        r.Register(new ShamanAncestralResolveShields());
    }
}
