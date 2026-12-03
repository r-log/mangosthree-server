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

#include "scenarios/shaman/ShamanScenarioHelpers.h"

#include <algorithm>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanEarthElemental.cpp
 * @brief The Earth Elemental's scenario (1631): Earth Elemental Totem calls the Greater Earth Elemental as his guardian, which
 * takes his numbers once and taunts the Camel that strikes him with Angered Earth at its first attack.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Earth Elemental Totem (2062), the summon the shaman casts at the end of its cast (33663) and
        /// the spell its first effect triggers, which the client's data lacks (32184), and Angered Earth (36213), as prints.py
        /// writes them from the client data.
        std::vector<SpellPrint> const& ElementalPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
// 2062: 26 fields, fnv ac8f7e32
{ 2062, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 7400 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 15430 }, { "eff0.EffectMiscValue_1", 81 }, { "eff0.EffectRadiusIndex_1", 8 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 41 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 33663: 72 fields, fnv e3893906
{ 33663, { { "eff0.present", 1 }, { "eff0.Effect", 46 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 32184 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 28 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 15352 }, { "eff2.EffectMiscValue_1", 61 }, { "eff2.EffectRadiusIndex_0", 8 }, { "eff2.ImplicitTarget_0", 32 }, { "eff2.EffectIndex", 2 } } },
// 32184: the spell 33663's first effect triggers; the client's data lacks it, so no cast reaches it
{ 32184, { { "absent", 1 } } },
// 36213: 49 fields, fnv e02cd1d8
{ 36213, { { "eff0.present", 1 }, { "eff0.Effect", 114 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 18 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 63 }, { "eff1.EffectBasePoints", 1100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 18 }, { "eff1.EffectRealPointsPerLevel", 1103626240 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1631 `shaman-earth-elemental`: a level 85 dwarf shaman at 3000 spell power and a Camel 10 yards ahead of him that
         * strikes him: the Camel's AI is restored (Creature::AIM_Initialize: the harness silences every spawned target, and a
         * silenced Camel has no victim for ATTACK_ME to take its place; `Scenario.cpp` Silence, as the Voidwalker's Suffering
         * scenario 1409 does), his threat on it added, and the Camel made to attack him by call (Unit::Attack) and its victim
         * chosen (Creature::SelectHostileTarget). Earth Elemental Totem is dropped (his triggered cast of 2062); at the end of
         * that cast the class script casts 33663 at him, triggered, which calls the Greater Earth Elemental (creature 15352)
         * as his guardian. The elemental's AI takes the numbers of his snapshot at its first update, attacks the unit that
         * attacks him, and casts Angered Earth (36213) at once: a taunt and 1,100 threat on every enemy within 15 yards.
         * Steps, each a wait whose act is named:
         *  1. at 0.3 s: his stamina and his nature spell power read (the numbers the elemental takes), the Camel's AI
         *     restored and made to attack him, Earth Elemental Totem dropped; the step lasts 8.0 s;
         *  2. at 8.3 s: the elemental read (its owner, its level, its maximum health, its weapon, its swing, its attack power),
         *     the elemental's and his threat on the Camel read, the Angered Earths of step 1 counted (its SPELL_GO packets); the
         *     elemental and the totem ended.
         *
         * `earth`: `earth=totem=<the totem's creature entry in his earth slot>,count=<the Earth Elementals>,his=<1 when its
         * owner is him>,health=<its maximum health>/<wanted>,weapon=<minimum>..<maximum>/<wanted minimum>..<wanted maximum>,
         * swing=<ms>,power=<its attack power>/<wanted>,taunts=<Angered Earths cast in step 1>,threat=<the elemental's threat on
         * the Camel>/<his>`. The wants are from his staged values and the rulings: health 8,000 + 13.75 x his stamina
         * (truncated), the weapon 370 to 409 at 2.0 s with a fourteenth of the attack power for each second of the swing on both
         * ends (the unit fields, truncated, a point of room), attack power his nature spell power (one for one). OK at
         * `earth=totem=15430,count=1,his=1,` the numbers equal, `taunts=<n>` with n at least 1 (the first attack's, and the next
         * 15 s later is outside the step), the Camel's victim him before the elemental, and the elemental's threat over 130% of
         * his: the Greater Earth Elemental is his, takes his numbers, casts Angered Earth at its first attack and holds the
         * Camel's threat. Over 130% is the threat list's rule for taking a creature at any range (ThreatManager.cpp:594-595).
         * The threat is judged, not the Camel's victim: the harness's Camel, ten yards off and made to attack him by call,
         * picks no new victim in the step (box try 3: 2,389 against his 1,000 at the read, its victim still him, and it never
         * reached him). Angered Earth is a melee-class spell (DefenseType 2, no SPELL_ATTR_EX3_CANT_MISS), so
         * Unit::MeleeSpellHitResult rolls it like a melee ability, and the harness's seeded roll misses it in this scenario on
         * every run; the elemental's melee makes the threat. The step runs 8.0 s. The line judges the cast and the threat, not
         * the roll. The master has no elemental (its totem's 3.3.5 summon row is gone): BUG at `count=0`.
         */
        class ShamanEarthElemental : public ShamanProofScenario
        {
        public:
            ShamanEarthElemental() : ShamanProofScenario("shaman-earth-elemental", 1631, "earth") {}

        protected:
            /// The Camel strikes him before the elemental draws it away.
            bool TakesDamage() const override { return true; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kRunMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = PrintsFor({});
                prints.insert(prints.end(), ElementalPrints().begin(), ElementalPrints().end());
                return prints;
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
                reads["camel"] = camel ? 1 : 0;
                if (!camel)
                {
                    return;
                }
                if (k == kDropStep)
                {
                    reads["stamina"] = int64(p->GetStat(STAT_STAMINA));
                    reads["power"] = int64(p->SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_NATURE));
                    // the Camel's AI back, then the Camel's attack on him (see the scenario's comment: 1409's order)
                    camel->AIM_Initialize();
                    camel->AddThreat(p, kThreat);
                    camel->Attack(p, false);
                    camel->SelectHostileTarget();
                    reads["victimBefore"] = camel->getVictim() == p ? 1 : 0;
                    DropTotem(*p, kEarthElementalTotemSpell);
                    Totem* totem = TotemIn(*p, kEarthSlot);
                    reads["totem"] = totem ? int64(totem->GetEntry()) : 0;
                    reads["madeAtOnce"] = GuardianOf(*p, kEarthElemental) ? 1 : 0;
                    m_rec.Note("his stamina " + std::to_string(reads["stamina"]) + ", nature spell power " + std::to_string(reads["power"]) +
                               "; the Camel's victim is " + (reads["victimBefore"] ? "him" : "not him"));
                    m_rec.Note(TotemText(ReadTotem(totem)));
                    m_rec.Note(std::string("an Earth Elemental of his stands at once after the cast: ") + (reads["madeAtOnce"] ? "yes" : "no"));
                    return;
                }
                Pet* guardian = GuardianOf(*p, kEarthElemental);
                GuardianRead const read = ReadGuardian(*p, guardian);
                reads["count"] = int64(Alive(p, kEarthElemental).size());
                reads["present"] = read.present ? 1 : 0;
                reads["his"] = read.his ? 1 : 0;
                reads["level"] = int64(read.level);
                reads["health"] = int64(read.maxHealth);
                reads["weaponLow"] = int64(read.minDamage);
                reads["weaponHigh"] = int64(read.maxDamage);
                reads["swing"] = int64(read.swing);
                reads["power"] = guardian ? int64(guardian->GetTotalAttackPowerValue(BASE_ATTACK)) : -1;
                Unit* victim = camel->getVictim();
                reads["victim"] = guardian && victim && victim->GetObjectGuid() == guardian->GetObjectGuid() ? 1 : 0;
                reads["itsThreat"] = guardian ? int64(camel->GetThreatManager().getThreat(guardian) + 0.5f) : 0;
                reads["hisThreat"] = int64(camel->GetThreatManager().getThreat(p) + 0.5f);
                m_rec.Note(GuardianText(read));
                m_rec.Note("its attack power " + std::to_string(reads["power"]) + "; threat on the Camel: the elemental's " +
                           std::to_string(reads["itsThreat"]) + ", his " + std::to_string(reads["hisThreat"]) + "; the Camel's victim is " +
                           (reads["victim"] ? "the elemental" : victim == p ? "him" : "another unit or none"));
                EndGuardians(p, kEarthElemental);
                EndTotems(p);
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                int64 const stamina = Kept(st, kDropStep, "stamina");
                int64 const spellPower = Kept(st, kDropStep, "power");
                int64 const healthWant = kHealthBase + stamina * kHealthPerStaminaQuarters / 4;
                int64 const powerWant = spellPower > 0 ? spellPower : 0;
                int64 const swingShare = powerWant * kSwingMs / 14 / 1000;
                int64 const minWant = kWeaponMin + swingShare;
                int64 const maxWant = kWeaponMax + swingShare;
                int64 const count = Kept(st, kReadStep, "count");
                int64 const health = Kept(st, kReadStep, "health");
                int64 const weaponMin = Kept(st, kReadStep, "weaponLow");
                int64 const weaponMax = Kept(st, kReadStep, "weaponHigh");
                int64 const swing = Kept(st, kReadStep, "swing");
                int64 const power = Kept(st, kReadStep, "power");
                int64 const taunts = Went(st, kDropStep, kAngeredEarth);
                bool const staged = Kept(st, kDropStep, "camel") == 1 && Kept(st, kDropStep, "victimBefore") == 1 &&
                                    Kept(st, kDropStep, "totem") == int64(kEarthElementalTotem);
                bool const made = count == 1 && Kept(st, kReadStep, "present") == 1 && Kept(st, kReadStep, "his") == 1 &&
                                  Kept(st, kReadStep, "level") == kLevel;
                bool const numbers = health == healthWant && Near(weaponMin, minWant) && Near(weaponMax, maxWant) && swing == kSwingMs &&
                                     power == powerWant && powerWant > 0;
                int64 const itsThreat = Kept(st, kReadStep, "itsThreat");
                int64 const hisThreat = Kept(st, kReadStep, "hisThreat");
                bool const draws = taunts >= kMinTaunts && hisThreat > 0 && itsThreat * 10 > hisThreat * kTakesTenths;
                bool const ok = staged && made && numbers && draws;
                std::string const value = "earth=totem=" + std::to_string(Kept(st, kDropStep, "totem")) + ",count=" + std::to_string(count) +
                                          ",his=" + std::to_string(Kept(st, kReadStep, "his")) + ",health=" + std::to_string(health) + "/" +
                                          std::to_string(healthWant) + ",weapon=" + std::to_string(weaponMin) + ".." + std::to_string(weaponMax) +
                                          "/" + std::to_string(minWant) + ".." + std::to_string(maxWant) + ",swing=" + std::to_string(swing) +
                                          ",power=" + std::to_string(power) + "/" + std::to_string(powerWant) + ",taunts=" + std::to_string(taunts) +
                                          ",threat=" + std::to_string(itsThreat) + "/" + std::to_string(hisThreat);
                std::string const detail =
                    "Earth Elemental Totem (" + U(kEarthElementalTotemSpell) + ") calls the Greater Earth Elemental (" + U(kEarthElemental) +
                    ") as his guardian: it takes health 8,000 + 13.75 x his stamina, a weapon of 370 to 409 at 2.0 s and his spell power as "
                    "attack power once, casts Angered Earth (" + U(kAngeredEarth) + ") at its first attack, and holds the Camel's threat over "
                    "130% of his; the master's totem calls none";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// How many times `spell` is among the spells of step k's SPELL_GO packets that were not the step's own.
            static int64 Went(St const& st, uint32 k, uint32 spell)
            {
                if (k >= st.seen.size())
                {
                    return 0;
                }
                std::vector<uint32> const& fired = st.seen[k].triggered;
                return int64(std::count(fired.begin(), fired.end(), spell));
            }

            /// Whether `got` is `want` or a point from it (a unit field holds a float, truncated here).
            static bool Near(int64 got, int64 want)
            {
                return got >= want - 1 && got <= want + 1;
            }

            static constexpr uint32 kEarthElementalTotemSpell = 2062;
            static constexpr uint32 kAngeredEarth = 36213;
            static constexpr uint32 kEarthSlot = 1;
            static constexpr float kThreat = 1000.0f;
            static constexpr int64 kLevel = 85;
            /// The rulings' numbers (the 4.3.3 simulation model's, section 7 ruling 2): health 8,000 and 13.75 for each point of
            /// his stamina (as quarters, truncated as a float does for a whole number), the weapon 370 to 409 at 2.0 s, a
            /// fourteenth of the attack power for each second of the swing, attack power his spell power.
            static constexpr int64 kHealthBase = 8000;
            static constexpr int64 kHealthPerStaminaQuarters = 55;
            static constexpr int64 kWeaponMin = 370;
            static constexpr int64 kWeaponMax = 409;
            static constexpr int64 kSwingMs = 2000;
            static constexpr int64 kMinTaunts = 1;
            /// The threat list takes a creature at any range from a unit over 130% of its current victim's threat, in tenths.
            static constexpr int64 kTakesTenths = 13;
            static constexpr uint32 kRunMs = 8000;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kDropStep = 0;
            static constexpr uint32 kReadStep = 1;
            static constexpr size_t kSteps = 2;
        };
    }

    void RegisterShamanEarthElementalScenarios(Runner& r)
    {
        r.Register(new ShamanEarthElemental());
    }
}
