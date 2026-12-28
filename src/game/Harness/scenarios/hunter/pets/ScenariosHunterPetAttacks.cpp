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

#include "Harness/StagedHunterPet.h"
#include "Harness/scenarios/hunter/HunterScenarioHelpers.h"
#include "spells/data/SpellMgr.h"

#include <string>
#include <vector>

/**
 * @file ScenariosHunterPetAttacks.cpp
 * @brief The hunter pet's abilities: the share of the hunter's ranged attack power in the Basic Attacks with Spiked
 * Collar (2670) and in the special abilities (2672), Wild Hunt's cost (2671) and Wolverine Bite's condition (2673).
 *
 * The world's proc row of 34666 is what 2673 needs beside the code. Before a hunter's pet held focus, a pet's focus
 * reads 0 and a cast with a cost is refused.
 */

namespace Harness
{
    namespace
    {
        /// The packet readers of the hunter proof scenarios, for a pet's casts.
        struct PetLog : HunterProofScenario
        {
            using HunterProofScenario::DamagesSince;
            using HunterProofScenario::TicksSince;
        };

        /**
         * What the four share: a pet built 22 yards ahead of the hunter, 3 short of the Camel, its own AI released, and
         * the casts it makes: PetCast as the client's pet bar (checked, paid, with its cooldown), its cooldowns and
         * global cooldown cleared first.
         */
        class HunterPetAttackScenario : public StagedHunterPetScenario
        {
        public:
            HunterPetAttackScenario(char const* name, int order, char const* ownCategory)
                : StagedHunterPetScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kClaw = 16827;
            static constexpr uint32 kCamelHealth = 1000000;

            Pet* Build(Player& owner, uint32 family, std::vector<uint32> const& talents = std::vector<uint32>())
            {
                PetPlan plan;
                plan.family = family;
                plan.talents = talents;
                plan.x = 22.0f;
                return BuildHunterPet(owner, plan);
            }

            /// The Camel without armor and with health no cast here takes.
            static void HoldCamel(Creature& camel)
            {
                camel.SetMaxHealth(kCamelHealth);
                camel.SetHealth(kCamelHealth);
                NoArmor(camel);
            }

            /// The pet's cast of `spell` at `target`; the answer of the pet cast check.
            int PetCast(Player& owner, Pet& pet, uint32 spell, Unit& target)
            {
                pet.m_CreatureSpellCooldowns.clear();
                pet.m_CreatureCategoryCooldowns.clear();
                if (SpellEntry const* info = sSpellStore.LookupEntry(spell))
                {
                    pet.GetCharmInfo()->GetGlobalCooldownMgr().CancelGlobalCooldown(info);
                }
                return PetCastAsHandler(&owner, &pet, spell, &target, 1);
            }

            /// The damage of the one hit of `spell` by `pet` since packet `from`; -1 for none or more than one.
            int64 Damage(size_t from, Unit const& pet, uint32 spell) const
            {
                std::vector<int64> const hits = PetLog::DamagesSince(m_rec, from, pet, spell);
                return hits.size() == 1 ? hits.front() : -1;
            }

            /// `hit` without the pet's damage percents of `school`: the 25% of its type's marker, the 5% physical of its
            /// family's passive and an orc owner's 5%, which stand on the share as on the base.
            static int64 Plain(int64 hit, Pet const& pet, uint32 school)
            {
                float const percents =
                    pet.Auras().GetTotalAuraMultiplierByMiscMask(SPELL_AURA_MOD_DAMAGE_PERCENT_DONE, school);
                return hit < 0 || percents <= 0.0f ? hit : int64(float(hit) / percents);
            }

            static char const* Held(bool value) { return value ? "held" : "none"; }
        };

