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
#include "Harness/StagedWarriorScenario.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosPaladinArdentDefender.cpp
 * @brief The scenarios of Ardent Defender (2190, 2191, 2192): the 20 percent it takes off every hit of any school
 * for its 10 seconds, the hit that would kill him left at 15 percent of his maximum health with the buff ended, and
 * the order in which the shields and the saves are met.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what the three scenarios put on him beyond the base prints: Ardent Defender (31850) and
        /// its heal (66235), Guardian Spirit (47788) and Power Word: Shield (17), as prints.py writes them from the
        /// client data.
        std::vector<SpellPrint> const& ArdentDefenderPrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
            {// 31850: 49 fields, fnv 47fde294
{ 31850, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectSpellClassMask.Flags", 4194304 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 4194304 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 66235: 26 fields, fnv c28756b1
{ 66235, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 47788: 49 fields, fnv 742961a9
{ 47788, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 118 }, { "eff0.EffectBasePoints", 60 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 69 }, { "eff1.EffectBasePoints", 50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 17: 26 fields, fnv bff13de9
{ 17, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /// What the three scenarios share: the numbers of the stage and the acts that put a shield on him, strike him
        /// and read the result.
        class ArdentDefenderBase : public PaladinProofScenario
        {
        public:
            ArdentDefenderBase(char const* name, int order, char const* category)
                : PaladinProofScenario(name, order, category) {}

        protected:
            std::vector<SpellPrint> Prints() const override { return ArdentDefenderPrints(); }

            /// Ardent Defender (31850), its heal (66235), Guardian Spirit (47788) and Power Word: Shield (17).
            static constexpr uint32 kArdentDefender = 31850;
            static constexpr uint32 kGuardianSpirit = 47788;
            static constexpr uint32 kPowerWordShield = 17;

            /// His maximum health, so that the cuts and the 15 percent are round numbers.
            static constexpr uint32 kMaxHealth = 100000;
            static constexpr uint32 kWaitMs = 1000;

            /// His health at full, no armor, no shield or save of the scenarios on him; true when the maximum holds.
            static bool Clean(Player& p)
            {
                p.Auras().RemoveAurasDueToSpell(kArdentDefender);
                p.Auras().RemoveAurasDueToSpell(kGuardianSpirit);
                p.Auras().RemoveAurasDueToSpell(kPowerWordShield);
                bool const maximum = StageMaxHealth(p, kMaxHealth) == kMaxHealth;
                NoArmor(p);
                return maximum;
            }

            /// A blow from the Camel by call (the `.damage` command's calls); with `keepHealth` his health is read as
            /// he holds it.
            static StagedWarriorScenario::HitRead Blow(Creature& camel, Player& p, uint32 amount,
                                                       SpellSchoolMask school, bool keepHealth)
            {
                return StagedWarriorScenario::BlowAt(camel, p, amount, school, keepHealth);
            }

            /// He is put back on his feet after a blow that killed him (the code before the fix), at full health.
            static void Revive(Player& p)
            {
                if (!p.IsAlive())
                {
                    p.ResurrectPlayer(1.0f);
                }
            }

            /// Power Word: Shield put on him as the aura command puts it, its amount set to `points`.
            static void Shield(Player& p, uint32 points)
            {
                PutAura(&p, kPowerWordShield, &p);
                if (SpellAuraHolder* holder = p.Auras().GetSpellAuraHolder(kPowerWordShield))
                {
                    if (Aura* aura = holder->GetAuraByEffectIndex(EFFECT_INDEX_0))
                    {
                        aura->GetModifier()->m_amount = int32(points);
                    }
                }
            }

            /// The last word of a scenario's text.
            static std::string Verdict(std::string const& value, bool ok, std::string const& detail)
            {
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }
        };

        /**
         * S2190 `paladin-ardent-defender`: a level 85 human paladin with no talents, his maximum health 100000 and no
         * armor, Ardent Defender put on him by call, and a Camel three yards ahead that strikes him three times by
         * call, each time at full health: 10000 physical, the same again, then 10000 Holy. The client's text takes the
         * damage taken down by $s1 percent and its first effect is an absorb of every school holding 20.
         *
         * `ardentDefender`: `absorb=<a>/<b>/<c> up=<n>`: the part of each blow that took no health and whether the
         * buff stands after the third. OK at `absorb=2000/2000/2000 up=1`: 20 percent of each blow, the buff kept. At
         * the base (BUG) the 20 is a pool that the first blow spends and ends the buff with: `absorb=20/0/0 up=0`.
         */
        class PaladinArdentDefender : public ArdentDefenderBase
        {
        public:
            PaladinArdentDefender() : ArdentDefenderBase("paladin-ardent-defender", 2190, "ardentDefender") {}

        protected:
            /// The blows the Camel lands on him are damage he takes.
            bool TakesDamage() const override { return true; }

            std::vector<Step> Steps() const override { return { Wait(kWaitMs) }; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= 1)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["max"] = Clean(*p) ? 1 : 0;
                PutAura(p, kArdentDefender, p);
                reads["put"] = Holds(p, kArdentDefender);
                reads["a"] = Blow(*camel, *p, kBlow, SPELL_SCHOOL_MASK_NORMAL, false).absorbed;
                reads["b"] = Blow(*camel, *p, kBlow, SPELL_SCHOOL_MASK_NORMAL, false).absorbed;
                reads["c"] = Blow(*camel, *p, kBlow, SPELL_SCHOOL_MASK_HOLY, false).absorbed;
                reads["up"] = Holds(p, kArdentDefender);
                m_rec.Note("three blows of " + U(kBlow) + " at full health of " + U(kMaxHealth) + ": absorbed " +
                           std::to_string(reads["a"]) + ", " + std::to_string(reads["b"]) + ", " +
                           std::to_string(reads["c"]) + "; the buff " + (reads["up"] ? "stands" : "is gone"));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1))
                {
                    return "BUG(the step did not run)";
                }
                if (Kept(st, 0, "max") != 1 || Kept(st, 0, "put") != 1)
                {
                    return "INVALID(his maximum health or the buff did not hold)";
                }
                std::string const value = "absorb=" + std::to_string(Kept(st, 0, "a")) + "/" +
                                          std::to_string(Kept(st, 0, "b")) + "/" + std::to_string(Kept(st, 0, "c")) +
                                          " up=" + std::to_string(Kept(st, 0, "up"));
                bool const ok = value == "absorb=2000/2000/2000 up=1";
                return Verdict(value, ok,
                               "the buff takes 20 percent off each of three blows of 10000, two physical and one "
                               "Holy, and stays up; a pool of 20 points would take 20 from the first and end");
            }

        private:
            static constexpr uint32 kBlow = 10000;
        };

        /**
         * S2191 `paladin-ardent-defender-save`: the same stage, Ardent Defender on him, and two blows of 80000 from the
         * Camel: (a) at 50000 health, (b) at 10000 health. The text has the next attack that would
         * otherwise kill him heal him for the 15 percent of effect 1; after the 20 percent the blow is 64000, which
         * kills in both. Each time he is read right after the blow (alive, health, the buff), and he is put back on his
         * feet if the blow killed him.
         *
         * `ardentDefenderSave`: `alive=<a>/<b> health=<a>/<b> buff=<a>/<b>`. OK at `alive=1/1 health=15000/15000
         * buff=0/0`: both blows leave 15 percent of 100000 and use the buff up. At the base (BUG) nothing saves him:
         * `alive=0/0 health=0/0 buff=0/0`.
         */
        class PaladinArdentDefenderSave : public ArdentDefenderBase
        {
        public:
            PaladinArdentDefenderSave()
                : ArdentDefenderBase("paladin-ardent-defender-save", 2191, "ardentDefenderSave") {}

        protected:
            /// The blows the Camel lands on him are damage he takes.
            bool TakesDamage() const override { return true; }

            bool Heals() const override { return true; }

            std::vector<Step> Steps() const override { return { Wait(kWaitMs), Wait(kWaitMs) }; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= 2)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["max"] = Clean(*p) ? 1 : 0;
                PutAura(p, kArdentDefender, p);
                reads["put"] = Holds(p, kArdentDefender);
                p->SetHealth(k == 0 ? kHealthA : kHealthB);
                reads["start"] = int64(p->GetHealth());
                Blow(*camel, *p, kBlow, SPELL_SCHOOL_MASK_NORMAL, true);
                reads["alive"] = p->IsAlive() ? 1 : 0;
                reads["health"] = int64(p->GetHealth());
                reads["buff"] = Holds(p, kArdentDefender);
                m_rec.Note("blow " + U(k + 1) + ": health " + std::to_string(reads["start"]) + ", a blow of " +
                           U(kBlow) + "; he is " + (reads["alive"] ? "alive" : "dead") + " at " +
                           std::to_string(reads["health"]) + ", the buff " + (reads["buff"] ? "stands" : "is gone"));
                Revive(*p);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 2))
                {
                    return "BUG(the steps did not all run)";
                }
                if (Kept(st, 0, "max") != 1 || Kept(st, 1, "max") != 1 || Kept(st, 0, "put") != 1 ||
                    Kept(st, 1, "put") != 1 || Kept(st, 0, "start") != int64(kHealthA) ||
                    Kept(st, 1, "start") != int64(kHealthB))
                {
                    return "INVALID(his maximum health, his health or the buff did not hold)";
                }
                std::string const value =
                    "alive=" + std::to_string(Kept(st, 0, "alive")) + "/" + std::to_string(Kept(st, 1, "alive")) +
                    " health=" + std::to_string(Kept(st, 0, "health")) + "/" + std::to_string(Kept(st, 1, "health")) +
                    " buff=" + std::to_string(Kept(st, 0, "buff")) + "/" + std::to_string(Kept(st, 1, "buff"));
                bool const ok = value == "alive=1/1 health=15000/15000 buff=0/0";
                return Verdict(value, ok,
                               "a blow of 80000 is 64000 after the 20 percent and kills at 50000 and at 10000 health; "
                               "the save leaves him at 15 percent of 100000 either way (from above by the damage he "
                               "keeps, from below by a heal) and ends the buff");
            }

        private:
            static constexpr uint32 kBlow = 80000;
            static constexpr uint32 kHealthA = 50000;
            static constexpr uint32 kHealthB = 10000;
        };

        /**
         * S2192 `paladin-ardent-defender-order`: the order the shields and the saves are met in, in three steps, each
         * with his maximum health 100000:
         *  - (a) Power Word: Shield (amount 100000) put on him before Ardent Defender, a blow of 5000 at full health:
         *    the shield takes it whole before the buff is asked, so his health and the buff are unchanged;
         *  - (b) Guardian Spirit put on him before Ardent Defender, a blow of 80000 at 10000 health: the older save
         *    is the one that saves (Guardian Spirit is used up), and Ardent Defender, which took its 20 percent of the
         *    blow, stays up;
         *  - (c) Ardent Defender put on him before Guardian Spirit, the same blow: Ardent Defender saves (it is used
         *    up) and Guardian Spirit stays.
         *
         * `ardentDefenderOrder`: `full=<n> gsOlder=<saver>,ad=<n> adOlder=<saver>,gs=<n>`: `full` is 1 when (a) left
         * his health and the buff alone; the saver is the save that is gone (GS, else AD, else none) and `ad` / `gs`
         * whether the other stands. OK at `full=1 gsOlder=GS,ad=1 adOlder=AD,gs=1`. At the base (BUG) the buff is a
         * pool of 20 the first blow spends, so it is gone in (b) and (c) and Guardian Spirit saves in both:
         * `full=1 gsOlder=GS,ad=0 adOlder=GS,gs=0`.
         */
        class PaladinArdentDefenderOrder : public ArdentDefenderBase
        {
        public:
            PaladinArdentDefenderOrder()
                : ArdentDefenderBase("paladin-ardent-defender-order", 2192, "ardentDefenderOrder") {}

        protected:
            bool Heals() const override { return true; }

            std::vector<Step> Steps() const override { return { Wait(kWaitMs), Wait(kWaitMs), Wait(kWaitMs) }; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= 3)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["max"] = Clean(*p) ? 1 : 0;
                if (k == 0)
                {
                    Shield(*p, kShieldPoints);
                    PutAura(p, kArdentDefender, p);
                    reads["put"] = Holds(p, kPowerWordShield) == 1 && Holds(p, kArdentDefender) == 1 ? 1 : 0;
                    StagedWarriorScenario::HitRead const hit =
                        Blow(*camel, *p, kSmallBlow, SPELL_SCHOOL_MASK_NORMAL, false);
                    reads["lost"] = hit.lost;
                    reads["ad"] = Holds(p, kArdentDefender);
                    reads["full"] = hit.lost == 0 && reads["ad"] == 1 ? 1 : 0;
                    m_rec.Note("a shield of " + U(kShieldPoints) + " before the buff, a blow of " + U(kSmallBlow) +
                               ": health lost " + std::to_string(hit.lost) + ", the buff " +
                               (reads["ad"] ? "stands" : "is gone"));
                }
                else
                {
                    uint32 const first = k == 1 ? kGuardianSpirit : kArdentDefender;
                    uint32 const second = k == 1 ? kArdentDefender : kGuardianSpirit;
                    PutAura(p, first, p);
                    PutAura(p, second, p);
                    reads["put"] = Holds(p, kGuardianSpirit) == 1 && Holds(p, kArdentDefender) == 1 ? 1 : 0;
                    p->SetHealth(kLowHealth);
                    reads["start"] = int64(p->GetHealth());
                    Blow(*camel, *p, kBigBlow, SPELL_SCHOOL_MASK_NORMAL, true);
                    reads["alive"] = p->IsAlive() ? 1 : 0;
                    reads["gs"] = Holds(p, kGuardianSpirit);
                    reads["ad"] = Holds(p, kArdentDefender);
                    m_rec.Note(std::string(k == 1 ? "Guardian Spirit" : "Ardent Defender") + " first, a blow of " +
                               U(kBigBlow) + " at " + U(kLowHealth) + " health: he is " +
                               (reads["alive"] ? "alive" : "dead") + " at " + std::to_string(p->GetHealth()) +
                               ", Guardian Spirit " + (reads["gs"] ? "stands" : "is gone") + ", Ardent Defender " +
                               (reads["ad"] ? "stands" : "is gone"));
                }
                Revive(*p);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 3))
                {
                    return "BUG(the steps did not all run)";
                }
                for (uint32 k = 0; k < 3; ++k)
                {
                    if (Kept(st, k, "max") != 1 || Kept(st, k, "put") != 1)
                    {
                        return "INVALID(his maximum health or a buff of step " + U(k) + " did not hold)";
                    }
                }
                std::string const value =
                    "full=" + std::to_string(Kept(st, 0, "full")) + " gsOlder=" + Saver(st, 1) +
                    ",ad=" + std::to_string(Kept(st, 1, "ad")) + " adOlder=" + Saver(st, 2) +
                    ",gs=" + std::to_string(Kept(st, 2, "gs"));
                bool const ok = value == "full=1 gsOlder=GS,ad=1 adOlder=AD,gs=1";
                return Verdict(value, ok,
                               "a shield that stands first takes the blow whole and leaves the buff alone; with two "
                               "saves up, the older one saves: Guardian Spirit when it is older, Ardent Defender when "
                               "it is, and the other stays up");
            }

        private:
            /// The save step k used up: Guardian Spirit when its aura is gone, else Ardent Defender, else none.
            static std::string Saver(St const& st, uint32 k)
            {
                if (Kept(st, k, "gs") == 0)
                {
                    return "GS";
                }
                return Kept(st, k, "ad") == 0 ? "AD" : "none";
            }

            static constexpr uint32 kShieldPoints = 100000;
            static constexpr uint32 kSmallBlow = 5000;
            static constexpr uint32 kBigBlow = 80000;
            static constexpr uint32 kLowHealth = 10000;
        };
    }

    void RegisterPaladinArdentDefenderScenarios(Runner& r)
    {
        r.Register(new PaladinArdentDefender());
        r.Register(new PaladinArdentDefenderSave());
        r.Register(new PaladinArdentDefenderOrder());
    }
}