        /**
         * S2670 `hunter-pet-basic-share`: the hunter's ranged attack power held at 60000. A cat's Claw, a wolf's Bite, a
         * gorilla's Smack and the Claw of a cat with Spiked Collar's third rank (53184), each on a Camel without armor,
         * a plain hit forced, read without the pet's damage percents. The texts read "$M1 + ($RAP x 0.40) x 0.20": 4800
         * of the 60000, so each hit is `held` above 4800 and below 6500 (the base roll of 132 to 186 stays under that; a
         * share taken twice does not). Spiked Collar adds 9% to the Basic Attacks: `collar` is held when the fourth hit is
         * more than 1.05 and less than 1.13 times the first (their base rolls differ by about 1%).
         *
         * `bite=<w>,claw=<w>,smack=<w>,collar=<w>`. BUG without the shares at
         * `bite=none,claw=none,smack=none,collar=none`
         * (a pet bonus damage of 0.1287 of his ranged attack power, where the server still gives it, adds about 3300 at
         * the coefficient 1.5 / 3.5, below 4800); OK at `bite=held,claw=held,smack=held,collar=held`.
         */
        class HunterPetBasicShare : public HunterPetAttackScenario
        {
        public:
            HunterPetBasicShare() : HunterPetAttackScenario("hunter-pet-basic-share", 2670, "hunterPetBasicShare") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kActMs), Wait(kActMs), Wait(kActMs), Wait(kActMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = HunterPrints(
                {
// 53184: 26 fields, fnv 4f0e4465
{ 53184, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 9 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 524288 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 16827: 26 fields, fnv 3284c579
{ 16827, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 17253: 26 fields, fnv 3284c579
{ 17253, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 49966: 26 fields, fnv 3284c579
{ 49966, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
                for (uint32 family : { uint32(FAMILY_CAT), uint32(FAMILY_WOLF), uint32(FAMILY_GORILLA) })
                {
                    AppendPetPrints(prints, family);
                }
                return prints;
            }

            void ReadOwn(St& /*st*/, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                if (atRead)
                {
                    m_rec.Note("step " + std::to_string(k) + " hit for " + std::to_string(m_hits[k]));
                    EndPet(*p);
                    return;
                }
                static uint32 const families[kSteps] = { FAMILY_CAT, FAMILY_WOLF, FAMILY_GORILLA, FAMILY_CAT };
                static uint32 const spells[kSteps] = { 16827, 17253, 49966, 16827 };
                Pet* pet = Build(*p, families[k],
                                 k == 3 ? std::vector<uint32>(1, 53184u) : std::vector<uint32>());
                if (!pet)
                {
                    return;
                }
                HoldCamel(*camel);
                m_rec.Note("his ranged attack power " + std::to_string(HoldRangedPower(*p, 60000)));
                ForceCleanHit(*pet);
                size_t const from = m_rec.Packets().size();
                pet->CastSpell(camel, spells[k], true);
                m_hits[k] = Plain(Damage(from, *pet, spells[k]), *pet, SPELL_SCHOOL_MASK_NORMAL);
                m_built[k] = true;
            }

            std::string Own(St const& /*st*/) const override
            {
                EndForced();
                for (bool built : m_built)
                {
                    if (!built)
                    {
                        return "BUG(not every pet was built and cast)";
                    }
                }
                auto const shared = [](int64 hit) { return hit > 4800 && hit < 6500; };
                std::string const value = std::string("bite=") + Held(shared(m_hits[1])) +
                                          ",claw=" + Held(shared(m_hits[0])) + ",smack=" + Held(shared(m_hits[2])) +
                                          ",collar=" + Held(m_hits[0] > 0 && m_hits[3] * 100 > m_hits[0] * 105 &&
                                                            m_hits[3] * 100 < m_hits[0] * 113);
                bool const ok = value == "bite=held,claw=held,smack=held,collar=held";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "the Basic Attacks take 8% of the hunter's ranged attack power, Spiked Collar 9% more)";
            }

        private:
            static constexpr uint32 kActMs = 1500;
            static constexpr uint32 kSteps = 4;
            int64 m_hits[kSteps] = { -1, -1, -1, -1 };
            bool m_built[kSteps] = {};
        };

        /**
         * S2671 `hunter-pet-wild-hunt`: a cat's Claw (25 focus), its focus read at once. Wild Hunt's second rank
         * (62762, +100% cost) at 100, 50 and 49 focus, then at 100 with Owl's Focus 53515 (-100% cost) on the pet; the
         * first rank (62758, +50%) at 100. At 50 focus or more the percent of the Claw's own cost comes on top;
         * a free one stays free.
         *
         * `100=<focus after>,50=<>,49=<>,one=<>,free=<>`. BUG with focus held and no reader of Wild Hunt at
         * `100=75,50=25,49=24,one=75,free=100`; on a base without pet focus every read is 0. OK at
         * `100=50,50=0,49=24,one=62,free=100`.
         */
        class HunterPetWildHunt : public HunterPetAttackScenario
        {
        public:
            HunterPetWildHunt() : HunterPetAttackScenario("hunter-pet-wild-hunt", 2671, "hunterPetWildHunt") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(kActMs), Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = HunterPrints(
                {
// 62758: 49 fields, fnv 6dd83b93
{ 62758, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 60 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 62762: 49 fields, fnv d590f656
{ 62762, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 120 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 53515: 49 fields, fnv 7780481d
{ 53515, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 72 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectMiscValue_1", 4 }, { "eff0.EffectSpellClassMask.Flags", 721555055319799 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 57 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 16827: 26 fields, fnv 3284c579
{ 16827, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
                AppendPetPrints(prints, FAMILY_CAT);
                return prints;
            }

            void ReadOwn(St& /*st*/, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                if (atRead)
                {
                    EndPet(*p);
                    return;
                }
                Pet* pet = Build(*p, FAMILY_CAT, std::vector<uint32>(1, k == 0 ? 62762u : 62758u));
                if (!pet)
                {
                    return;
                }
                HoldCamel(*camel);
                if (k == 0)
                {
                    m_focus[0] = Claw(*p, *pet, *camel, 100);
                    m_focus[1] = Claw(*p, *pet, *camel, 50);
                    m_focus[2] = Claw(*p, *pet, *camel, 49);
                    PutReadyAura(pet, 53515, 8000);
                    m_focus[4] = Claw(*p, *pet, *camel, 100);
                }
                else
                {
                    m_focus[3] = Claw(*p, *pet, *camel, 100);
                }
            }

            std::string Own(St const& /*st*/) const override
            {
                EndForced();
                static char const* const names[kReads] = { "100", "50", "49", "one", "free" };
                std::string value;
                for (uint32 n = 0; n < kReads; ++n)
                {
                    if (m_focus[n] < 0)
                    {
                        return "BUG(not every Claw was cast and read)";
                    }
                    value += (n ? "," : "") + std::string(names[n]) + "=" + std::to_string(m_focus[n]);
                }
                bool const ok = value == "100=50,50=0,49=24,one=62,free=100";
                return value + (ok ? "(OK: " : "(BUG: ") + "Wild Hunt raises the cost from 50 focus)";
            }

        private:
            static constexpr uint32 kActMs = 1500;
            static constexpr uint32 kSteps = 2;
            static constexpr uint32 kReads = 5;

            /// The focus left after a Claw cast at `focus`, a plain hit forced.
            int64 Claw(Player& owner, Pet& pet, Creature& camel, uint32 focus)
            {
                uint32 const held = SetPetFocus(pet, focus);
                ForceCleanHit(pet);
                int const result = PetCast(owner, pet, kClaw, camel);
                m_rec.Note("Claw at " + std::to_string(held) + " focus answers " + std::to_string(result) +
                           ", focus after " + std::to_string(PetFocus(pet)));
                return int64(PetFocus(pet));
            }

            int64 m_focus[kReads] = { -1, -1, -1, -1, -1 };
        };

        /**
         * S2672 `hunter-pet-special-share`: the ranged attack power held at 60000. A cat casts, triggered, Thunderstomp
         * 63900, Burrow Attack's hit 95714 and Froststorm Breath's 95725 at the Camel and Spirit Mend 90361 at itself,
         * its health at 1 of 200000, magic hits forced and no crit; the hits are read without the pet's damage percents.
         * The shares of the texts: 588, 6912, 6912 and, for
         * Spirit Mend, 10500 on the heal and 7035 on each tick. The pet's spell damage (Hunter Pet Scaling 01, 34902,
         * and its bonus damage) is taken off it first: the server adds a part of it to these spells, which the shares
         * are not to be hidden in.
         *
         * `stomp=<w>,burrow=<w>,frost=<w>,mend=<w>`, `held` above the share and below a bound over share and base that
         * a share taken twice passes (Spirit Mend: heal and first tick, neither a crit). BUG at all `none`, OK at all
         * `held`.
         */
        class HunterPetSpecialShare : public HunterPetAttackScenario
        {
        public:
            HunterPetSpecialShare()
                : HunterPetAttackScenario("hunter-pet-special-share", 2672, "hunterPetSpecialShare") {}

        protected:
            bool Heals() const override { return true; }

            std::vector<Step> Steps() const override { return { WaitRead(4000, 2500) }; }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = HunterPrints(
                {
// 63900: 26 fields, fnv d0a0229c
{ 63900, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.EffectRadiusIndex_1", 14 }, { "eff0.EffectRealPointsPerLevel", 1073741824 }, { "eff0.ImplicitTarget_0", 53 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 95714: 26 fields, fnv 74b1f463
{ 95714, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.ImplicitTarget_0", 18 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 95725: 26 fields, fnv 029b829b
{ 95725, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 32 }, { "eff0.ImplicitTarget_0", 104 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 90361: 49 fields, fnv 32ea6eb8
{ 90361, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 8 }, { "eff1.EffectAuraPeriod", 2000 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
                AppendPetPrints(prints, FAMILY_CAT);
                return prints;
            }

            void ReadOwn(St& /*st*/, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k || !p || !camel)
                {
                    return;
                }
                if (atRead)
                {
                    if (Pet* pet = PetOf(*p))
                    {
                        std::vector<int64> const ticks = PetLog::TicksSince(m_rec, m_from, *pet, 90361);
                        m_tick = ticks.empty() ? -1 : ticks.front();
                        m_rec.Note("Spirit Mend's first tick " + std::to_string(m_tick));
                        EndPet(*p);
                    }
                    return;
                }
                Pet* pet = Build(*p, FAMILY_CAT);
                if (!pet)
                {
                    return;
                }
                HoldCamel(*camel);
                m_rec.Note("his ranged attack power " + std::to_string(HoldRangedPower(*p, 60000)));
                pet->Auras().RemoveAurasDueToSpell(34902);
                pet->SetBonusDamage(0);
                m_from = m_rec.Packets().size();
                static uint32 const spells[3] = { 63900, 95714, 95725 };
                for (uint32 n = 0; n < 3; ++n)
                {
                    ArmPetMagic(*pet);
                    pet->CastSpell(camel, spells[n], true);
                    m_hits[n] = Plain(Damage(m_from, *pet, spells[n]), *pet,
                                      GetSpellSchoolMask(sSpellStore.LookupEntry(spells[n])));
                    m_rec.Note("spell " + std::to_string(spells[n]) + " hit for " + std::to_string(m_hits[n]));
                }
                pet->SetMaxHealth(200000);
                pet->SetHealth(1);
                ArmPetMagic(*pet);
                pet->CastSpell(pet, 90361, true);
                Force(*pet, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);    // the first tick's
                m_heal = int64(pet->GetHealth()) - 1;
                m_built = true;
                m_rec.Note("Spirit Mend healed " + std::to_string(m_heal));
            }

            std::string Own(St const& /*st*/) const override
            {
                EndForced();
                if (!m_built)
                {
                    return "BUG(the pet was not built)";
                }
                auto const within = [](int64 amount, int64 share, int64 bound)
                {
                    return amount > share && amount < bound;
                };
                std::string const value = std::string("stomp=") + Held(within(m_hits[0], 588, 1000)) +
                                          ",burrow=" + Held(within(m_hits[1], 6912, 8500)) +
                                          ",frost=" + Held(within(m_hits[2], 6912, 8500)) +
                                          ",mend=" + Held(within(m_heal, 10500, 13500) && within(m_tick, 7035, 9000));
                bool const ok = value == "stomp=held,burrow=held,frost=held,mend=held";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "the special abilities take their share of the hunter's ranged attack power)";
            }

        private:
            static void ArmPetMagic(Pet& pet)
            {
                DropForced();
                Force(pet, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                Force(pet, Combat::ForcedRoll::MagicResist, Combat::ForcedOutcome::Hit);
                Force(pet, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
            }

            size_t m_from = 0;
            int64 m_hits[3] = { -1, -1, -1 };
            int64 m_heal = -1;
            int64 m_tick = -1;
            bool m_built = false;
        };

        /**
         * S2673 `hunter-pet-wolverine-bite`: a cat with Wolverine Bite 53508. It casts it before any critical strike;
         * then a Claw at 100 focus with a critical hit forced; then Wolverine Bite, and once more at once with its
         * cooldown cleared. The text: usable after the pet makes a critical attack.
         *
         * `before=<cast|refused>,after=<>,again=<>`. BUG at `before=cast,after=cast,again=cast`; OK at
         * `before=refused,after=cast,again=refused`.
         */
        class HunterPetWolverineBite : public HunterPetAttackScenario
        {
        public:
            HunterPetWolverineBite()
                : HunterPetAttackScenario("hunter-pet-wolverine-bite", 2673, "hunterPetWolverineBite") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(kActMs), Wait(kActMs), Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = HunterPrints(
                {
// 53508: 26 fields, fnv 3284c579
{ 53508, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 16827: 26 fields, fnv 3284c579
{ 16827, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
                AppendPetPrints(prints, FAMILY_CAT);
                return prints;
            }

            void ReadOwn(St& /*st*/, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                if (atRead)
                {
                    if (k == kSteps - 1)
                    {
                        EndPet(*p);
                    }
                    return;
                }
                if (k == 0)
                {
                    Pet* built = Build(*p, FAMILY_CAT, std::vector<uint32>(1, kWolverineBite));
                    if (built)
                    {
                        HoldCamel(*camel);
                        m_rec.Note(std::string("the pet holds 34666: ") + Word(built->Auras().HasAura(34666)));
                    }
                }
                Pet* pet = PetOf(*p);
                if (!pet)
                {
                    return;
                }
                if (k == 0)
                {
                    m_words[0] = Bite(*p, *pet, *camel);
                }
                else if (k == 1)
                {
                    SetPetFocus(*pet, 100);
                    DropForced();
                    Force(*pet, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                    Force(*pet, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
                    Force(*pet, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Crit);
                    int const result = PetCast(*p, *pet, kClaw, *camel);
                    m_rec.Note("the critical Claw answers " + std::to_string(result));
                }
                else
                {
                    m_words[1] = Bite(*p, *pet, *camel);
                    m_words[2] = Bite(*p, *pet, *camel);
                }
            }

            std::string Own(St const& /*st*/) const override
            {
                EndForced();
                if (m_words[0].empty() || m_words[1].empty() || m_words[2].empty())
                {
                    return "BUG(not every Wolverine Bite was tried)";
                }
                std::string const value = "before=" + m_words[0] + ",after=" + m_words[1] + ",again=" + m_words[2];
                bool const ok = value == "before=refused,after=cast,again=refused";
                return value + (ok ? "(OK: " : "(BUG: ") + "Wolverine Bite follows a critical strike, once)";
            }

        private:
            static constexpr uint32 kActMs = 1500;
            static constexpr uint32 kSteps = 3;
            static constexpr uint32 kWolverineBite = 53508;

            static char const* Word(bool value) { return value ? "yes" : "no"; }

            std::string Bite(Player& owner, Pet& pet, Creature& camel)
            {
                ForceCleanHit(pet);
                int const result = PetCast(owner, pet, kWolverineBite, camel);
                m_rec.Note("Wolverine Bite answers " + std::to_string(result));
                return result == SPELL_CAST_OK ? "cast" : "refused";
            }

            std::string m_words[3];
        };
    }

    void RegisterHunterPetAttacksScenarios(Runner& r)
    {
        r.Register(new HunterPetBasicShare());
        r.Register(new HunterPetWildHunt());
        r.Register(new HunterPetSpecialShare());
        r.Register(new HunterPetWolverineBite());
    }
}
